#include <QtTest>

#include "cueindex.h"
#include "subtitles.h"
#include "subtiming.h"
#include "textutil.h"

// Expected values for the cue index are mpv's own `sub-seek` results from mobile OQ-03 (cues 2-4, 6-8, 10-12 s).
class CoreTests : public QObject {
    Q_OBJECT
    CueIndex idx{{Cue{6000, 8000, "two"}, Cue{2000, 4000, "one"}, Cue{10000, 12000, "three"}}};
    static qint64 start(const std::optional<Cue> &c) { return c ? c->startMs : -1; }

private slots:
    void fr07_next_matches_sub_seek_1() {
        QCOMPARE(start(idx.next(3000)), 6000);
        QCOMPARE(start(idx.next(6040)), 10000);
        QCOMPARE(start(idx.next(7920)), 10000);
        QVERIFY(!idx.next(11000));
        QCOMPARE(start(idx.next(0)), 2000);
    }
    void fr07_previous_matches_sub_seek_minus_1() {
        QVERIFY(!idx.previous(3000));
        QCOMPARE(start(idx.previous(5000)), 2000);
        QCOMPARE(start(idx.previous(7000)), 2000);
        QCOMPARE(start(idx.previous(11000)), 6000);
        QVERIFY(!idx.previous(1000));
    }
    void fr07_restart_matches_sub_seek_0() {
        QCOMPARE(start(idx.restart(3000)), 2000);
        QCOMPARE(start(idx.restart(5000)), 2000);
        QCOMPARE(start(idx.restart(7000)), 6000);
    }
    void fr07_current_cue_lookup() {
        QCOMPARE(idx.current(6500)->text, QString("two"));
        QVERIFY(!idx.current(9000));
    }
    void fr07_cues_sharing_a_start_are_merged_and_empty_dropped() {
        CueIndex i({Cue{1000, 2000, "a"}, Cue{1000, 2500, "b"}, Cue{3000, 3000, "x"}, Cue{4000, 5000, " "}});
        QCOMPARE(i.cues(), QList<Cue>({Cue{1000, 2500, "a\nb"}}));
    }

    // FR-04
    void fr04_strips_ass_override_blocks_and_converts_line_breaks() {
        QCOMPARE(CueText::clean(R"({\an8\fs40}我们走吧\N{\i1}快点{\i0})"), QString("我们走吧\n快点"));
    }
    void fr04_strips_srt_html_tags_and_decodes_entities() {
        QCOMPARE(CueText::clean("<i>&lt;不是&gt;</i> &amp; <font color=\"#fff\">是</font>"), QString("<不是> & 是"));
    }
    void fr04_collapses_spaces_and_drops_empty_lines() {
        QCOMPARE(CueText::clean(QString::fromUtf8("  今日は\u3000\u3000いい天気 \n\n  ")), QString::fromUtf8("今日は いい天気"));
    }
    void fr04_empty_gives_empty() { QCOMPARE(CueText::clean(""), QString()); }

    // FR-03
    void fr03_parses_srt_with_bom_crlf_and_tags() {
        const QString srt = QString::fromUtf8("\uFEFF1\r\n00:00:02,000 --> 00:00:04,500\r\n<i>我们</i>走吧\r\n\r\n2\r\n00:01:06,07 --> 00:01:08,000\r\n第二\r\n行\r\n");
        QCOMPARE(SubtitleParser::parse(srt, "srt"), QList<Cue>({Cue{2000, 4500, "我们走吧"}, Cue{66070, 68000, "第二\n行"}}));
    }
    void fr03_parses_ass_dialogue_with_commas_in_text_and_centiseconds() {
        const QString ass = QString::fromUtf8(R"([Script Info]
Title: x

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
Comment: 0,0:00:00.00,0:00:01.00,Default,,0,0,0,,ignored
Dialogue: 0,0:00:02.50,0:00:04.05,Default,,0,0,0,,{\an8}はい、そうです\Nええ
Dialogue: 0,1:02:03.00,1:02:04.00,Default,,0,0,0,,{\p1}m 0 0 l 1 1{\p0}
)");
        QCOMPARE(SubtitleParser::parse(ass, "ass"),
                 QList<Cue>({Cue{2500, 4050, "はい、そうです\nええ"}, Cue{3723000, 3724000, "m 0 0 l 1 1"}}));
    }
    void fr03_parses_vtt_with_and_without_hours() {
        const QString vtt = QString::fromUtf8("WEBVTT\n\n00:02.000 --> 00:04.000 align:start\n一\n\n01:00:05.250 --> 01:00:06.000\n<c.yellow>二</c>\n");
        QCOMPARE(SubtitleParser::parse(vtt, "vtt"), QList<Cue>({Cue{2000, 4000, "一"}, Cue{3605250, 3606000, "<c.yellow>二</c>"}}));
    }
    void fr03_matroska_ass_block_text_skips_the_8_leading_fields() {
        QCOMPARE(SubtitleParser::assBlockText(QString::fromUtf8(R"(0,0,Default,,0,0,0,,{\an8}我们走吧\N第二行)")),
                 QString::fromUtf8("我们走吧\n第二行"));
    }
    void fr03_finds_tagged_siblings_like_the_owners_drama_folder() {
        const QString video = "The.Bad.Kids.2020.E09.2020.1080p.WEB-DL.x265.10bit.AC3-BitsTV.mkv";
        const QString stem = video.chopped(4);
        const auto got = SubtitleFileMatcher::match(video, {video, stem + ".en.srt", stem + ".zh.srt",
            "The.Bad.Kids.2020.E10.2020.1080p.WEB-DL.x265.10bit.AC3-BitsTV.zh.srt", "cover.jpg"});
        QCOMPARE(got.size(), 2);
        QCOMPARE(got[0].language, QString("en"));
        QCOMPARE(got[1].language, QString("zh"));
    }
    void fr03_untagged_region_tagged_and_ass_files() {
        const auto got = SubtitleFileMatcher::match("Ep01.mkv", {"Ep01.srt", "Ep01.ja.ass", "ep01.zh-CN.ssa", "Ep02.srt"});
        QStringList names; for (const auto &c : got) names << c.name;
        QCOMPARE(names, QStringList({"Ep01.ja.ass", "ep01.zh-CN.ssa", "Ep01.srt"}));
        QCOMPARE(got[1].language, QString("zh"));
        QVERIFY(got[2].language.isEmpty());
    }
    void fr03_non_language_suffixes_are_not_tags() {
        const auto got = SubtitleFileMatcher::match("Movie.mkv", {"Movie.forced.signs.srt"});
        QVERIFY(got[0].language.isEmpty());
    }
    void fr03_netflix_style_capitalized_tags() {
        const QString v = "Brush.Up.Life.EP01.1080p.NF.WEB-DL.DDP2.0.H.264-MagicStar.mkv", stem = v.chopped(4);
        const auto got = SubtitleFileMatcher::match(v, {stem + ".Chs.srt", stem + ".Eng.srt", stem + ".Jpn.srt"});
        QCOMPARE(got[0].language, QString("chs"));
        QCOMPARE(got[1].language, QString("eng"));
        QCOMPARE(got[2].language, QString("jpn"));
        QCOMPARE(LanguageResolver::profileFor(got[0].language), Profile::Chinese);
        QCOMPARE(LanguageResolver::profileFor(got[1].language), Profile::None);
        QCOMPARE(LanguageResolver::profileFor(got[2].language), Profile::Japanese);
    }

    // FR-08
    void fr08_maps_common_tags_to_profiles() {
        for (auto t : {"ja", "jpn", "JA", "ja-JP"}) QCOMPARE(LanguageResolver::profileFor(t), Profile::Japanese);
        for (auto t : {"zh", "chi", "zho", "zh-CN", "zh_Hans", "cmn", "chs"}) QCOMPARE(LanguageResolver::profileFor(t), Profile::Chinese);
        QCOMPARE(LanguageResolver::profileFor("en"), Profile::None);
        QCOMPARE(LanguageResolver::profileFor(""), Profile::None);
    }
    void fr08_override_then_track_language_then_last_used() {
        QCOMPARE(LanguageResolver::resolve(Profile::Chinese, "ja", Profile::Japanese), Profile::Chinese);
        QCOMPARE(LanguageResolver::resolve(Profile::None, "jpn", Profile::Chinese), Profile::Japanese);
        QCOMPARE(LanguageResolver::resolve(Profile::None, "", Profile::Chinese), Profile::Chinese);
        QCOMPARE(LanguageResolver::resolve(Profile::None, "und", Profile::Japanese), Profile::Japanese);
    }

    // FR-05
    void fr05_lookup_starts_at_the_hovered_character_and_runs_to_line_end() {
        QCOMPARE(LookupText::from(QString::fromUtf8("私は食べたい\n次"), 2), QString::fromUtf8("食べたい"));
    }
    void fr05_lookup_is_capped() { QCOMPARE(LookupText::from(QString::fromUtf8("一二三四五"), 0, 3), QString::fromUtf8("一二三")); }
    void fr05_punctuation_and_spaces_do_not_start_a_lookup() {
        QVERIFY(LookupText::from(QString::fromUtf8("好，走"), 1).isEmpty());
        QVERIFY(LookupText::from("a b", 1).isEmpty());
        QVERIFY(LookupText::from(QString::fromUtf8("「はい」"), 0).isEmpty());
    }
    void fr05_out_of_range_is_empty() {
        QVERIFY(LookupText::from("abc", 3).isEmpty());
        QVERIFY(LookupText::from("abc", -1).isEmpty());
    }
    void fr05_surrogate_pairs_are_kept_whole() {
        const QString s = QString::fromUtf8("\xF0\xA0\xAE\x9F") + QString::fromUtf8("家");  // U+20B9F then 家
        QCOMPARE(LookupText::from(s, 1), s);
        QCOMPARE(LookupText::from(s, 0), s);
    }

    // FR-10
    void fr10_align_and_label() {
        QCOMPARE(SubTiming::alignTo(2000, 10000), 8000);
        QCOMPARE(SubTiming::alignTo(6000, 1000), -5000);
        QCOMPARE(SubTiming::label(-1250), QString::fromUtf8("\u22121.250 s"));
        QCOMPARE(SubTiming::label(100), QString("+0.100 s"));
    }
    void fr01_resume_policy_and_clock() {
        QVERIFY(!SubTiming::shouldResume(3, 100));
        QVERIFY(SubTiming::shouldResume(15, 100));
        QVERIFY(!SubTiming::shouldResume(95, 100));
        QCOMPARE(SubTiming::clock(3725), QString("1:02:05"));
        QCOMPARE(SubTiming::clock(65), QString("1:05"));
    }
    void br01_scan_pause_tracker_restores_state() {
        ScanPauseTracker t;
        QVERIFY(!t.onScan(false, false));
        QVERIFY(t.onScan(true, false));
        QVERIFY(t.onDismiss());
        QVERIFY(!t.onDismiss());
        QVERIFY(t.onScan(true, false));
        t.onUserPlayToggle();
        QVERIFY(!t.onDismiss());
        QVERIFY(!t.onScan(true, true));
        QVERIFY(!t.onDismiss());
    }
};

int run_core(int argc, char **argv) { CoreTests t; return QTest::qExec(&t, argc, argv); }
#include "t_core.moc"
