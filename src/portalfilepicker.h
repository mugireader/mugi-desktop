#pragma once

#include "filepicker.h"

class PortalFilePicker : public FilePicker {
    Q_OBJECT
public:
    using FilePicker::FilePicker;
    void open(const QString &purpose, bool directory) override;
    static bool portalAvailable();
private slots:
    void onResponse(uint response, const QVariantMap &results);
private:
    QString m_purpose;
    QString m_requestPath;
};
