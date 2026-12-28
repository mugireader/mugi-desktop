#include "library.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

void Library::load() {
    QFile f(m_file);
    if (!f.open(QIODevice::ReadOnly)) return;
    const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
    for (auto it = root.begin(); it != root.end(); ++it) {
        const QJsonObject o = it.value().toObject();
        VideoMemory m;
        m.position = o["position"].toDouble();
        m.hasTracks = o["hasTracks"].toBool();
        m.scannedKey = o["scanned"].toString();
        m.secondKey = o["second"].toString();
        m.profileOverride = o["profile"].toString();
        const QJsonObject offs = o["offsets"].toObject();
        for (auto k = offs.begin(); k != offs.end(); ++k) m.offsets.insert(k.key(), k.value().toInteger());
        m_items.insert(it.key(), m);
    }
}

void Library::put(const QString &videoPath, const VideoMemory &m) {
    m_items.insert(videoPath, m);
    save();
}

bool Library::save() const {
    QJsonObject root;
    for (auto it = m_items.begin(); it != m_items.end(); ++it) {
        QJsonObject offs;
        for (auto k = it->offsets.begin(); k != it->offsets.end(); ++k) offs[k.key()] = k.value();
        root[it.key()] = QJsonObject{{"position", it->position}, {"hasTracks", it->hasTracks}, {"scanned", it->scannedKey},
                                     {"second", it->secondKey}, {"profile", it->profileOverride}, {"offsets", offs}};
    }
    QDir().mkpath(QFileInfo(m_file).absolutePath());
    QSaveFile f(m_file);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    return f.commit();
}
