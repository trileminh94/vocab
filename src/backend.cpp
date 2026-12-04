#include "backend.h"

#include <QFileInfo>
#include <QProcess>

static QVariantMap toMap(const Word &w, const QDateTime &now) {
    return {{"text", w.text},       {"meaning", w.meaning}, {"context", w.context},
            {"source", w.source},   {"reps", w.reps},       {"due", w.dueAt <= now},
            {"dueAt", w.dueAt.toString(Qt::ISODate)}};
}

Backend::Backend(const QString &directory, QObject *parent)
    : QObject(parent), m_store(directory.isEmpty() ? Store::defaultDirectory() : directory) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(80);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &Backend::reload);

    // The CLI rewrites words.json (atomically, so the path itself is replaced);
    // watch the directory too and re-arm on every change.
    const QString dir = QFileInfo(m_store.path()).absolutePath();
    if (QFileInfo::exists(dir))
        m_watcher.addPath(dir);
    if (QFileInfo::exists(m_store.path()))
        m_watcher.addPath(m_store.path());

    // Whether the user has enabled the reminder timer.
    QProcess probe;
    probe.start("systemctl", {"--user", "is-enabled", "vocab-remind.timer"});
    if (probe.waitForFinished(2000))
        m_reminderEnabled = probe.exitCode() == 0;
}

QVariantList Backend::words() const {
    QVariantList list;
    const auto now = QDateTime::currentDateTime();
    for (const auto &word : m_store.sorted())
        list.append(toMap(word, now));
    return list;
}

int Backend::dueCount() const {
    return m_store.due().size();
}

QVariantMap Backend::current() const {
    return m_current;
}

void Backend::reload() {
    const QString path = m_store.path();
    if (QFileInfo::exists(path) && !m_watcher.files().contains(path))
        m_watcher.addPath(path);
    const QString currentText = m_current.value("text").toString();
    m_store = Store(m_store.path().section('/', 0, -2));
    // Drop the current card if the word vanished under us.
    if (!currentText.isEmpty() && !m_store.contains(currentText)) {
        m_current = {};
        m_revealed = false;
        emit currentChanged();
    }
    emit changed();
}

void Backend::startReview() {
    m_deck = m_store.due();
    std::sort(m_deck.begin(), m_deck.end(), [](const Word &a, const Word &b) { return a.dueAt < b.dueAt; });
    m_revealed = false;
    if (m_deck.isEmpty()) {
        m_current = {};
    } else {
        m_current = toMap(m_deck.first(), QDateTime::currentDateTime());
    }
    emit currentChanged();
    emit remainingChanged();
}

void Backend::reveal() {
    if (m_current.isEmpty() || m_revealed)
        return;
    m_revealed = true;
    emit currentChanged();
}

void Backend::grade(const QString &result) {
    const QString text = m_current.value("text").toString();
    if (text.isEmpty())
        return;
    m_store.review(text, result);
    if (!m_deck.isEmpty())
        m_deck.removeFirst();
    m_revealed = false;
    m_current = m_deck.isEmpty() ? QVariantMap{} : toMap(m_deck.first(), QDateTime::currentDateTime());
    emit currentChanged();
    emit remainingChanged();
    emit changed(); // due counts and the due badge moved
}

void Backend::removeWord(const QString &text) {
    if (m_store.remove(text))
        emit changed();
}

void Backend::setReminderEnabled(bool enabled) {
    QProcess process;
    if (enabled)
        process.start("systemctl", {"--user", "enable", "--now", "vocab-remind.timer"});
    else
        process.start("systemctl", {"--user", "disable", "--now", "vocab-remind.timer"});
    // Report failure in the UI rather than silently leaving the old state.
    if (!process.waitForFinished(10000) || process.exitCode() != 0)
        return;
    if (m_reminderEnabled != enabled) {
        m_reminderEnabled = enabled;
        emit reminderChanged();
    }
}
