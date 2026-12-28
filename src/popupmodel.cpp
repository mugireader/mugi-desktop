#include "popupmodel.h"

#include <QHash>
#include <QSet>
#include <QVariantMap>

#include "glossary.h"
#include "pinyin.h"

namespace PopupModel {
QList<DictEntry> group(const QList<DictEntry> &entries, int limit) {
    QList<DictEntry> out;
    QHash<QString, int> seen;
    for (const DictEntry &e : entries) {
        const QString key = e.expression + '\x1f' + e.reading;
        const auto it = seen.constFind(key);
        if (it == seen.constEnd()) {
            if (out.size() >= limit) break;
            seen.insert(key, out.size());
            out.append(e);
            continue;
        }
        DictEntry &p = out[*it];
        for (const auto &g : e.glossaries) if (!p.glossaries.contains(g)) p.glossaries.append(g);
        for (const auto &f : e.frequencies) { bool dup = false; for (const auto &q : p.frequencies) dup |= q.dictName == f.dictName; if (!dup) p.frequencies.append(f); }
        for (const auto &f : e.pitches) { bool dup = false; for (const auto &q : p.pitches) dup |= q.dictName == f.dictName; if (!dup) p.pitches.append(f); }
    }
    return out;
}

QVariantList build(const QList<DictEntry> &entries, Profile profile, const QString &palette) {
    QVariantList out;
    for (const DictEntry &e : group(entries, 8)) {
        QStringList glosses;
        QString simp, trad;
        for (const auto &g : e.glossaries) {
            glosses += Glossary::flatten(g.glossary);
            if (profile == Profile::Chinese && (simp.isEmpty() || trad.isEmpty())) {
                const auto h = Glossary::headwords(g.glossary);
                if (simp.isEmpty()) simp = h.simplified;
                if (trad.isEmpty()) trad = h.traditional;
            }
        }
        glosses.removeDuplicates();
        QVariantMap m;
        m["matched"] = e.matched;
        m["expression"] = e.expression;
        m["profile"] = profileId(profile);
        m["gloss"] = Glossary::line(glosses);
        m["deinflection"] = e.deinflection;
        QVariantList freqs, pitches;
        for (const auto &f : e.frequencies) freqs << QVariantMap{{"dict", f.dictName}, {"value", f.values.join(", ")}};
        for (const auto &p : e.pitches) for (int pos : p.positions) pitches << QVariantMap{{"dict", p.dictName}, {"position", pos}};
        m["frequencies"] = freqs;
        m["pitches"] = pitches;
        if (profile == Profile::Chinese) {
            const QString head = simp.isEmpty() ? e.expression : simp;
            m["headword"] = head;
            m["traditional"] = (!trad.isEmpty() && trad != head) ? trad : QString();
            QVariantList syl;
            for (const auto &s : Pinyin::syllables(e.reading))
                syl << QVariantMap{{"text", s.text}, {"tone", s.tone}, {"color", Pinyin::toneColor(palette, s.tone)}};
            m["syllables"] = syl;
            m["reading"] = e.reading;
        } else {
            m["headword"] = e.expression;
            m["traditional"] = QString();
            // Furigana only when the reading adds something.
            m["reading"] = (e.reading.isEmpty() || e.reading == e.expression) ? QString() : e.reading;
            m["syllables"] = QVariantList();
        }
        out << m;
    }
    return out;
}
}
