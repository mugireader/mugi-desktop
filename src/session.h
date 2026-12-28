#pragma once

#include <QFutureWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>

#include "cueindex.h"
#include "dictionaries.h"
#include "library.h"
#include "matroska.h"
#include "playerbackend.h"
#include "settings.h"
#include "subtiming.h"

struct SubTrack {
    QString key;       // "ext:<file name>" or "emb:<number>:<lang>"
    QString label;
    QString language;  // normalized tag or empty
    QString detail;
    bool embedded = false;
    CueIndex index;
};

// Everything one watched video needs (FR-01..FR-11): tracks, cue indexes, offsets, the cues shown now,
// navigation, hover scanning and per-video memory. QML sees it as `session`.
class Session : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString videoPath READ videoPath NOTIFY videoChanged)
    Q_PROPERTY(QString title READ title NOTIFY videoChanged)
    Q_PROPERTY(QString scannedText READ scannedText NOTIFY textsChanged)
    Q_PROPERTY(QString secondText READ secondText NOTIFY textsChanged)
    Q_PROPERTY(QString scannedKey READ scannedKey NOTIFY tracksChanged)
    Q_PROPERTY(QString secondKey READ secondKey NOTIFY tracksChanged)
    Q_PROPERTY(QVariantList trackList READ trackList NOTIFY tracksChanged)
    Q_PROPERTY(bool indexing READ indexing NOTIFY tracksChanged)
    Q_PROPERTY(QString toast READ toast NOTIFY toastChanged)
    Q_PROPERTY(QString offsetLabel READ offsetLabel NOTIFY offsetChanged)
    Q_PROPERTY(QString timingTarget READ timingTarget NOTIFY timingChanged)
    Q_PROPERTY(QString timingTrackName READ timingTrackName NOTIFY timingChanged)
    Q_PROPERTY(bool timingFlash READ timingFlash NOTIFY toastChanged)
    Q_PROPERTY(QVariantList popup READ popup NOTIFY popupChanged)
    Q_PROPERTY(bool popupVisible READ popupVisible NOTIFY popupChanged)
    Q_PROPERTY(QString popupRole READ popupRole NOTIFY popupChanged)
    Q_PROPERTY(int hoverStart READ hoverStart NOTIFY popupChanged)
    Q_PROPERTY(int hoverLength READ hoverLength NOTIFY popupChanged)
    Q_PROPERTY(QString popupProfile READ popupProfile NOTIFY popupChanged)
    Q_PROPERTY(QString missingProfile READ missingProfile NOTIFY popupChanged)
    Q_PROPERTY(QString profile READ profile NOTIFY tracksChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(int playlistSize READ playlistSize NOTIFY videoChanged)

public:
    Session(PlayerBackend *player, Dictionaries *dicts, Settings *settings, Library *library, QObject *parent = nullptr);
    ~Session() override;

    QString videoPath() const { return m_path; }
    QString title() const;
    QString scannedText() const { return m_scannedText; }
    QString secondText() const { return m_secondText; }
    QString scannedKey() const { return m_scannedKey; }
    QString secondKey() const { return m_secondKey; }
    QVariantList trackList() const;
    bool indexing() const { return m_pendingIndexing > 0; }
    QString toast() const { return m_toast; }
    QString offsetLabel() const;
    // The track that z/Z and the align keys act on (FR-16): the second line only when it was targeted and
    // is still shown there, else the scanned line.
    QString timingKey() const;
    QString timingTarget() const { return !m_secondKey.isEmpty() && timingKey() == m_secondKey ? "second" : "scanned"; }
    QString timingTrackName() const;
    bool timingFlash() const { return m_timingFlash; }
    QVariantList popup() const { return m_popup; }
    bool popupVisible() const { return m_popupVisible; }
    QString popupRole() const { return m_hoverRole; }
    int hoverStart() const { return m_hoverStart; }
    int hoverLength() const { return m_hoverLength; }
    QString popupProfile() const { return profileId(m_popupProfile); }
    QString missingProfile() const { return m_missingProfile; }
    QString profile() const;
    QString error() const { return m_error; }
    int playlistSize() const { return m_playlist.size(); }

    const QList<SubTrack> &tracks() const { return m_tracks; }
    qint64 offsetFor(const QString &key) const { return m_offsets.value(key, 0); }
    // For tests: block until embedded tracks are read.
    bool waitForIndexing(int timeoutMs = 5000);

    static bool isVideoFile(const QString &path);
    static QString languageName(const QString &tag);

public slots:
    Q_INVOKABLE void open(const QString &path);          // a file, or a folder (opens its first video)
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void seekBy(double seconds);
    Q_INVOKABLE void seekToFraction(double fraction);
    Q_INVOKABLE void previousCue();
    Q_INVOKABLE void nextCue();
    Q_INVOKABLE void alignToPrevious();
    Q_INVOKABLE void alignToNext();
    Q_INVOKABLE void nudge(int ms);
    Q_INVOKABLE void nudgeTrack(const QString &key, int ms);
    Q_INVOKABLE void toggleTimingTarget();
    Q_INVOKABLE void setTimingTarget(const QString &role);
    Q_INVOKABLE void cycleTrack(int direction);
    Q_INVOKABLE void swapLines();
    Q_INVOKABLE void setScanned(const QString &key);
    Q_INVOKABLE void setSecond(const QString &key);
    Q_INVOKABLE void scan(const QString &role, int charIndex);
    Q_INVOKABLE void closePopup();
    Q_INVOKABLE void setProfileOverride(const QString &profile);
    Q_INVOKABLE void nextFile();
    Q_INVOKABLE void previousFile();
    Q_INVOKABLE void rescan();       // repeat the last hover, e.g. when the activation key is pressed
    Q_INVOKABLE void commit();       // save position and choices now
    Q_INVOKABLE void reloadDictionaries();

signals:
    void videoChanged();
    void textsChanged();
    void tracksChanged();
    void toastChanged();
    void offsetChanged();
    void timingChanged();
    void popupChanged();
    void errorChanged();
    void indexingFinished();

private:
    struct EmbeddedResult { QList<MkvTextTrack> tracks; QMap<qint64, QList<Cue>> cues; QString error; };

    void openFile(const QString &path);
    void loadExternal(const QString &path);
    void loadEmbedded(const QString &path);
    void addTrack(const SubTrack &t);
    void autoSelect();
    void onPosition();
    void updateTexts();
    qint64 playbackMs() const { return qRound64(m_player->position() * 1000.0); }
    const SubTrack *track(const QString &key) const;
    const SubTrack *scannedTrack() const { return track(m_scannedKey); }
    QString textAt(const QString &key) const;
    void showToast(const QString &text);
    void seekToCue(const Cue &cue);
    void setSelection(QString scanned, QString second);
    Profile resolveProfile(const QString &role) const;
    void clearPopup();
    VideoMemory memory() const;
    void flashOffset();
    void showTimingToast(const QString &text);
    QString lineName() const { return timingTarget() == "second" ? tr("Top line") : tr("Bottom line"); }

    PlayerBackend *m_player;
    Dictionaries *m_dicts;
    Settings *m_settings;
    Library *m_library;

    QString m_path;
    QStringList m_playlist;
    int m_playIndex = -1;
    QList<SubTrack> m_tracks;
    QString m_scannedKey, m_secondKey, m_timingKey;
    bool m_timingFlash = false;
    QHash<QString, qint64> m_offsets;
    Profile m_profileOverride = Profile::None;
    QString m_scannedText, m_secondText, m_toast, m_error;
    bool m_hasTracksChoice = false, m_userChose = false;
    int m_pendingIndexing = 0;
    int m_generation = 0;
    double m_resumeAt = 0;

    QVariantList m_popup;
    bool m_popupVisible = false;
    QString m_hoverRole, m_lastQuery, m_missingProfile;
    int m_hoverStart = 0, m_hoverLength = 0, m_lastIndex = -1, m_scanGeneration = 0;
    Profile m_popupProfile = Profile::None;
    ScanPauseTracker m_pauseTracker;
    QTimer m_toastTimer, m_saveTimer;
    QFutureWatcher<EmbeddedResult> m_embeddedWatcher;
    QFutureWatcher<QList<DictEntry>> m_lookupWatcher;
    QString m_pendingLookupText;
    Profile m_pendingLookupProfile = Profile::None;
    QString m_pendingLookupRole;
    int m_pendingLookupStart = 0;
};
