#include <QtTest>
#include <QTemporaryDir>

#include "fakeplayer.h"
#include "session.h"

// cues.mkv: embedded jpn track with cues at 2-4, 6-8, 10-12 s; cues.zh.srt / cues.en.srt next to it.
class SessionTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString video, nameBase;
    struct Env {
        FakePlayer player; Dictionaries dicts; Settings settings; Library library; Session session;
        Env(const QString &d) : dicts(d + "/dicts"), settings(d + "/s.ini"), library(d + "/lib.json"), session(&player, &dicts, &settings, &library) {}
    };
    bool setup() {
        const QString fx = FIXTURES_DIR;
        if (!QFile::exists(fx + "/cues.mkv")) return false;
        video = dir.path() + "/Show.E01.mkv";
        for (const char *ext : {"", ".zh.srt", ".en.srt"}) {
            const QString src = fx + "/cues" + (ext[0] ? ext : ".mkv");
            QFile::remove(video.chopped(4) + (ext[0] ? ext : ".mkv"));
            if (!QFile::copy(src, video.chopped(4) + (ext[0] ? ext : ".mkv"))) return false;
        }
        return true;
    }
private slots:
    void initTestCase() { if (!setup()) QSKIP("run tools/fixtures/build_fixtures.py"); }

    void fr03_lists_external_and_embedded_tracks_and_picks_zh_scanned_en_second() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video);
        QVERIFY(e.session.waitForIndexing());
        QStringList keys; for (const auto &t : e.session.tracks()) keys << t.key;
        QVERIFY(keys.contains("ext:Show.E01.zh.srt"));
        QVERIFY(keys.contains("ext:Show.E01.en.srt"));
        QVERIFY(keys.contains("emb:3:jpn"));
        QCOMPARE(e.session.tracks().size(), 3);
        // FR-11: a Japanese or Chinese track is scanned and English goes on top.
        QVERIFY(e.session.scannedKey() == "emb:3:jpn" || e.session.scannedKey() == "ext:Show.E01.zh.srt");
        QCOMPARE(e.session.secondKey(), QString("ext:Show.E01.en.srt"));
    }
    void fr04_texts_follow_playback_time() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt"); e.session.setSecond("ext:Show.E01.en.srt");
        e.player.setTime(3.0);
        QCOMPARE(e.session.scannedText(), QString::fromUtf8("我们走吧"));
        QCOMPARE(e.session.secondText(), QString("Let's go"));
        e.player.setTime(5.0);
        QVERIFY(e.session.scannedText().isEmpty());
    }
    void fr07_navigation_uses_the_embedded_index() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("emb:3:jpn");
        e.player.setTime(3.0);
        e.session.nextCue();
        QCOMPARE(e.player.seeks.last(), 6.020);
        e.session.nextCue();
        QCOMPARE(e.player.seeks.last(), 10.020);
        e.session.previousCue();   // inside the third cue: previous is the second
        QCOMPARE(e.player.seeks.last(), 6.020);
        e.player.setTime(1.0);
        const int n = e.player.seeks.size();
        e.session.previousCue();   // before the first cue: nothing
        QCOMPARE(e.player.seeks.size(), n);
    }
    void fr06_align_to_next_and_previous_sets_the_offset() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt");
        e.player.setTime(5.0);
        e.session.alignToNext();   // the cue starting at 6 s should show now (5 s)
        QCOMPARE(e.session.offsetFor("ext:Show.E01.zh.srt"), -1000);
        QCOMPARE(e.session.scannedText(), QString::fromUtf8("我们吃饭"));
        e.session.alignToPrevious();
        QVERIFY(e.session.offsetFor("ext:Show.E01.zh.srt") != -1000);
    }
    void fr10_nudge_changes_offset_by_100_ms_and_is_remembered() {
        QTemporaryDir d; QString key = "ext:Show.E01.zh.srt";
        {
            Env e(d.path());
            e.session.open(video); e.session.waitForIndexing();
            e.session.setScanned(key);
            e.session.nudge(-100); e.session.nudge(-100);
            QCOMPARE(e.session.offsetFor(key), -200);
            e.session.commit();
        }
        Env again(d.path());
        again.session.open(video); again.session.waitForIndexing();
        QCOMPARE(again.session.offsetFor(key), -200);
        QCOMPARE(again.session.scannedKey(), key);   // FR-03 remembered
    }
    void fr10_offsets_are_per_track() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt"); e.session.nudge(300);
        e.session.setScanned("ext:Show.E01.en.srt");
        QCOMPARE(e.session.offsetFor("ext:Show.E01.en.srt"), 0);
        QCOMPARE(e.session.offsetFor("ext:Show.E01.zh.srt"), 300);
    }
    void fr06_swap_and_cycle_tracks() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt"); e.session.setSecond("ext:Show.E01.en.srt");
        e.session.swapLines();
        QCOMPARE(e.session.scannedKey(), QString("ext:Show.E01.en.srt"));
        QCOMPARE(e.session.secondKey(), QString("ext:Show.E01.zh.srt"));
        const QString before = e.session.scannedKey();
        e.session.cycleTrack(1);
        QVERIFY(e.session.scannedKey() != before);
        e.session.cycleTrack(-1);
        QCOMPARE(e.session.scannedKey(), before);
    }
    void fr01_resume_position_is_remembered() {
        QTemporaryDir d;
        {
            Env e(d.path());
            e.session.open(video); e.session.waitForIndexing();
            e.player.setLength(100); e.player.setTime(15.0);
            e.session.commit();
        }
        Env again(d.path());
        again.session.open(video);
        QCOMPARE(again.player.loadedStart, 15.0);
    }
    void fr01_opening_a_folder_queues_videos_by_name() {
        QTemporaryDir d;
        QDir().mkpath(d.path() + "/vids");
        for (const char *n : {"E02.mkv", "E10.mkv", "E01.mkv", "notes.txt"}) { QFile f(d.path() + "/vids/" + n); f.open(QIODevice::WriteOnly); }
        Env e(d.path());
        e.session.open(d.path() + "/vids");
        QCOMPARE(e.session.playlistSize(), 3);
        QVERIFY(e.player.loadedPath.endsWith("E01.mkv"));
        e.session.nextFile();
        QVERIFY(e.player.loadedPath.endsWith("E02.mkv"));
        e.session.nextFile();
        QVERIFY(e.player.loadedPath.endsWith("E10.mkv"));   // numeric order
    }
    void fr05_scan_looks_up_from_the_hovered_character_and_pause_restores() {
        QTemporaryDir d; Env e(d.path());
        const QString fx = FIXTURES_DIR;
        if (!QFile::exists(fx + "/zh-test-dict.zip")) QSKIP("fixtures");
        QCOMPARE(e.dicts.importZip(Profile::Chinese, fx + "/zh-test-dict.zip"), QString());
        e.settings.setPauseOnScan(true);
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt");
        e.player.setTime(7.0);   // 我们吃饭
        QCOMPARE(e.session.profile(), QString("zh"));
        QSignalSpy spy(&e.session, &Session::popupChanged);
        e.session.scan("scanned", 2);   // 吃饭
        QTRY_VERIFY(e.session.popupVisible());
        const QVariantMap entry = e.session.popup()[0].toMap();
        QCOMPARE(entry["headword"].toString(), QString::fromUtf8("吃饭"));
        QCOMPARE(e.session.hoverStart(), 2);
        QCOMPARE(e.session.hoverLength(), 2);
        QVERIFY(e.player.paused());          // pause on scan
        e.session.closePopup();
        QVERIFY(!e.player.paused());         // BR-01: back to playing
    }
    void fr05_hovering_punctuation_or_outside_closes() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt");
        e.player.setTime(7.0);
        e.session.scan("scanned", 99);
        QVERIFY(!e.session.popupVisible());
    }
    void fr09_missing_dictionary_is_reported_in_the_popup() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt");
        e.player.setTime(7.0);
        e.session.scan("scanned", 0);
        QTRY_VERIFY(e.session.popupVisible());
        QCOMPARE(e.session.missingProfile(), QString("zh"));
    }
    void fr08_profile_override_wins() {
        QTemporaryDir d; Env e(d.path());
        e.session.open(video); e.session.waitForIndexing();
        e.session.setScanned("ext:Show.E01.zh.srt");
        QCOMPARE(e.session.profile(), QString("zh"));
        e.session.setProfileOverride("ja");
        QCOMPARE(e.session.profile(), QString("ja"));
    }
};

int run_session(int argc, char **argv) { SessionTests t; return QTest::qExec(&t, argc, argv); }
#include "t_session.moc"
