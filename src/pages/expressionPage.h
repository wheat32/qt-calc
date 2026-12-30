#pragma once

#include <QPointer>

#include "calcPage.h"

class CalcButton;
class DisplayLabel;
class Flyout;
class Keypad;
class QLineEdit;

// The Expression mode: a whole calculation typed as text, with its result
// shown while it is being typed.
class ExpressionPage : public CalcPage
{
    Q_OBJECT

public:
    explicit ExpressionPage(QWidget* parent = nullptr);

    bool handleKey(const QKeyEvent* event) override;
    [[nodiscard]] QString resultText() const override;
    void paste(const QString& text) override;

    [[nodiscard]] bool usesHistory() const override { return true; }
    void restoreHistory(int index) override;
    [[nodiscard]] QString formatted(const Number& value) const override;

    [[nodiscard]] bool usesUndo() const override { return true; }
    [[nodiscard]] bool canUndo() const override;
    [[nodiscard]] bool canRedo() const override;
    void undo() override;
    void redo() override;

    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

    [[nodiscard]] int sheetTop() const override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    struct State
    {
        QString text;
        Number answer;
        bool finished;
    };

    void buildKeys();
    void insert(const QString& text);
    // A function's name with the cursor between its parentheses.
    void insertFunction(const QString& name);
    void clear();
    void commit();
    void openFunctions();
    void openConstants();
    void cycleAngleUnit();
    void recalculate();
    void refreshAngleUnit();

    QLineEdit* m_edit;
    DisplayLabel* m_result;
    CalcButton* m_angleButton;
    CalcButton* m_functionButton;
    CalcButton* m_constantsButton;
    Keypad* m_keypad;
    QPointer<Flyout> m_flyout;

    Number m_answer; // the last result, for "ans"
    std::optional<Number> m_value;
    bool m_finished = false; // Enter was the last thing pressed
};
