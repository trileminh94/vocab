#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "backend.h"
#include "store.h"
#include "theme.h"
#include "translator.h"

class VocabTests : public QObject {
    Q_OBJECT

private slots:
    void seedsAFirstRun()
    {
        QTemporaryDir dir;
        Store store(dir.path());
        QVERIFY(store.words().size() > 10);
        QVERIFY(store.contains("trade-off"));
        // The seed file exists and reloads to the same words.
        Store reloaded(dir.path());
        QCOMPARE(reloaded.words().size(), store.words().size());
    }

    void addRejectsDuplicatesAndEmpties()
    {
        QTemporaryDir dir;
        Store store(dir.path());
        Word w;
        w.text = "serendipity";
        w.meaning = "tình cờ may mắn";
        w.dueAt = QDateTime::currentDateTime();
        QVERIFY(store.add(w));
        QVERIFY(!store.add(w)); // duplicate
        Word empty;
        QVERIFY(!store.add(empty)); // missing fields
    }

    void reviewSchedulesAndResets()
    {
        QTemporaryDir dir;
        Store store(dir.path());
        // Every seeded word starts due.
        QCOMPARE(store.due().size(), store.words().size());

        QVERIFY(store.review("trade-off", "good"));
        const auto remaining = store.due();
        QCOMPARE(remaining.size(), store.words().size() - 1);

        // "again" makes it due right away.
        QVERIFY(store.review("trade-off", "again"));
        QCOMPARE(store.due().size(), store.words().size());
        QVERIFY(!store.review("trade-off", "bogus"));
        QVERIFY(!store.review("no-such-word", "good"));
    }

    void reviewIntervalDoubles()
    {
        QTemporaryDir dir;
        Store store(dir.path());
        store.review("atomic", "good");
        double first;
        for (const auto &w : store.words())
            if (w.text == "atomic")
                first = w.intervalDays;
        QCOMPARE(first, 1.0);
        store.review("atomic", "good");
        for (const auto &w : store.words())
            if (w.text == "atomic")
                QCOMPARE(w.intervalDays, 2.0);
    }

    void removeDeletesAndPersists()
    {
        QTemporaryDir dir;
        Store store(dir.path());
        QVERIFY(store.remove("trade-off"));
        QVERIFY(!store.contains("trade-off"));
        Store reloaded(dir.path());
        QVERIFY(!reloaded.contains("trade-off"));
    }

    void backendReviewSession()
    {
        QTemporaryDir dir;
        Backend backend(dir.path());
        backend.startReview();
        QCOMPARE(backend.remaining(), backend.dueCount());
        QVERIFY(!backend.current().isEmpty());
        QVERIFY(!backend.revealed());

        backend.reveal();
        QVERIFY(backend.revealed());
        backend.grade("good");
        QCOMPARE(backend.remaining(), backend.dueCount()); // one done; dueCount shrank too
        QVERIFY(!backend.revealed());
    }

    void themeFallsBack()
    {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QString("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QString("black"));
    }

    void translatorPicksVietnameseForms()
    {
        QTemporaryDir dir;
        write(dir.path() + "/language", "vi\n");
        write(dir.path() + "/en.json", R"({"%n words": {"one": "%n word", "other": "%n words"}})");
        write(dir.path() + "/vi.json", R"({"%n words": {"other": "%n từ"}})");

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n words", nullptr, 1), QString("%n từ"));
        QCOMPARE(translator.translate("Main", "%n words", nullptr, 5), QString("%n từ"));
        QVERIFY(translator.translate("Main", "unseen").isNull());
    }

private:
    static void write(const QString &path, const QByteArray &contents)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(contents);
    }
};

QTEST_MAIN(VocabTests)
#include "vocab_tests.moc"
