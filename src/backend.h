#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include "store.h"

// The QML-facing side of the app: the word library, the review session, and
// the reminder timer toggle. Reloads when the file changes so words an agent
// adds through `vocab add` show up in a running window.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList words READ words NOTIFY changed)
    Q_PROPERTY(int dueCount READ dueCount NOTIFY changed)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY changed)
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)
    Q_PROPERTY(bool revealed READ revealed NOTIFY currentChanged)
    Q_PROPERTY(int remaining READ remaining NOTIFY remainingChanged)
    Q_PROPERTY(bool reminderEnabled READ reminderEnabled NOTIFY reminderChanged)

public:
    explicit Backend(const QString &directory = {}, QObject *parent = nullptr);

    QVariantList words() const;
    int dueCount() const;
    int totalCount() const { return m_store.words().size(); }
    QVariantMap current() const;
    bool revealed() const { return m_revealed; }
    int remaining() const { return m_deck.size(); }
    bool reminderEnabled() const { return m_reminderEnabled; }

    Q_INVOKABLE void startReview();
    Q_INVOKABLE void reveal();
    Q_INVOKABLE void grade(const QString &result);
    Q_INVOKABLE void removeWord(const QString &text);
    Q_INVOKABLE void setReminderEnabled(bool enabled);

signals:
    void changed();
    void currentChanged();
    void remainingChanged();
    void reminderChanged();

private:
    void reload();

    Store m_store;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QVector<Word> m_deck;   // the review session's remaining words
    QVariantMap m_current;  // empty when no session is running
    bool m_revealed = false;
    bool m_reminderEnabled = false;
};
