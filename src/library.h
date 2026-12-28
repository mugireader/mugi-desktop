#pragma once

#include <QHash>
#include <QJsonObject>
#include <QString>

// What the app remembers about each video (FR-01, FR-03, FR-10): position, picked tracks, per-track
// offsets and the profile override. Stored as one JSON file, written atomically.
struct VideoMemory {
    double position = 0;
    bool hasTracks = false;      // false until the user (or the auto-pick) stored a choice
    QString scannedKey, secondKey;
    QHash<QString, qint64> offsets;
    QString profileOverride;     // "", "ja" or "zh"
};

class Library {
public:
    explicit Library(const QString &file) : m_file(file) { load(); }
    VideoMemory get(const QString &videoPath) const { return m_items.value(videoPath); }
    void put(const QString &videoPath, const VideoMemory &m);
    bool save() const;
private:
    void load();
    QString m_file;
    QHash<QString, VideoMemory> m_items;
};
