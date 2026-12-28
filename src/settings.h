#pragma once

#include <QObject>
#include <QSettings>

// User settings (FR-12), stored with QSettings. Tests pass an ini path.
class Settings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString activationKey READ activationKey WRITE setActivationKey NOTIFY changed)   // none|shift|ctrl|alt
    Q_PROPERTY(bool pauseOnScan READ pauseOnScan WRITE setPauseOnScan NOTIFY changed)
    Q_PROPERTY(QString fontFamily READ fontFamily WRITE setFontFamily NOTIFY changed)
    Q_PROPERTY(int fontSize READ fontSize WRITE setFontSize NOTIFY changed)
    Q_PROPERTY(int bottomMargin READ bottomMargin WRITE setBottomMargin NOTIFY changed)
    Q_PROPERTY(QString tonePalette READ tonePalette WRITE setTonePalette NOTIFY changed)         // standard|pleco
    Q_PROPERTY(bool oledPopup READ oledPopup WRITE setOledPopup NOTIFY changed)
    Q_PROPERTY(QString hwdec READ hwdec WRITE setHwdec NOTIFY changed)                          // auto|no
    Q_PROPERTY(QString lastProfile READ lastProfile WRITE setLastProfile NOTIFY changed)
    Q_PROPERTY(QStringList skippedDownloads READ skippedDownloads NOTIFY changed)
public:
    explicit Settings(const QString &iniPath = {}, QObject *parent = nullptr);

    QString activationKey() const { return m_activation; }
    bool pauseOnScan() const { return m_pause; }
    QString fontFamily() const { return m_font; }
    int fontSize() const { return m_size; }
    int bottomMargin() const { return m_margin; }
    QString tonePalette() const { return m_palette; }
    bool oledPopup() const { return m_oled; }
    QString hwdec() const { return m_hwdec; }
    QString lastProfile() const { return m_lastProfile; }
    QStringList skippedDownloads() const { return m_skipped; }

    void setActivationKey(const QString &v);
    void setPauseOnScan(bool v);
    void setFontFamily(const QString &v);
    void setFontSize(int v);
    void setBottomMargin(int v);
    void setTonePalette(const QString &v);
    void setOledPopup(bool v);
    void setHwdec(const QString &v);
    void setLastProfile(const QString &v);
    // OQ-01: the first-run download is offered once per profile, then only from the dictionary panel.
    Q_INVOKABLE void skipDownloadOffer(const QString &profile);

    // Modifier needed for a scan: none, shift, ctrl or alt (D-04).
    static Qt::KeyboardModifier modifierFor(const QString &activationKey);

signals:
    void changed();

private:
    template <typename T> void store(const char *key, T &field, const T &value);
    QSettings m_store;
    QString m_activation = "none", m_font, m_palette = "standard", m_hwdec = "auto", m_lastProfile = "ja";
    bool m_pause = false, m_oled = false;
    int m_size = 34, m_margin = 64;
    QStringList m_skipped;
};
