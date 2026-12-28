#include "dictionaries.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUrl>
#include <QUuid>
#include <QtConcurrent>
#include <map>

#include "hoshidicts.h"

struct Dictionaries::Impl {
    struct Session {
        std::unique_ptr<DictionaryQuery> query;
        std::unique_ptr<Lookup> lookup;
        bool dirty = true;
    };
    std::map<Profile, Session> sessions;
};

Dictionaries::Dictionaries(const QString &root, QObject *parent) : QObject(parent), m_root(root), d(new Impl) {
    QDir().mkpath(root);
    connect(this, &Dictionaries::changed, this, [this] { ++m_revision; });
}

Dictionaries::~Dictionaries() = default;

QString Dictionaries::profileDir(Profile p) const {
    const QString dir = m_root + "/" + profileId(p);
    QDir().mkpath(dir);
    return dir;
}

QList<InstalledDictionary> Dictionaries::list(Profile p) const {
    QMutexLocker lock(&m_lock);
    QList<InstalledDictionary> out;
    QFile f(profileDir(p) + "/dictionaries.json");
    if (!f.open(QIODevice::ReadOnly)) return out;
    for (const auto &v : QJsonDocument::fromJson(f.readAll()).array()) {
        const QJsonObject o = v.toObject();
        out.append({o["dir"].toString(), o["title"].toString(), o["terms"].toInteger(), o["freqs"].toInteger(),
                    o["pitches"].toInteger(), o["kanji"].toInteger(), o["enabled"].toBool(true)});
    }
    return out;
}

bool Dictionaries::hasDictionaries(Profile p) const {
    for (const auto &d : list(p)) if (d.enabled && d.terms > 0) return true;
    return false;
}

void Dictionaries::save(Profile p, QList<InstalledDictionary> items) {
    QJsonArray arr;
    for (const auto &i : items)
        arr.append(QJsonObject{{"dir", i.dir}, {"title", i.title}, {"terms", i.terms}, {"freqs", i.freqs},
                               {"pitches", i.pitches}, {"kanji", i.kanji}, {"enabled", i.enabled}});
    QSaveFile f(profileDir(p) + "/dictionaries.json");
    if (f.open(QIODevice::WriteOnly)) { f.write(QJsonDocument(arr).toJson()); f.commit(); }
    d->sessions[p].dirty = true;
}

static QString safeName(const QString &title, const QSet<QString> &taken) {
    static const QRegularExpression bad(QStringLiteral("[^\\p{L}\\p{N}._-]+"));
    QString base = QString(title).replace(bad, "_");
    while (base.startsWith('_')) base.remove(0, 1);
    while (base.endsWith('_')) base.chop(1);
    if (base.isEmpty()) base = "dictionary";
    base = base.left(60);
    QString name = base;
    for (int i = 2; taken.contains(name); ++i) name = base + "_" + QString::number(i);
    return name;
}

QString Dictionaries::importZip(Profile p, const QString &zipPath, QString *titleOut) {
    QMutexLocker importing(&m_importLock);
    const QString dir = profileDir(p);
    const QString staging = dir + "/.import-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    QDir().mkpath(staging);
    struct Cleanup { QString path; ~Cleanup() { QDir(path).removeRecursively(); } } cleanup{staging};

    const ImportResult r = dictionary_importer::import(zipPath.toStdString(), staging.toStdString(), false);
    if (!r.success)
        return r.error.empty() ? tr("This file is not a Yomitan dictionary.") : QString::fromStdString(r.error);
    const auto &c = r.summary.counts;
    auto meta = [&](const char *k) { const auto it = c.termMeta.find(k); return it == c.termMeta.end() ? 0 : qint64(it->second); };
    InstalledDictionary entry;
    entry.title = QString::fromStdString(r.title);
    entry.terms = qint64(c.terms.total);
    entry.freqs = meta("freq");
    entry.pitches = meta("pitch") + meta("ipa");
    entry.kanji = qint64(c.kanji.total);
    if (entry.terms + entry.freqs + entry.pitches + entry.kanji == 0)
        return tr("The dictionary had no terms, frequencies, pitch or kanji.");
    const auto produced = QDir(staging).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (produced.isEmpty()) return tr("The dictionary had no supported contents.");

    QList<InstalledDictionary> existing = list(p);
    QMutexLocker lock(&m_lock);
    QSet<QString> taken;
    int replaced = -1;
    for (int i = 0; i < existing.size(); ++i) {
        taken.insert(existing[i].dir);
        if (existing[i].title == entry.title) replaced = i;
    }
    entry.dir = replaced >= 0 ? existing[replaced].dir : safeName(entry.title, taken);
    entry.enabled = replaced >= 0 ? existing[replaced].enabled : true;
    QDir(dir + "/" + entry.dir).removeRecursively();
    if (!QDir().rename(staging + "/" + produced.first(), dir + "/" + entry.dir))
        return tr("Could not store the dictionary.");
    if (replaced >= 0) existing[replaced] = entry; else existing.append(entry);
    save(p, existing);
    lock.unlock();
    if (titleOut) *titleOut = entry.title;
    emit changed();
    return {};
}

void Dictionaries::remove(Profile p, const QString &dir) {
    auto items = list(p);
    QMutexLocker lock(&m_lock);
    QDir(profileDir(p) + "/" + dir).removeRecursively();
    items.erase(std::remove_if(items.begin(), items.end(), [&](const auto &i) { return i.dir == dir; }), items.end());
    save(p, items);
    lock.unlock();
    emit changed();
}

void Dictionaries::setEnabled(Profile p, const QString &dir, bool enabled) {
    auto items = list(p);
    for (auto &i : items) if (i.dir == dir) i.enabled = enabled;
    QMutexLocker lock(&m_lock);
    save(p, items);
    lock.unlock();
    emit changed();
}

void Dictionaries::move(Profile p, const QString &dir, int delta) {
    auto items = list(p);
    int i = -1;
    for (int k = 0; k < items.size(); ++k) if (items[k].dir == dir) i = k;
    const int j = qBound(0, i + delta, int(items.size()) - 1);
    if (i < 0 || i == j) return;
    items.move(i, j);
    QMutexLocker lock(&m_lock);
    save(p, items);
    lock.unlock();
    emit changed();
}

QList<DictEntry> Dictionaries::lookup(Profile p, const QString &text, int maxResults) {
    QList<DictEntry> out;
    if (p == Profile::None || text.trimmed().isEmpty()) return out;
    const auto items = list(p);
    QMutexLocker lock(&m_lock);
    auto &s = d->sessions[p];
    if (!s.query) {
        s.query = std::make_unique<DictionaryQuery>();
        s.lookup = std::make_unique<Lookup>(*s.query, language::get(profileId(p).toStdString()));
        s.dirty = true;
    }
    if (s.dirty) {
        // A fresh query object is the simplest way to drop the old dictionary set.
        s.query = std::make_unique<DictionaryQuery>();
        s.lookup = std::make_unique<Lookup>(*s.query, language::get(profileId(p).toStdString()));
        const QString base = profileDir(p);
        for (const auto &i : items) {
            if (!i.enabled) continue;
            const std::string path = (base + "/" + i.dir).toStdString();
            if (i.terms > 0) s.query->try_add_term_dict(path);
            if (i.freqs > 0) s.query->try_add_freq_dict(path);
            if (i.pitches > 0) s.query->try_add_pitch_dict(path);
            if (i.kanji > 0) s.query->try_add_kanji_dict(path);
        }
        s.dirty = false;
    }
    const auto results = s.lookup->lookup(text.toStdString(), maxResults, 16, LookupOptions{});
    for (const LookupResult &r : results) {
        DictEntry e;
        e.matched = QString::fromStdString(r.matched);
        e.expression = QString::fromStdString(r.term.expression);
        e.reading = QString::fromStdString(r.term.reading);
        for (const auto &g : r.term.glossaries)
            e.glossaries.append({QString::fromStdString(g.dict_name), QString::fromStdString(g.glossary),
                                 QString::fromStdString(g.definition_tags), QString::fromStdString(g.term_tags)});
        for (const auto &f : r.term.frequencies) {
            FrequencyBlock b{QString::fromStdString(f.dict_name), {}};
            for (const auto &v : f.frequencies)
                b.values << (v.display_value.empty() ? QString::number(v.value) : QString::fromStdString(v.display_value));
            e.frequencies.append(b);
        }
        for (const auto &pe : r.term.pitches) {
            PitchBlock b{QString::fromStdString(pe.dict_name), {}};
            for (const auto &pi : pe.pitches) b.positions << pi.position;
            e.pitches.append(b);
        }
        if (!r.trace_candidates.empty())
            for (const auto &t : r.trace_candidates.front().trace)
                if (!t.name.empty()) e.deinflection << QString::fromStdString(t.name);
        out.append(e);
    }
    return out;
}

QVariantList Dictionaries::dictionaryList(const QString &profile) const {
    QVariantList out;
    for (const auto &i : list(profileFromId(profile))) {
        QStringList kinds;
        if (i.terms > 0) kinds << tr("Terms");
        if (i.freqs > 0) kinds << tr("Frequency");
        if (i.pitches > 0) kinds << tr("Pitch");
        if (i.kanji > 0) kinds << tr("Kanji");
        out << QVariantMap{{"dir", i.dir}, {"title", i.title}, {"kinds", kinds.join(" · ")}, {"enabled", i.enabled}};
    }
    return out;
}

void Dictionaries::importAsync(const QString &profile, const QUrl &file) {
    const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    (void)QtConcurrent::run([this, profile, path] {
        QString title;
        const QString err = importZip(profileFromId(profile), path, &title);
        emit importFinished(profile, err.isEmpty(), err.isEmpty() ? title : err);
    });
}

void Dictionaries::removeDictionary(const QString &profile, const QString &dir) { remove(profileFromId(profile), dir); }
void Dictionaries::toggleDictionary(const QString &profile, const QString &dir, bool enabled) { setEnabled(profileFromId(profile), dir, enabled); }
void Dictionaries::moveDictionary(const QString &profile, const QString &dir, int delta) { move(profileFromId(profile), dir, delta); }
