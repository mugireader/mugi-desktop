#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QTimer>

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(bool omarchy READ omarchy NOTIFY changed)
    // The Mugi palette (near-black surfaces, GTM Lab style); only the accent and radius follow Omarchy.
    Q_PROPERTY(QString bg READ bg CONSTANT)
    Q_PROPERTY(QString surface READ surface CONSTANT)
    Q_PROPERTY(QString surface2 READ surface2 CONSTANT)
    Q_PROPERTY(QString border READ border CONSTANT)
    Q_PROPERTY(QString fg READ fg CONSTANT)
    Q_PROPERTY(QString muted READ muted CONSTANT)
    Q_PROPERTY(QString faint READ faint CONSTANT)
    Q_PROPERTY(QString danger READ danger CONSTANT)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

    QString bg() const { return "#0D0D0D"; }
    QString surface() const { return "#141414"; }
    QString surface2() const { return "#1A1A1A"; }
    QString border() const { return "#262626"; }
    QString fg() const { return "#F5F5F5"; }
    QString muted() const { return "#9A9A9A"; }
    QString faint() const { return "#6B6B6B"; }
    QString danger() const { return "#E5665F"; }
    QString accent() const { return m_accent; }
    QString accentForeground() const;
    int radius() const { return m_radius; }
    // True when an Omarchy theme file was found; the app uses its own Mugi look otherwise (ADR-0006).
    bool omarchy() const { return m_omarchy; }

    static QString readAccent(const QString &path, const QString &fallback = QStringLiteral("#9B2CF5"));

signals:
    void changed();

private:
    void reload();
    void refreshRounding();

    QString m_directory;
    bool m_omarchy = false;
    QString m_accent = "#9B2CF5";
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 8;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
