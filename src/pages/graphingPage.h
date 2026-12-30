#pragma once

#include <QList>
#include <QMap>

#include "../historyStore.h"
#include "../math/graphParameter.h"
#include "../widgets/graphView.h"
#include "calcPage.h"

class CalcButton;
class EquationRow;
class ParameterRow;
class QBoxLayout;
class QTimer;
class QVBoxLayout;

// The Graphing mode: a list of equations, sliders for the letters in them, and
// their curves. Its history has the equations that were typed.
class GraphingPage : public CalcPage
{
    Q_OBJECT

public:
    explicit GraphingPage(QWidget* parent = nullptr);

    bool handleKey(const QKeyEvent* event) override;
    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

    [[nodiscard]] bool usesHistory() const override { return true; }
    [[nodiscard]] QList<RecordList::Record> historyRecords() const override;
    void removeHistory(int index) override;
    void clearHistory() override;
    void restoreHistory(int index) override;
    // The graph needs the width. The sheet covers the equations beside it.
    [[nodiscard]] bool docksPanel() const override { return false; }
    [[nodiscard]] int sheetLeft() const override;

protected:
    void resizeEvent(QResizeEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    struct EquationState
    {
        QString text;
        bool shown;
    };
    struct State
    {
        QList<EquationState> equations;
        QMap<QString, GraphParameter> parameters;
        GraphView::Section section;
    };

    EquationRow* addRow();
    void removeRow(EquationRow* row);
    void cycleAngleUnit();
    void refreshSettings();
    // Reads the equations again and draws them.
    void refresh();
    // Makes the sliders that the equations need, and removes the others.
    void updateParameterRows();
    [[nodiscard]] ParameterRow* parameterRow(const QString& name) const;
    // The letters in an equation, or nothing when it is none.
    [[nodiscard]] static QStringList lettersIn(const EquationRow* row);
    // What the history keeps of an equation; without a text when it is none.
    [[nodiscard]] HistoryStore::Equation entryOf(const EquationRow* row) const;
    void remember(EquationRow* row);
    void rememberAll();
    [[nodiscard]] bool isWide() const;
    [[nodiscard]] int sideWidth() const;

    GraphView* m_view;
    CalcButton* m_angleButton;
    QWidget* m_side;
    QVBoxLayout* m_rowLayout = nullptr;
    QBoxLayout* m_layout;
    QList<EquationRow*> m_rows;

    QVBoxLayout* m_parameterLayout = nullptr;
    QList<ParameterRow*> m_parameterRows;
    // Also of letters that are gone, in case they come back.
    QMap<QString, GraphParameter> m_parameters;
    QStringList m_letters; // in all equations, sorted
    // Whether an equation is incomplete: its letters are not known then.
    bool m_isTyping = false;
    QTimer* m_letterTimer;
    QTimer* m_historyTimer;
};
