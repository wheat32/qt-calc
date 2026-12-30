#pragma once

#include <QList>
#include <QMap>
#include <QObject>
#include <QString>

#include "math/number.h"

// ---------------------------------------------------------------------------
// HistoryStore - the finished calculations and the equations that were graphed,
// newest first. Kept in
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
    struct Equation
    {
        QString text; // "y = ax^2", as it was typed
        QMap<QString, double> parameters; // the values of its letters

        bool operator==(const Equation& other) const = default;
    };

    static HistoryStore& instance();

    [[nodiscard]] const QList<Entry>& entries() const { return m_entries; }

    void add(const QString& expression, const Number& result);
    void remove(int index);
    void clear();

    [[nodiscard]] const QList<Equation>& equations() const { return m_equations; }
    // An equation that is there already moves to the front.
    void addEquation(const Equation& equation);
    void removeEquation(int index);
    void clearEquations();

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
    QList<Equation> m_equations;
    bool m_persistent = false;
};
