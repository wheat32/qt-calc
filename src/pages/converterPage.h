#pragma once

#include <array>

#include "../engine/numberEntry.h"
#include "../math/unitConversion.h"
#include "calcPage.h"

class DisplayLabel;
class Keypad;
class QComboBox;
class QGridLayout;
class QLabel;

// A converter: two values with their units. The one being typed is bold, and
// the other one follows it.
class ConverterPage : public CalcPage
{
    Q_OBJECT

public:
    explicit ConverterPage(UnitConversion::Category category, QWidget* parent = nullptr);

    bool handleKey(const QKeyEvent* event) override;
    [[nodiscard]] QString resultText() const override;
    void paste(const QString& text) override;

    [[nodiscard]] std::any state() const override;
    void setState(const std::any& state) override;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    // The units are among the settings.
    struct State
    {
        int active;
        NumberEntry entry;
        Number value;
        bool typing;
    };

    static constexpr int SIDES = 2;

    void buildKeys();
    // Puts the values above the keys, or beside them.
    void arrange(bool wide);
    // Makes one of the two values the one that is typed.
    void setActive(int side);
    void swapUnits();
    void edit(const std::function<void(NumberEntry&)>& change);
    void refresh();
    [[nodiscard]] int other() const { return 1 - m_active; }

    UnitConversion::Category m_category;
    int m_active = 0;
    // What was typed. After switching sides it is the number that was shown
    // there, until the first key replaces it.
    NumberEntry m_entry;
    Number m_value;
    bool m_typing = true;

    QGridLayout* m_grid;
    bool m_wide = false;
    std::array<DisplayLabel*, SIDES> m_values{};
    std::array<QComboBox*, SIDES> m_units{};
    QLabel* m_equivalents;
    Keypad* m_keypad;
};
