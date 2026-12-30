#include "converterPage.h"

#include <QComboBox>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>

#include "../appConfig.h"
#include "../appMode.h"
#include "../keyboardInput.h"
#include "../localization.h"
#include "../math/numberFormat.h"
#include "../widgets/calcButton.h"
#include "../widgets/displayLabel.h"
#include "../widgets/keypad.h"

namespace
{
constexpr int PAGE_MARGIN  = 4;
constexpr int PAGE_SPACING = 2;
constexpr int TEXT_MARGIN  = 6;

constexpr int VALUE_MIN_TEXT_SIZE = 15;
constexpr int VALUE_TEXT_SIZE     = 40;
constexpr int ENTRY_DIGITS        = 15;
constexpr int RESULT_DIGITS       = 12;
constexpr int EQUIVALENT_DIGITS   = 4;
constexpr int EQUIVALENT_COUNT    = 3;
constexpr int DIGIT_LABEL_SIZE    = 20;
constexpr int COMBO_MAX_ITEMS     = 14;

// The rows of the grid: a value and its unit twice, the equivalents, and the
// keys, which are beside the others where the page is wider than tall.
enum Row { ValueRow, UnitRow, EquivalentsRow = 4, KeypadRow, Rows };
constexpr int TALL_STRETCH[Rows] = {2, 0, 2, 0, 0, 9};
constexpr int WIDE_STRETCH[Rows] = {4, 2, 4, 2, 4, 0};

// Where the keys are.
constexpr int DIGITS_PER_ROW = 3;
constexpr int LAST_ROW       = 4;
} // namespace

ConverterPage::ConverterPage(const UnitConversion::Category category, QWidget* parent)
    : CalcPage(parent), m_category(category), m_grid(new QGridLayout(this)), m_equivalents(new QLabel(this)),
      m_keypad(new Keypad(this))
{
    m_grid->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    m_grid->setSpacing(PAGE_SPACING);

    for (int side = 0; side < SIDES; ++side)
    {
        DisplayLabel* value = new DisplayLabel(this);
        value->setSizes(VALUE_MIN_TEXT_SIZE, VALUE_TEXT_SIZE);
        value->setAlignment(Qt::AlignLeft);
        value->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
        value->setCursor(Qt::PointingHandCursor);
        connect(value, &DisplayLabel::clicked, this, [this, side]() { setActive(side); });
        value->setGrows(true);

        QComboBox* units = new QComboBox(this);
        units->setObjectName(QStringLiteral("unitCombo"));
        units->setMaxVisibleItems(COMBO_MAX_ITEMS);
        //: The unit of the first of two values.
        const QString firstName = tr("First unit");
        //: The unit of the second of two values, not the unit of time.
        const QString secondName = tr("Second unit");
        units->setAccessibleName(side == 0 ? firstName : secondName);
        for (const UnitConversion::Unit& unit : UnitConversion::units(category))
        {
            units->addItem(UnitConversion::unitName(unit), QString::fromLatin1(unit.id));
        }
        m_values[side] = value;
        m_units[side] = units;
    }

    m_equivalents->setObjectName(QStringLiteral("secondary"));
    m_equivalents->setWordWrap(true);
    m_equivalents->setContentsMargins(TEXT_MARGIN, PAGE_SPACING, TEXT_MARGIN, PAGE_SPACING);
    // Room for two lines, so the keys stay where they are.
    m_equivalents->setMinimumHeight(2 * m_equivalents->fontMetrics().lineSpacing() + 2 * PAGE_SPACING);
    m_equivalents->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    buildKeys();
    arrange(false);

    // The units used last time, or else the category's usual ones.
    const UnitConversion::DefaultUnits defaults = UnitConversion::defaultUnits(category);
    const AppConfig::UnitPair saved = AppConfig::instance().converterUnits(
        AppMode{AppMode::Kind::Converter, category}.id());
    const int from = m_units[0]->findData(saved.from);
    const int to = m_units[1]->findData(saved.to);
    m_units[0]->setCurrentIndex(from >= 0 ? from : defaults.from);
    m_units[1]->setCurrentIndex(to >= 0 ? to : defaults.to);
    for (const QComboBox* units : m_units)
    {
        connect(units, &QComboBox::activated, this, [this]()
        {
            AppConfig::instance().setConverterUnits(AppMode{AppMode::Kind::Converter, m_category}.id(),
                                                    {m_units[0]->currentData().toString(),
                                                     m_units[1]->currentData().toString()});
            refresh();
            setFocus();
        });
    }
    connect(&AppConfig::instance(), &AppConfig::changed, this, &ConverterPage::refresh);
    refresh();
}

void ConverterPage::arrange(const bool wide)
{
    m_wide = wide;
    while (m_grid->count() > 0)
    {
        delete m_grid->takeAt(0);
    }
    for (int side = 0; side < SIDES; ++side)
    {
        const int row = side * SIDES;
        m_grid->addWidget(m_values[side], row + ValueRow, 0);
        m_grid->addWidget(m_units[side], row + UnitRow, 0, Qt::AlignLeft | Qt::AlignVCenter);
    }
    m_grid->addWidget(m_equivalents, EquivalentsRow, 0);
    if (wide == true)
    {
        m_grid->addWidget(m_keypad, 0, 1, Rows, 1);
    }
    else
    {
        m_grid->addWidget(m_keypad, KeypadRow, 0);
    }
    for (int row = 0; row < Rows; ++row)
    {
        m_grid->setRowStretch(row, wide == true ? WIDE_STRETCH[row] : TALL_STRETCH[row]);
    }
    m_grid->setColumnStretch(0, 1);
    m_grid->setColumnStretch(1, wide == true ? 1 : 0);
}

void ConverterPage::resizeEvent(QResizeEvent* event)
{
    const bool wide = width() > height();
    if (m_wide != wide)
    {
        arrange(wide);
    }
    CalcPage::resizeEvent(event);
}

void ConverterPage::buildKeys()
{
    m_keypad->addKey(0, 0, QStringLiteral("⇅"), CalcButton::Role::Function, tr("Swap units"),
                [this]() { swapUnits(); });
    m_keypad->addKey(0, 1, QStringLiteral("CE"), CalcButton::Role::Function, tr("Clear entry"), [this]()
    {
        edit([](NumberEntry& entry) { entry = NumberEntry(); });
    });
    m_keypad->addKey(0, 2, QStringLiteral("@backspace"), CalcButton::Role::Function, tr("Backspace"), [this]()
    {
        edit([](NumberEntry& entry) { entry.backspace(); });
    })->setAutoRepeat(true);
    for (int digit = 1; digit <= DIGITS_PER_ROW * DIGITS_PER_ROW; ++digit)
    {
        m_keypad->addKey(LAST_ROW - 1 - (digit - 1) / DIGITS_PER_ROW, (digit - 1) % DIGITS_PER_ROW,
                    QLocale().toString(digit), CalcButton::Role::Number, QString(), [this, digit]()
        {
            edit([digit](NumberEntry& entry) { entry.appendDigit(digit, ENTRY_DIGITS); });
        })->setLabelSize(DIGIT_LABEL_SIZE);
    }
    if (UnitConversion::allowsNegative(m_category) == true)
    {
        m_keypad->addKey(LAST_ROW, 0, QStringLiteral("+/−"), CalcButton::Role::Number, tr("Positive or negative"),
                    [this]()
        {
            edit([](NumberEntry& entry) { entry.toggleSign(); });
        });
    }
    m_keypad->addKey(LAST_ROW, 1, QLocale().toString(0), CalcButton::Role::Number, QString(), [this]()
    {
        edit([](NumberEntry& entry) { entry.appendDigit(0, ENTRY_DIGITS); });
    })->setLabelSize(DIGIT_LABEL_SIZE);
    m_keypad->addKey(LAST_ROW, 2, NumberFormat::decimalPoint(QLocale()), CalcButton::Role::Number,
                tr("Decimal separator"), [this]()
    {
        edit([](NumberEntry& entry) { entry.appendPoint(); });
    })->setLabelSize(DIGIT_LABEL_SIZE);
}

void ConverterPage::edit(const std::function<void(NumberEntry&)>& change)
{
    if (m_typing == false)
    {
        m_entry = NumberEntry();
        m_typing = true;
    }
    change(m_entry);
    m_value = m_entry.toNumber();
    refresh();
}

void ConverterPage::setActive(const int side)
{
    setFocus();
    if (m_active == side) return;
    const MathResult shown = UnitConversion::convert(m_category, m_units[m_active]->currentIndex(),
                                                     m_units[side]->currentIndex(), m_value);
    m_active = side;
    m_value = shown.value_or(Number());
    m_typing = false;
    refresh();
}

void ConverterPage::swapUnits()
{
    const int first = m_units[0]->currentIndex();
    m_units[0]->setCurrentIndex(m_units[1]->currentIndex());
    m_units[1]->setCurrentIndex(first);
    AppConfig::instance().setConverterUnits(AppMode{AppMode::Kind::Converter, m_category}.id(),
                                            {m_units[0]->currentData().toString(),
                                             m_units[1]->currentData().toString()});
    refresh();
}

void ConverterPage::refresh()
{
    const int from = m_units[m_active]->currentIndex();
    const int to = m_units[other()]->currentIndex();
    NumberFormat::Options options;
    options.digits = RESULT_DIGITS;
    options.decimals = AppConfig::instance().decimals();

    m_values[m_active]->setText(m_typing == true ? NumberFormat::formatTyped(m_entry.text(), QLocale())
                                                 : NumberFormat::format(m_value, options, QLocale()));
    const MathResult result = UnitConversion::convert(m_category, from, to, m_value);
    m_values[other()]->setText(result.has_value() == true ? NumberFormat::format(*result, options, QLocale())
                                                          : errorText(result.error()));
    m_values[m_active]->setBold(true);
    m_values[other()]->setBold(false);

    NumberFormat::Options rough;
    rough.digits = EQUIVALENT_DIGITS;
    QStringList texts;
    for (const UnitConversion::Equivalent& equivalent :
         UnitConversion::equivalents(m_category, from, to, m_value, EQUIVALENT_COUNT))
    {
        const UnitConversion::Unit& unit = UnitConversion::units(m_category).at(equivalent.unit);
        texts.append(Localization::leftToRight(NumberFormat::format(equivalent.value, rough, QLocale())
                                               + QChar(QChar::Nbsp) + QString::fromUtf8(unit.symbol)));
    }
    //: %1 is the same value in other units: "0.3 m   12 in".
    m_equivalents->setText(texts.isEmpty() == true ? QString()
                                                   : tr("About equal to %1").arg(texts.join(QStringLiteral("   "))));
    emit changed();
}

QString ConverterPage::resultText() const
{
    return m_values[other()]->text();
}

std::any ConverterPage::state() const
{
    return State{m_active, m_entry, m_value, m_typing};
}

void ConverterPage::setState(const std::any& state)
{
    const State* saved = std::any_cast<State>(&state);
    if (saved == nullptr) return;
    m_active = saved->active;
    m_entry = saved->entry;
    m_value = saved->value;
    m_typing = saved->typing;
    refresh();
}

void ConverterPage::paste(const QString& text)
{
    const std::optional<Number> value = Number::fromString(NumberFormat::toNeutral(text, QLocale()));
    if (value.has_value() == false) return;
    if (value->isNegative() == true && UnitConversion::allowsNegative(m_category) == false) return;
    m_value = *value;
    m_typing = false;
    refresh();
}

bool ConverterPage::handleKey(const QKeyEvent* event)
{
    if ((event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) != 0) return false;
    const int key = KeyboardInput::key(*event);
    const std::optional<int> digit = KeyboardInput::digit(key);
    if (digit.has_value() == true)
    {
        edit([digit](NumberEntry& entry) { entry.appendDigit(*digit, ENTRY_DIGITS); });
        return true;
    }
    switch (key)
    {
        case Qt::Key_Period:
            edit([](NumberEntry& entry) { entry.appendPoint(); });
            return true;

        case Qt::Key_Backspace:
            edit([](NumberEntry& entry) { entry.backspace(); });
            return true;

        case Qt::Key_Delete:
        case Qt::Key_Escape:
            edit([](NumberEntry& entry) { entry = NumberEntry(); });
            return true;

        case Qt::Key_Minus:
        case Qt::Key_F9:
            if (UnitConversion::allowsNegative(m_category) == false) return true;
            edit([](NumberEntry& entry) { entry.toggleSign(); });
            return true;

        case Qt::Key_Up:
            setActive(0);
            return true;

        case Qt::Key_Down:
            setActive(1);
            return true;

        default:
            return false;
    }
}
