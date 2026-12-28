#include "matroska.h"

#include <QSet>

#include "subtitles.h"
#include "textutil.h"

namespace {
constexpr qint64 ID_SEGMENT = 0x18538067, ID_INFO = 0x1549A966, ID_TIMESTAMP_SCALE = 0x2AD7B1,
    ID_TRACKS = 0x1654AE6B, ID_TRACK_ENTRY = 0xAE, ID_TRACK_NUMBER = 0xD7, ID_TRACK_TYPE = 0x83,
    ID_CODEC_ID = 0x86, ID_LANGUAGE = 0x22B59C, ID_LANGUAGE_BCP47 = 0x22B59D, ID_NAME = 0x536E,
    ID_FLAG_DEFAULT = 0x88, ID_CONTENT_ENCODINGS = 0x6D80, ID_CONTENT_ENCODING = 0x6240,
    ID_CONTENT_COMPRESSION = 0x5034, ID_COMP_ALGO = 0x4254, ID_COMP_SETTINGS = 0x4255,
    ID_CLUSTER = 0x1F43B675, ID_CLUSTER_TIMESTAMP = 0xE7, ID_SIMPLE_BLOCK = 0xA3, ID_BLOCK_GROUP = 0xA0,
    ID_BLOCK = 0xA1, ID_BLOCK_DURATION = 0x9B;
const QSet<qint64> TOP_LEVEL{ID_CLUSTER, 0x1C53BB6B, 0x1043A770, 0x1254C367, 0x1941A469, ID_TRACKS, ID_INFO, 0x114D9B74};
const QSet<QString> TEXT_CODECS{"S_TEXT/UTF8", "S_TEXT/ASS", "S_TEXT/SSA", "S_TEXT/WEBVTT", "S_ASS", "S_SSA"};
}

qint64 BufferSource::read(qint64 pos, char *buf, qint64 len) {
    if (pos >= m_data.size()) return -1;
    const qint64 n = qMin(len, m_data.size() - pos);
    memcpy(buf, m_data.constData() + pos, n);
    return n;
}

qint64 FileSource::read(qint64 pos, char *buf, qint64 len) {
    if (!m_file.seek(pos)) return -1;
    return m_file.read(buf, len);
}

bool MatroskaSubtitleReader::isText(const Track &t) { return t.type == 0x11 && TEXT_CODECS.contains(t.codec); }

int MatroskaSubtitleReader::byteAt(qint64 pos) {
    if (m_bufStart < 0 || pos < m_bufStart || pos >= m_bufStart + m_bufLen) {
        m_bufStart = pos;
        m_bufLen = qMax<qint64>(0, m_src.read(pos, m_buf.data(), m_buf.size()));
        if (m_bufLen == 0) throw MatroskaException("unexpected end");
    }
    return static_cast<unsigned char>(m_buf[pos - m_bufStart]);
}

QByteArray MatroskaSubtitleReader::bytes(qint64 pos, qint64 len) {
    QByteArray out(len, 0);
    qint64 done = 0;
    while (done < len) {
        const qint64 n = m_src.read(pos + done, out.data() + done, len - done);
        if (n <= 0) throw MatroskaException("unexpected end");
        done += n;
    }
    return out;
}

MatroskaSubtitleReader::VInt MatroskaSubtitleReader::readId(qint64 pos) {
    const int first = byteAt(pos);
    const int len = first == 0 ? 0 : __builtin_clz(first) - 23;
    if (len < 1 || len > 4) throw MatroskaException("bad element id");
    qint64 v = first;
    for (int i = 1; i < len; ++i) v = (v << 8) | byteAt(pos + i);
    return {v, len, false};
}

MatroskaSubtitleReader::VInt MatroskaSubtitleReader::readSize(qint64 pos) {
    const int first = byteAt(pos);
    if (first == 0) throw MatroskaException("bad size");
    const int len = __builtin_clz(first) - 23;
    qint64 v = first & (0xFF >> len);
    bool allOnes = v == (0xFF >> len);
    for (int i = 1; i < len; ++i) {
        const int b = byteAt(pos + i);
        allOnes = allOnes && b == 0xFF;
        v = (v << 8) | b;
    }
    return {v, len, allOnes};
}

MatroskaSubtitleReader::Element MatroskaSubtitleReader::element(qint64 pos, qint64 parentEnd) {
    const VInt id = readId(pos);
    const VInt size = readSize(pos + id.length);
    const qint64 start = pos + id.length + size.length;
    if (size.unknown) return {id.value, start, parentEnd - start, true};
    return {id.value, start, size.value, false};
}

qint64 MatroskaSubtitleReader::uintOf(const Element &e) {
    qint64 v = 0;
    for (qint64 i = 0; i < e.size; ++i) v = (v << 8) | byteAt(e.dataStart + i);
    return v;
}

QString MatroskaSubtitleReader::strOf(const Element &e) {
    QString s = QString::fromUtf8(bytes(e.dataStart, e.size));
    while (s.endsWith(QChar(0))) s.chop(1);
    return s;
}

template <typename F> void MatroskaSubtitleReader::children(const Element &parent, F f) {
    qint64 p = parent.dataStart;
    while (p < parent.end()) {
        const Element c = element(p, parent.end());
        f(c);
        p = c.end();
    }
}

QList<MkvTextTrack> MatroskaSubtitleReader::textTracks() {
    if (!m_scannedHeader) scan(false, nullptr);
    QList<MkvTextTrack> out;
    for (const Track &t : std::as_const(m_tracks))
        if (isText(t)) out.append({t.number, t.codec, t.langBcp.isEmpty() ? t.lang : t.langBcp, t.name, t.isDefault});
    return out;
}

QMap<qint64, QList<Cue>> MatroskaSubtitleReader::readCues() {
    QMap<qint64, QList<Cue>> out;
    scan(true, &out);
    return out;
}

void MatroskaSubtitleReader::scan(bool collectBlocks, QMap<qint64, QList<Cue>> *out) {
    m_tracks.clear();
    qint64 pos = 0;
    const qint64 total = m_src.size();
    while (pos < total) {
        const Element e = element(pos, total);
        if (e.id == ID_SEGMENT) { scanSegment(e, collectBlocks, out); break; }
        pos = e.end();
    }
    m_scannedHeader = true;
}

void MatroskaSubtitleReader::scanSegment(const Element &seg, bool collectBlocks, QMap<qint64, QList<Cue>> *out) {
    qint64 pos = seg.dataStart;
    const qint64 end = qMin(seg.end(), m_src.size());
    QSet<qint64> textNumbers;
    while (pos < end) {
        Element e{};
        try { e = element(pos, end); } catch (const MatroskaException &) { break; }
        if (e.id == ID_INFO) {
            children(e, [&](const Element &c) { if (c.id == ID_TIMESTAMP_SCALE) m_timestampScale = uintOf(c); });
        } else if (e.id == ID_TRACKS) {
            children(e, [&](const Element &te) { if (te.id == ID_TRACK_ENTRY) m_tracks.append(parseTrack(te)); });
            for (const Track &t : std::as_const(m_tracks)) if (isText(t)) textNumbers.insert(t.number);
            if (!collectBlocks || textNumbers.isEmpty()) return;
        } else if (e.id == ID_CLUSTER && collectBlocks && !textNumbers.isEmpty()) {
            pos = scanCluster(e, end, textNumbers, *out);
            continue;
        }
        if (e.unknownSize) break;
        pos = e.end();
    }
}

MatroskaSubtitleReader::Track MatroskaSubtitleReader::parseTrack(const Element &te) {
    Track t;
    children(te, [&](const Element &c) {
        switch (c.id) {
        case ID_TRACK_NUMBER: t.number = uintOf(c); break;
        case ID_TRACK_TYPE: t.type = uintOf(c); break;
        case ID_CODEC_ID: t.codec = strOf(c); break;
        case ID_LANGUAGE: t.lang = strOf(c); break;
        case ID_LANGUAGE_BCP47: t.langBcp = strOf(c); break;
        case ID_NAME: t.name = strOf(c); break;
        case ID_FLAG_DEFAULT: t.isDefault = uintOf(c) != 0; break;
        case ID_CONTENT_ENCODINGS:
            children(c, [&](const Element &enc) {
                if (enc.id != ID_CONTENT_ENCODING) return;
                children(enc, [&](const Element &comp) {
                    if (comp.id != ID_CONTENT_COMPRESSION) return;
                    t.compAlgo = 0;
                    children(comp, [&](const Element &s) {
                        if (s.id == ID_COMP_ALGO) t.compAlgo = uintOf(s);
                        if (s.id == ID_COMP_SETTINGS) t.compSettings = bytes(s.dataStart, s.size);
                    });
                });
            });
            break;
        }
    });
    return t;
}

// Returns the position after the cluster. Unknown-size clusters stop at the next top-level element.
qint64 MatroskaSubtitleReader::scanCluster(const Element &cl, qint64 segEnd, const QSet<qint64> &text,
                                           QMap<qint64, QList<Cue>> &out) {
    qint64 clusterTs = 0, p = cl.dataStart;
    const qint64 end = cl.unknownSize ? segEnd : qMin(cl.end(), segEnd);
    while (p < end) {
        Element c{};
        try { c = element(p, end); } catch (const MatroskaException &) { return end; }
        if (cl.unknownSize && TOP_LEVEL.contains(c.id)) return p;
        if (c.id == ID_CLUSTER_TIMESTAMP) {
            clusterTs = uintOf(c);
        } else if (c.id == ID_SIMPLE_BLOCK) {
            block(c, clusterTs, 0, false, text, out);
        } else if (c.id == ID_BLOCK_GROUP) {
            Element blockEl{};
            bool have = false, hasDur = false;
            qint64 duration = 0;
            children(c, [&](const Element &g) {
                if (g.id == ID_BLOCK) { blockEl = g; have = true; }
                if (g.id == ID_BLOCK_DURATION) { duration = uintOf(g); hasDur = true; }
            });
            if (have) block(blockEl, clusterTs, duration, hasDur, text, out);
        }
        p = c.end();
    }
    return end;
}

void MatroskaSubtitleReader::block(const Element &b, qint64 clusterTs, qint64 duration, bool hasDuration,
                                   const QSet<qint64> &text, QMap<qint64, QList<Cue>> &out) {
    const VInt tn = readSize(b.dataStart);
    if (!text.contains(tn.value)) return;
    const qint64 hdr = b.dataStart + tn.length;
    const qint64 rel = static_cast<int16_t>((byteAt(hdr) << 8) | byteAt(hdr + 1));
    const int flags = byteAt(hdr + 2);
    if (flags & 0x06) return;  // laced blocks do not occur for text subtitles
    const qint64 payloadStart = hdr + 3;
    const qint64 payloadLen = b.end() - payloadStart;
    if (payloadLen <= 0) return;
    const Track *track = nullptr;
    for (const Track &t : std::as_const(m_tracks)) if (t.number == tn.value) track = &t;
    if (!track) return;
    const QByteArray raw = decode(bytes(payloadStart, payloadLen), *track);
    const qint64 startMs = (clusterTs + rel) * m_timestampScale / 1000000;
    const qint64 durMs = (hasDuration ? duration : 0) * m_timestampScale / 1000000;
    const QString s = QString::fromUtf8(raw);
    const bool ass = track->codec == "S_TEXT/ASS" || track->codec == "S_TEXT/SSA";
    const QString body = ass ? SubtitleParser::assBlockText(s) : CueText::clean(s);
    out[tn.value].append({startMs, startMs + durMs, body});
}

QByteArray MatroskaSubtitleReader::decode(const QByteArray &data, const Track &t) {
    if (t.compAlgo == 0) {
        // qUncompress wants a 4-byte big-endian expected size first and grows its buffer when it is short.
        const quint32 guess = static_cast<quint32>(qMax<qsizetype>(64, data.size() * 4));
        QByteArray framed;
        framed.append(char(guess >> 24)).append(char(guess >> 16)).append(char(guess >> 8)).append(char(guess));
        framed.append(data);
        return qUncompress(framed);
    }
    if (t.compAlgo == 3) return t.compSettings + data;
    return data;
}
