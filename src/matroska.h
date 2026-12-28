#pragma once

#include <QByteArray>
#include <QFile>
#include <QMap>
#include <QSet>
#include <stdexcept>
#include <vector>

#include "cue.h"

// Random-access bytes, so the Matroska reader can skip video and audio data without reading it.
class ByteSource {
public:
    virtual ~ByteSource() = default;
    virtual qint64 size() const = 0;
    // Reads up to len bytes at pos; returns the count read, or -1 at the end.
    virtual qint64 read(qint64 pos, char *buf, qint64 len) = 0;
};

class BufferSource : public ByteSource {
public:
    explicit BufferSource(QByteArray data) : m_data(std::move(data)) {}
    qint64 size() const override { return m_data.size(); }
    qint64 read(qint64 pos, char *buf, qint64 len) override;
private:
    QByteArray m_data;
};

class FileSource : public ByteSource {
public:
    explicit FileSource(const QString &path) : m_file(path) { m_ok = m_file.open(QIODevice::ReadOnly); }
    bool ok() const { return m_ok; }
    qint64 size() const override { return m_file.size(); }
    qint64 read(qint64 pos, char *buf, qint64 len) override;
private:
    QFile m_file;
    bool m_ok = false;
};

struct MkvTextTrack {
    qint64 number = 0;
    QString codec;
    QString language;  // BCP-47 tag if present, else the ISO 639-2 code
    QString name;
    bool isDefault = true;
    bool operator==(const MkvTextTrack &o) const {
        return number == o.number && codec == o.codec && language == o.language && name == o.name && isDefault == o.isDefault;
    }
};

class MatroskaException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Reads the text subtitle tracks of a Matroska/WebM file (ADR-0005): the track list and every block of
// S_TEXT/UTF8, S_TEXT/ASS, S_TEXT/SSA and S_TEXT/WEBVTT tracks, with zlib and header-stripping content
// compression. Everything else is skipped by seeking past it. Ported from mugi-reader Matroska.kt.
class MatroskaSubtitleReader {
public:
    explicit MatroskaSubtitleReader(ByteSource &src) : m_src(src) {}
    QList<MkvTextTrack> textTracks();
    // All cues of the text tracks, keyed by track number. Reads the whole cluster structure once.
    QMap<qint64, QList<Cue>> readCues();

private:
    struct Track {
        qint64 number = 0, type = 0;
        QString codec, lang, langBcp, name;
        bool isDefault = true;
        qint64 compAlgo = -1;
        QByteArray compSettings;
    };
    struct VInt { qint64 value; int length; bool unknown; };
    struct Element {
        qint64 id, dataStart, size;
        bool unknownSize;
        qint64 end() const { return dataStart + size; }
    };

    int byteAt(qint64 pos);
    QByteArray bytes(qint64 pos, qint64 len);
    VInt readId(qint64 pos);
    VInt readSize(qint64 pos);
    Element element(qint64 pos, qint64 parentEnd);
    qint64 uintOf(const Element &e);
    QString strOf(const Element &e);
    template <typename F> void children(const Element &parent, F f);
    void scan(bool collectBlocks, QMap<qint64, QList<Cue>> *out);
    void scanSegment(const Element &seg, bool collectBlocks, QMap<qint64, QList<Cue>> *out);
    Track parseTrack(const Element &te);
    qint64 scanCluster(const Element &cl, qint64 segEnd, const QSet<qint64> &text, QMap<qint64, QList<Cue>> &out);
    void block(const Element &b, qint64 clusterTs, qint64 duration, bool hasDuration, const QSet<qint64> &text,
               QMap<qint64, QList<Cue>> &out);
    static QByteArray decode(const QByteArray &data, const Track &t);
    static bool isText(const Track &t);

    ByteSource &m_src;
    std::vector<char> m_buf = std::vector<char>(64 * 1024);
    qint64 m_bufStart = -1;
    qint64 m_bufLen = 0;
    qint64 m_timestampScale = 1000000;
    QList<Track> m_tracks;
    bool m_scannedHeader = false;
};
