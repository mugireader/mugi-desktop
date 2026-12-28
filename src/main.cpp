// mugi: a video player whose subtitles you can scan with Yomitan dictionaries.

#include <clocale>

#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include "appcontext.h"
#include "dictfetcher.h"
#include "mpvplayer.h"
#include "portalfilepicker.h"

int main(int argc, char *argv[]) {
    // The scene graph must be chosen before the first window. OpenGL carries the video; the software
    // backend is used when asked for and on the offscreen platform, where libmpv renders into an image.
    const bool offscreen = qgetenv("QT_QPA_PLATFORM") == "offscreen";
    const bool software = offscreen || qEnvironmentVariableIntValue("MUGI_SOFTWARE") == 1;
    QQuickWindow::setGraphicsApi(software ? QSGRendererInterface::Software : QSGRendererInterface::OpenGL);

    QGuiApplication app(argc, argv);
    // libmpv refuses to start unless numbers parse the C way; Qt sets the locale from the environment.
    setlocale(LC_NUMERIC, "C");
    app.setApplicationName("mugi");
    app.setOrganizationName("mugi");
    app.setApplicationVersion("0.1.0");
    // Matches the window to mugi.desktop, so the compositor (Wayland app_id) and launcher use its icon.
    app.setDesktopFileName("mugi");
    app.setWindowIcon(QIcon::fromTheme("mugi", QIcon(":/mugi-256.png")));
    QQuickStyle::setStyle("Material");

    QCommandLineParser parser;
    parser.setApplicationDescription("Video player with subtitles you can scan.");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("file", "Video file or folder to open.");
    // Development helpers used for screenshots and checks without touching the desktop.
    QCommandLineOption shot("screenshot", "Save the window to <png> and quit.", "png");
    QCommandLineOption seek("seek", "Seek to <seconds> after loading.", "seconds");
    QCommandLineOption hover("hover", "Scan <role>:<index> (role scanned or second) before the screenshot.", "role:index");
    QCommandLineOption delay("delay", "Milliseconds to wait before the screenshot (default 1500).", "ms", "1500");
    QCommandLineOption pause("pause", "Start paused.");
    QCommandLineOption panel("panel", "Open a panel (tracks, dictionaries, settings).", "name");
    QCommandLineOption import("import", "Import a dictionary before opening: <ja|zh>:<zip>.", "profile:zip");
    QCommandLineOption plain("no-omarchy", "Ignore Omarchy's theme and language files (for screenshots).");
    QCommandLineOption size("size", "Window size, WxH.", "size", "1280x720");
    for (auto *o : {&shot, &seek, &hover, &delay, &pause, &panel, &size, &import, &plain}) parser.addOption(*o);
    parser.process(app);

    AppContext::registerTypes();
    MpvPlayer player{QStringLiteral("auto")};
    PortalFilePicker picker;
    NetworkDownloader downloader;
    AppPaths paths;
    paths.dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (parser.isSet(plain)) { paths.themeDir = "/nonexistent/mugi"; paths.languageFile = "/nonexistent/mugi-language"; }
    AppContext ctx(&player, &picker, &downloader, paths, software);
    // Zero-copy hardware frames cannot be drawn by the software renderer.
    player.setHardwareDecoding(software ? QStringLiteral("no") : ctx.settings()->hwdec());

    for (const QString &spec : parser.values(import)) {
        const QString err = ctx.dictionaries()->importZip(profileFromId(spec.section(':', 0, 0)), spec.section(':', 1));
        if (!err.isEmpty()) qWarning().noquote() << "import failed:" << err;
    }

    QQmlApplicationEngine engine;
    ctx.install(&engine);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty()) return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());

    if (parser.isSet(size)) {
        const QStringList wh = parser.value(size).split('x');
        if (wh.size() == 2) window->resize(wh[0].toInt(), wh[1].toInt());
    }
    if (parser.isSet(panel)) window->setProperty("panel", parser.value(panel));

    QString target = parser.positionalArguments().value(0);
    if (target.startsWith("file://")) target = QUrl(target).toLocalFile();
    if (!target.isEmpty()) {
        if (parser.isSet(seek)) {
            const double at = parser.value(seek).toDouble();
            QObject::connect(&player, &PlayerBackend::fileLoaded, &player, [&player, at, &parser, pause = parser.isSet(pause)] {
                player.seek(at, false, true);
                if (pause) player.setPaused(true);
            }, Qt::SingleShotConnection);
        }
        ctx.session()->open(QDir::current().absoluteFilePath(target));
    }

    if (parser.isSet(shot)) {
        QTimer::singleShot(parser.value(delay).toInt(), &app, [&] {
            if (parser.isSet(hover)) {
                const QStringList rh = parser.value(hover).split(':');
                if (rh.size() == 2) ctx.session()->scan(rh[0], rh[1].toInt());
            }
            QTimer::singleShot(parser.isSet(hover) ? 1200 : 100, &app, [&] {
                const QImage img = window->grabWindow();
                img.save(parser.value(shot));
                QCoreApplication::quit();
            });
        });
    }

    const int rc = app.exec();
    ctx.session()->commit();
    return rc;
}
