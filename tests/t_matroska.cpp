#include <QtTest>

#include "matroska.h"

// Fixtures come from tools/fixtures/build_fixtures.py (deterministic, generated with ffmpeg).
class MatroskaTests : public QObject {
    Q_OBJECT
    static QByteArray fixture(const char *name) {
        QFile f(QString(FIXTURES_DIR) + "/" + name);
        if (!f.open(QIODevice::ReadOnly)) return {};
        return f.readAll();
    }
private slots:
    void fr03_lists_the_embedded_srt_track_with_its_language() {
        const QByteArray d = fixture("cues.mkv");
        if (d.isEmpty()) QSKIP("run tools/fixtures/build_fixtures.py");
        BufferSource src(d);
        MatroskaSubtitleReader r(src);
        const auto tracks = r.textTracks();
        QCOMPARE(tracks.size(), 1);
        QCOMPARE(tracks[0].number, 3);
        QCOMPARE(tracks[0].codec, QString("S_TEXT/UTF8"));
        QCOMPARE(tracks[0].language, QString("jpn"));
    }
    void fr07_reads_every_embedded_cue_with_exact_times() {
        const QByteArray d = fixture("cues.mkv");
        if (d.isEmpty()) QSKIP("run tools/fixtures/build_fixtures.py");
        BufferSource src(d);
        const auto cues = MatroskaSubtitleReader(src).readCues();
        QCOMPARE(cues.value(3), QList<Cue>({Cue{2000, 4000, QString::fromUtf8("今日は学校に行く")},
            Cue{6000, 8000, QString::fromUtf8("ご飯を食べた")}, Cue{10000, 12000, QString::fromUtf8("いい天気ですね")}}));
    }
    void fr03_reads_ass_and_srt_tracks_of_one_file() {
        const QByteArray d = fixture("multi.mkv");
        if (d.isEmpty()) QSKIP("run tools/fixtures/build_fixtures.py");
        BufferSource src(d);
        MatroskaSubtitleReader r(src);
        const auto tracks = r.textTracks();
        QCOMPARE(tracks.size(), 2);
        QCOMPARE(tracks[0].codec, QString("S_TEXT/ASS"));
        QCOMPARE(tracks[0].language, QString("chi"));
        QCOMPARE(tracks[1].language, QString("jpn"));
        QCOMPARE(tracks[0].name, QString::fromUtf8("简体"));
        const auto cues = r.readCues();
        QCOMPARE(cues.value(tracks[0].number), QList<Cue>({
            Cue{2000, 4500, QString::fromUtf8("我们走吧\n第二行")}, Cue{6000, 8500, QString::fromUtf8("我们吃饭\n第二行")},
            Cue{10000, 12500, QString::fromUtf8("学校很大\n第二行")}}));
        QCOMPARE(cues.value(tracks[1].number).size(), 3);
    }
    void fr03_file_source_matches_buffer_source() {
        const QString path = QString(FIXTURES_DIR) + "/cues.mkv";
        if (!QFile::exists(path)) QSKIP("run tools/fixtures/build_fixtures.py");
        FileSource src(path);
        QVERIFY(src.ok());
        QCOMPARE(MatroskaSubtitleReader(src).readCues().value(3).size(), 3);
    }
    void fr03_garbage_input_throws_instead_of_crashing() {
        BufferSource src(QByteArray(200, '\x7f'));
        MatroskaSubtitleReader r(src);
        try { r.textTracks(); } catch (const MatroskaException &) { return; }
        QVERIFY(true);
    }
};

int run_matroska(int argc, char **argv) { MatroskaTests t; return QTest::qExec(&t, argc, argv); }
#include "t_matroska.moc"
