#pragma once

#include <QList>
#include <QPointer>

#include "../engine/calculatorEngine.h"
#include "calcPage.h"

class CalcButton;
class DisplayLabel;
class Flyout;
class Keypad;
class QHBoxLayout;
class QVBoxLayout;

// ---------------------------------------------------------------------------
// CalculatorPage - the Standard and the Scientific mode: the display and the
// keys, all of which end up in a CalculatorEngine.
// ---------------------------------------------------------------------------
class CalculatorPage : public CalcPage
{
    Q_OBJECT

public:
    enum class Kind { Standard, Scientific };

    explicit CalculatorPage(Kind kind, QWidget* parent = nullptr);

    bool handleKey(const QKeyEvent* event) override;
    [[nodiscard]] QString resultText() const override;
    void paste(const QString& text) override;

    [[nodiscard]] bool usesHistory() const override { return true; }
    void restoreHistory(int index) override;
    [[nodiscard]] QString formatted(const Number& value) const override;

    [[nodiscard]] bool usesMemory() const override { return true; }
    [[nodiscard]] QStringList memoryTexts() const override;
    void storeMemory() override;
    void recallMemory(int index) override;
    void addToMemory(int index) override;
    void subtractFromMemory(int index) override;
    void removeMemory(int index) override;
    void clearMemory() override;

    [[nodiscard]] bool usesUndo() const override { return true; }
    [[nodiscard]] bool canUndo() const override { return m_engine.canUndo(); }
    [[nodiscard]] bool canRedo() const override { return m_engine.canRedo(); }
    void undo() override;
    void redo() override;

    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

    [[nodiscard]] int sheetTop() const override;

private:
    struct State
    {
        CalculatorEngine engine;
        bool second;
    };

    // A key whose meaning the 2nd key switches.
    struct ShiftedKey
    {
        CalcButton* button = nullptr;
        QString labels[2];
        QString names[2];
    };

    void buildStandardKeys();
    void buildScientificKeys();
    void addCommonKeys(int firstRow, int firstColumn);
    void buildToolbar(QVBoxLayout* layout);
    void buildConstantKeys(QVBoxLayout* layout);
    void refreshConstantKeys();
    void showConstantKeyMenu(int index);

    CalcButton* addFunction(int row, int column, const QString& label, const QString& name, CalcFunction function);
    CalcButton* addOperator(int row, int column, const QString& label, const QString& name, CalcOperator op);
    void addShifted(int row, const QString& label, const QString& name, const QString& shiftedLabel,
                    const QString& shiftedName, const std::function<void(bool shifted)>& action);

    void apply(CalcFunction function);
    void insertRandom();
    void equals();
    void setSecond(bool second);
    void cycleAngleUnit();
    void setAngleUnit(AngleUnit unit);
    void toggleNotation();
    void openTrigonometry();
    void openFunctions();
    void openConstants(const std::function<void(int)>& onChosen);
    bool handleScientificKey(const QKeyEvent* event);
    void refresh();

    Kind m_kind;
    CalculatorEngine m_engine;
    bool m_second = false;
    bool m_trigSecond = false;
    bool m_trigHyperbolic = false;

    DisplayLabel* m_expression;
    DisplayLabel* m_result;
    QWidget* m_memoryRow;
    Keypad* m_keypad;
    CalcButton* m_angleButton = nullptr;
    CalcButton* m_notationButton = nullptr;
    CalcButton* m_secondButton = nullptr;
    CalcButton* m_trigButton = nullptr;
    CalcButton* m_functionButton = nullptr;
    CalcButton* m_constantsButton = nullptr;
    CalcButton* m_openParenthesis = nullptr;
    QWidget* m_constantRow = nullptr;
    QList<CalcButton*> m_constantKeys;
    QList<ShiftedKey> m_shiftedKeys;
    // The keys that need a number to work on, so not after an error.
    QList<QWidget*> m_operandKeys;
    QPointer<Flyout> m_flyout;
};
