#include <QtTest>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>

#include "appcontext.h"
#include "fakeplayer.h"

// Loads the real Main.qml offscreen with the software scene graph and a fake player, then drives it
// with mouse and key events like a user would (FR-04, FR-05, FR-06, FR-11, FR-14).
namespace {
class FakePicker : public FilePicker {
public:
    QString lastPurpose;
    void open(const QString &purpose, bool) override { lastPurpose = purpose; }
};
class NullDownloader : public Downloader {
public:
    void start(const QUrl &, const QString &) override {}
    void cancel() override {}
};
}

class HarnessTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    QString video;
    FakePlayer *player = nullptr;
    FakePicker *picker = nullptr;
    NullDownloader *downloader = nullptr;
    AppContext *ctx = nullptr;
    QQmlApplicationEngine *engine = nullptr;
    QQuickWindow *win = nullptr;

    QQuickItem *item(const char *name) { return win->findChild<QQuickItem *>(name); }
    // Center of character `i` of a cue line, in window coordinates.
    QPoint charPos(const char *cue, int i) {
        QVariant p;
        QMetaObject::invokeMethod(item(cue), "sceneCenterOf", Q_RETURN_ARG(QVariant, p), Q_ARG(QVariant, i));
        return p.toPointF().toPoint();
    }
    // Move first like a real pointer, then click (a bare synthetic click skips the hover update).
    void click(QPoint p) { QTest::mouseMove(win, p); QTest::mouseClick(win, Qt::LeftButton, Qt::NoModifier, p); }
    void key(Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier) { QTest::keyClick(win, k, m); }

private slots:
    void init() {
        const QString fx = FIXTURES_DIR;
        if (!QFile::exists(fx + "/cues.mkv")) QSKIP("run tools/fixtures/build_fixtures.py");
        video = dir.path() + "/Show.E01.mkv";
        for (const char *ext : {".mkv", ".zh.srt", ".en.srt"}) {
            QFile::remove(video.chopped(4) + ext);
            QVERIFY(QFile::copy(fx + "/cues" + ext, video.chopped(4) + ext));
        }
        player = new FakePlayer; picker = new FakePicker; downloader = new NullDownloader;
        AppPaths paths;
        paths.dataDir = dir.path() + "/data" + QString::number(QRandomGenerator::global()->generate());
        paths.settingsIni = paths.dataDir + "/s.ini";
        paths.themeDir = "/nonexistent/mugi";
        paths.languageFile = "/nonexistent/mugi-lang";
        ctx = new AppContext(player, picker, downloader, paths, true);
        QVERIFY(ctx->dictionaries()->importZip(Profile::Chinese, fx + "/zh-test-dict.zip").isEmpty());
        engine = new QQmlApplicationEngine;
        ctx->install(engine);
        engine->load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine->rootObjects().isEmpty());
        win = qobject_cast<QQuickWindow *>(engine->rootObjects().first());
        win->resize(1280, 720);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));
        ctx->session()->open(video);
        ctx->session()->waitForIndexing();
        ctx->session()->setScanned("ext:Show.E01.zh.srt");
        ctx->session()->setSecond("ext:Show.E01.en.srt");
        player->setLength(100);
        player->setTime(7.0);   // 我们吃饭 / We eat
        QTRY_VERIFY(item("bottomCue")->isVisible());
    }
    void cleanup() {
        delete engine; engine = nullptr;
        delete ctx; ctx = nullptr;
        delete player; delete picker; delete downloader;
    }

    void fr04_cue_lines_show_scanned_at_the_bottom_and_second_on_top() {
        QCOMPARE(item("bottomCue")->property("text").toString(), QString::fromUtf8("我们吃饭"));
        QCOMPARE(item("topCue")->property("text").toString(), QString("We eat"));
        QVERIFY(item("topCue")->y() < item("bottomCue")->y());
    }
    void fr05_plain_hover_opens_the_popup_for_the_word_under_the_pointer() {
        QTest::mouseMove(win, charPos("bottomCue", 0));
        QTRY_VERIFY(ctx->session()->popupVisible());
        const QVariantMap e = ctx->session()->popup()[0].toMap();
        QCOMPARE(e["headword"].toString(), QString::fromUtf8("我们"));
        QVERIFY(item("popup")->isVisible());
        QCOMPARE(ctx->session()->hoverLength(), 2);
        // The popup sits above the cue line and does not cover it.
        QVERIFY(item("popup")->y() + item("popup")->height() <= item("bottomCue")->y());
        // FR-14: tone colors reach the model.
        QCOMPARE(e["syllables"].toList()[0].toMap()["tone"].toInt(), 3);
    }
    void fr05_hovering_a_later_character_looks_up_from_there() {
        QTest::mouseMove(win, charPos("bottomCue", 2));
        QTRY_VERIFY(ctx->session()->popupVisible());
        QCOMPARE(ctx->session()->popup()[0].toMap()["headword"].toString(), QString::fromUtf8("吃饭"));
    }
    void fr05_shift_activation_needs_the_key() {
        ctx->settings()->setActivationKey("shift");
        QTest::mouseMove(win, charPos("bottomCue", 0));
        QTest::mouseEvent(QTest::MouseMove, win, Qt::NoButton, Qt::NoModifier, charPos("bottomCue", 0) + QPoint(2, 0));
        QTest::qWait(300);
        QVERIFY(!ctx->session()->popupVisible());
        QTest::mouseEvent(QTest::MouseMove, win, Qt::NoButton, Qt::ShiftModifier, charPos("bottomCue", 0) + QPoint(3, 0));
        QTRY_VERIFY(ctx->session()->popupVisible());
    }
    void fr05_ctrl_and_alt_activation_keys() {
        for (auto [name, mod] : {std::pair<const char *, Qt::KeyboardModifier>{"ctrl", Qt::ControlModifier}, {"alt", Qt::AltModifier}}) {
            ctx->settings()->setActivationKey(name);
            ctx->session()->closePopup();
            QTest::mouseEvent(QTest::MouseMove, win, Qt::NoButton, Qt::ShiftModifier, charPos("bottomCue", 0) + QPoint(1, 0));
            QTest::qWait(150);
            QVERIFY2(!ctx->session()->popupVisible(), name);
            QTest::mouseEvent(QTest::MouseMove, win, Qt::NoButton, mod, charPos("bottomCue", 0) + QPoint(2, 0));
            QTRY_VERIFY2(ctx->session()->popupVisible(), name);
        }
    }
    void fr05_leaving_the_cue_closes_the_popup_after_a_moment() {
        QTest::mouseMove(win, charPos("bottomCue", 0));
        QTRY_VERIFY(ctx->session()->popupVisible());
        QTest::mouseMove(win, QPoint(60, 300));
        QTRY_VERIFY_WITH_TIMEOUT(!ctx->session()->popupVisible(), 2000);
    }
    void fr05_the_scanned_characters_are_marked() {
        QTest::mouseMove(win, charPos("bottomCue", 0));
        QTRY_VERIFY(ctx->session()->popupVisible());
        QCOMPARE(item("bottomCue")->property("markStart").toInt(), 0);
        QCOMPARE(item("bottomCue")->property("markLength").toInt(), 2);
    }
    void fr11_second_line_is_not_scanned_without_a_dictionary_for_english() {
        // English second line: profile falls back to the last used one, so a lookup runs but finds nothing.
        QTest::mouseMove(win, charPos("topCue", 0));
        QTest::qWait(300);
        QVERIFY(!ctx->session()->popupVisible() || ctx->session()->popup().isEmpty());
    }
    void fr06_space_toggles_pause() {
        QVERIFY(!player->paused());
        key(Qt::Key_Space);
        QVERIFY(player->paused());
        key(Qt::Key_Space);
        QVERIFY(!player->paused());
    }
    void fr06_arrow_keys_seek_5_and_60_seconds() {
        player->seeks.clear();
        key(Qt::Key_Right); key(Qt::Key_Left); key(Qt::Key_Up); key(Qt::Key_Down);
        QCOMPARE(player->seeks.size(), 4);
        QCOMPARE(player->seeks[0], 12.0);
        QCOMPARE(player->seeks[1], 7.0);
        QCOMPARE(player->seeks[2], 67.0);
        QCOMPARE(player->seeks[3], 7.0);
    }
    void fr06_ctrl_arrows_jump_between_cues() {
        player->seeks.clear();
        key(Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(player->seeks.last(), 10.020);
        key(Qt::Key_Left, Qt::ControlModifier);
        QCOMPARE(player->seeks.last(), 6.020);   // from 10.02, inside the third cue: the second cue
    }
    void fr06_ctrl_shift_arrows_align_timing() {
        player->setTime(5.0);
        key(Qt::Key_Right, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(ctx->session()->offsetFor("ext:Show.E01.zh.srt"), -1000);
        QCOMPARE(item("bottomCue")->property("text").toString(), QString::fromUtf8("我们吃饭"));
    }
    void fr06_z_and_shift_z_nudge_100_ms() {
        key(Qt::Key_Z);
        QCOMPARE(ctx->session()->offsetFor("ext:Show.E01.zh.srt"), -100);
        key(Qt::Key_Z, Qt::ShiftModifier); key(Qt::Key_Z, Qt::ShiftModifier);
        QCOMPARE(ctx->session()->offsetFor("ext:Show.E01.zh.srt"), 100);
    }
    void fr06_j_cycles_tracks_and_ctrl_t_swaps_lines() {
        const QString before = ctx->session()->scannedKey();
        key(Qt::Key_J);
        QVERIFY(ctx->session()->scannedKey() != before);
        key(Qt::Key_J, Qt::ShiftModifier);
        QCOMPARE(ctx->session()->scannedKey(), before);
        const QString second = ctx->session()->secondKey();
        key(Qt::Key_T, Qt::ControlModifier);
        QCOMPARE(ctx->session()->scannedKey(), second);
        QCOMPARE(item("bottomCue")->property("text").toString(), QString("We eat"));
    }
    void fr17_tab_toggles_the_timing_target_and_shows_the_marker_on_the_top_line() {
        QCOMPARE(ctx->session()->timingTarget(), QString("scanned"));
        QVERIFY(!item("topCue")->findChild<QQuickItem *>("targetMark")->isVisible());
        key(Qt::Key_Tab);
        QCOMPARE(ctx->session()->timingTarget(), QString("second"));
        QTRY_VERIFY(item("topCue")->findChild<QQuickItem *>("targetMark")->isVisible());
        key(Qt::Key_Z);                                   // FR-18 through the real shortcut
        QCOMPARE(ctx->session()->offsetFor("ext:Show.E01.en.srt"), -100);
        QCOMPARE(ctx->session()->offsetFor("ext:Show.E01.zh.srt"), 0);
        key(Qt::Key_Tab);
        QCOMPARE(ctx->session()->timingTarget(), QString("scanned"));
        QTRY_VERIFY(!item("topCue")->findChild<QQuickItem *>("targetMark")->isVisible());
    }
    void fr21_the_bottom_marker_shows_only_while_the_toast_is_up() {
        QVERIFY(!item("bottomCue")->findChild<QQuickItem *>("targetMark")->isVisible());
        key(Qt::Key_Tab); key(Qt::Key_Tab);               // toast for the bottom line
        QTRY_VERIFY(item("bottomCue")->findChild<QQuickItem *>("targetMark")->isVisible());
        QTRY_VERIFY_WITH_TIMEOUT(!item("bottomCue")->findChild<QQuickItem *>("targetMark")->isVisible(), 4000);
    }
    void fr20_clicking_a_line_targets_it_without_pausing() {
        const bool paused = player->paused();
        click(charPos("topCue", 0));
        QCOMPARE(ctx->session()->timingTarget(), QString("second"));
        QCOMPARE(player->paused(), paused);
        click(charPos("bottomCue", 0));
        QCOMPARE(ctx->session()->timingTarget(), QString("scanned"));
        QCOMPARE(player->paused(), paused);
        click(QPoint(60, 300));   // empty video: still toggles pause
        QCOMPARE(player->paused(), !paused);
    }
    void fr20_hover_scanning_still_works_after_a_click() {
        click(charPos("bottomCue", 0));
        QTest::mouseMove(win, charPos("bottomCue", 1));
        QTRY_VERIFY(ctx->session()->popupVisible());
    }
    void fr06_question_mark_shows_the_shortcuts_and_escape_hides_them() {
        QVERIFY(!item("helpOverlay")->isVisible());
        QTest::keyClick(win, Qt::Key_Question);
        QTRY_VERIFY(item("helpOverlay")->isVisible());
        key(Qt::Key_Escape);
        QTRY_VERIFY(!item("helpOverlay")->isVisible());
    }
    void fr06_f_toggles_fullscreen() {
        key(Qt::Key_F);
        QCOMPARE(win->property("fullscreen").toBool(), true);
        key(Qt::Key_Escape);
        QCOMPARE(win->property("fullscreen").toBool(), false);
    }
    void fr01_ctrl_o_opens_the_file_picker() {
        key(Qt::Key_O, Qt::ControlModifier);
        QCOMPARE(picker->lastPurpose, QString("video"));
        emit picker->picked("video", video);
    }
    void fr12_window_renders_and_can_be_grabbed() {
        QTest::mouseMove(win, charPos("bottomCue", 0));
        QTRY_VERIFY(ctx->session()->popupVisible());
        QTest::qWait(200);
        const QImage img = win->grabWindow();
        QVERIFY(!img.isNull());
        QCOMPARE(img.size(), QSize(1280, 720));
        QDir().mkpath("/tmp/mugi-shots");
        img.save("/tmp/mugi-shots/harness-hover.png");
    }
};

int run_harness(int argc, char **argv) { HarnessTests t; return QTest::qExec(&t, argc, argv); }
#include "t_harness.moc"
