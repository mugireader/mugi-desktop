#include "settings.h"

#include <QStandardPaths>

Settings::Settings(const QString &iniPath, QObject *parent)
    : QObject(parent), m_store(iniPath.isEmpty() ? QSettings("mugi", "mugi") : QSettings(iniPath, QSettings::IniFormat)) {
    m_activation = m_store.value("scan/activationKey", m_activation).toString();
    if (!QStringList{"none", "shift", "ctrl", "alt"}.contains(m_activation)) m_activation = "none";
    m_pause = m_store.value("scan/pauseOnScan", false).toBool();
    m_font = m_store.value("subtitles/fontFamily", "Noto Serif CJK JP").toString();
    m_size = m_store.value("subtitles/fontSize", m_size).toInt();
    m_margin = m_store.value("subtitles/bottomMargin", m_margin).toInt();
    m_palette = m_store.value("popup/tonePalette", m_palette).toString();
    m_oled = m_store.value("popup/oled", false).toBool();
    m_hwdec = m_store.value("player/hwdec", m_hwdec).toString();
    m_lastProfile = m_store.value("dictionary/lastProfile", m_lastProfile).toString();
    m_skipped = m_store.value("dictionary/skippedDownloads").toStringList();
}

template <typename T> void Settings::store(const char *key, T &field, const T &value) {
    if (field == value) return;
    field = value;
    m_store.setValue(key, value);
    emit changed();
}

void Settings::setActivationKey(const QString &v) {
    if (QStringList{"none", "shift", "ctrl", "alt"}.contains(v)) store("scan/activationKey", m_activation, v);
}
void Settings::setPauseOnScan(bool v) { store("scan/pauseOnScan", m_pause, v); }
void Settings::setFontFamily(const QString &v) { store("subtitles/fontFamily", m_font, v); }
void Settings::setFontSize(int v) { store("subtitles/fontSize", m_size, qBound(16, v, 96)); }
void Settings::setBottomMargin(int v) { store("subtitles/bottomMargin", m_margin, qBound(0, v, 400)); }
void Settings::setTonePalette(const QString &v) { store("popup/tonePalette", m_palette, v == "pleco" ? v : QString("standard")); }
void Settings::setOledPopup(bool v) { store("popup/oled", m_oled, v); }
void Settings::setHwdec(const QString &v) { store("player/hwdec", m_hwdec, v == "no" ? v : QString("auto")); }
void Settings::setLastProfile(const QString &v) { store("dictionary/lastProfile", m_lastProfile, v); }

void Settings::skipDownloadOffer(const QString &profile) {
    if (m_skipped.contains(profile)) return;
    m_skipped << profile;
    m_store.setValue("dictionary/skippedDownloads", m_skipped);
    emit changed();
}

Qt::KeyboardModifier Settings::modifierFor(const QString &k) {
    if (k == "shift") return Qt::ShiftModifier;
    if (k == "ctrl") return Qt::ControlModifier;
    if (k == "alt") return Qt::AltModifier;
    return Qt::NoModifier;
}
