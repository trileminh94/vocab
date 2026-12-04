#include "store.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

QJsonObject Word::toJson() const {
    return {{"text", text},
            {"meaning", meaning},
            {"context", context},
            {"source", source},
            {"addedAt", addedAt.toString(Qt::ISODate)},
            {"dueAt", dueAt.toString(Qt::ISODate)},
            {"intervalDays", intervalDays},
            {"reps", reps}};
}

Word Word::fromJson(const QJsonObject &o) {
    Word w;
    w.text = o.value("text").toString();
    w.meaning = o.value("meaning").toString();
    w.context = o.value("context").toString();
    w.source = o.value("source").toString();
    w.addedAt = QDateTime::fromString(o.value("addedAt").toString(), Qt::ISODate);
    w.dueAt = QDateTime::fromString(o.value("dueAt").toString(), Qt::ISODate);
    w.intervalDays = o.value("intervalDays").toDouble();
    w.reps = o.value("reps").toInt();
    return w;
}

QString Store::defaultDirectory() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

Store::Store(const QString &directory) : m_directory(directory.isEmpty() ? defaultDirectory() : directory) {
    load();
}

void Store::load() {
    QFile file(path());
    if (!file.exists()) {
        // First run: hand the user a deck instead of an empty app.
        m_words = seedWords();
        save();
        return;
    }
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonArray array = QJsonDocument::fromJson(file.readAll()).object().value("words").toArray();
    for (const auto &value : array)
        m_words.append(Word::fromJson(value.toObject()));
}

bool Store::save(QString *error) const {
    QDir().mkpath(m_directory);
    QSaveFile file(path()); // writes beside the target, then renames atomically
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    QJsonArray array;
    for (const auto &word : m_words)
        array.append(word.toJson());
    file.write(QJsonDocument(QJsonObject{{"version", 1}, {"words", array}}).toJson());
    if (!file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

bool Store::contains(const QString &text) const {
    for (const auto &word : m_words)
        if (word.text.compare(text, Qt::CaseInsensitive) == 0)
            return true;
    return false;
}

bool Store::add(const Word &word, QString *error) {
    if (word.text.isEmpty() || word.meaning.isEmpty()) {
        if (error)
            *error = "word and meaning are required";
        return false;
    }
    if (contains(word.text)) {
        if (error)
            *error = "word already exists: " + word.text;
        return false;
    }
    m_words.append(word);
    return save(error);
}

bool Store::remove(const QString &text) {
    for (qsizetype i = 0; i < m_words.size(); ++i) {
        if (m_words[i].text.compare(text, Qt::CaseInsensitive) == 0) {
            m_words.removeAt(i);
            save();
            return true;
        }
    }
    return false;
}

bool Store::review(const QString &text, const QString &result) {
    if (result != "good" && result != "again")
        return false;
    for (auto &word : m_words) {
        if (word.text.compare(text, Qt::CaseInsensitive) != 0)
            continue;
        word.reps++;
        if (result == "good")
            word.intervalDays = word.intervalDays < 1 ? 1 : word.intervalDays * 2;
        else
            word.intervalDays = 0;
        word.dueAt = QDateTime::currentDateTime().addSecs(qint64(word.intervalDays * 86400));
        save();
        return true;
    }
    return false;
}

QVector<Word> Store::due() const {
    QVector<Word> result;
    const auto now = QDateTime::currentDateTime();
    for (const auto &word : m_words)
        if (word.dueAt <= now)
            result.append(word);
    return result;
}

QVector<Word> Store::sorted() const {
    auto words = m_words;
    const auto now = QDateTime::currentDateTime();
    std::sort(words.begin(), words.end(), [&](const Word &a, const Word &b) {
        const bool aDue = a.dueAt <= now, bDue = b.dueAt <= now;
        if (aDue != bDue)
            return aDue;
        return a.dueAt < b.dueAt;
    });
    return words;
}

// The starter deck: vocabulary from the rate-limiter series the user just read.
QVector<Word> Store::seedWords() {
    const auto now = QDateTime::currentDateTime();
    auto entry = [&](const char *text, const char *meaning, const char *context) {
        Word w;
        w.text = text;
        w.meaning = meaning;
        w.context = context;
        w.source = "rate-limiter-notes";
        w.addedAt = now;
        w.dueAt = now; // everything is due on day one
        return w;
    };
    return {
        entry("underspecified", "thiếu thông tin, mơ hồ",
              "This requirement is underspecified — and recognizing that is the first step."),
        entry("trade-off", "sự đánh đổi",
              "There is no correct solution, only conscious trade-offs."),
        entry("loophole", "lỗ hổng",
              "The burst loophole lets 200 requests through within seconds at a window boundary."),
        entry("hot path", "đường code chạy trên mọi request",
              "The limit check sits on the hot path of every request — even +1ms matters."),
        entry("contention", "tranh chấp (khóa, tài nguyên)",
              "The critical section is a few comparisons; contention is negligible."),
        entry("fail-open", "sự cố thì cho qua",
              "Fail-open lets everything through when Redis dies — the limiter silently vanishes."),
        entry("fail-closed", "sự cố thì chặn hết",
              "Fail-closed blocks everything, so a Redis outage becomes a service outage."),
        entry("burst", "chùm request dồn dập ngắn hạn",
              "A token bucket tolerates bursts; a leaky bucket destroys them."),
        entry("evict", "dọn/xóa (dữ liệu hết hạn)",
              "Sweep evicts keys once their bucket is full, losing no information."),
        entry("premature optimization", "tối ưu sớm khi chưa cần",
              "Sharding is premature optimization — do it when a benchmark says so."),
        entry("atomic", "nguyên tử, không thể chia cắt",
              "Redis executes Lua scripts atomically, as one unit that cannot be interleaved."),
        entry("thundering herd", "cả đàn cùng ùa vào một lúc",
              "Every client resets at once, so traffic bunches up — a mild thundering herd."),
        entry("single point of failure", "điểm chết duy nhất",
              "Redis is a single point of failure for the limiter."),
        entry("false positive", "chặn oan",
              "Requests clustered early make the estimate higher than reality — false positives."),
        entry("deliberate", "có chủ đích, có cân nhắc",
              "Pick one deliberately and write it down, with an alert for when it happens."),
        entry("self-critique", "tự phê bình",
              "Every chapter ends with a list of its own weaknesses — self-critique is a skill."),
    };
}
