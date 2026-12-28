#pragma once

#include <QObject>

// Opens file and folder choosers (FR-01). Production goes through xdg-desktop-portal; when no portal is
// running, `unavailable` tells QML to open its own dialog. Tests inject a fake. The portal picker follows
// the pattern of Omacut's portalfilepicker (MIT, David Heinemeier Hansson).
class FilePicker : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    // purpose is an opaque tag returned with the result: "video", "folder", "subtitle", "dictionary:ja"...
    Q_INVOKABLE virtual void open(const QString &purpose, bool directory) = 0;
signals:
    void picked(const QString &purpose, const QString &path);
    void unavailable(const QString &purpose, bool directory);
};
