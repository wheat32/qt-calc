#pragma once

#include <QList>

#include "calcPage.h"

class QBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class RecordList;

// The Statistics mode: a list of numbers and their mean, deviation and so on.
class StatisticsPage : public CalcPage
{
    Q_OBJECT

public:
    explicit StatisticsPage(QWidget* parent = nullptr);

    bool handleKey(const QKeyEvent* event) override;
    void paste(const QString& text) override;

    [[nodiscard]] bool usesUndo() const override { return true; }
    [[nodiscard]] bool canUndo() const override { return m_undo.isEmpty() == false; }
    [[nodiscard]] bool canRedo() const override { return m_redo.isEmpty() == false; }
    void undo() override;
    void redo() override;

    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    struct State
    {
        QString text; // still being typed
        QList<Number> data;
        QList<QList<Number>> undo;
        QList<QList<Number>> redo;
    };

    // The rows of the results, in the order they are shown.
    enum Row { Count, Sum, Mean, Median, Minimum, Maximum, SampleDeviation, PopulationDeviation, SumOfSquares, Rows };

    void add();
    // Changes the data in a way that can be undone.
    void setData(const QList<Number>& data);
    void copySummary() const;
    void refresh();
    // Places the numbers and the results, as the width of the page allows.
    void arrange();

    QList<Number> m_data;
    QList<QList<Number>> m_undo;
    QList<QList<Number>> m_redo;

    QBoxLayout* m_layout;
    QWidget* m_side; // the results and the buttons
    QLineEdit* m_edit;
    QPushButton* m_add;
    QLabel* m_error;
    RecordList* m_list;
    QPushButton* m_clear;
    QPushButton* m_copy;
    QList<QLabel*> m_names;
    QList<QLabel*> m_results;
};
