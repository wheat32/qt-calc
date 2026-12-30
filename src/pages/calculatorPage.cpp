#include "calculatorPage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMenu>
#include <QVBoxLayout>

#include "../appConfig.h"
#include "../engine/sharedMemory.h"
#include "../historyStore.h"
#include "../keyboardInput.h"
#include "../localization.h"
#include "../math/constants.h"
#include "../math/expression.h"
#include "../widgets/calcButton.h"
#include "../widgets/constantPicker.h"
#include "../widgets/displayLabel.h"
#include "../widgets/flyout.h"
#include "../widgets/keypad.h"

namespace
{
constexpr int PAGE_MARGIN  = 4;
constexpr int PAGE_SPACING = 2;

constexpr int EXPRESSION_TEXT_SIZE     = 15;
constexpr int RESULT_MIN_TEXT_SIZE     = 15;
constexpr int STANDARD_RESULT_SIZE     = 48;
constexpr int SCIENTIFIC_RESULT_SIZE   = 40;
constexpr int DISPLAY_STRETCH          = 2;
constexpr int STANDARD_KEYPAD_STRETCH  = 9;
constexpr int SCIENTIFIC_KEYPAD_STRETCH = 11;
constexpr int KEYPAD_COLUMNS_STANDARD  = 4;

constexpr int CONSTANT_KEY_LABEL_SIZE = 13;
constexpr int CONSTANT_NAME_LENGTH    = 12;

constexpr int FLYOUT_KEY_WIDTH  = 68;
constexpr int FLYOUT_KEY_HEIGHT = 42;
constexpr int TRIG_COLUMNS      = 4;
// The two toggles take the first place of each row.
constexpr int TRIG_KEYS_PER_ROW = TRIG_COLUMNS - 1;
constexpr int OPERATOR_LABEL_SIZE = 24;
constexpr int DIGIT_LABEL_SIZE  = 20;
constexpr int SCIENTIFIC_LABEL_SIZE = 17;

// A trigonometric function in its four forms, in the order plain, inverse,
// hyperbolic and inverse hyperbolic.
struct TrigFunction
{
    const char* labels[4];
    const char* names[4];
    CalcFunction functions[4];
    Qt::Key key;
};

constexpr TrigFunction TRIG_FUNCTIONS[] = {
    {{"sin", "sin^{−1}", "sinh", "sinh^{−1}"},
     {QT_TRANSLATE_NOOP("CalculatorPage", "Sine"), QT_TRANSLATE_NOOP("CalculatorPage", "Arcsine"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Hyperbolic sine"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Inverse hyperbolic sine")},
     {CalcFunction::Sine, CalcFunction::ArcSine, CalcFunction::SineH, CalcFunction::ArcSineH}, Qt::Key_S},
    {{"cos", "cos^{−1}", "cosh", "cosh^{−1}"},
     {QT_TRANSLATE_NOOP("CalculatorPage", "Cosine"), QT_TRANSLATE_NOOP("CalculatorPage", "Arccosine"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Hyperbolic cosine"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Inverse hyperbolic cosine")},
     {CalcFunction::Cosine, CalcFunction::ArcCosine, CalcFunction::CosineH, CalcFunction::ArcCosineH}, Qt::Key_O},
    {{"tan", "tan^{−1}", "tanh", "tanh^{−1}"},
     {QT_TRANSLATE_NOOP("CalculatorPage", "Tangent"), QT_TRANSLATE_NOOP("CalculatorPage", "Arctangent"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Hyperbolic tangent"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Inverse hyperbolic tangent")},
     {CalcFunction::Tangent, CalcFunction::ArcTangent, CalcFunction::TangentH, CalcFunction::ArcTangentH}, Qt::Key_T},
    {{"sec", "sec^{−1}", "sech", "sech^{−1}"},
     {QT_TRANSLATE_NOOP("CalculatorPage", "Secant"), QT_TRANSLATE_NOOP("CalculatorPage", "Arcsecant"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Hyperbolic secant"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Inverse hyperbolic secant")},
     {CalcFunction::Secant, CalcFunction::ArcSecant, CalcFunction::SecantH, CalcFunction::ArcSecantH}, Qt::Key_U},
    {{"csc", "csc^{−1}", "csch", "csch^{−1}"},
     {QT_TRANSLATE_NOOP("CalculatorPage", "Cosecant"), QT_TRANSLATE_NOOP("CalculatorPage", "Arccosecant"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Hyperbolic cosecant"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Inverse hyperbolic cosecant")},
     {CalcFunction::Cosecant, CalcFunction::ArcCosecant, CalcFunction::CosecantH, CalcFunction::ArcCosecantH},
     Qt::Key_I},
    {{"cot", "cot^{−1}", "coth", "coth^{−1}"},
     {QT_TRANSLATE_NOOP("CalculatorPage", "Cotangent"), QT_TRANSLATE_NOOP("CalculatorPage", "Arccotangent"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Hyperbolic cotangent"),
      QT_TRANSLATE_NOOP("CalculatorPage", "Inverse hyperbolic cotangent")},
     {CalcFunction::Cotangent, CalcFunction::ArcCotangent, CalcFunction::CotangentH, CalcFunction::ArcCotangentH},
     Qt::Key_J},
};

// The hyperbolic forms come after the two others.
constexpr int HYPERBOLIC_FORMS = 2;

// Which of a TrigFunction's four forms the toggles ask for.
int trigForm(const bool inverse, const bool hyperbolic)
{
    return (hyperbolic == true ? HYPERBOLIC_FORMS : 0) + (inverse == true ? 1 : 0);
}

constexpr int DIGITS_PER_ROW = 3;
constexpr int DIGIT_ROWS     = 3;
} // namespace

CalculatorPage::CalculatorPage(const Kind kind, QWidget* parent)
    : CalcPage(parent), m_kind(kind),
      m_engine(kind == Kind::Standard ? CalculatorEngine::Order::LeftToRight : CalculatorEngine::Order::Precedence),
      m_expression(new DisplayLabel(this)), m_result(new DisplayLabel(this)), m_memoryRow(createMemoryRow()),
      m_keypad(new Keypad(this))
{
    // Like the numbers, in every language.
    setLayoutDirection(Qt::LeftToRight);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    layout->setSpacing(PAGE_SPACING);

    m_expression->setSizes(EXPRESSION_TEXT_SIZE, EXPRESSION_TEXT_SIZE);
    m_expression->setSecondary(true);
    m_expression->setFixedHeight(m_expression->sizeHint().height());
    m_result->setSizes(RESULT_MIN_TEXT_SIZE, kind == Kind::Standard ? STANDARD_RESULT_SIZE : SCIENTIFIC_RESULT_SIZE);
    m_result->setBold(true);
    m_result->setGrows(true);
    m_result->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    layout->addWidget(m_expression);
    layout->addWidget(m_result, DISPLAY_STRETCH);

    if (kind == Kind::Scientific)
    {
        buildToolbar(layout);
        buildConstantKeys(layout);
        buildScientificKeys();
        layout->addWidget(m_keypad, SCIENTIFIC_KEYPAD_STRETCH);
    }
    else
    {
        layout->addWidget(m_memoryRow);
        buildStandardKeys();
        layout->addWidget(m_keypad, STANDARD_KEYPAD_STRETCH);
    }

    connect(&SharedMemory::instance(), &SharedMemory::changed, this, &CalcPage::memoryChanged);
    const auto followSettings = [this]()
    {
        const AppConfig& config = AppConfig::instance();
        m_engine.setDecimals(config.decimals());
        m_engine.setAngleUnit(config.angleUnit());
        refreshConstantKeys();
        refresh();
    };
    connect(&AppConfig::instance(), &AppConfig::changed, this, followSettings);
    followSettings();
}

// ---------------------------------------------------------------------------
// The keys
// ---------------------------------------------------------------------------

CalcButton* CalculatorPage::addFunction(const int row, const int column, const QString& label, const QString& name,
                                        const CalcFunction function)
{
    CalcButton* key = m_keypad->addKey(row, column, label, CalcButton::Role::Function, name, [this, function]()
    {
        apply(function);
    });
    key->setLabelSize(SCIENTIFIC_LABEL_SIZE);
    m_operandKeys.append(key);
    return key;
}

CalcButton* CalculatorPage::addOperator(const int row, const int column, const QString& label, const QString& name,
                                        const CalcOperator op)
{
    CalcButton* key = m_keypad->addKey(row, column, label, CalcButton::Role::Function, name, [this, op]()
    {
        m_engine.pressOperator(op);
        refresh();
    });
    m_operandKeys.append(key);
    return key;
}

// The digits with the operators at their right, from the row of 7 8 9 on.
void CalculatorPage::addCommonKeys(const int firstRow, const int firstColumn)
{
    for (int digit = 1; digit <= DIGITS_PER_ROW * DIGIT_ROWS; ++digit)
    {
        const int row = firstRow + DIGIT_ROWS - 1 - (digit - 1) / DIGITS_PER_ROW;
        const int column = firstColumn + (digit - 1) % DIGITS_PER_ROW;
        m_keypad->addKey(row, column, QLocale().toString(digit), CalcButton::Role::Number, QString(),
                         [this, digit]()
        {
            m_engine.digit(digit);
            refresh();
        })->setLabelSize(DIGIT_LABEL_SIZE);
    }

    const int lastRow = firstRow + DIGIT_ROWS;
    const int operatorColumn = firstColumn + DIGITS_PER_ROW;
    CalcButton* sign = m_keypad->addKey(lastRow, firstColumn, QStringLiteral("+/−"), CalcButton::Role::Number,
                                        QString(), [this]()
    {
        m_engine.toggleSign();
        refresh();
    });
    sign->setName(tr("Positive or negative"), QStringLiteral("F9"));
    m_operandKeys.append(sign);
    m_keypad->addKey(lastRow, firstColumn + 1, QLocale().toString(0), CalcButton::Role::Number, QString(), [this]()
    {
        m_engine.digit(0);
        refresh();
    })->setLabelSize(DIGIT_LABEL_SIZE);
    m_keypad->addKey(lastRow, firstColumn + 2, NumberFormat::decimalPoint(QLocale()), CalcButton::Role::Number,
                     tr("Decimal separator"), [this]()
    {
        m_engine.decimalPoint();
        refresh();
    })->setLabelSize(DIGIT_LABEL_SIZE);

    CalcButton* divide = addOperator(firstRow - 1, operatorColumn, QStringLiteral("÷"), tr("Divide by"),
                                     CalcOperator::Divide);
    CalcButton* multiply = addOperator(firstRow, operatorColumn, QStringLiteral("×"), tr("Multiply by"),
                                       CalcOperator::Multiply);
    CalcButton* subtract = addOperator(firstRow + 1, operatorColumn, QStringLiteral("−"), tr("Minus"),
                                       CalcOperator::Subtract);
    CalcButton* add = addOperator(firstRow + 2, operatorColumn, QStringLiteral("+"), tr("Plus"), CalcOperator::Add);
    CalcButton* equalsKey = m_keypad->addKey(lastRow, operatorColumn, QStringLiteral("="), CalcButton::Role::Accent,
                                             tr("Equals"), [this]() { equals(); });
    for (CalcButton* key : {divide, multiply, subtract, add, equalsKey})
    {
        key->setLabelSize(OPERATOR_LABEL_SIZE);
    }
}

void CalculatorPage::buildStandardKeys()
{
    CalcButton* percent = m_keypad->addKey(0, 0, QStringLiteral("%"), CalcButton::Role::Function, tr("Percent"),
                                           [this]()
    {
        m_engine.percent();
        refresh();
    });
    m_operandKeys.append(percent);
    m_keypad->addKey(0, 1, QStringLiteral("CE"), CalcButton::Role::Function, QString(), [this]()
    {
        m_engine.clearEntry();
        refresh();
    })->setName(tr("Clear entry"), QKeySequence(Qt::Key_Delete).toString(QKeySequence::NativeText));
    m_keypad->addKey(0, 2, QStringLiteral("C"), CalcButton::Role::Function, QString(), [this]()
    {
        m_engine.clear();
        refresh();
    })->setName(tr("Clear"), QKeySequence(Qt::Key_Escape).toString(QKeySequence::NativeText));
    CalcButton* backspace = m_keypad->addKey(0, KEYPAD_COLUMNS_STANDARD - 1, QStringLiteral("@backspace"),
                                             CalcButton::Role::Function, tr("Backspace"), [this]()
    {
        m_engine.backspace();
        refresh();
    });
    backspace->setAutoRepeat(true);

    addFunction(1, 0, QStringLiteral("1/x"), tr("Reciprocal"), CalcFunction::Reciprocal);
    //: The key that multiplies a number by itself.
    addFunction(1, 1, QStringLiteral("x^{2}"), tr("Square"), CalcFunction::Square);
    addFunction(1, 2, QStringLiteral("√x"), tr("Square root"), CalcFunction::SquareRoot);
    addCommonKeys(2, 0);
}

void CalculatorPage::addShifted(const int row, const QString& label, const QString& name, const QString& shiftedLabel,
                                const QString& shiftedName, const std::function<void(bool)>& action)
{
    CalcButton* key = m_keypad->addKey(row, 0, label, CalcButton::Role::Function, name, [this, action]()
    {
        action(m_second);
        refresh();
    });
    key->setLabelSize(SCIENTIFIC_LABEL_SIZE);
    m_operandKeys.append(key);
    m_shiftedKeys.append({key, {label, shiftedLabel}, {name, shiftedName}});
}

void CalculatorPage::buildScientificKeys()
{
    int row = 0;
    m_secondButton = m_keypad->addKey(row, 0, QStringLiteral("2^{nd}"), CalcButton::Role::Function,
                                      tr("More functions on the keys below"), [this]()
    {
        setSecond(m_second == false);
    });
    m_secondButton->setCheckable(true);
    m_secondButton->setFilledWhenChecked(true);
    m_secondButton->setLabelSize(SCIENTIFIC_LABEL_SIZE);
    m_keypad->addKey(row, 1, QStringLiteral("π"), CalcButton::Role::Function, tr("Pi"), [this]()
    {
        m_engine.insertConstant(Number::pi(), QStringLiteral("π"));
        refresh();
    });
    m_keypad->addKey(row, 2, QStringLiteral("e"), CalcButton::Role::Function, tr("Euler's number"), [this]()
    {
        m_engine.insertConstant(Number::euler(), QStringLiteral("e"));
        refresh();
    });
    m_keypad->addKey(row, 3, QStringLiteral("C"), CalcButton::Role::Function, QString(), [this]()
    {
        m_engine.clear();
        refresh();
    })->setName(tr("Clear"), QKeySequence(Qt::Key_Escape).toString(QKeySequence::NativeText));
    m_keypad->addKey(row, 4, QStringLiteral("@backspace"), CalcButton::Role::Function, tr("Backspace"), [this]()
    {
        m_engine.backspace();
        refresh();
    })->setAutoRepeat(true);

    ++row;
    //: The key for the third power of a number.
    const QString cube = tr("Cube");
    addShifted(row, QStringLiteral("x^{2}"), tr("Square"), QStringLiteral("x^{3}"), cube, [this](const bool second)
    {
        m_engine.apply(second == true ? CalcFunction::Cube : CalcFunction::Square);
    });
    addFunction(row, 1, QStringLiteral("1/x"), tr("Reciprocal"), CalcFunction::Reciprocal);
    addFunction(row, 2, QStringLiteral("|x|"), tr("Absolute value"), CalcFunction::Absolute);
    CalcButton* exponent = m_keypad->addKey(row, 3, QStringLiteral("exp"), CalcButton::Role::Function,
                                            tr("Exponent of ten"), [this]()
    {
        m_engine.exponent();
        refresh();
    });
    exponent->setLabelSize(SCIENTIFIC_LABEL_SIZE);
    m_operandKeys.append(exponent);
    addOperator(row, 4, QStringLiteral("mod"), tr("Modulo"), CalcOperator::Modulo)
        ->setLabelSize(SCIENTIFIC_LABEL_SIZE);

    ++row;
    addShifted(row, QStringLiteral("√x"), tr("Square root"), QStringLiteral("^{3}√x"), tr("Cube root"),
               [this](const bool second)
    {
        m_engine.apply(second == true ? CalcFunction::CubeRoot : CalcFunction::SquareRoot);
    });
    m_openParenthesis = m_keypad->addKey(row, 1, QStringLiteral("("), CalcButton::Role::Function,
                                         tr("Left parenthesis"), [this]()
    {
        m_engine.openParenthesis();
        refresh();
    });
    CalcButton* close = m_keypad->addKey(row, 2, QStringLiteral(")"), CalcButton::Role::Function,
                                         tr("Right parenthesis"), [this]()
    {
        m_engine.closeParenthesis();
        refresh();
    });
    m_operandKeys.append(m_openParenthesis);
    m_operandKeys.append(close);
    addFunction(row, 3, QStringLiteral("n!"), tr("Factorial"), CalcFunction::Factorial);

    ++row;
    addCommonKeys(row, 1);
    addShifted(row, QStringLiteral("x^{y}"), tr("x to the power of y"), QStringLiteral("^{y}√x"), tr("y root of x"),
               [this](const bool second)
    {
        m_engine.pressOperator(second == true ? CalcOperator::Root : CalcOperator::Power);
    });
    ++row;
    addShifted(row, QStringLiteral("10^{x}"), tr("Ten to the power of x"), QStringLiteral("2^{x}"),
               tr("Two to the power of x"), [this](const bool second)
    {
        m_engine.apply(second == true ? CalcFunction::PowerOfTwo : CalcFunction::PowerOfTen);
    });
    ++row;
    addShifted(row, QStringLiteral("log"), tr("Logarithm"), QStringLiteral("log_{y}x"), tr("Logarithm of x to base y"),
               [this](const bool second)
    {
        if (second == true)
        {
            m_engine.pressOperator(CalcOperator::LogBase);
            return;
        }
        m_engine.apply(CalcFunction::CommonLogarithm);
    });
    ++row;
    addShifted(row, QStringLiteral("ln"), tr("Natural logarithm"), QStringLiteral("e^{x}"),
               tr("e to the power of x"), [this](const bool second)
    {
        m_engine.apply(second == true ? CalcFunction::Exponential : CalcFunction::NaturalLogarithm);
    });
}

void CalculatorPage::buildToolbar(QVBoxLayout* layout)
{
    QHBoxLayout* units = new QHBoxLayout;
    units->setSpacing(0);
    m_angleButton = new CalcButton(QStringLiteral("DEG"), CalcButton::Role::Subtle, QString(), this);
    connect(m_angleButton, &QAbstractButton::clicked, this, &CalculatorPage::cycleAngleUnit);
    m_notationButton = new CalcButton(QStringLiteral("F-E"), CalcButton::Role::Subtle, QString(), this);
    m_notationButton->setName(tr("Scientific notation"), QStringLiteral("V"));
    m_notationButton->setCheckable(true);
    connect(m_notationButton, &QAbstractButton::clicked, this, &CalculatorPage::toggleNotation);
    units->addWidget(m_angleButton);
    units->addWidget(m_notationButton);
    units->addStretch();
    layout->addLayout(units);
    layout->addWidget(m_memoryRow);

    QHBoxLayout* functions = new QHBoxLayout;
    functions->setSpacing(0);
    m_trigButton = new CalcButton(tr("Trigonometry"), CalcButton::Role::Subtle, QString(), this);
    connect(m_trigButton, &QAbstractButton::clicked, this, &CalculatorPage::openTrigonometry);
    //: Opens a menu with more mathematical functions.
    m_functionButton = new CalcButton(tr("Function"), CalcButton::Role::Subtle, QString(), this);
    connect(m_functionButton, &QAbstractButton::clicked, this, &CalculatorPage::openFunctions);
    m_constantsButton = new CalcButton(tr("Constants"), CalcButton::Role::Subtle, QString(), this);
    connect(m_constantsButton, &QAbstractButton::clicked, this, [this]()
    {
        openConstants([this](const int index)
        {
            const Constants::Constant& constant = Constants::all().at(index);
            m_engine.insertConstant(Constants::value(constant), QString::fromUtf8(constant.symbol));
            refresh();
        });
    });
    for (CalcButton* button : {m_trigButton, m_functionButton, m_constantsButton})
    {
        button->setHasMenu(true);
        functions->addWidget(button);
    }
    functions->addStretch();
    layout->addLayout(functions);
    m_operandKeys.append({m_trigButton, m_functionButton});
}

// ---------------------------------------------------------------------------
// The keys C1 to C6
// ---------------------------------------------------------------------------

void CalculatorPage::buildConstantKeys(QVBoxLayout* layout)
{
    m_constantRow = new QWidget(this);
    QHBoxLayout* row = new QHBoxLayout(m_constantRow);
    row->setContentsMargins(0, 0, 0, PAGE_SPACING);
    row->setSpacing(PAGE_SPACING);
    for (int i = 0; i < AppConfig::CONSTANT_KEY_COUNT; ++i)
    {
        CalcButton* key = new CalcButton(QString(), CalcButton::Role::Function, QString(), m_constantRow);
        key->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        key->setLabelSize(CONSTANT_KEY_LABEL_SIZE);
        key->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(key, &QAbstractButton::clicked, this, [this, i]()
        {
            const AppConfig::ConstantKey constant = AppConfig::instance().constantKey(i);
            if (constant.value.has_value() == false)
            {
                showConstantKeyMenu(i);
                return;
            }
            if (constant.name.isEmpty() == true)
            {
                m_engine.insertValue(*constant.value);
            }
            else
            {
                m_engine.insertConstant(*constant.value, constant.name);
            }
            refresh();
        });
        connect(key, &QWidget::customContextMenuRequested, this, [this, i]()
        {
            showConstantKeyMenu(i);
        });
        row->addWidget(key);
        m_constantKeys.append(key);
    }
    layout->addWidget(m_constantRow);
}

void CalculatorPage::refreshConstantKeys()
{
    if (m_constantRow == nullptr) return;
    m_constantRow->setVisible(AppConfig::instance().showConstantKeys());
    for (int i = 0; i < m_constantKeys.size(); ++i)
    {
        const AppConfig::ConstantKey constant = AppConfig::instance().constantKey(i);
        const QString keyName = QStringLiteral("C%1").arg(i + 1);
        CalcButton* key = m_constantKeys.at(i);
        key->setLabel(constant.name.isEmpty() == true ? keyName : constant.name);
        key->setName(constant.value.has_value() == true
                         ? tr("%1: %2").arg(keyName, m_engine.formatted(*constant.value))
                         : tr("%1: empty, click to store a number").arg(keyName));
    }
}

void CalculatorPage::showConstantKeyMenu(const int index)
{
    const AppConfig::ConstantKey constant = AppConfig::instance().constantKey(index);
    QMenu* menu = new QMenu(this);
    menu->setLayoutDirection(QGuiApplication::layoutDirection());
    menu->setAttribute(Qt::WA_DeleteOnClose);
    QAction* store = menu->addAction(tr("Store %1").arg(Localization::leftToRight(m_engine.displayText())), this, [this, index, constant]()
    {
        AppConfig::instance().setConstantKey(index, {constant.name, m_engine.value()});
    });
    store->setEnabled(m_engine.error().has_value() == false);
    menu->addAction(tr("Choose from the constants…"), this, [this, index]()
    {
        openConstants([index](const int chosen)
        {
            const Constants::Constant& picked = Constants::all().at(chosen);
            AppConfig::instance().setConstantKey(index, {QString::fromUtf8(picked.symbol), Constants::value(picked)});
        });
    });
    if (constant.value.has_value() == true)
    {
        menu->addAction(tr("Rename…"), this, [this, index, constant]()
        {
            QInputDialog dialog(this);
            dialog.setWindowTitle(tr("Rename Key"));
            dialog.setLabelText(tr("Name:"));
            dialog.setTextValue(constant.name);
            // The desktop's own texts for them may be in another language.
            dialog.setOkButtonText(tr("Rename"));
            dialog.setCancelButtonText(tr("Cancel"));
            if (dialog.exec() != QDialog::Accepted) return;
            const QString name = dialog.textValue().trimmed().left(CONSTANT_NAME_LENGTH);
            AppConfig::instance().setConstantKey(index, {name, constant.value});
        });
        menu->addSeparator();
        menu->addAction(tr("Clear"), this, [index]()
        {
            AppConfig::instance().setConstantKey(index, {});
        });
    }
    const CalcButton* key = m_constantKeys.at(index);
    menu->popup(key->mapToGlobal(QPoint(0, key->height())));
}

// ---------------------------------------------------------------------------
// The flyouts
// ---------------------------------------------------------------------------

void CalculatorPage::openTrigonometry()
{
    Keypad* pad = new Keypad;
    QList<CalcButton*> keys;
    for (int i = 0; i < static_cast<int>(std::size(TRIG_FUNCTIONS)); ++i)
    {
        CalcButton* key = pad->addKey(i / TRIG_KEYS_PER_ROW, 1 + i % TRIG_KEYS_PER_ROW, QString(), CalcButton::Role::Function, QString(),
                                      [this, i]()
        {
            m_flyout->dismiss();
            apply(TRIG_FUNCTIONS[i].functions[trigForm(m_trigSecond, m_trigHyperbolic)]);
        });
        keys.append(key);
    }
    const auto refreshKeys = [this, keys]()
    {
        const int form = trigForm(m_trigSecond, m_trigHyperbolic);
        for (int i = 0; i < keys.size(); ++i)
        {
            keys.at(i)->setLabel(QString::fromUtf8(TRIG_FUNCTIONS[i].labels[form]));
            keys.at(i)->setName(tr(TRIG_FUNCTIONS[i].names[form]));
        }
    };
    CalcButton* second = pad->addKey(0, 0, QStringLiteral("2^{nd}"), CalcButton::Role::Function,
                                     tr("Inverse functions"), [this, refreshKeys]()
    {
        m_trigSecond = m_trigSecond == false;
        refreshKeys();
    });
    CalcButton* hyperbolic = pad->addKey(1, 0, QStringLiteral("hyp"), CalcButton::Role::Function,
                                         tr("Hyperbolic functions"), [this, refreshKeys]()
    {
        m_trigHyperbolic = m_trigHyperbolic == false;
        refreshKeys();
    });
    second->setCheckable(true);
    second->setChecked(m_trigSecond);
    hyperbolic->setCheckable(true);
    hyperbolic->setChecked(m_trigHyperbolic);
    for (CalcButton* key : pad->findChildren<CalcButton*>())
    {
        key->setFilledWhenChecked(true);
        key->setLabelSize(SCIENTIFIC_LABEL_SIZE);
        key->setMinimumSize(FLYOUT_KEY_WIDTH, FLYOUT_KEY_HEIGHT);
        key->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    }
    refreshKeys();
    m_flyout = new Flyout(m_trigButton, pad);
}

void CalculatorPage::openFunctions()
{
    Keypad* pad = new Keypad;
    const auto add = [this, pad](const int row, const int column, const QString& label, const QString& name,
                                 const CalcFunction function)
    {
        pad->addKey(row, column, label, CalcButton::Role::Function, name, [this, function]()
        {
            m_flyout->dismiss();
            apply(function);
        });
    };
    add(0, 0, QStringLiteral("|x|"), tr("Absolute value"), CalcFunction::Absolute);
    add(0, 1, QStringLiteral("⌊x⌋"), tr("Round down"), CalcFunction::Floor);
    add(0, 2, QStringLiteral("⌈x⌉"), tr("Round up"), CalcFunction::Ceiling);
    pad->addKey(1, 0, QStringLiteral("rand"), CalcButton::Role::Function, tr("Random number"), [this]()
    {
        m_flyout->dismiss();
        insertRandom();
    });
    add(1, 1, QStringLiteral("→dms"), tr("Decimal degrees to degrees, minutes and seconds"), CalcFunction::ToDms);
    add(1, 2, QStringLiteral("→deg"), tr("Degrees, minutes and seconds to decimal degrees"), CalcFunction::FromDms);
    for (CalcButton* key : pad->findChildren<CalcButton*>())
    {
        key->setLabelSize(SCIENTIFIC_LABEL_SIZE);
        key->setMinimumSize(FLYOUT_KEY_WIDTH, FLYOUT_KEY_HEIGHT);
    }
    m_flyout = new Flyout(m_functionButton, pad);
}

void CalculatorPage::openConstants(const std::function<void(int)>& onChosen)
{
    ConstantPicker* picker = new ConstantPicker;
    m_flyout = new Flyout(m_constantsButton, picker, Flyout::Placement::Fill);
    connect(picker, &ConstantPicker::chosen, this, [this, onChosen](const int index)
    {
        m_flyout->dismiss();
        onChosen(index);
    });
}

// ---------------------------------------------------------------------------
// What the keys do
// ---------------------------------------------------------------------------

void CalculatorPage::apply(const CalcFunction function)
{
    m_engine.apply(function);
    refresh();
}

void CalculatorPage::insertRandom()
{
    m_engine.insertValue(Math::random());
    refresh();
}

void CalculatorPage::equals()
{
    const std::optional<CalculatorEngine::Evaluation> finished = m_engine.equals();
    if (finished.has_value() == true)
    {
        HistoryStore::instance().add(finished->expression, finished->result);
    }
    refresh();
}

void CalculatorPage::setSecond(const bool second)
{
    m_second = second;
    m_secondButton->setChecked(second);
    for (const ShiftedKey& key : std::as_const(m_shiftedKeys))
    {
        const int index = second == true ? 1 : 0;
        key.button->setLabel(key.labels[index]);
        key.button->setName(key.names[index]);
    }
}

void CalculatorPage::cycleAngleUnit()
{
    switch (m_engine.angleUnit())
    {
        case AngleUnit::Degrees:
            setAngleUnit(AngleUnit::Radians);
            break;

        case AngleUnit::Radians:
            setAngleUnit(AngleUnit::Gradians);
            break;

        case AngleUnit::Gradians:
            setAngleUnit(AngleUnit::Degrees);
            break;
    }
}

void CalculatorPage::setAngleUnit(const AngleUnit unit)
{
    m_engine.setAngleUnit(unit);
    AppConfig::instance().setAngleUnit(unit);
    refresh();
}

void CalculatorPage::toggleNotation()
{
    m_engine.setScientificNotation(m_engine.scientificNotation() == false);
    refresh();
}

void CalculatorPage::refresh()
{
    const std::optional<MathError> error = m_engine.error();
    m_expression->setText(m_engine.expressionText());
    m_result->setText(resultText());
    for (QWidget* key : std::as_const(m_operandKeys))
    {
        key->setEnabled(error.has_value() == false);
    }
    if (m_kind == Kind::Scientific)
    {
        const int open = m_engine.openParentheses();
        m_openParenthesis->setLabel(open == 0 ? QStringLiteral("(") : QStringLiteral("(_{%1}").arg(open));
        m_notationButton->setChecked(m_engine.scientificNotation());
        switch (m_engine.angleUnit())
        {
            case AngleUnit::Degrees:
                m_angleButton->setLabel(QStringLiteral("DEG"));
                m_angleButton->setName(tr("Angles in degrees"), QStringLiteral("F3"));
                break;

            case AngleUnit::Radians:
                m_angleButton->setLabel(QStringLiteral("RAD"));
                m_angleButton->setName(tr("Angles in radians"), QStringLiteral("F4"));
                break;

            case AngleUnit::Gradians:
                m_angleButton->setLabel(QStringLiteral("GRAD"));
                m_angleButton->setName(tr("Angles in gradians"), QStringLiteral("F5"));
                break;
        }
    }
    emit changed();
}

std::any CalculatorPage::state() const
{
    return State{m_engine, m_second};
}

void CalculatorPage::setState(const std::any& state)
{
    const State* saved = std::any_cast<State>(&state);
    if (saved == nullptr) return;
    m_engine = saved->engine;
    if (m_kind == Kind::Scientific)
    {
        setSecond(saved->second);
    }
    refresh();
}

QString CalculatorPage::resultText() const
{
    const std::optional<MathError> error = m_engine.error();
    return error.has_value() == true ? errorText(*error) : m_engine.displayText();
}

QString CalculatorPage::formatted(const Number& value) const
{
    return m_engine.formatted(value);
}

void CalculatorPage::paste(const QString& text)
{
    if (m_engine.paste(text) == false)
    {
        // Not a number, but maybe a whole calculation: "2*(3+4)".
        const auto expression = Expression::parse(text.trimmed(), {}, QLocale());
        if (expression.has_value() == false) return;
        const MathResult value = expression->evaluate(m_engine.angleUnit());
        if (value.has_value() == false) return;
        m_engine.insertValue(*value);
    }
    refresh();
}

// ---------------------------------------------------------------------------
// History, memory and undo
// ---------------------------------------------------------------------------

void CalculatorPage::restoreHistory(const int index)
{
    const QList<HistoryStore::Entry>& entries = HistoryStore::instance().entries();
    if (index < 0 || index >= entries.size()) return;
    m_engine.restore(entries.at(index).expression, entries.at(index).result);
    refresh();
}

QStringList CalculatorPage::memoryTexts() const
{
    QStringList texts;
    for (const Number& value : SharedMemory::instance().store().items())
    {
        texts.append(m_engine.formatted(value));
    }
    return texts;
}

void CalculatorPage::storeMemory()
{
    if (m_engine.error().has_value() == true) return;
    SharedMemory::instance().store().store(m_engine.value());
}

void CalculatorPage::recallMemory(const int index)
{
    const MemoryStore<Number>& memory = SharedMemory::instance().store();
    if (memory.isEmpty() == true) return;
    m_engine.insertValue(memory.at(index));
    refresh();
}

void CalculatorPage::addToMemory(const int index)
{
    if (m_engine.error().has_value() == true) return;
    MemoryStore<Number>& memory = SharedMemory::instance().store();
    const MathResult sum = Math::add(memory.at(index), m_engine.value());
    if (sum.has_value() == false) return;
    memory.replace(index, *sum);
}

void CalculatorPage::subtractFromMemory(const int index)
{
    if (m_engine.error().has_value() == true) return;
    MemoryStore<Number>& memory = SharedMemory::instance().store();
    const MathResult difference = Math::subtract(memory.at(index), m_engine.value());
    if (difference.has_value() == false) return;
    memory.replace(index, *difference);
}

void CalculatorPage::removeMemory(const int index)
{
    SharedMemory::instance().store().remove(index);
}

void CalculatorPage::clearMemory()
{
    SharedMemory::instance().store().clear();
}

void CalculatorPage::undo()
{
    m_engine.undo();
    refresh();
}

void CalculatorPage::redo()
{
    m_engine.redo();
    refresh();
}

int CalculatorPage::sheetTop() const
{
    return m_memoryRow->y();
}

// ---------------------------------------------------------------------------
// The keyboard
// ---------------------------------------------------------------------------

bool CalculatorPage::handleKey(const QKeyEvent* event)
{
    if (m_kind == Kind::Scientific && handleScientificKey(event) == true) return true;
    if ((event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) != 0) return false;

    const int key = KeyboardInput::key(*event);
    const std::optional<int> digit = KeyboardInput::digit(key);
    if (digit.has_value() == true)
    {
        m_engine.digit(*digit);
        refresh();
        return true;
    }

    switch (key)
    {
        case Qt::Key_Period:
            m_engine.decimalPoint();
            break;

        case Qt::Key_Plus:
            m_engine.pressOperator(CalcOperator::Add);
            break;

        case Qt::Key_Minus:
            m_engine.pressOperator(CalcOperator::Subtract);
            break;

        case Qt::Key_Asterisk:
            m_engine.pressOperator(CalcOperator::Multiply);
            break;

        case Qt::Key_Slash:
            m_engine.pressOperator(CalcOperator::Divide);
            break;

        case Qt::Key_Percent:
            m_engine.percent();
            break;

        case Qt::Key_Equal:
        case Qt::Key_Return:
        case Qt::Key_Enter:
            equals();
            return true;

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

        case Qt::Key_R:
            m_engine.apply(CalcFunction::Reciprocal);
            break;

        case Qt::Key_Q:
        case Qt::Key_twosuperior:
            m_engine.apply(CalcFunction::Square);
            break;

        case Qt::Key_At:
            m_engine.apply(CalcFunction::SquareRoot);
            break;

        default:
            return false;
    }
    refresh();
    return true;
}

bool CalculatorPage::handleScientificKey(const QKeyEvent* event)
{
    const bool control = event->modifiers().testFlag(Qt::ControlModifier);
    const bool shift = event->modifiers().testFlag(Qt::ShiftModifier);
    if ((event->modifiers() & (Qt::AltModifier | Qt::MetaModifier)) != 0) return false;

    const int key = KeyboardInput::key(*event);
    for (const TrigFunction& function : TRIG_FUNCTIONS)
    {
        if (key == function.key)
        {
            apply(function.functions[trigForm(shift, control)]);
            return true;
        }
    }
    if (control == true)
    {
        switch (key)
        {
            case Qt::Key_N:
                apply(CalcFunction::Exponential);
                return true;

            case Qt::Key_G:
                apply(CalcFunction::PowerOfTen);
                return true;

            case Qt::Key_D:
                apply(CalcFunction::FromDms);
                return true;

            default:
                return false;
        }
    }
    if (shift == true && key == Qt::Key_L)
    {
        m_engine.pressOperator(CalcOperator::LogBase);
        refresh();
        return true;
    }
    if (shift == true && key == Qt::Key_R)
    {
        insertRandom();
        return true;
    }

    switch (key)
    {
        case Qt::Key_ParenLeft:
            m_engine.openParenthesis();
            break;

        case Qt::Key_ParenRight:
            m_engine.closeParenthesis();
            break;

        case Qt::Key_Percent:
        case Qt::Key_D:
            m_engine.pressOperator(CalcOperator::Modulo);
            break;

        case Qt::Key_AsciiCircum:
        case Qt::Key_Y:
            m_engine.pressOperator(CalcOperator::Power);
            break;

        case Qt::Key_X:
            m_engine.exponent();
            break;

        case Qt::Key_P:
            m_engine.insertConstant(Number::pi(), QStringLiteral("π"));
            break;

        case Qt::Key_E:
            m_engine.insertConstant(Number::euler(), QStringLiteral("e"));
            break;

        case Qt::Key_NumberSign:
        case Qt::Key_threesuperior:
            m_engine.apply(CalcFunction::Cube);
            break;

        case Qt::Key_B:
            m_engine.apply(CalcFunction::CubeRoot);
            break;

        case Qt::Key_Exclam:
            m_engine.apply(CalcFunction::Factorial);
            break;

        case Qt::Key_L:
            m_engine.apply(CalcFunction::CommonLogarithm);
            break;

        case Qt::Key_N:
            m_engine.apply(CalcFunction::NaturalLogarithm);
            break;

        case Qt::Key_G:
            m_engine.apply(CalcFunction::PowerOfTwo);
            break;

        case Qt::Key_Bar:
            m_engine.apply(CalcFunction::Absolute);
            break;

        case Qt::Key_BracketLeft:
            m_engine.apply(CalcFunction::Floor);
            break;

        case Qt::Key_BracketRight:
            m_engine.apply(CalcFunction::Ceiling);
            break;

        case Qt::Key_M:
            m_engine.apply(CalcFunction::ToDms);
            break;

        case Qt::Key_V:
            toggleNotation();
            return true;

        case Qt::Key_F3:
            setAngleUnit(AngleUnit::Gradians);
            return true;

        case Qt::Key_F4:
            setAngleUnit(AngleUnit::Degrees);
            return true;

        case Qt::Key_F5:
            setAngleUnit(AngleUnit::Radians);
            return true;

        default:
            return false;
    }
    refresh();
    return true;
}
