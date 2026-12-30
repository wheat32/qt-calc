#pragma once

#include <QList>
#include <QPointer>

#include "../engine/memoryStore.h"
#include "../engine/programmerEngine.h"
#include "calcPage.h"

class BaseRow;
class BitPanel;
class CalcButton;
class DisplayLabel;
class Flyout;
class Keypad;
class QStackedLayout;

// The Programmer mode: whole numbers in four bases at once, bit by bit.
class ProgrammerPage : public CalcPage
{
    Q_OBJECT

public:
    explicit ProgrammerPage(QWidget* parent = nullptr);

    bool handleKey(const QKeyEvent* event) override;
    [[nodiscard]] QString resultText() const override;
    void paste(const QString& text) override;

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
        ProgrammerEngine engine;
        QList<qint64> memory;
        bool bits;
    };

    void buildKeys();
    void addOperator(int row, int column, const QString& label, const QString& name, BitOperator op);
    void openBitwise();
    void openShiftModes();
    void setBase(ProgrammerEngine::Base base);
    void setWordSize(ProgrammerEngine::WordSize size);
    void cycleWordSize();
    void showBits(bool bits);
    void press(const std::function<void()>& action);
    void changeMemory(int index, bool add);
    void refresh();

    ProgrammerEngine m_engine;
    MemoryStore<qint64> m_memory;

    DisplayLabel* m_expression;
    DisplayLabel* m_result;
    QList<BaseRow*> m_baseRows;
    QWidget* m_toolbar;
    CalcButton* m_keypadButton;
    CalcButton* m_bitsButton;
    CalcButton* m_wordButton;
    CalcButton* m_bitwiseButton;
    CalcButton* m_shiftButton;
    QStackedLayout* m_stack;
    Keypad* m_keypad;
    BitPanel* m_bits;
    CalcButton* m_openParenthesis = nullptr;
    CalcButton* m_shiftLeft = nullptr;
    CalcButton* m_shiftRight = nullptr;
    // The digits 0 to F, to disable the ones the base does not have.
    QList<CalcButton*> m_digits;
    QList<QWidget*> m_operandKeys;
    QPointer<Flyout> m_flyout;
};
