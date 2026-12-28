#include "portalfilepicker.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusArgument>
#include <QUrl>
#include <QUuid>

namespace {
constexpr auto kService = "org.freedesktop.portal.Desktop";
constexpr auto kPath = "/org/freedesktop/portal/desktop";
}

bool PortalFilePicker::portalAvailable() {
    auto bus = QDBusConnection::sessionBus();
    return bus.isConnected() && bus.interface() && bus.interface()->isServiceRegistered(kService);
}

void PortalFilePicker::open(const QString &purpose, bool directory) {
    if (!portalAvailable()) { emit unavailable(purpose, directory); return; }
    m_purpose = purpose;
    auto bus = QDBusConnection::sessionBus();
    // The request object path is known in advance from our unique name and a token, so the Response
    // signal can be connected before the call and cannot be missed.
    const QString token = "mugi" + QUuid::createUuid().toString(QUuid::Id128).left(12);
    QString sender = bus.baseService().mid(1);
    sender.replace('.', '_');
    m_requestPath = QString("/org/freedesktop/portal/desktop/request/%1/%2").arg(sender, token);
    bus.connect(kService, m_requestPath, "org.freedesktop.portal.Request", "Response", this, SLOT(onResponse(uint, QVariantMap)));

    QVariantMap options{{"handle_token", token}, {"directory", directory}, {"multiple", false}};
    QString title = directory ? tr("Open folder") : tr("Open file");
    if (purpose.startsWith("dictionary")) title = tr("Import dictionary");
    else if (purpose == "video") title = tr("Open video");
    auto msg = QDBusMessage::createMethodCall(kService, kPath, "org.freedesktop.portal.FileChooser", "OpenFile");
    msg << QString() << title << options;
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, directory](QDBusPendingCallWatcher *w) {
        if (w->isError()) {
            QDBusConnection::sessionBus().disconnect(kService, m_requestPath, "org.freedesktop.portal.Request", "Response", this, SLOT(onResponse(uint, QVariantMap)));
            emit unavailable(m_purpose, directory);
        }
        w->deleteLater();
    });
}

void PortalFilePicker::onResponse(uint response, const QVariantMap &results) {
    QDBusConnection::sessionBus().disconnect(kService, m_requestPath, "org.freedesktop.portal.Request", "Response", this, SLOT(onResponse(uint, QVariantMap)));
    if (response != 0) return;  // cancelled
    const QStringList uris = results.value("uris").toStringList();
    if (!uris.isEmpty()) emit picked(m_purpose, QUrl(uris.first()).toLocalFile());
}
