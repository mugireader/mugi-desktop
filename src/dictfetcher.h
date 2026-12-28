#pragma once

#include <QObject>
#include <QUrl>

#include "dictionaries.h"

// How bytes get from a URL to a file. Production uses QNetworkAccessManager; tests inject a fake (NFR-03).
class Downloader : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual void start(const QUrl &url, const QString &destination) = 0;
    virtual void cancel() = 0;
signals:
    void progress(qint64 received, qint64 total);
    void finished(bool ok, const QString &error);
};

class NetworkDownloader : public Downloader {
    Q_OBJECT
public:
    explicit NetworkDownloader(QObject *parent = nullptr);
    ~NetworkDownloader() override;
    void start(const QUrl &url, const QString &destination) override;
    void cancel() override;
private:
    struct Impl;
    Impl *d;
};

struct PinnedDictionary {
    QString profile, fileName, url, sha256, label;
};

// First-run download of Jitendex and CC-CEDICT, pinned by SHA-256 (FR-09). Same URLs and hashes as
// mugi-reader tools/bundle/fetch_dictionaries.py. A file with the wrong hash is deleted, never imported.
class DictFetcher : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
public:
    DictFetcher(Dictionaries *dicts, Downloader *downloader, const QString &cacheDir, QObject *parent = nullptr);
    static QList<PinnedDictionary> pinned();
    static QString sha256File(const QString &path);

    bool busy() const { return m_busy; }
    double progress() const { return m_progress; }
    QString status() const { return m_status; }

    Q_INVOKABLE void start(const QString &profile);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE QString labelFor(const QString &profile) const;

signals:
    void busyChanged();
    void progressChanged();
    void statusChanged();
    void finished(const QString &profile, bool ok, const QString &message);

private:
    void setStatus(const QString &s);
    void finish(const QString &profile, bool ok, const QString &message);

    Dictionaries *m_dicts;
    Downloader *m_downloader;
    QString m_cacheDir, m_status, m_current;
    bool m_busy = false;
    double m_progress = 0;
};
