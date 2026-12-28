#pragma once

#include <QMutex>
#include <QObject>
#include <QVariantList>
#include <memory>

#include "popupmodel.h"
#include "subtitles.h"

struct InstalledDictionary {
    QString dir, title;
    qint64 terms = 0, freqs = 0, pitches = 0, kanji = 0;
    bool enabled = true;
};

// Imports Yomitan dictionaries per profile and answers lookups through hoshidicts (FR-08, ADR-0004).
// Layout: <root>/<profile>/<dir>/ holds what the native importer wrote; <root>/<profile>/dictionaries.json
// holds titles, counts, order and the enabled flag. Mirrors mugi-reader's DictionaryManager: the metadata
// lock is only held briefly, so lists and lookups work while a long import runs under the import lock.
class Dictionaries : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)
public:
    explicit Dictionaries(const QString &root, QObject *parent = nullptr);
    ~Dictionaries() override;

    int revision() const { return m_revision; }
    Q_INVOKABLE bool hasProfileDictionaries(const QString &profile) const { return hasDictionaries(profileFromId(profile)); }
    QList<InstalledDictionary> list(Profile p) const;
    bool hasDictionaries(Profile p) const;
    // Synchronous import of one Yomitan zip. Returns an error message, or an empty string on success.
    QString importZip(Profile p, const QString &zipPath, QString *titleOut = nullptr);
    void remove(Profile p, const QString &dir);
    void setEnabled(Profile p, const QString &dir, bool enabled);
    void move(Profile p, const QString &dir, int delta);

    // Longest-match lookup of `text` for `p`. Safe to call off the main thread.
    QList<DictEntry> lookup(Profile p, const QString &text, int maxResults = 16);

    // QML API
    Q_INVOKABLE QVariantList dictionaryList(const QString &profile) const;
    Q_INVOKABLE void importAsync(const QString &profile, const QUrl &file);
    Q_INVOKABLE void removeDictionary(const QString &profile, const QString &dir);
    Q_INVOKABLE void toggleDictionary(const QString &profile, const QString &dir, bool enabled);
    Q_INVOKABLE void moveDictionary(const QString &profile, const QString &dir, int delta);

signals:
    void changed();
    void importFinished(const QString &profile, bool ok, const QString &message);

private:
    struct Impl;
    QString profileDir(Profile p) const;
    void save(Profile p, QList<InstalledDictionary> items);

    QString m_root;
    int m_revision = 0;
    mutable QMutex m_lock, m_importLock;
    std::unique_ptr<Impl> d;
};
