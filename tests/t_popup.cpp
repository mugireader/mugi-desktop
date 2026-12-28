#include <QtTest>

#include "glossary.h"
#include "pinyin.h"
#include "popupmodel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
QJsonObject node(const QString &tag, const QJsonValue &content, const QJsonObject &data = {}) {
    QJsonObject o{{"tag", tag}, {"content", content}};
    if (!data.isEmpty()) o["data"] = data;
    return o;
}
// A CC-CEDICT for Yomitan glossary, shaped like the real data (MarvNC converter).
QString ccedict(const QString &simp, const QString &trad, const QStringList &defs) {
    QJsonArray head{QString::fromUtf8("【")};
    if (!trad.isEmpty()) { head << node("span", trad, {{"cccedict", "headword-trad"}}); head << QString::fromUtf8("・"); }
    head << node("span", simp, {{"cccedict", "headword-simp"}});
    head << QString::fromUtf8("】");
    QJsonArray lis;
    for (const auto &d : defs) lis << node("li", QJsonArray{d});
    const QJsonObject body = node("div", QJsonArray{node("div", head, {{"cccedict", "headword"}}), node("ul", lis, {{"cccedict", "definition"}})});
    const QJsonObject sc{{"type", "structured-content"}, {"content", QJsonArray{body}}};
    return QString::fromUtf8(QJsonDocument(QJsonArray{sc}).toJson(QJsonDocument::Compact));
}
const char *kJitendex = R"J([{"type":"structured-content","content":[{"tag":"ul","data":{"content":"sense-groups"},"content":{"tag":"li","data":{"content":"sense-group"},"content":[
  {"tag":"ol","content":[
    {"tag":"li","data":{"content":"sense"},"content":[{"tag":"ul","data":{"content":"glossary"},"content":{"tag":"li","content":"to eat"}},
      {"tag":"div","data":{"content":"extra-info"},"content":{"tag":"div","data":{"content":"example-sentence"},"content":"You should eat."}}]},
    {"tag":"li","data":{"content":"sense"},"content":[{"tag":"ul","data":{"content":"glossary"},"content":[{"tag":"li","content":"to live on"},{"tag":"li","content":"to subsist on"}]}]}]}]}}]}])J";
}

class PopupTests : public QObject {
    Q_OBJECT
    static DictEntry entry(const QString &expr, const QString &reading, const QString &glossary) {
        DictEntry e; e.expression = expr; e.reading = reading; e.matched = expr;
        e.glossaries << GlossaryBlock{"Dict", glossary, "", ""};
        return e;
    }
private slots:
    void fr14_tone_parsing_marked_pinyin() {
        const auto s = Pinyin::syllables(QString::fromUtf8("xiángxì"));
        QCOMPARE(s.size(), 2);
        QCOMPARE(s[0].tone, 2); QCOMPARE(s[0].text, QString::fromUtf8("xiáng"));
        QCOMPARE(s[1].tone, 4); QCOMPARE(s[1].text, QString::fromUtf8("xì"));
    }
    void fr14_neutral_tone_and_spaced_pinyin() {
        const auto s = Pinyin::syllables(QString::fromUtf8("shén me"));
        QCOMPARE(s.size(), 2);
        QCOMPARE(s[1].tone, 5);
        const auto u = Pinyin::syllables(QString::fromUtf8("wǒmen"));
        QCOMPARE(u.size(), 2); QCOMPARE(u[0].tone, 3); QCOMPARE(u[1].tone, 5);
    }
    void fr14_tone_numbers_become_marks() {
        const auto s = Pinyin::syllables("xiang2 xi4");
        QCOMPARE(s[0].text, QString::fromUtf8("xiáng")); QCOMPARE(s[0].tone, 2);
        QCOMPARE(s[1].text, QString::fromUtf8("xì"));
        const auto n = Pinyin::syllables("lu:4 ma5");
        QCOMPARE(n[0].text, QString::fromUtf8("lǜ")); QCOMPARE(n[1].tone, 5);
    }
    void fr14_final_n_and_ng_split_before_vowels() {
        QCOMPARE(Pinyin::syllables(QString::fromUtf8("chángān")).size(), 2);  // cháng ān
        QCOMPARE(Pinyin::syllables(QString::fromUtf8("xiānān")).size(), 2);   // xiā nān? two syllables either way
        QCOMPARE(Pinyin::syllables(QString::fromUtf8("nǚrén")).size(), 2);
        QCOMPARE(Pinyin::syllables(QString::fromUtf8("huār")).size(), 1);     // erhua
    }
    void fr14_palettes() {
        QCOMPARE(Pinyin::toneColor("standard", 2), QString("#f47c36"));
        QCOMPARE(Pinyin::toneColor("standard", 4), QString("#649cd3"));
        QCOMPARE(Pinyin::toneColor("standard", 5), QString("#a0a0a0"));
        QCOMPARE(Pinyin::toneColor("pleco", 1), QString("#e30000"));
    }
    void fr14_flattens_structured_content_dropping_examples() {
        const QString jitendex = QString::fromUtf8(kJitendex);
        QCOMPARE(Glossary::flatten(jitendex), QStringList({"to eat", "to live on", "to subsist on"}));
    }
    void fr14_flattens_plain_and_cc_cedict_glosses() {
        QCOMPARE(Glossary::flatten(R"(["to eat","to consume"])"), QStringList({"to eat", "to consume"}));
        QCOMPARE(Glossary::flatten("plain text"), QStringList({"plain text"}));
        QCOMPARE(Glossary::flatten(ccedict("吃", "", {"to eat", "to absorb"})), QStringList({"to eat", "to absorb"}));
    }
    void fr14_gloss_line_caps_at_six_with_ellipsis() {
        QStringList nine; for (int i = 1; i <= 9; ++i) nine << QString("g%1").arg(i);
        QCOMPARE(Glossary::line(nine), QString::fromUtf8("g1 ◆ g2 ◆ g3 ◆ g4 ◆ g5 ◆ g6 …"));
        QCOMPARE(Glossary::line({"a", "b"}), QString::fromUtf8("a ◆ b"));
    }
    void fr14_chinese_headwords_simplified_and_traditional() {
        const auto both = Glossary::headwords(ccedict("详细", "詳細", {"detailed"}));
        QCOMPARE(both.simplified, QString::fromUtf8("详细")); QCOMPARE(both.traditional, QString::fromUtf8("詳細"));
        const auto one = Glossary::headwords(ccedict("吃", "", {"to eat"}));
        QVERIFY(one.traditional.isEmpty());
    }
    void fr14_chinese_entry_model() {
        const auto m = PopupModel::build({entry(QString::fromUtf8("详细"), QString::fromUtf8("xiángxì"),
            ccedict("详细", "詳細", {"detailed", "in detail", "minute"}))}, Profile::Chinese, "standard");
        QCOMPARE(m.size(), 1);
        const QVariantMap e = m[0].toMap();
        QCOMPARE(e["headword"].toString(), QString::fromUtf8("详细"));
        QCOMPARE(e["traditional"].toString(), QString::fromUtf8("詳細"));
        QCOMPARE(e["gloss"].toString(), QString::fromUtf8("detailed ◆ in detail ◆ minute"));
        const QVariantList syl = e["syllables"].toList();
        QCOMPARE(syl[0].toMap()["color"].toString(), QString("#f47c36"));
        QCOMPARE(syl[1].toMap()["color"].toString(), QString("#649cd3"));
    }
    void fr14_chinese_single_form_has_no_traditional() {
        const auto m = PopupModel::build({entry(QString::fromUtf8("吃"), QString::fromUtf8("chī"), ccedict("吃", "", {"to eat"}))}, Profile::Chinese, "standard");
        QVERIFY(m[0].toMap()["traditional"].toString().isEmpty());
        const auto same = PopupModel::build({entry(QString::fromUtf8("我们"), QString::fromUtf8("wǒmen"), ccedict("我们", "我們", {"we"}))}, Profile::Chinese, "standard");
        QCOMPARE(same[0].toMap()["traditional"].toString(), QString::fromUtf8("我們"));
    }
    void fr14_japanese_entry_has_furigana_and_no_tone_colors() {
        const auto m = PopupModel::build({entry(QString::fromUtf8("食べる"), QString::fromUtf8("たべる"), R"(["to eat"])")}, Profile::Japanese, "standard");
        const QVariantMap e = m[0].toMap();
        QCOMPARE(e["reading"].toString(), QString::fromUtf8("たべる"));
        QVERIFY(e["syllables"].toList().isEmpty());
        QCOMPARE(e["gloss"].toString(), QString("to eat"));
    }
    void fr14_entries_group_by_expression_and_reading() {
        DictEntry a = entry("A", "a", R"(["x"])"), b = entry("A", "a", R"(["y"])");
        b.glossaries[0].dictName = "Other";
        QCOMPARE(PopupModel::group({a, b, a}).size(), 1);
        QCOMPARE(PopupModel::group({a, b}).first().glossaries.size(), 2);
    }
};

int run_popup(int argc, char **argv) { PopupTests t; return QTest::qExec(&t, argc, argv); }
#include "t_popup.moc"
