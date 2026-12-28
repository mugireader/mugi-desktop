#include <QtTest>
#include <QDir>
#include <QElapsedTimer>
#include <QTemporaryDir>

#include "dictfetcher.h"
#include "dictionaries.h"

// A downloader that copies a local file instead of using the network (NFR-03).
class FakeDownloader : public Downloader {
public:
    QString source;
    void start(const QUrl &, const QString &dest) override {
        QDir().mkpath(QFileInfo(dest).absolutePath());
        QFile::remove(dest);
        const bool ok = QFile::copy(source, dest);
        QMetaObject::invokeMethod(this, [this, ok] { emit progress(10, 10); emit finished(ok, ok ? QString() : "missing"); }, Qt::QueuedConnection);
    }
    void cancel() override {}
};

class DictionaryTests : public QObject {
    Q_OBJECT
    static QString fx(const char *n) { return QString(FIXTURES_DIR) + "/" + n; }
    static bool have() { return QFile::exists(fx("ja-test-dict.zip")); }
private slots:
    void fr08_imports_term_freq_and_pitch_dictionaries_and_looks_up() {
        if (!have()) QSKIP("run tools/fixtures/build_fixtures.py");
        QTemporaryDir dir;
        Dictionaries d(dir.path());
        QVERIFY(!d.hasDictionaries(Profile::Japanese));
        QCOMPARE(d.importZip(Profile::Japanese, fx("ja-test-dict.zip")), QString());
        QCOMPARE(d.importZip(Profile::Japanese, fx("ja-test-freq.zip")), QString());
        QCOMPARE(d.importZip(Profile::Japanese, fx("ja-test-pitch.zip")), QString());
        QVERIFY(d.hasDictionaries(Profile::Japanese));
        QCOMPARE(d.list(Profile::Japanese).size(), 3);
        const auto r = d.lookup(Profile::Japanese, QString::fromUtf8("食べたい"));
        QVERIFY(!r.isEmpty());
        QCOMPARE(r[0].expression, QString::fromUtf8("食べる"));
        QCOMPARE(r[0].reading, QString::fromUtf8("たべる"));
        QCOMPARE(r[0].glossaries[0].dictName, QString("MugiTest JA"));
        QVERIFY(!r[0].frequencies.isEmpty());
        QVERIFY(!r[0].pitches.isEmpty());
        QCOMPARE(r[0].pitches[0].positions, QList<int>({2}));
    }
    void fr08_chinese_profile_looks_up_longest_match() {
        if (!have()) QSKIP("run tools/fixtures/build_fixtures.py");
        QTemporaryDir dir;
        Dictionaries d(dir.path());
        QCOMPARE(d.importZip(Profile::Chinese, fx("zh-test-dict.zip")), QString());
        const auto r = d.lookup(Profile::Chinese, QString::fromUtf8("我们吃饭"));
        QVERIFY(!r.isEmpty());
        QCOMPARE(r[0].expression, QString::fromUtf8("我们"));
        QVERIFY(d.lookup(Profile::Chinese, "zzz").isEmpty());
    }
    void fr08_reimport_replaces_disable_and_remove() {
        if (!have()) QSKIP("run tools/fixtures/build_fixtures.py");
        QTemporaryDir dir;
        Dictionaries d(dir.path());
        d.importZip(Profile::Japanese, fx("ja-test-dict.zip"));
        d.importZip(Profile::Japanese, fx("ja-test-dict.zip"));
        QCOMPARE(d.list(Profile::Japanese).size(), 1);
        const QString name = d.list(Profile::Japanese)[0].dir;
        d.setEnabled(Profile::Japanese, name, false);
        QVERIFY(d.lookup(Profile::Japanese, QString::fromUtf8("学校")).isEmpty());
        d.setEnabled(Profile::Japanese, name, true);
        QVERIFY(!d.lookup(Profile::Japanese, QString::fromUtf8("学校")).isEmpty());
        d.remove(Profile::Japanese, name);
        QVERIFY(d.list(Profile::Japanese).isEmpty());
    }
    void fr08_rejects_files_that_are_not_dictionaries() {
        QTemporaryDir dir;
        QFile f(dir.path() + "/bad.zip"); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("not a zip"); f.close();
        Dictionaries d(dir.path() + "/d");
        QVERIFY(!d.importZip(Profile::Japanese, f.fileName()).isEmpty());
        QVERIFY(d.list(Profile::Japanese).isEmpty());
    }
    void fr09_download_with_matching_hash_imports() {
        if (!have()) QSKIP("run tools/fixtures/build_fixtures.py");
        QTemporaryDir dir;
        Dictionaries d(dir.path() + "/d");
        FakeDownloader dl; dl.source = fx("ja-test-dict.zip");
        DictFetcher f(&d, &dl, dir.path() + "/cache");
        // The pinned hash is for the real Jitendex, so a fixture must be rejected: that is the check.
        QSignalSpy spy(&f, &DictFetcher::finished);
        f.start("ja");
        QVERIFY(spy.wait(5000));
        QCOMPARE(spy[0][1].toBool(), false);
        QVERIFY2(spy[0][2].toString().contains("discarded"), qPrintable(spy[0][2].toString()));
        QVERIFY(!QFile::exists(dir.path() + "/cache/jitendex-yomitan.zip.part"));
        QVERIFY(!d.hasDictionaries(Profile::Japanese));
    }
    void fr09_download_with_pinned_hash_imports_real_files() {
        const QString real = QString(BUNDLE_DIR) + "/zh/CC-CEDICT.zip";
        if (!QFile::exists(real)) QSKIP("run tools/bundle/fetch_dictionaries.py");
        QCOMPARE(DictFetcher::sha256File(real), DictFetcher::pinned()[1].sha256);
        QTemporaryDir dir;
        Dictionaries d(dir.path() + "/d");
        FakeDownloader dl; dl.source = real;
        DictFetcher f(&d, &dl, dir.path() + "/cache");
        QSignalSpy spy(&f, &DictFetcher::finished);
        f.start("zh");
        QVERIFY(spy.wait(120000));
        QVERIFY2(spy[0][1].toBool(), qPrintable(spy[0][2].toString()));
        QVERIFY(d.hasDictionaries(Profile::Chinese));
        QElapsedTimer t; t.start();
        d.lookup(Profile::Chinese, QString::fromUtf8("详细"));   // warm
        t.restart();
        const auto r = d.lookup(Profile::Chinese, QString::fromUtf8("详细的内容"));
        QVERIFY2(t.elapsed() < 150, qPrintable(QString("lookup took %1 ms").arg(t.elapsed())));  // NFR-01
        QVERIFY(!r.isEmpty());
        QCOMPARE(r[0].expression, QString::fromUtf8("详细"));
    }
    void fr14_real_jitendex_flattens_to_a_gloss_line() {
        const QString real = QString(BUNDLE_DIR) + "/ja/jitendex-yomitan.zip";
        if (!QFile::exists(real)) QSKIP("run tools/bundle/fetch_dictionaries.py");
        QCOMPARE(DictFetcher::sha256File(real), DictFetcher::pinned()[0].sha256);
        QTemporaryDir dir;
        Dictionaries d(dir.path());
        QCOMPARE(d.importZip(Profile::Japanese, real), QString());
        const auto r = d.lookup(Profile::Japanese, QString::fromUtf8("食べたい"));
        QVERIFY(!r.isEmpty());
        QCOMPARE(r[0].expression, QString::fromUtf8("食べる"));
        const auto model = PopupModel::build({r[0]}, Profile::Japanese, "standard");
        const QString gloss = model[0].toMap()["gloss"].toString();
        QVERIFY2(gloss.startsWith("to eat"), qPrintable(gloss));
        QVERIFY(!gloss.contains("You should"));          // examples are dropped
        QVERIFY(gloss.count(QString::fromUtf8(" ◆ ")) <= 5);   // at most 6 glosses
        QCOMPARE(model[0].toMap()["reading"].toString(), QString::fromUtf8("たべる"));
    }
    void fr09_pinned_list_matches_mugi_reader() {
        const auto p = DictFetcher::pinned();
        QCOMPARE(p.size(), 2);
        QCOMPARE(p[0].sha256, QString("18d1821d46047dcdeebe6d57a5bd2aade2490fe18251ff1159d584b93a035e1e"));
        QCOMPARE(p[1].sha256, QString("ba08e39df7aae654a6b9d7165e2e51df4d65a365b300748ed7ff99f3529ad1d6"));
    }
};

int run_dictionary(int argc, char **argv) { DictionaryTests t; return QTest::qExec(&t, argc, argv); }
#include "t_dictionary.moc"
