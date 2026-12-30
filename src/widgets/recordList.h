#pragma once

#include <QList>
#include <QScrollArea>
#include <QString>

class QLabel;
class QVBoxLayout;

// ---------------------------------------------------------------------------
// RecordList - the list of the history, the memory and the statistics data: a
// result on each row, optionally with the expression above it. Clicking a row
// chooses it, and small buttons on the row under the mouse do the rest.
// ---------------------------------------------------------------------------
class RecordList : public QScrollArea
{
    Q_OBJECT

public:
    struct Record
    {
        QString caption; // the small line above; may be empty
        QString text;
    };
    // One of the buttons every row has.
    struct Action
    {
        QString label; // as for a CalcButton
        QString name;
    };

    explicit RecordList(const QString& emptyText, const QList<Action>& actions, QWidget* parent = nullptr);

    void setRecords(const QList<Record>& records);
    // The size of the results, in pixels.
    void setTextSize(int pixels) { m_textSize = pixels; }

signals:
    void chosen(int index);
    // `action` is an index into the constructor's actions.
    void actionTriggered(int index, int action);

private:
    QList<Action> m_actions;
    int m_textSize;
    QLabel* m_empty;
    QWidget* m_rows;
    QVBoxLayout* m_layout;
};
