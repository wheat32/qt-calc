#include "programmerPage.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QStackedLayout>
#include <QVBoxLayout>

#include "../keyboardInput.h"
#include "../math/numberFormat.h"
#include "../themeManager.h"
#include "../widgets/bitPanel.h"
#include "../widgets/calcButton.h"
#include "../widgets/displayLabel.h"
#include "../widgets/flyout.h"
#include "../widgets/keypad.h"

namespace
{
constexpr int PAGE_MARGIN  = 4;
constexpr int PAGE_SPACING = 2;

constexpr int EXPRESSION_TEXT_SIZE = 15;
constexpr int RESULT_MIN_TEXT_SIZE = 14;
constexpr int RESULT_TEXT_SIZE     = 36;
constexpr int RESULT_STRETCH       = 2;
constexpr int KEYPAD_STRETCH       = 11;

constexpr int BASE_ROW_HEIGHT    = 26;
constexpr int BASE_LABEL_WIDTH   = 48;
constexpr int BASE_TEXT_SIZE     = 13;
constexpr int BASE_MIN_TEXT_SIZE = 8;
constexpr int BASE_ROW_PADDING   = 10;
constexpr qreal BASE_ROW_RADIUS  = 4.0;
constexpr int PILL_WIDTH         = 3;
constexpr int PILL_HEIGHT        = 14;

constexpr int LABEL_SIZE          = 18;
constexpr int OPERATOR_LABEL_SIZE = 24;
constexpr int FLYOUT_KEY_WIDTH    = 68;
constexpr int FLYOUT_KEY_HEIGHT   = 42;
constexpr int FLYOUT_COLUMNS      = 3;

constexpr int HEXADECIMAL_DIGITS = 16;
constexpr int DECIMAL_DIGITS     = 10;

struct BitwiseKey
{
    const char* label;
    BitOperator op;
};

constexpr BitwiseKey BITWISE_KEYS[] = {
    {"AND", BitOperator::And}, {"OR", BitOperator::Or},   {"NAND", BitOperator::Nand},
    {"NOR", BitOperator::Nor}, {"XOR", BitOperator::Xor},
};

struct ShiftModeInfo
{
    ProgrammerEngine::ShiftMode mode;
    const char* name;
};

constexpr ShiftModeInfo SHIFT_MODES[] = {
    {ProgrammerEngine::ShiftMode::Arithmetic, QT_TRANSLATE_NOOP("ProgrammerPage", "Arithmetic shift")},
    {ProgrammerEngine::ShiftMode::Logical, QT_TRANSLATE_NOOP("ProgrammerPage", "Logical shift")},
    {ProgrammerEngine::ShiftMode::Rotate, QT_TRANSLATE_NOOP("ProgrammerPage", "Rotate circular shift")},
    {ProgrammerEngine::ShiftMode::RotateThroughCarry,
     QT_TRANSLATE_NOOP("ProgrammerPage", "Rotate through carry circular shift")},
};

// Where the keys are.
constexpr int DIGITS_PER_ROW  = 3;
constexpr int LAST_ROW        = 5;
constexpr int OPERATOR_COLUMN = 4;
} // namespace

// The value in one base; clicking it switches to that base.
class BaseRow : public QAbstractButton
{
public:
    BaseRow(const QString& label, const ProgrammerEngine::Base base, const QString& name, QWidget* parent)
        : QAbstractButton(parent), m_label(label), m_base(base), m_name(name)
    {
        setCheckable(true);
        setFocusPolicy(Qt::TabFocus);
        setAttribute(Qt::WA_Hover);
        setFixedHeight(BASE_ROW_HEIGHT);
        connect(&ThemeManager::instance(), &ThemeManager::changed, this, qOverload<>(&QWidget::update));
    }

    [[nodiscard]] ProgrammerEngine::Base base() const { return m_base; }

    void setValue(const QString& value)
    {
        m_value = value;
        setAccessibleName(m_name + QLatin1Char(' ') + value);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        const ThemeColors& colors = ThemeManager::instance().colors();
        QPainter painter(this);
        painter.setLayoutDirection(layoutDirection());
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(hasFocus() == true ? QPen(colors.text) : QPen(Qt::NoPen));
        if (underMouse() == true)
        {
            painter.setBrush(isDown() == true ? colors.subtle.pressed : colors.subtle.hover);
        }
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), BASE_ROW_RADIUS, BASE_ROW_RADIUS);
        if (isChecked() == true)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(colors.accentOnWindow);
            painter.drawRoundedRect(QRectF(0, (height() - PILL_HEIGHT) / 2.0, PILL_WIDTH, PILL_HEIGHT),
                                    PILL_WIDTH / 2.0, PILL_WIDTH / 2.0);
        }

        QFont textFont = font();
        textFont.setPixelSize(BASE_TEXT_SIZE);
        painter.setFont(textFont);
        painter.setPen(isChecked() == true ? colors.accentOnWindow : colors.textSecondary);
        painter.drawText(rect().adjusted(BASE_ROW_PADDING, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, m_label);

        // 64 binary digits only fit in small letters.
        const QRect area = rect().adjusted(BASE_LABEL_WIDTH, 0, -BASE_ROW_PADDING, 0);
        int size = BASE_TEXT_SIZE;
        while (size > BASE_MIN_TEXT_SIZE && QFontMetrics(textFont).horizontalAdvance(m_value) > area.width())
        {
            --size;
            textFont.setPixelSize(size);
        }
        painter.setFont(textFont);
        painter.setPen(colors.text);
        painter.drawText(area, Qt::AlignLeft | Qt::AlignVCenter,
                         painter.fontMetrics().elidedText(m_value, Qt::ElideLeft, area.width()));
    }

private:
    QString m_label;
    ProgrammerEngine::Base m_base;
    QString m_name;
    QString m_value;
};

ProgrammerPage::ProgrammerPage(QWidget* parent)
    : CalcPage(parent), m_expression(new DisplayLabel(this)), m_result(new DisplayLabel(this)),
      m_toolbar(new QWidget(this)),
      m_keypadButton(new CalcButton(QStringLiteral("@grid-3x3-gap"), CalcButton::Role::Subtle, tr("Full keypad"),
                                    m_toolbar)),
      m_bitsButton(new CalcButton(QStringLiteral("@toggles"), CalcButton::Role::Subtle, tr("Bit toggling keypad"),
                                  m_toolbar)),
      m_wordButton(new CalcButton(QStringLiteral("QWORD"), CalcButton::Role::Subtle, QString(), m_toolbar)),
      m_bitwiseButton(new CalcButton(tr("Bitwise"), CalcButton::Role::Subtle, QString(), this)),
      m_shiftButton(new CalcButton(tr("Bit shift"), CalcButton::Role::Subtle, QString(), this)),
      m_stack(new QStackedLayout), m_keypad(new Keypad(this)), m_bits(new BitPanel(this))
{
    // Like the numbers, in every language.
    setLayoutDirection(Qt::LeftToRight);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    layout->setSpacing(PAGE_SPACING);

    m_expression->setSizes(EXPRESSION_TEXT_SIZE, EXPRESSION_TEXT_SIZE);
    m_expression->setSecondary(true);
    m_expression->setFixedHeight(m_expression->sizeHint().height());
    m_result->setSizes(RESULT_MIN_TEXT_SIZE, RESULT_TEXT_SIZE);
    m_result->setBold(true);
    m_result->setGrows(true);
    m_result->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    layout->addWidget(m_expression);
    layout->addWidget(m_result, RESULT_STRETCH);

    QVBoxLayout* bases = new QVBoxLayout;
    bases->setSpacing(0);
    m_baseRows = {
        new BaseRow(QStringLiteral("HEX"), ProgrammerEngine::Base::Hexadecimal, tr("Hexadecimal"), this),
        //: The number system with ten digits.
        new BaseRow(QStringLiteral("DEC"), ProgrammerEngine::Base::Decimal, tr("Decimal"), this),
        new BaseRow(QStringLiteral("OCT"), ProgrammerEngine::Base::Octal, tr("Octal"), this),
        new BaseRow(QStringLiteral("BIN"), ProgrammerEngine::Base::Binary, tr("Binary"), this),
    };
    for (BaseRow* row : std::as_const(m_baseRows))
    {
        bases->addWidget(row);
        connect(row, &QAbstractButton::clicked, this, [this, row]() { setBase(row->base()); });
    }
    layout->addLayout(bases);

    QHBoxLayout* toolbar = new QHBoxLayout(m_toolbar);
    toolbar->setContentsMargins(0, 0, 0, 0);
    toolbar->setSpacing(0);
    CalcButton* store = new CalcButton(QStringLiteral("MS"), CalcButton::Role::Subtle, QString(), m_toolbar);
    store->setName(tr("Memory store"), QKeySequence(Qt::CTRL | Qt::Key_M).toString(QKeySequence::NativeText));
    m_memoryList = new CalcButton(QStringLiteral("M"), CalcButton::Role::Subtle, tr("Show memory"), m_toolbar);
    m_memoryList->setHasMenu(true);
    m_keypadButton->setCheckable(true);
    m_bitsButton->setCheckable(true);
    for (CalcButton* button : {m_keypadButton, m_bitsButton, m_wordButton, store, m_memoryList})
    {
        toolbar->addWidget(button, 1);
    }
    connect(m_keypadButton, &QAbstractButton::clicked, this, [this]() { showBits(false); });
    connect(m_bitsButton, &QAbstractButton::clicked, this, [this]() { showBits(true); });
    connect(m_wordButton, &QAbstractButton::clicked, this, &ProgrammerPage::cycleWordSize);
    connect(store, &QAbstractButton::clicked, this, &ProgrammerPage::storeMemory);
    connect(m_memoryList, &QAbstractButton::clicked, this, &CalcPage::memoryListRequested);
    layout->addWidget(m_toolbar);

    QHBoxLayout* functions = new QHBoxLayout;
    functions->setSpacing(0);
    m_bitwiseButton->setHasMenu(true);
    m_shiftButton->setHasMenu(true);
    functions->addWidget(m_bitwiseButton);
    functions->addWidget(m_shiftButton);
    functions->addStretch();
    connect(m_bitwiseButton, &QAbstractButton::clicked, this, &ProgrammerPage::openBitwise);
    connect(m_shiftButton, &QAbstractButton::clicked, this, &ProgrammerPage::openShiftModes);
    layout->addLayout(functions);
    m_operandKeys.append(m_bitwiseButton);

    buildKeys();
    m_stack->addWidget(m_keypad);
    m_stack->addWidget(m_bits);
    layout->addLayout(m_stack, KEYPAD_STRETCH);
    connect(m_bits, &BitPanel::toggled, this, [this](const int bit)
    {
        press([this, bit]() { m_engine.toggleBit(bit); });
    });

    m_memory.onChanged = [this]()
    {
        m_memoryList->setEnabled(m_memory.isEmpty() == false);
        emit memoryChanged();
    };
    m_memoryList->setEnabled(false);
    showBits(false);
    refresh();
}

void ProgrammerPage::addOperator(const int row, const int column, const QString& label, const QString& name,
                                 const BitOperator op)
{
    CalcButton* key = m_keypad->addKey(row, column, label, CalcButton::Role::Function, name, [this, op]()
    {
        press([this, op]() { m_engine.pressOperator(op); });
    });
    key->setLabelSize(OPERATOR_LABEL_SIZE);
    m_operandKeys.append(key);
}

void ProgrammerPage::buildKeys()
{
    m_digits.resize(HEXADECIMAL_DIGITS);
    for (int digit = 0; digit < HEXADECIMAL_DIGITS; ++digit)
    {
        int row = LAST_ROW;
        int column = 2;
        if (digit >= DECIMAL_DIGITS)
        {
            row = digit - DECIMAL_DIGITS; // A to F down the first column
            column = 0;
        }
        else if (digit > 0)
        {
            row = LAST_ROW - 1 - (digit - 1) / DIGITS_PER_ROW;
            column = 1 + (digit - 1) % DIGITS_PER_ROW;
        }
        const QString label = QString::number(digit, HEXADECIMAL_DIGITS).toUpper();
        m_digits[digit] = m_keypad->addKey(row, column, label, CalcButton::Role::Number, QString(), [this, digit]()
        {
            press([this, digit]() { m_engine.digit(digit); });
        });
    }

    m_shiftLeft = m_keypad->addKey(0, 1, QStringLiteral("<<"), CalcButton::Role::Function, tr("Left shift"), [this]()
    {
        press([this]() { m_engine.shiftLeft(); });
    });
    m_shiftRight = m_keypad->addKey(0, 2, QStringLiteral(">>"), CalcButton::Role::Function, tr("Right shift"),
                                    [this]()
    {
        press([this]() { m_engine.shiftRight(); });
    });
    m_keypad->addKey(0, 3, QStringLiteral("C"), CalcButton::Role::Function, QString(), [this]()
    {
        press([this]() { m_engine.clear(); });
    })->setName(tr("Clear"), QKeySequence(Qt::Key_Escape).toString(QKeySequence::NativeText));
    m_keypad->addKey(0, OPERATOR_COLUMN, QStringLiteral("@backspace"), CalcButton::Role::Function, tr("Backspace"),
                     [this]()
    {
        press([this]() { m_engine.backspace(); });
    })->setAutoRepeat(true);

    m_openParenthesis = m_keypad->addKey(1, 1, QStringLiteral("("), CalcButton::Role::Function,
                                         tr("Left parenthesis"), [this]()
    {
        press([this]() { m_engine.openParenthesis(); });
    });
    CalcButton* close = m_keypad->addKey(1, 2, QStringLiteral(")"), CalcButton::Role::Function,
                                         tr("Right parenthesis"), [this]()
    {
        press([this]() { m_engine.closeParenthesis(); });
    });
    addOperator(1, 3, QStringLiteral("%"), tr("Modulo"), BitOperator::Modulo);
    addOperator(1, OPERATOR_COLUMN, QStringLiteral("÷"), tr("Divide by"), BitOperator::Divide);
    addOperator(2, OPERATOR_COLUMN, QStringLiteral("×"), tr("Multiply by"), BitOperator::Multiply);
    addOperator(3, OPERATOR_COLUMN, QStringLiteral("−"), tr("Minus"), BitOperator::Subtract);
    addOperator(4, OPERATOR_COLUMN, QStringLiteral("+"), tr("Plus"), BitOperator::Add);
    CalcButton* sign = m_keypad->addKey(LAST_ROW, 1, QStringLiteral("+/−"), CalcButton::Role::Number, QString(),
                                        [this]()
    {
        press([this]() { m_engine.toggleSign(); });
    });
    sign->setName(tr("Positive or negative"), QStringLiteral("F9"));
    CalcButton* point = m_keypad->addKey(LAST_ROW, 3, NumberFormat::decimalPoint(QLocale()),
                                         CalcButton::Role::Number, tr("Decimal separator"), []() {});
    point->setEnabled(false);
    m_keypad->addKey(LAST_ROW, OPERATOR_COLUMN, QStringLiteral("="), CalcButton::Role::Accent, tr("Equals"),
                     [this]()
    {
        press([this]() { m_engine.equals(); });
    })->setLabelSize(OPERATOR_LABEL_SIZE);
    for (CalcButton* key : {m_shiftLeft, m_shiftRight, m_openParenthesis, close})
    {
        key->setLabelSize(LABEL_SIZE);
    }
    m_operandKeys.append({m_shiftLeft, m_shiftRight, m_openParenthesis, close, sign});
}

void ProgrammerPage::openBitwise()
{
    Keypad* pad = new Keypad;
    int index = 0;
    for (const BitwiseKey& key : BITWISE_KEYS)
    {
        pad->addKey(index / FLYOUT_COLUMNS, index % FLYOUT_COLUMNS, QString::fromLatin1(key.label),
                    CalcButton::Role::Function, QString(), [this, op = key.op]()
        {
            m_flyout->dismiss();
            press([this, op]() { m_engine.pressOperator(op); });
        });
        ++index;
    }
    pad->addKey(index / FLYOUT_COLUMNS, index % FLYOUT_COLUMNS, QStringLiteral("NOT"), CalcButton::Role::Function,
                QString(), [this]()
    {
        m_flyout->dismiss();
        press([this]() { m_engine.bitwiseNot(); });
    });
    for (CalcButton* key : pad->findChildren<CalcButton*>())
    {
        key->setLabelSize(LABEL_SIZE);
        key->setMinimumSize(FLYOUT_KEY_WIDTH, FLYOUT_KEY_HEIGHT);
    }
    m_flyout = new Flyout(m_bitwiseButton, pad);
}

void ProgrammerPage::openShiftModes()
{
    QWidget* list = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(list);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(PAGE_SPACING);
    for (const ShiftModeInfo& info : SHIFT_MODES)
    {
        CalcButton* button = new CalcButton(tr(info.name), CalcButton::Role::Subtle, QString(), list);
        button->setLeftAligned(true);
        button->setCheckable(true);
        button->setFilledWhenChecked(true);
        button->setChecked(info.mode == m_engine.shiftMode());
        connect(button, &QAbstractButton::clicked, this, [this, mode = info.mode]()
        {
            m_flyout->dismiss();
            m_engine.setShiftMode(mode);
            refresh();
        });
        layout->addWidget(button);
    }
    m_flyout = new Flyout(m_shiftButton, list);
}

void ProgrammerPage::press(const std::function<void()>& action)
{
    action();
    refresh();
}

void ProgrammerPage::setBase(const ProgrammerEngine::Base base)
{
    m_engine.setBase(base);
    refresh();
    emit memoryChanged(); // shown in the new base
}

void ProgrammerPage::setWordSize(const ProgrammerEngine::WordSize size)
{
    m_engine.setWordSize(size);
    refresh();
    emit memoryChanged();
}

void ProgrammerPage::cycleWordSize()
{
    switch (m_engine.wordSize())
    {
        case ProgrammerEngine::WordSize::QuadWord:
            setWordSize(ProgrammerEngine::WordSize::DoubleWord);
            break;

        case ProgrammerEngine::WordSize::DoubleWord:
            setWordSize(ProgrammerEngine::WordSize::Word);
            break;

        case ProgrammerEngine::WordSize::Word:
            setWordSize(ProgrammerEngine::WordSize::Byte);
            break;

        case ProgrammerEngine::WordSize::Byte:
            setWordSize(ProgrammerEngine::WordSize::QuadWord);
            break;
    }
}

void ProgrammerPage::showBits(const bool bits)
{
    m_stack->setCurrentWidget(bits == true ? static_cast<QWidget*>(m_bits) : m_keypad);
    m_keypadButton->setChecked(bits == false);
    m_bitsButton->setChecked(bits);
}

std::any ProgrammerPage::state() const
{
    return State{m_engine, m_memory.items(), m_bitsButton->isChecked()};
}

void ProgrammerPage::setState(const std::any& state)
{
    const State* saved = std::any_cast<State>(&state);
    if (saved == nullptr) return;
    m_engine = saved->engine;
    // The store puts each number before the ones it has.
    for (auto it = saved->memory.crbegin(); it != saved->memory.crend(); ++it)
    {
        m_memory.store(*it);
    }
    showBits(saved->bits);
    refresh();
}

void ProgrammerPage::refresh()
{
    const bool hasError = m_engine.error().has_value();
    m_expression->setText(m_engine.expressionText());
    m_result->setText(resultText());
    for (BaseRow* row : std::as_const(m_baseRows))
    {
        row->setValue(hasError == true ? QString() : m_engine.formatted(m_engine.value(), row->base()));
        row->setChecked(row->base() == m_engine.base());
    }
    for (QWidget* key : std::as_const(m_operandKeys))
    {
        key->setEnabled(hasError == false);
    }
    for (int digit = 0; digit < m_digits.size(); ++digit)
    {
        m_digits.at(digit)->setEnabled(digit < static_cast<int>(m_engine.base()));
    }
    m_bits->setValue(static_cast<quint64>(m_engine.value()), m_engine.bits());
    m_bits->setEnabled(hasError == false);

    const int open = m_engine.openParentheses();
    m_openParenthesis->setLabel(open == 0 ? QStringLiteral("(") : QStringLiteral("(_{%1}").arg(open));
    const bool rotates = m_engine.shiftMode() == ProgrammerEngine::ShiftMode::Rotate
        || m_engine.shiftMode() == ProgrammerEngine::ShiftMode::RotateThroughCarry;
    m_shiftLeft->setName(rotates == true ? tr("Rotate left") : tr("Left shift"), QStringLiteral("<"));
    m_shiftRight->setName(rotates == true ? tr("Rotate right") : tr("Right shift"), QStringLiteral(">"));

    switch (m_engine.wordSize())
    {
        case ProgrammerEngine::WordSize::QuadWord:
            m_wordButton->setLabel(QStringLiteral("QWORD"));
            break;

        case ProgrammerEngine::WordSize::DoubleWord:
            m_wordButton->setLabel(QStringLiteral("DWORD"));
            break;

        case ProgrammerEngine::WordSize::Word:
            m_wordButton->setLabel(QStringLiteral("WORD"));
            break;

        case ProgrammerEngine::WordSize::Byte:
            m_wordButton->setLabel(QStringLiteral("BYTE"));
            break;
    }
    //: The size of the numbers in the Programmer mode; %L1 is 8, 16, 32 or 64.
    m_wordButton->setName(tr("%L1-bit numbers").arg(m_engine.bits()));
    emit changed();
}

QString ProgrammerPage::resultText() const
{
    const std::optional<MathError> error = m_engine.error();
    return error.has_value() == true ? errorText(*error) : m_engine.displayText();
}

void ProgrammerPage::paste(const QString& text)
{
    if (m_engine.paste(text) == false) return;
    refresh();
}

QStringList ProgrammerPage::memoryTexts() const
{
    QStringList texts;
    for (const qint64 value : m_memory.items())
    {
        texts.append(m_engine.formatted(value, m_engine.base()));
    }
    return texts;
}

void ProgrammerPage::storeMemory()
{
    if (m_engine.error().has_value() == true) return;
    m_memory.store(m_engine.value());
}

void ProgrammerPage::recallMemory(const int index)
{
    if (m_memory.isEmpty() == true) return;
    m_engine.insertValue(m_memory.at(index));
    // A number stored in a larger word size is cut down to the current one.
    m_engine.setWordSize(m_engine.wordSize());
    refresh();
}

void ProgrammerPage::changeMemory(const int index, const bool add)
{
    if (m_engine.error().has_value() == true) return;
    // Unsigned, because it may wrap around.
    const quint64 stored = static_cast<quint64>(m_memory.at(index));
    const quint64 value = static_cast<quint64>(m_engine.value());
    m_memory.replace(index, static_cast<qint64>(add == true ? stored + value : stored - value));
}

void ProgrammerPage::addToMemory(const int index)
{
    changeMemory(index, true);
}

void ProgrammerPage::subtractFromMemory(const int index)
{
    changeMemory(index, false);
}

void ProgrammerPage::removeMemory(const int index)
{
    m_memory.remove(index);
}

void ProgrammerPage::clearMemory()
{
    m_memory.clear();
}

void ProgrammerPage::undo()
{
    press([this]() { m_engine.undo(); });
}

void ProgrammerPage::redo()
{
    press([this]() { m_engine.redo(); });
}

int ProgrammerPage::sheetTop() const
{
    return m_baseRows.constFirst()->y();
}

bool ProgrammerPage::handleKey(const QKeyEvent* event)
{
    if ((event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) != 0) return false;

    const int key = KeyboardInput::key(*event);
    std::optional<int> digit = KeyboardInput::digit(key);
    if (key >= Qt::Key_A && key <= Qt::Key_F)
    {
        digit = DECIMAL_DIGITS + key - Qt::Key_A;
    }
    if (digit.has_value() == true)
    {
        press([this, digit]() { m_engine.digit(*digit); });
        return true;
    }

    // The point is NAND, as in Windows, since there are no fractions here. Not
    // on the numpad, where it would only be a surprise.
    if (event->text() == QLatin1String(".") && event->modifiers().testFlag(Qt::KeypadModifier) == false)
    {
        m_engine.pressOperator(BitOperator::Nand);
        refresh();
        return true;
    }

    switch (key)
    {
        case Qt::Key_Plus:
            m_engine.pressOperator(BitOperator::Add);
            break;

        case Qt::Key_Minus:
            m_engine.pressOperator(BitOperator::Subtract);
            break;

        case Qt::Key_Asterisk:
            m_engine.pressOperator(BitOperator::Multiply);
            break;

        case Qt::Key_Slash:
            m_engine.pressOperator(BitOperator::Divide);
            break;

        case Qt::Key_Percent:
            m_engine.pressOperator(BitOperator::Modulo);
            break;

        case Qt::Key_Ampersand:
            m_engine.pressOperator(BitOperator::And);
            break;

        case Qt::Key_Bar:
            m_engine.pressOperator(BitOperator::Or);
            break;

        case Qt::Key_AsciiCircum:
            m_engine.pressOperator(BitOperator::Xor);
            break;

        case Qt::Key_Backslash:
            m_engine.pressOperator(BitOperator::Nor);
            break;

        case Qt::Key_AsciiTilde:
            m_engine.bitwiseNot();
            break;

        case Qt::Key_Less:
            m_engine.shiftLeft();
            break;

        case Qt::Key_Greater:
            m_engine.shiftRight();
            break;

        case Qt::Key_ParenLeft:
            m_engine.openParenthesis();
            break;

        case Qt::Key_ParenRight:
            m_engine.closeParenthesis();
            break;

        case Qt::Key_Equal:
        case Qt::Key_Return:
        case Qt::Key_Enter:
            m_engine.equals();
            break;

        case Qt::Key_Backspace:
            m_engine.backspace();
            break;

        case Qt::Key_Delete:
            m_engine.clearEntry();
            break;

        case Qt::Key_Escape:
            m_engine.clear();
            break;

        case Qt::Key_F9:
            m_engine.toggleSign();
            break;

        case Qt::Key_F2:
            setWordSize(ProgrammerEngine::WordSize::QuadWord);
            return true;

        case Qt::Key_F3:
            setWordSize(ProgrammerEngine::WordSize::DoubleWord);
            return true;

        case Qt::Key_F4:
            setWordSize(ProgrammerEngine::WordSize::Word);
            return true;

        case Qt::Key_F12:
            setWordSize(ProgrammerEngine::WordSize::Byte);
            return true;

        case Qt::Key_F5:
            setBase(ProgrammerEngine::Base::Hexadecimal);
            return true;

        case Qt::Key_F6:
            setBase(ProgrammerEngine::Base::Decimal);
            return true;

        case Qt::Key_F7:
            setBase(ProgrammerEngine::Base::Octal);
            return true;

        case Qt::Key_F8:
            setBase(ProgrammerEngine::Base::Binary);
            return true;

        default:
            return false;
    }
    refresh();
    return true;
}
