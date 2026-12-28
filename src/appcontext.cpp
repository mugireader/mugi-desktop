#include "appcontext.h"

#include <QCoreApplication>
#include <QFontDatabase>
#include <QQmlContext>

#include "mpvvideo.h"

AppContext::AppContext(PlayerBackend *player, FilePicker *picker, Downloader *downloader, const AppPaths &paths,
                       bool software, QObject *parent)
    : QObject(parent), m_player(player), m_picker(picker) {
    m_translator = std::make_unique<Translator>(paths.languageFile, paths.catalogDir);
    QCoreApplication::installTranslator(m_translator.get());
    m_theme = std::make_unique<Theme>(paths.themeDir, nullptr, paths.hyprctl);
    m_settings = std::make_unique<Settings>(paths.settingsIni);
    m_library = std::make_unique<Library>(paths.dataDir + "/library.json");
    m_dicts = std::make_unique<Dictionaries>(paths.dataDir + "/dictionaries");
    m_fetcher = std::make_unique<DictFetcher>(m_dicts.get(), downloader, paths.dataDir + "/downloads");
    m_session = std::make_unique<Session>(player, m_dicts.get(), m_settings.get(), m_library.get());

    auto family = [](const QString &file, const QString &fallback) {
        const int id = QFontDatabase::addApplicationFont(file);
        const QStringList f = id >= 0 ? QFontDatabase::applicationFontFamilies(id) : QStringList();
        return f.isEmpty() ? fallback : f.first();
    };
    m_ui["family"] = family(":/fonts/SpaceGrotesk.ttf", "sans-serif");
    m_ui["mono"] = family(":/fonts/JetBrainsMono.ttf", "monospace");
    m_ui["software"] = software;
    m_ui["stillFrame"] = QString();
}

AppContext::~AppContext() { QCoreApplication::removeTranslator(m_translator.get()); }

void AppContext::registerTypes() { registerMpvVideoTypes(); }

void AppContext::install(QQmlEngine *engine) {
    QObject::connect(m_translator.get(), &Translator::changed, engine, &QQmlEngine::retranslate);
    auto *c = engine->rootContext();
    c->setContextProperty("translator", m_translator.get());
    c->setContextProperty("theme", m_theme.get());
    c->setContextProperty("settings", m_settings.get());
    c->setContextProperty("dictionaries", m_dicts.get());
    c->setContextProperty("fetcher", m_fetcher.get());
    c->setContextProperty("session", m_session.get());
    c->setContextProperty("player", m_player);
    c->setContextProperty("appPlayer", m_player);  // the video items have their own `player` property
    c->setContextProperty("filePicker", m_picker);
    c->setContextProperty("ui", m_ui);
}
