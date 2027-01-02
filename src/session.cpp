#include "session.h"

#include <QCollator>
#include <QDir>
#include <QFileInfo>
#include <QtConcurrent>

#include "popupmodel.h"
#include "subtitles.h"
#include "textutil.h"

namespace {
bool isEnglish(const QString &tag) { const QString t = LanguageResolver::normalize(tag); return t == "en" || t == "eng"; }
}

Session::Session(PlayerBackend *player, Dictionaries *dicts, Settings *settings, Library *library, QObject *parent)
    : QObject(parent), m_player(player), m_dicts(dicts), m_settings(settings), m_library(library) {
    connect(m_player, &PlayerBackend::positionChanged, this, &Session::onPosition);
    connect(m_player, &PlayerBackend::endReached, this, [this] {
        if (m_playIndex + 1 < m_playlist.size()) nextFile();
    });
    connect(m_player, &PlayerBackend::notice, this, &Session::showToast);
    connect(m_player, &PlayerBackend::errorOccurred, this, [this](const QString &e) { m_error = e; emit errorChanged(); });
    connect(m_player, &PlayerBackend::fileLoaded, this, [this] {
        // A resume point close to the end would start the credits again: start over instead.
        if (m_resumeAt > 1 && !SubTiming::shouldResume(m_resumeAt, m_player->duration()))
            m_player->seek(0, false, false);
    });
    m_toastTimer.setSingleShot(true);
    m_toastTimer.setInterval(1800);
    connect(&m_toastTimer, &QTimer::timeout, this, [this] { m_toast.clear(); m_timingFlash = false; emit toastChanged(); });
    m_saveTimer.setInterval(5000);
    connect(&m_saveTimer, &QTimer::timeout, this, &Session::commit);
    m_saveTimer.start();
    connect(&m_embeddedWatcher, &QFutureWatcher<EmbeddedResult>::finished, this, [this] {
        const EmbeddedResult r = m_embeddedWatcher.result();
        m_pendingIndexing = 0;
        if (!r.error.isEmpty()) showToast(tr("Could not read the subtitles inside this file."));
        for (const MkvTextTrack &t : r.tracks) {
            SubTrack st;
            st.embedded = true;
            st.language = LanguageResolver::normalize(t.language);
            if (st.language == "und") st.language.clear();
            st.key = QString("emb:%1:%2").arg(t.number).arg(st.language);
            st.label = !t.name.isEmpty() ? t.name : languageName(st.language);
            st.detail = tr("embedded %1").arg(t.codec.section('/', -1).replace("UTF8", "SRT"));
            st.index = CueIndex(r.cues.value(t.number));
            if (!st.index.isEmpty()) m_tracks.append(st);
        }
        autoSelect();
        emit tracksChanged();
        emit indexingFinished();
    });
    connect(&m_lookupWatcher, &QFutureWatcher<QList<DictEntry>>::finished, this, [this] {
        if (m_scanGeneration != m_lookupWatcher.property("gen").toInt()) return;
        const QList<DictEntry> entries = m_lookupWatcher.result();
        m_missingProfile.clear();
        if (entries.isEmpty()) {
            if (!m_dicts->hasDictionaries(m_pendingLookupProfile)) {
                m_missingProfile = profileId(m_pendingLookupProfile);
                m_popup = {};
                m_hoverRole = m_pendingLookupRole;
                m_hoverStart = m_pendingLookupStart;
                m_hoverLength = 1;
                m_popupProfile = m_pendingLookupProfile;
                m_popupVisible = true;
                emit popupChanged();
            } else {
                clearPopup();
            }
            return;
        }
        m_popup = PopupModel::build(entries, m_pendingLookupProfile, m_settings->tonePalette());
        m_popupProfile = m_pendingLookupProfile;
        m_hoverRole = m_pendingLookupRole;
        m_hoverStart = m_pendingLookupStart;
        m_hoverLength = qMax(1, entries.first().matched.size());
        if (m_pauseTracker.onScan(m_settings->pauseOnScan(), m_player->paused())) m_player->setPaused(true);
        m_settings->setLastProfile(profileId(m_pendingLookupProfile));
        m_popupVisible = true;
        emit popupChanged();
    });
}

Session::~Session() { commit(); }

QString Session::title() const {
    const QString base = QFileInfo(m_path).completeBaseName();
    return base.isEmpty() ? QStringLiteral("Mugi") : base;
}

bool Session::isVideoFile(const QString &path) {
    static const QStringList ext{"mkv", "mp4", "m4v", "webm", "avi", "mov", "ts", "m2ts", "flv", "wmv", "mpg", "mpeg", "ogv"};
    return ext.contains(QFileInfo(path).suffix().toLower());
}

QString Session::languageName(const QString &tag) {
    const QString t = LanguageResolver::normalize(tag);
    if (t.isEmpty() || t == "und") return tr("Subtitles");
    if (isEnglish(t)) return QStringLiteral("English");
    if (LanguageResolver::profileFor(t) == Profile::Japanese) return QStringLiteral("Japanese");
    if (LanguageResolver::profileFor(t) == Profile::Chinese) return QStringLiteral("Chinese");
    if (t == "ko" || t == "kor") return QStringLiteral("Korean");
    if (t == "es" || t == "spa") return QStringLiteral("Spanish");
    if (t == "fr" || t == "fre" || t == "fra") return QStringLiteral("French");
    if (t == "de" || t == "ger" || t == "deu") return QStringLiteral("German");
    return t.toUpper();
}

// ---- opening ------------------------------------------------------------------------------------

void Session::open(const QString &path) {
    const QFileInfo fi(path);
    if (fi.isDir()) {
        QDir dir(fi.absoluteFilePath());
        QCollator collator;
        collator.setNumericMode(true);
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        QStringList names = dir.entryList(QDir::Files, QDir::Name);
        std::sort(names.begin(), names.end(), [&](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
        m_playlist.clear();
        for (const QString &n : std::as_const(names)) if (isVideoFile(n)) m_playlist << dir.absoluteFilePath(n);
        if (m_playlist.isEmpty()) { m_error = tr("No videos found in this folder."); emit errorChanged(); return; }
        m_playIndex = 0;
        openFile(m_playlist.first());
        return;
    }
    if (!fi.exists()) { m_error = tr("File not found: %1").arg(path); emit errorChanged(); return; }
    // Queue the other videos of the folder by name, like mpv's autoload.
    QDir dir = fi.absoluteDir();
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    QStringList names = dir.entryList(QDir::Files, QDir::Name);
    std::sort(names.begin(), names.end(), [&](const QString &a, const QString &b) { return collator.compare(a, b) < 0; });
    m_playlist.clear();
    for (const QString &n : std::as_const(names)) if (isVideoFile(n)) m_playlist << dir.absoluteFilePath(n);
    m_playIndex = m_playlist.indexOf(fi.absoluteFilePath());
    if (m_playIndex < 0) { m_playlist = {fi.absoluteFilePath()}; m_playIndex = 0; }
    openFile(fi.absoluteFilePath());
}

void Session::openFile(const QString &path) {
    commit();
    ++m_generation;
    m_path = path;
    m_error.clear();
    m_tracks.clear();
    m_scannedKey.clear();
    m_secondKey.clear();
    m_timingKey.clear();
    m_scannedText.clear();
    m_secondText.clear();
    m_embeddedWatcher.cancel();
    clearPopup();
    const VideoMemory mem = m_library->get(path);
    m_offsets = mem.offsets;
    m_profileOverride = profileFromId(mem.profileOverride);
    m_hasTracksChoice = mem.hasTracks;
    m_userChose = false;
    m_resumeAt = mem.position > 5 ? mem.position : 0;
    loadExternal(path);
    loadEmbedded(path);
    autoSelect();
    m_player->load(path, m_resumeAt);
    emit videoChanged();
    emit tracksChanged();
    emit textsChanged();
    emit offsetChanged();
    emit timingChanged();
    emit errorChanged();
}

void Session::loadExternal(const QString &path) {
    const QFileInfo fi(path);
    const QStringList siblings = fi.absoluteDir().entryList(QDir::Files);
    for (const SubtitleCandidate &c : SubtitleFileMatcher::match(fi.fileName(), siblings)) {
        SubTrack t;
        t.key = "ext:" + c.name;
        t.language = c.language;
        t.label = languageName(c.language);
        t.detail = tr("file .%1").arg(c.format);
        t.index = CueIndex(SubtitleParser::parseFile(fi.absoluteDir().filePath(c.name)));
        if (!t.index.isEmpty()) m_tracks.append(t);
    }
}

void Session::loadEmbedded(const QString &path) {
    static const QStringList containers{"mkv", "mka", "mks", "mk3d", "webm"};
    if (!containers.contains(QFileInfo(path).suffix().toLower())) return;
    m_pendingIndexing = 1;
    m_embeddedWatcher.setFuture(QtConcurrent::run([path]() -> EmbeddedResult {
        EmbeddedResult r;
        FileSource src(path);
        if (!src.ok()) { r.error = "open"; return r; }
        try {
            MatroskaSubtitleReader reader(src);
            r.tracks = reader.textTracks();
            if (!r.tracks.isEmpty()) r.cues = reader.readCues();
        } catch (const std::exception &e) {
            r.error = e.what();
        }
        return r;
    }));
}

bool Session::waitForIndexing(int timeoutMs) {
    if (m_pendingIndexing == 0) return true;
    QEventLoop loop;
    QTimer t;
    t.setSingleShot(true);
    connect(this, &Session::indexingFinished, &loop, &QEventLoop::quit);
    connect(&t, &QTimer::timeout, &loop, &QEventLoop::quit);
    t.start(timeoutMs);
    loop.exec();
    return m_pendingIndexing == 0;
}

// ---- tracks -------------------------------------------------------------------------------------

const SubTrack *Session::track(const QString &key) const {
    for (const SubTrack &t : m_tracks) if (t.key == key) return &t;
    return nullptr;
}

QVariantList Session::trackList() const {
    QVariantList out;
    for (const SubTrack &t : m_tracks)
        out << QVariantMap{{"key", t.key}, {"label", t.label}, {"detail", t.detail}, {"language", t.language},
                           {"scanned", t.key == m_scannedKey}, {"second", t.key == m_secondKey},
                           {"offset", SubTiming::label(offsetFor(t.key))}};
    return out;
}

// FR-03, FR-11: the remembered choice first; else a Japanese/Chinese track for the scanned line and an
// English one for the second line (unless the scanned line is English). Runs after the external tracks
// and again after the embedded ones arrive, so a remembered embedded track still wins.
void Session::autoSelect() {
    QString scanned = m_scannedKey, second = m_secondKey;
    if (!m_userChose) {
        const VideoMemory mem = m_library->get(m_path);
        if (mem.hasTracks && (mem.scannedKey.isEmpty() || track(mem.scannedKey))) {
            scanned = mem.scannedKey;
        } else {
            const Profile last = profileFromId(m_settings->lastProfile());
            const SubTrack *pick = nullptr;
            for (const SubTrack &t : m_tracks) {
                const Profile p = LanguageResolver::profileFor(t.language);
                if (p == Profile::None) continue;
                if (!pick || (p == last && LanguageResolver::profileFor(pick->language) != last)) pick = &t;
            }
            if (!pick) for (const SubTrack &t : m_tracks) if (!isEnglish(t.language)) { pick = &t; break; }
            if (!pick && !m_tracks.isEmpty()) pick = &m_tracks.first();
            scanned = pick ? pick->key : QString();
        }
        if (mem.hasTracks && (mem.secondKey.isEmpty() || track(mem.secondKey))) {
            second = mem.secondKey;
        } else {
            second.clear();
            const SubTrack *s = track(scanned);
            if (s && !isEnglish(s->language))
                for (const SubTrack &t : m_tracks) if (t.key != scanned && isEnglish(t.language)) { second = t.key; break; }
        }
    }
    if (!track(scanned)) scanned.clear();
    if (!track(second) || second == scanned) second.clear();
    m_scannedKey = scanned;
    m_secondKey = second;
    if (m_timingKey != m_scannedKey && m_timingKey != m_secondKey) m_timingKey.clear();
    updateTexts();
    emit offsetChanged();
    emit timingChanged();
}

void Session::setSelection(QString scanned, QString second) {
    m_scannedKey = scanned;
    m_secondKey = second == scanned ? QString() : second;
    // FR-19: the target follows its track between lines and falls back when that track is gone.
    if (m_timingKey != m_scannedKey && m_timingKey != m_secondKey) m_timingKey.clear();
    m_hasTracksChoice = true;
    m_userChose = true;
    clearPopup();
    updateTexts();
    emit tracksChanged();
    emit offsetChanged();
    emit timingChanged();
    commit();
}

void Session::setScanned(const QString &key) {
    if (key == m_secondKey) setSelection(key, m_scannedKey);
    else setSelection(key, m_secondKey);
}
void Session::setSecond(const QString &key) { setSelection(m_scannedKey, key); }
void Session::swapLines() {
    if (m_secondKey.isEmpty()) { showToast(tr("No second line to swap with")); return; }
    setSelection(m_secondKey, m_scannedKey);
    showToast(tr("Scanning %1").arg(track(m_scannedKey) ? track(m_scannedKey)->label : QString()));
}

void Session::cycleTrack(int direction) {
    if (m_tracks.isEmpty()) return;
    int i = -1;
    for (int k = 0; k < m_tracks.size(); ++k) if (m_tracks[k].key == m_scannedKey) i = k;
    const int n = m_tracks.size() + 1;  // the tracks, then "off", like mpv's cycle sub
    int next = ((i < 0 ? m_tracks.size() : i) + direction + n) % n;
    const QString key = next == m_tracks.size() ? QString() : m_tracks[next].key;
    setScanned(key);
    showToast(key.isEmpty() ? tr("Subtitles off") : tr("Subtitles: %1 (%2)").arg(track(key)->label, track(key)->detail));
}

// ---- time and text ------------------------------------------------------------------------------

QString Session::textAt(const QString &key) const {
    const SubTrack *t = track(key);
    if (!t) return {};
    const auto cue = t->index.current(playbackMs() - offsetFor(key));
    return cue ? cue->text : QString();
}

void Session::onPosition() { updateTexts(); }

void Session::updateTexts() {
    const QString a = textAt(m_scannedKey), b = textAt(m_secondKey);
    if (a == m_scannedText && b == m_secondText) return;
    const bool scannedChanged = a != m_scannedText, secondChanged = b != m_secondText;
    m_scannedText = a;
    m_secondText = b;
    // The hovered line moved on, so its popup no longer belongs to what is on screen.
    if (m_popupVisible && ((m_hoverRole == "scanned" && scannedChanged) || (m_hoverRole == "second" && secondChanged))) clearPopup();
    emit textsChanged();
}

void Session::seekToCue(const Cue &cue) {
    const qint64 ms = cue.startMs + CueIndex::LandAfterStartMs + offsetFor(m_scannedKey);
    m_player->seek(qMax<qint64>(0, ms) / 1000.0, false, true);
    // Show the line at once; mpv confirms the position a moment later.
}

void Session::nextCue() {
    const SubTrack *t = scannedTrack();
    if (!t) return;
    if (const auto c = t->index.next(playbackMs() - offsetFor(m_scannedKey))) seekToCue(*c);
}

void Session::previousCue() {
    const SubTrack *t = scannedTrack();
    if (!t) return;
    if (const auto c = t->index.previous(playbackMs() - offsetFor(m_scannedKey))) seekToCue(*c);
}

void Session::alignToNext() {
    const QString key = timingKey();
    const SubTrack *t = track(key);
    if (!t) return;
    const qint64 now = playbackMs();
    if (const auto c = t->index.next(now - offsetFor(key))) {
        m_offsets[key] = SubTiming::alignTo(c->startMs, now);
        flashOffset();
    }
}

void Session::alignToPrevious() {
    const QString key = timingKey();
    const SubTrack *t = track(key);
    if (!t) return;
    const qint64 now = playbackMs();
    if (const auto c = t->index.previous(now - offsetFor(key))) {
        m_offsets[key] = SubTiming::alignTo(c->startMs, now);
        flashOffset();
    }
}

void Session::nudge(int ms) {
    const QString key = timingKey();
    if (!track(key)) return;
    m_offsets[key] = offsetFor(key) + ms;
    flashOffset();
}

// FR-23: the panel buttons adjust any track without moving the target.
void Session::nudgeTrack(const QString &key, int ms) {
    if (!track(key)) return;
    m_offsets[key] = offsetFor(key) + ms;
    updateTexts();
    emit offsetChanged();
    emit tracksChanged();
    commit();
}

void Session::flashOffset() {
    updateTexts();
    emit offsetChanged();
    emit tracksChanged();
    showTimingToast(tr("%1 delay %2").arg(lineName(), offsetLabel()));
    commit();
}

QString Session::timingKey() const {
    if (!m_timingKey.isEmpty() && (m_timingKey == m_scannedKey || m_timingKey == m_secondKey)) return m_timingKey;
    return m_scannedKey;
}

QString Session::timingTrackName() const {
    const SubTrack *t = track(timingKey());
    return t ? t->label : QString();
}

// FR-17, FR-20
void Session::setTimingTarget(const QString &role) {
    if (role == "second" && m_secondKey.isEmpty()) return;
    const QString key = role == "second" ? m_secondKey : m_scannedKey;
    const bool changed = timingKey() != key;
    m_timingKey = key;
    if (changed) emit timingChanged();
    emit offsetChanged();
    const QString which = timingTarget() == "second" ? tr("top line") : tr("bottom line");
    showTimingToast(tr("Timing: %1 \u00b7 %2 \u00b7 %3").arg(which, timingTrackName(), offsetLabel()));
}

void Session::toggleTimingTarget() {
    if (m_secondKey.isEmpty()) {
        m_timingKey.clear();
        showToast(tr("No top line to adjust"));
        return;
    }
    setTimingTarget(timingTarget() == "second" ? "scanned" : "second");
}

void Session::showTimingToast(const QString &text) {
    showToast(text);
    m_timingFlash = true;
    emit toastChanged();
}

QString Session::offsetLabel() const { return SubTiming::label(offsetFor(timingKey())); }

void Session::showToast(const QString &text) {
    m_timingFlash = false;
    m_toast = text;
    emit toastChanged();
    m_toastTimer.start();
}

// ---- playback passthrough -----------------------------------------------------------------------

void Session::togglePause() {
    m_pauseTracker.onUserPlayToggle();
    m_player->setPaused(!m_player->paused());
}
void Session::seekBy(double seconds) { m_player->seek(seconds, true, false); }
void Session::seekToFraction(double f) {
    if (m_player->duration() > 0) m_player->seek(qBound(0.0, f, 1.0) * m_player->duration(), false, false);
}
void Session::nextFile() { if (m_playIndex + 1 < m_playlist.size()) { ++m_playIndex; openFile(m_playlist[m_playIndex]); } }
void Session::previousFile() { if (m_playIndex > 0) { --m_playIndex; openFile(m_playlist[m_playIndex]); } }

// ---- scanning -----------------------------------------------------------------------------------

Profile Session::resolveProfile(const QString &role) const {
    const SubTrack *t = track(role == "second" ? m_secondKey : m_scannedKey);
    return LanguageResolver::resolve(m_profileOverride, t ? t->language : QString(), profileFromId(m_settings->lastProfile()));
}

QString Session::profile() const {
    const SubTrack *t = scannedTrack();
    return profileId(LanguageResolver::resolve(m_profileOverride, t ? t->language : QString(), profileFromId(m_settings->lastProfile())));
}

void Session::setProfileOverride(const QString &p) {
    m_profileOverride = profileFromId(p);
    clearPopup();
    emit tracksChanged();
    commit();
}

void Session::scan(const QString &role, int charIndex) {
    const QString text = role == "second" ? m_secondText : m_scannedText;
    m_lastIndex = charIndex;
    m_hoverRole = role;
    const QString query = LookupText::from(text, charIndex);
    if (query.isEmpty()) { clearPopup(); return; }
    const Profile p = resolveProfile(role);
    const QString queryKey = role + ":" + QString::number(charIndex - 0) + ":" + query;
    if (m_popupVisible && m_hoverRole == role && charIndex >= m_hoverStart && charIndex < m_hoverStart + m_hoverLength
        && p == m_popupProfile && m_lastQuery.startsWith(role + ":"))
        return;  // still on the word already shown
    m_lastQuery = queryKey;
    m_pendingLookupText = query;
    m_pendingLookupProfile = p;
    m_pendingLookupRole = role;
    m_pendingLookupStart = charIndex;
    const int gen = ++m_scanGeneration;
    m_lookupWatcher.setProperty("gen", gen);
    Dictionaries *d = m_dicts;
    m_lookupWatcher.setFuture(QtConcurrent::run([d, p, query] { return d->lookup(p, query); }));
}

void Session::rescan() { if (m_lastIndex >= 0 && !m_hoverRole.isEmpty()) scan(m_hoverRole, m_lastIndex); }

void Session::clearPopup() {
    ++m_scanGeneration;
    m_lastQuery.clear();
    m_lastIndex = -1;
    const bool wasVisible = m_popupVisible;
    m_popupVisible = false;
    m_popup = {};
    m_missingProfile.clear();
    if (m_pauseTracker.onDismiss()) m_player->setPaused(false);
    if (wasVisible) emit popupChanged();
}

void Session::closePopup() { clearPopup(); }

void Session::reloadDictionaries() { clearPopup(); }

// ---- memory -------------------------------------------------------------------------------------

VideoMemory Session::memory() const {
    VideoMemory m;
    m.position = m_player->position();
    m.hasTracks = m_hasTracksChoice;
    m.scannedKey = m_scannedKey;
    m.secondKey = m_secondKey;
    m.offsets = m_offsets;
    m.profileOverride = profileId(m_profileOverride);
    return m;
}

void Session::commit() {
    if (m_path.isEmpty()) return;
    VideoMemory m = memory();
    // Do not overwrite a stored position with 0 before the new file has loaded.
    if (!m_player->loaded() && m.position <= 0) m.position = m_library->get(m_path).position;
    if (m_player->duration() > 0 && m.position > m_player->duration() - 10) m.position = 0;
    m_library->put(m_path, m);
}
