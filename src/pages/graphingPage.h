#pragma once

#include <QList>

#include "../widgets/graphView.h"
#include "calcPage.h"

class CalcButton;
class EquationRow;
class QBoxLayout;
class QVBoxLayout;

// The Graphing mode: a list of equations and their curves.
class GraphingPage : public CalcPage
{
    Q_OBJECT

public:
    explicit GraphingPage(QWidget* parent = nullptr);

    bool handleKey(const QKeyEvent* event) override;
    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    struct EquationState
    {
        QString text;
        bool shown;
    };
    struct State
    {
        QList<EquationState> equations;
        GraphView::Section section;
    };

    EquationRow* addRow();
    void removeRow(EquationRow* row);
    void cycleAngleUnit();
    void refreshAngleUnit();
    void refresh();

    GraphView* m_view;
    CalcButton* m_angleButton;
    QWidget* m_side;
    QVBoxLayout* m_rowLayout = nullptr;
    QBoxLayout* m_layout;
    QList<EquationRow*> m_rows;
};
