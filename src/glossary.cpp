#include "glossary.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace {
QString dataOf(const QJsonObject &o, const char *key) { return o.value("data").toObject().value(key).toString(); }

QString plain(const QJsonValue &v) {
    if (v.isString()) return v.toString();
    if (v.isArray()) { QString s; for (const auto &x : v.toArray()) s += plain(x); return s; }
    if (!v.isObject()) return {};
    const QJsonObject o = v.toObject();
    const QString tag = o.value("tag").toString();
    if (tag == "rt" || tag == "rp") return {};
    const QString content = dataOf(o, "content");
    if (content.startsWith("example-sentence") || content == "extra-info" || content == "attribution") return {};
    if (tag == "br") return QStringLiteral(" ");
    return plain(o.value("content"));
}

QString tidy(QString s) {
    static const QRegularExpression ws(QStringLiteral("\\s+"));
    return s.replace(ws, " ").trimmed();
}

bool isGlossList(const QJsonObject &o) {
    return dataOf(o, "content") == "glossary" || dataOf(o, "cccedict") == "definition";
}

void collect(const QJsonValue &v, QStringList &out, bool &found) {
    if (v.isArray()) { for (const auto &x : v.toArray()) collect(x, out, found); return; }
    if (!v.isObject()) return;
    const QJsonObject o = v.toObject();
    if (isGlossList(o)) {
        found = true;
        const QJsonValue c = o.value("content");
        const QJsonArray items = c.isArray() ? c.toArray() : QJsonArray{c};
        for (const auto &li : items) {
            const QString t = tidy(plain(li));
            if (!t.isEmpty()) out << t;
        }
        return;
    }
    collect(o.value("content"), out, found);
}

void spans(const QJsonValue &v, QString &simp, QString &trad) {
    if (v.isArray()) { for (const auto &x : v.toArray()) spans(x, simp, trad); return; }
    if (!v.isObject()) return;
    const QJsonObject o = v.toObject();
    const QString k = dataOf(o, "cccedict");
    if (k == "headword-simp" && simp.isEmpty()) simp = tidy(plain(o.value("content")));
    else if (k == "headword-trad" && trad.isEmpty()) trad = tidy(plain(o.value("content")));
    spans(o.value("content"), simp, trad);
}

QJsonValue parse(const QString &raw, bool &json) {
    const QString t = raw.trimmed();
    json = !t.isEmpty() && (t[0] == '[' || t[0] == '{' || t[0] == '"');
    if (!json) return {};
    QJsonParseError err;
    const QJsonDocument d = QJsonDocument::fromJson("{\"v\":" + t.toUtf8() + "}", &err);
    if (err.error != QJsonParseError::NoError) { json = false; return {}; }
    return d.object().value("v");
}
}

namespace Glossary {
QStringList flatten(const QString &raw) {
    bool json = false;
    const QJsonValue v = parse(raw, json);
    if (!json) { const QString t = tidy(raw); return t.isEmpty() ? QStringList() : QStringList{t}; }
    QStringList out;
    bool found = false;
    collect(v, out, found);
    if (found) return out;
    // No known gloss list: plain strings stay, structured nodes become their text.
    const QJsonArray items = v.isArray() ? v.toArray() : QJsonArray{v};
    for (const auto &x : items) {
        const QString t = tidy(plain(x));
        if (!t.isEmpty()) out << t;
    }
    return out;
}

Headwords headwords(const QString &raw) {
    bool json = false;
    const QJsonValue v = parse(raw, json);
    Headwords h;
    if (json) spans(v, h.simplified, h.traditional);
    return h;
}

QString line(const QStringList &glosses, int cap) {
    QString s = glosses.mid(0, cap).join(QStringLiteral(" \u25C6 "));
    if (glosses.size() > cap) s += QStringLiteral(" \u2026");
    return s;
}
}
