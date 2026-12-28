#pragma once

#include <QList>
#include <QString>

// One timed subtitle line, times in milliseconds of file time (before sub-delay).
struct Cue {
    qint64 startMs = 0;
    qint64 endMs = 0;
    QString text;
    bool operator==(const Cue &o) const { return startMs == o.startMs && endMs == o.endMs && text == o.text; }
};
