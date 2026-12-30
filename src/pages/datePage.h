#pragma once

#include <QDate>

#include "calcPage.h"

class QComboBox;
class QDateEdit;
class QLabel;
class QSpinBox;
class QStackedWidget;

// The Date calculation mode: the time between two dates, or a date some time
// before or after another.
class DatePage : public CalcPage
{
    Q_OBJECT

public:
    explicit DatePage(QWidget* parent = nullptr);

    [[nodiscard]] QString resultText() const override;

    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

private:
    struct State
    {
        int task;
        QDate from;
        QDate to;
        QDate start;
        int direction;
        int years;
        int months;
        int days;
    };

    // The entries of the task box, and the pages of the stack.
    enum Task { Difference, Move };

    [[nodiscard]] QWidget* createDifference();
    [[nodiscard]] QWidget* createMove();
    void refresh();

    QComboBox* m_task;
    QStackedWidget* m_stack;

    QDateEdit* m_from = nullptr;
    QDateEdit* m_to = nullptr;
    QLabel* m_difference = nullptr;
    QLabel* m_totalDays = nullptr;

    QDateEdit* m_start = nullptr;
    QComboBox* m_direction = nullptr;
    QSpinBox* m_years = nullptr;
    QSpinBox* m_months = nullptr;
    QSpinBox* m_days = nullptr;
    QLabel* m_moved = nullptr;
};
