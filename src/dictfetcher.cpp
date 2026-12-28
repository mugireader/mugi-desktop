#include "dictfetcher.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QtConcurrent>

struct NetworkDownloader::Impl {
    QNetworkAccessManager nam;
    QNetworkReply *reply = nullptr;
    QFile file;
};

NetworkDownloader::NetworkDownloader(QObject *parent) : Downloader(parent), d(new Impl) {}
NetworkDownloader::~NetworkDownloader() { cancel(); delete d; }

void NetworkDownloader::start(const QUrl &url, const QString &destination) {
    QDir().mkpath(QFileInfo(destination).absolutePath());
    d->file.setFileName(destination);
    if (!d->file.open(QIODevice::WriteOnly)) { emit finished(false, tr("Cannot write %1").arg(destination)); return; }
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    d->reply = d->nam.get(req);
    connect(d->reply, &QNetworkReply::readyRead, this, [this] { d->file.write(d->reply->readAll()); });
    connect(d->reply, &QNetworkReply::downloadProgress, this, &Downloader::progress);
    connect(d->reply, &QNetworkReply::finished, this, [this] {
        QNetworkReply *r = d->reply;
        d->reply = nullptr;
        d->file.write(r->readAll());
        d->file.close();
        const bool ok = r->error() == QNetworkReply::NoError;
        const QString err = r->errorString();
        r->deleteLater();
        if (!ok) d->file.remove();
        emit finished(ok, err);
    });
}

void NetworkDownloader::cancel() {
    if (d->reply) { d->reply->abort(); }
}

QList<PinnedDictionary> DictFetcher::pinned() {
    return {
        {"ja", "jitendex-yomitan.zip",
         "https://github.com/stephenmk/stephenmk.github.io/releases/download/2026.11.23.0/jitendex-yomitan.zip",
         "18d1821d46047dcdeebe6d57a5bd2aade2490fe18251ff1159d584b93a035e1e", "Jitendex"},
        {"zh", "CC-CEDICT.zip",
         "https://github.com/MarvNC/cc-cedict-yomitan/releases/download/2026-12-27/CC-CEDICT.zip",
         "ba08e39df7aae654a6b9d7165e2e51df4d65a365b300748ed7ff99f3529ad1d6", "CC-CEDICT"},
    };
}

QString DictFetcher::sha256File(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(&f);
    return QString::fromLatin1(h.result().toHex());
}

DictFetcher::DictFetcher(Dictionaries *dicts, Downloader *downloader, const QString &cacheDir, QObject *parent)
    : QObject(parent), m_dicts(dicts), m_downloader(downloader), m_cacheDir(cacheDir) {
    connect(m_downloader, &Downloader::progress, this, [this](qint64 got, qint64 total) {
        m_progress = total > 0 ? double(got) / double(total) : 0;
        emit progressChanged();
    });
}

QString DictFetcher::labelFor(const QString &profile) const {
    for (const auto &p : pinned()) if (p.profile == profile) return p.label;
    return {};
}

void DictFetcher::setStatus(const QString &s) { m_status = s; emit statusChanged(); }

void DictFetcher::finish(const QString &profile, bool ok, const QString &message) {
    m_busy = false;
    emit busyChanged();
    setStatus(message);
    emit finished(profile, ok, message);
}

void DictFetcher::start(const QString &profile) {
    if (m_busy) return;
    for (const PinnedDictionary &p : pinned()) {
        if (p.profile != profile) continue;
        m_busy = true;
        m_current = profile;
        m_progress = 0;
        emit busyChanged();
        emit progressChanged();
        setStatus(tr("Downloading %1").arg(p.label));
        const QString part = m_cacheDir + "/" + p.fileName + ".part";
        disconnect(m_downloader, &Downloader::finished, this, nullptr);
        connect(m_downloader, &Downloader::finished, this, [this, p, part](bool ok, const QString &err) {
            disconnect(m_downloader, &Downloader::finished, this, nullptr);
            if (!ok) { QFile::remove(part); finish(p.profile, false, tr("Download failed: %1").arg(err)); return; }
            setStatus(tr("Checking %1").arg(p.label));
            const QString got = sha256File(part);
            if (got != p.sha256) {
                QFile::remove(part);
                finish(p.profile, false, tr("The downloaded %1 file is not the expected one and was discarded.").arg(p.label));
                return;
            }
            const QString zip = m_cacheDir + "/" + p.fileName;
            QFile::remove(zip);
            QFile::rename(part, zip);
            setStatus(tr("Importing %1, this takes a minute").arg(p.label));
            auto *watcher = new QFutureWatcher<QString>(this);
            connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher, p, zip] {
                const QString error = watcher->result();
                watcher->deleteLater();
                QFile::remove(zip);
                finish(p.profile, error.isEmpty(), error.isEmpty() ? tr("%1 is ready").arg(p.label) : error);
            });
            watcher->setFuture(QtConcurrent::run([this, p, zip] { return m_dicts->importZip(profileFromId(p.profile), zip); }));
        });
        m_downloader->start(QUrl(p.url), part);
        return;
    }
}

void DictFetcher::cancel() {
    if (m_busy) m_downloader->cancel();
}
