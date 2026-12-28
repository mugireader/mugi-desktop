#pragma once

#include <QObject>
#include <QQmlEngine>
#include <memory>

#include "dictfetcher.h"
#include "dictionaries.h"
#include "filepicker.h"
#include "library.h"
#include "playerbackend.h"
#include "session.h"
#include "settings.h"
#include "theme.h"
#include "translator.h"

struct AppPaths {
    QString dataDir;       // dictionaries, library.json, downloads
    QString settingsIni;   // empty: the user's QSettings
    QString themeDir;      // empty: Omarchy's current theme directory
    QString languageFile;  // empty: Omarchy's language file
    QString catalogDir = ":/i18n";
    QString hyprctl;       // tests only
};

// Owns the app's objects and hands them to QML under the names the QML files use. The real app and the
// offscreen harness both build one, so the harness runs the very same Main.qml.
class AppContext : public QObject {
    Q_OBJECT
public:
    AppContext(PlayerBackend *player, FilePicker *picker, Downloader *downloader, const AppPaths &paths,
               bool software, QObject *parent = nullptr);
    ~AppContext() override;
    void install(QQmlEngine *engine);

    Theme *theme() { return m_theme.get(); }
    Settings *settings() { return m_settings.get(); }
    Dictionaries *dictionaries() { return m_dicts.get(); }
    Session *session() { return m_session.get(); }
    DictFetcher *fetcher() { return m_fetcher.get(); }
    Translator *translator() { return m_translator.get(); }
    QVariantMap &ui() { return m_ui; }

    static void registerTypes();

private:
    PlayerBackend *m_player;
    FilePicker *m_picker;
    std::unique_ptr<Translator> m_translator;
    std::unique_ptr<Theme> m_theme;
    std::unique_ptr<Settings> m_settings;
    std::unique_ptr<Library> m_library;
    std::unique_ptr<Dictionaries> m_dicts;
    std::unique_ptr<DictFetcher> m_fetcher;
    std::unique_ptr<Session> m_session;
    QVariantMap m_ui;
};
