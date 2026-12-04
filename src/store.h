#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QString>
#include <QVector>

// One vocabulary entry plus its spaced-repetition state.
struct Word {
    QString text;     // the term itself, e.g. "trade-off"
    QString meaning;  // gloss in the user's language
    QString context;  // an example sentence showing real usage
    QString source;   // where the user met it
    QDateTime addedAt;
    QDateTime dueAt;      // next time it should be reviewed
    double intervalDays = 0; // current spacing; 0 means "due now"
    int reps = 0;

    QJsonObject toJson() const;
    static Word fromJson(const QJsonObject &object);
};

// Owns the word list and the review scheduling. Persists as one JSON file,
// written atomically so a crash can never leave a half-written file behind.
class Store {
public:
    // directory holds words.json; a missing file is seeded with starter words.
    explicit Store(const QString &directory = {});

    const QVector<Word> &words() const { return m_words; }

    bool add(const Word &word, QString *error = nullptr);
    bool remove(const QString &text);
    bool contains(const QString &text) const;

    // "good" doubles the spacing (starting at one day), "again" resets it, so
    // forgotten words come back soon and remembered ones fade into the distance.
    bool review(const QString &text, const QString &result);

    QVector<Word> due() const;
    QVector<Word> sorted() const; // due first, then by next due date

    QString path() const { return m_directory + "/words.json"; }
    bool save(QString *error = nullptr) const;

    static QString defaultDirectory();
    static QVector<Word> seedWords();

private:
    void load();

    QString m_directory;
    QVector<Word> m_words;
};
