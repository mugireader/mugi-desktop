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

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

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
