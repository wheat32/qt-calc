#pragma once

#include <QList>
#include <QObject>
#include <QString>

#include "math/number.h"

// ---------------------------------------------------------------------------
// HistoryStore - the finished calculations, newest first. Kept in
//   $XDG_DATA_HOME/QtCalc/history.json
// while AppConfig::keepHistory() is on, and only in memory otherwise.
// ---------------------------------------------------------------------------
class HistoryStore : public QObject
{
    Q_OBJECT

public:
    static constexpr int MAX_ENTRIES = 200;

    struct Entry
    {
        QString expression; // "5 + 3 ="
        Number result;
    };

    static HistoryStore& instance();

    [[nodiscard]] const QList<Entry>& entries() const { return m_entries; }

    void add(const QString& expression, const Number& result);
    void remove(int index);
    void clear();

    // Follows a change of the setting: writes the history out, or deletes the
    // file.
    void setPersistent(bool persistent);
    // Reads the saved history again.
    void load();

    static QString filePath();

signals:
    void changed();

private:
    HistoryStore();

    void save() const;

    QList<Entry> m_entries;
    bool m_persistent = false;
};
