#include "keypad.h"

#include <QGridLayout>

namespace
{
constexpr int KEY_SPACING = 3;

// From which size of a key on its label is larger, and how much. The same
// steps as in the calculator of Windows.
struct LabelStep
{
    QSize key;
    double scale;
};
constexpr LabelStep LABEL_STEPS[] = {{QSize(175, 120), 1.9}, {QSize(105, 73), 1.35}};
} // namespace

Keypad::Keypad(QWidget* parent) : QWidget(parent), m_grid(new QGridLayout(this))
{
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setSpacing(KEY_SPACING);
    // Also where everything else is written from right to left.
    setLayoutDirection(Qt::LeftToRight);
}

CalcButton* Keypad::addKey(const int row, const int column, const QString& label, const CalcButton::Role role,
                           const QString& name, const std::function<void()>& action)
{
    CalcButton* key = new CalcButton(label, role, name, this);
    m_grid->addWidget(key, row, column);
    m_grid->setRowStretch(row, 1);
    m_grid->setColumnStretch(column, 1);
    connect(key, &QAbstractButton::clicked, this, action);
    return key;
}

void Keypad::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    const int columns = m_grid->columnCount();
    const int rows = m_grid->rowCount();
    const QSize key((width() - (columns - 1) * KEY_SPACING) / columns, (height() - (rows - 1) * KEY_SPACING) / rows);
    double scale = 1.0;
    for (const LabelStep& step : LABEL_STEPS)
    {
        if (key.width() >= step.key.width() && key.height() >= step.key.height())
        {
            scale = step.scale;
            break;
        }
    }
    for (CalcButton* button : findChildren<CalcButton*>(Qt::FindDirectChildrenOnly))
    {
        button->setLabelScale(scale);
    }
}
