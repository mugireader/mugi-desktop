#include <QtTest>
#include <QTemporaryDir>

#include "library.h"
#include "mpvplayer.h"
#include "settings.h"
#include "theme.h"
#include "translator.h"

class AppTests : public QObject {
    Q_OBJECT
    static void write(const QString &path, const QByteArray &data) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(data);
    }
private slots:
    // Dolby Vision profile 5 has no SDR/HDR10 base layer: unprocessed it plays green and purple (ADR-0007).
    void fr02_only_dolby_vision_profile_5_needs_conversion() {
        const QVariantMap audio{{"type", "audio"}}, plain{{"type", "video"}};
        const QVariantMap p5{{"type", "video"}, {"dolby-vision-profile", 5}}, p8{{"type", "video"}, {"dolby-vision-profile", 8}};
        QVERIFY(MpvPlayer::needsDolbyVision({audio, p5}));
        QVERIFY(!MpvPlayer::needsDolbyVision({p8, audio}));
        QVERIFY(!MpvPlayer::needsDolbyVision({plain, audio}));
        QVERIFY(!MpvPlayer::needsDolbyVision({}));
    }
    void fr13_theme_falls_back_to_the_mugi_accent_without_omarchy() {
        QTemporaryDir dir;
        Theme theme(dir.path() + "/none");
        QCOMPARE(theme.accent(), QString("#9B2CF5"));
        QCOMPARE(theme.accentForeground(), QString("white"));
        QCOMPARE(theme.radius(), 8);
        QVERIFY(!theme.omarchy());
    }
    void fr13_theme_reads_the_omarchy_accent() {
        QTemporaryDir dir;
        write(dir.path() + "/theme/colors.toml", "accent = \"#112233\"\n");
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#112233"));
        QVERIFY(theme.omarchy());
    }
    void fr13_theme_follows_hyprland_rounding() {
        QTemporaryDir dir;
        const QString response = dir.filePath("response.json"), command = dir.filePath("hyprctl");
        write(command, "#!/bin/sh\ncat '" + response.toUtf8() + "'\n");
        QVERIFY(QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        write(response, "{\"int\":0}");
        Theme theme(dir.path(), nullptr, command);
        QTRY_COMPARE(theme.radius(), 0);   // a real 0 from Hyprland is honoured
        write(response, "{\"int\":6}");
        QTRY_COMPARE(theme.radius(), 6);
    }
    void fr13_translator_falls_back_to_english_for_unknown_strings() {
        QTemporaryDir dir;
        Translator tr(dir.path() + "/language", dir.path());
        QVERIFY(tr.translate("Main", "Save").isNull());
    }
    void fr13_translator_follows_the_language_file_with_regional_fallback() {
        QTemporaryDir dir;
        write(dir.path() + "/language", "pt-BR\n");
        write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})");
        write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})");
        Translator tr(dir.path() + "/language", dir.path());
        QCOMPARE(tr.language(), QString("pt-BR"));
        QCOMPARE(tr.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(tr.translate("Main", "Open"), QString("Abrir"));
    }
    void fr13_translator_without_omarchy_uses_the_system_locale() {
        QTemporaryDir dir;
        const QString code = Translator::readLanguage(dir.path() + "/missing");
        QVERIFY(!code.isEmpty());
        QCOMPARE(code, QLocale::system().name().replace('_', '-').size() >= 2 && QLocale::system().name() != "C"
                           ? QLocale::system().name().replace('_', '-') : QString("en"));
    }
    void fr13_bundled_spanish_catalog_translates_the_window_strings() {
        QTemporaryDir dir;
        write(dir.path() + "/language", "es-AR\n");
        Translator tr(dir.path() + "/language", ":/i18n");
        QCOMPARE(tr.translate("Main", "Open video"), QString("Abrir video"));
        QCOMPARE(tr.translate("Main", "Settings"), QString("Ajustes"));
        QVERIFY(tr.translate("Main", "Not a string").isNull());   // untranslated falls back to English
    }
    void fr12_settings_persist_and_validate() {
        QTemporaryDir dir;
        {
            Settings s(dir.path() + "/s.ini");
            QCOMPARE(s.activationKey(), QString("none"));   // D-04 default
            QVERIFY(!s.pauseOnScan());
            s.setActivationKey("shift"); s.setActivationKey("meta");   // invalid ignored
            s.setTonePalette("pleco"); s.setOledPopup(true); s.setFontSize(500);
        }
        Settings s(dir.path() + "/s.ini");
        QCOMPARE(s.activationKey(), QString("shift"));
        QCOMPARE(s.tonePalette(), QString("pleco"));
        QVERIFY(s.oledPopup());
        QCOMPARE(s.fontSize(), 96);
        QCOMPARE(Settings::modifierFor("alt"), Qt::AltModifier);
        QCOMPARE(Settings::modifierFor("none"), Qt::NoModifier);
    }
    void fr10_library_roundtrip_is_atomic_json() {
        QTemporaryDir dir;
        const QString file = dir.path() + "/sub/lib.json";
        {
            Library lib(file);
            VideoMemory m; m.position = 42.5; m.hasTracks = true; m.scannedKey = "emb:3:jpn"; m.secondKey = "ext:a.en.srt";
            m.offsets["emb:3:jpn"] = -300; m.profileOverride = "zh";
            lib.put("/v/a.mkv", m);
        }
        Library lib(file);
        const VideoMemory m = lib.get("/v/a.mkv");
        QCOMPARE(m.position, 42.5);
        QCOMPARE(m.offsets.value("emb:3:jpn"), -300);
        QCOMPARE(m.profileOverride, QString("zh"));
        QVERIFY(lib.get("/nope").scannedKey.isEmpty());
    }
};

int run_app(int argc, char **argv) { AppTests t; return QTest::qExec(&t, argc, argv); }
#include "t_app.moc"
