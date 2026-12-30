#include "expressionPage.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QScrollArea>
#include <QVBoxLayout>

#include "../appConfig.h"
#include "../historyStore.h"
#include "../math/constants.h"
#include "../math/expression.h"
#include "../math/numberFormat.h"
#include "../widgets/calcButton.h"
#include "../widgets/constantPicker.h"
#include "../widgets/displayLabel.h"
#include "../widgets/flyout.h"
#include "../widgets/keypad.h"
#include "../widgets/numpadPoint.h"

namespace
{
constexpr int PAGE_MARGIN  = 4;
constexpr int PAGE_SPACING = 2;
constexpr int EDIT_MARGIN  = 6;

constexpr int EDIT_TEXT_SIZE       = 24;
constexpr int EDIT_HEIGHT          = 44;
constexpr int RESULT_MIN_TEXT_SIZE = 14;
constexpr int RESULT_TEXT_SIZE     = 36;
constexpr int RESULT_STRETCH       = 2;
constexpr int KEYPAD_STRETCH       = 10;
constexpr int RESULT_DIGITS        = 32;

constexpr int FUNCTION_LABEL_SIZE = 16;
constexpr int DIGIT_LABEL_SIZE    = 20;
constexpr int OPERATOR_LABEL_SIZE = 24;
constexpr int FUNCTION_COLUMNS    = 4;
constexpr int FUNCTION_KEY_WIDTH  = 68;
constexpr int FUNCTION_KEY_HEIGHT = 34;

// The last result, as it is typed.
const QString ANSWER = QStringLiteral("ans");

struct TextKey
{
    const char* label;
    const char* text; // what it types; null for the label itself
    CalcButton::Role role;
    int labelSize;
};

constexpr CalcButton::Role NUMBER   = CalcButton::Role::Number;
constexpr CalcButton::Role FUNCTION = CalcButton::Role::Function;

// A text ending in "(" is a function, which gets both parentheses.
constexpr TextKey KEYS[][5] = {
    {{"sin", "sin(", FUNCTION, FUNCTION_LABEL_SIZE}, {"cos", "cos(", FUNCTION, FUNCTION_LABEL_SIZE},
     {"tan", "tan(", FUNCTION, FUNCTION_LABEL_SIZE}, {"C", nullptr, FUNCTION, FUNCTION_LABEL_SIZE},
     {"@backspace", nullptr, FUNCTION, FUNCTION_LABEL_SIZE}},
    {{"ln", "ln(", FUNCTION, FUNCTION_LABEL_SIZE}, {"log", "log(", FUNCTION, FUNCTION_LABEL_SIZE},
     {"√", "sqrt(", FUNCTION, FUNCTION_LABEL_SIZE}, {"%", nullptr, FUNCTION, FUNCTION_LABEL_SIZE},
     {"÷", nullptr, FUNCTION, OPERATOR_LABEL_SIZE}},
    {{"x^{y}", "^", FUNCTION, FUNCTION_LABEL_SIZE}, {"7", nullptr, NUMBER, DIGIT_LABEL_SIZE},
     {"8", nullptr, NUMBER, DIGIT_LABEL_SIZE}, {"9", nullptr, NUMBER, DIGIT_LABEL_SIZE},
     {"×", nullptr, FUNCTION, OPERATOR_LABEL_SIZE}},
    {{"(", nullptr, FUNCTION, FUNCTION_LABEL_SIZE}, {"4", nullptr, NUMBER, DIGIT_LABEL_SIZE},
     {"5", nullptr, NUMBER, DIGIT_LABEL_SIZE}, {"6", nullptr, NUMBER, DIGIT_LABEL_SIZE},
     {"−", nullptr, FUNCTION, OPERATOR_LABEL_SIZE}},
    {{")", nullptr, FUNCTION, FUNCTION_LABEL_SIZE}, {"1", nullptr, NUMBER, DIGIT_LABEL_SIZE},
     {"2", nullptr, NUMBER, DIGIT_LABEL_SIZE}, {"3", nullptr, NUMBER, DIGIT_LABEL_SIZE},
     {"+", nullptr, FUNCTION, OPERATOR_LABEL_SIZE}},
    {{"π", nullptr, FUNCTION, FUNCTION_LABEL_SIZE}, {"ans", nullptr, NUMBER, FUNCTION_LABEL_SIZE},
     {"0", nullptr, NUMBER, DIGIT_LABEL_SIZE}, {".", nullptr, NUMBER, DIGIT_LABEL_SIZE},
     {"=", nullptr, CalcButton::Role::Accent, OPERATOR_LABEL_SIZE}},
};
} // namespace

ExpressionPage::ExpressionPage(QWidget* parent)
    : CalcPage(parent), m_edit(new QLineEdit(this)), m_result(new DisplayLabel(this)),
      m_angleButton(new CalcButton(QStringLiteral("DEG"), CalcButton::Role::Subtle, QString(), this)),
      //: Opens a menu with every mathematical function.
      m_functionButton(new CalcButton(tr("Functions"), CalcButton::Role::Subtle, QString(), this)),
      m_constantsButton(new CalcButton(tr("Constants"), CalcButton::Role::Subtle, QString(), this)),
      m_keypad(new Keypad(this))
{
    // Like the numbers, in every language.
    setLayoutDirection(Qt::LeftToRight);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    layout->setSpacing(PAGE_SPACING);

    m_edit->setObjectName(QStringLiteral("expressionEdit"));
    QFont editFont = m_edit->font();
    editFont.setPixelSize(EDIT_TEXT_SIZE);
    m_edit->setFont(editFont);
    m_edit->setFixedHeight(EDIT_HEIGHT);
    m_edit->setAlignment(Qt::AlignRight | Qt::AlignAbsolute);
    m_edit->setTextMargins(EDIT_MARGIN, 0, EDIT_MARGIN, 0);
    m_edit->setPlaceholderText(tr("Type a calculation"));
    m_edit->setAccessibleName(tr("Calculation"));
    m_edit->installEventFilter(this);
    new NumpadPoint(m_edit);
    m_result->setSizes(RESULT_MIN_TEXT_SIZE, RESULT_TEXT_SIZE);
    m_result->setBold(true);
    m_result->setGrows(true);
    m_result->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    layout->addWidget(m_edit);
    layout->addWidget(m_result, RESULT_STRETCH);

    QHBoxLayout* toolbar = new QHBoxLayout;
    toolbar->setSpacing(0);
    m_functionButton->setHasMenu(true);
    m_constantsButton->setHasMenu(true);
    for (CalcButton* button : {m_angleButton, m_functionButton, m_constantsButton})
    {
        toolbar->addWidget(button);
    }
    toolbar->addStretch();
    layout->addLayout(toolbar);
    buildKeys();
    layout->addWidget(m_keypad, KEYPAD_STRETCH);

    setFocusProxy(m_edit);
    connect(m_edit, &QLineEdit::textEdited, this, [this]() { m_finished = false; });
    connect(m_edit, &QLineEdit::textChanged, this, &ExpressionPage::recalculate);
    connect(m_angleButton, &QAbstractButton::clicked, this, &ExpressionPage::cycleAngleUnit);
    connect(m_functionButton, &QAbstractButton::clicked, this, &ExpressionPage::openFunctions);
    connect(m_constantsButton, &QAbstractButton::clicked, this, &ExpressionPage::openConstants);
    connect(&AppConfig::instance(), &AppConfig::changed, this, [this]()
    {
        refreshAngleUnit();
        recalculate();
    });
    refreshAngleUnit();
    recalculate();
}

void ExpressionPage::buildKeys()
{
    int row = 0;
    for (const auto& keys : KEYS)
    {
        int column = 0;
        for (const TextKey& key : keys)
        {
            QString label = QString::fromUtf8(key.label);
            if (label.size() == 1 && label.at(0).isDigit() == true)
            {
                label = QLocale().toString(label.at(0).digitValue());
            }
            const QString text = key.text == nullptr ? label : QString::fromUtf8(key.text);
            if (label == QLatin1String("."))
            {
                label = NumberFormat::decimalPoint(QLocale());
            }
            std::function<void()> action = [this, text = text == QLatin1String(".") ? label : text]()
            {
                insert(text);
            };
            QString name;
            if (text.endsWith(QLatin1Char('(')) == true && text.size() > 1)
            {
                action = [this, function = text.chopped(1)]() { insertFunction(function); };
            }
            else if (label == QLatin1String("C"))
            {
                action = [this]() { clear(); };
                name = tr("Clear");
            }
            else if (label == QLatin1String("@backspace"))
            {
                action = [this]() { m_edit->backspace(); };
                name = tr("Backspace");
            }
            else if (label == QLatin1String("="))
            {
                action = [this]() { commit(); };
                name = tr("Equals");
            }
            else if (label == ANSWER)
            {
                name = tr("The last result");
            }
            CalcButton* button = m_keypad->addKey(row, column, label, key.role, name, action);
            button->setLabelSize(key.labelSize);
            button->setAutoRepeat(label == QLatin1String("@backspace"));
            ++column;
        }
        ++row;
    }
}

void ExpressionPage::insert(const QString& text)
{
    static const QString OPERATORS = QStringLiteral("+−×÷^%*/-!²³");
    if (m_finished == true)
    {
        // An operator goes on with the result, anything else starts over.
        const bool continues = text.size() == 1 && OPERATORS.contains(text) == true;
        m_edit->selectAll();
        m_edit->insert(continues == true ? ANSWER : QString());
        m_finished = false;
    }
    m_edit->insert(text);
    m_edit->setFocus();
}

void ExpressionPage::insertFunction(const QString& name)
{
    const QString selected = m_finished == true ? QString() : m_edit->selectedText();
    insert(name + QLatin1Char('(') + selected + QLatin1Char(')'));
    if (selected.isEmpty() == true)
    {
        m_edit->cursorBackward(false);
    }
}

void ExpressionPage::clear()
{
    m_edit->selectAll();
    m_edit->del(); // unlike clear(), this can be undone
    m_finished = false;
    m_edit->setFocus();
}

void ExpressionPage::recalculate()
{
    m_value.reset();
    const Number answer = m_answer;
    const auto expression = Expression::parse(m_edit->text(), {ANSWER}, QLocale());
    if (expression.has_value() == true)
    {
        const MathResult result = expression->evaluate(AppConfig::instance().angleUnit(), std::span(&answer, 1));
        if (result.has_value() == true)
        {
            m_value = *result;
            m_result->setText(formatted(*result));
        }
        else
        {
            m_result->setText(errorText(result.error()));
        }
    }
    else if (expression.error().kind == Expression::ParseErrorKind::Empty)
    {
        m_result->setText(QLocale().toString(0));
    }
    else if (expression.error().kind == Expression::ParseErrorKind::UnknownName)
    {
        m_result->setText(QString());
    }
    // While something is still missing, the last result stays in gray.
    m_result->setSecondary(m_value.has_value() == false || m_finished == false);
    emit changed();
}

void ExpressionPage::commit()
{
    const auto expression = Expression::parse(m_edit->text(), {ANSWER}, QLocale());
    if (expression.has_value() == false)
    {
        switch (expression.error().kind)
        {
            case Expression::ParseErrorKind::Empty:
                return;

            case Expression::ParseErrorKind::UnknownName:
                m_result->setText(tr("Unknown name: %1").arg(expression.error().detail));
                break;

            case Expression::ParseErrorKind::Incomplete:
                m_result->setText(tr("The calculation is incomplete"));
                break;

            case Expression::ParseErrorKind::Syntax:
                m_result->setText(tr("This cannot be calculated"));
                break;
        }
        return;
    }
    if (m_value.has_value() == false) return;
    HistoryStore::instance().add(m_edit->text().trimmed() + QStringLiteral(" ="), *m_value);
    const Number result = *m_value;
    m_finished = true;
    recalculate(); // with the old answer, which this calculation may use
    m_answer = result;
    m_edit->selectAll();
}

std::any ExpressionPage::state() const
{
    return State{m_edit->text(), m_answer, m_finished};
}

void ExpressionPage::setState(const std::any& state)
{
    const State* saved = std::any_cast<State>(&state);
    if (saved == nullptr) return;
    m_answer = saved->answer;
    m_finished = saved->finished;
    m_edit->setText(saved->text);
    recalculate();
}

QString ExpressionPage::formatted(const Number& value) const
{
    NumberFormat::Options options;
    options.digits = RESULT_DIGITS;
    options.decimals = AppConfig::instance().decimals();
    return NumberFormat::format(value, options, QLocale());
}

QString ExpressionPage::resultText() const
{
    return m_result->text();
}

void ExpressionPage::paste(const QString& text)
{
    insert(text.simplified());
}

void ExpressionPage::restoreHistory(const int index)
{
    const QList<HistoryStore::Entry>& entries = HistoryStore::instance().entries();
    if (index < 0 || index >= entries.size()) return;
    QString text = entries.at(index).expression;
    if (text.endsWith(QLatin1Char('=')) == true)
    {
        text.chop(1);
    }
    text = text.trimmed();
    // The Standard mode's notes, such as sqr(5), are not all typed the same
    // way here; its result always is.
    const auto expression = Expression::parse(text, {ANSWER}, QLocale());
    const bool usable = expression.has_value() == true && expression->usesVariable(0) == false;
    m_finished = false;
    m_edit->selectAll();
    m_edit->insert(usable == true ? text : formatted(entries.at(index).result));
    m_edit->setFocus();
}

bool ExpressionPage::canUndo() const
{
    return m_edit->isUndoAvailable();
}

bool ExpressionPage::canRedo() const
{
    return m_edit->isRedoAvailable();
}

void ExpressionPage::undo()
{
    m_finished = false;
    m_edit->undo();
}

void ExpressionPage::redo()
{
    m_edit->redo();
}

void ExpressionPage::openFunctions()
{
    Keypad* pad = new Keypad;
    int index = 0;
    for (const QString& name : Expression::functionNames())
    {
        CalcButton* key = pad->addKey(index / FUNCTION_COLUMNS, index % FUNCTION_COLUMNS, name,
                                      CalcButton::Role::Function, QString(), [this, name]()
        {
            m_flyout->dismiss();
            insertFunction(name);
        });
        key->setLabelSize(FUNCTION_LABEL_SIZE);
        key->setMinimumSize(FUNCTION_KEY_WIDTH, FUNCTION_KEY_HEIGHT);
        key->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        ++index;
    }
    QScrollArea* scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(pad);
    // After setWidget(), which turns it on.
    pad->setAutoFillBackground(false);
    scroll->setMinimumWidth(pad->sizeHint().width());
    m_flyout = new Flyout(m_functionButton, scroll);
}

void ExpressionPage::openConstants()
{
    ConstantPicker* picker = new ConstantPicker;
    m_flyout = new Flyout(m_constantsButton, picker, Flyout::Placement::Fill);
    connect(picker, &ConstantPicker::chosen, this, [this](const int index)
    {
        m_flyout->dismiss();
        NumberFormat::Options options;
        options.digits = RESULT_DIGITS;
        options.grouping = false;
        const Number value = Constants::value(Constants::all().at(index));
        // In parentheses, so a power or an exponent keeps to itself.
        insert(QLatin1Char('(') + NumberFormat::format(value, options, QLocale()) + QLatin1Char(')'));
    });
}

void ExpressionPage::cycleAngleUnit()
{
    AppConfig& config = AppConfig::instance();
    switch (config.angleUnit())
    {
        case AngleUnit::Degrees:
            config.setAngleUnit(AngleUnit::Radians);
            break;

        case AngleUnit::Radians:
            config.setAngleUnit(AngleUnit::Gradians);
            break;

        case AngleUnit::Gradians:
            config.setAngleUnit(AngleUnit::Degrees);
            break;
    }
    m_edit->setFocus();
}

void ExpressionPage::refreshAngleUnit()
{
    switch (AppConfig::instance().angleUnit())
    {
        case AngleUnit::Degrees:
            m_angleButton->setLabel(QStringLiteral("DEG"));
            m_angleButton->setName(tr("Angles in degrees"));
            break;

        case AngleUnit::Radians:
            m_angleButton->setLabel(QStringLiteral("RAD"));
            m_angleButton->setName(tr("Angles in radians"));
            break;

        case AngleUnit::Gradians:
            m_angleButton->setLabel(QStringLiteral("GRAD"));
            m_angleButton->setName(tr("Angles in gradians"));
            break;
    }
}

int ExpressionPage::sheetTop() const
{
    return m_angleButton->y();
}

bool ExpressionPage::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::KeyPress)
    {
        const QKeyEvent* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Escape)
        {
            clear();
            return true;
        }
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter)
        {
            // Here rather than on returnPressed(): the field passes the key on
            // to the window, which would bring it back to handleKey().
            commit();
            return true;
        }
        const bool typesText = key->text().isEmpty() == false && key->text().at(0).isPrint() == true
            && (key->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) == 0;
        if (key->key() == Qt::Key_Equal && typesText == true)
        {
            commit();
            return true;
        }
        if (m_finished == true && typesText == true)
        {
            insert(key->text());
            return true;
        }
    }
    if (event->type() == QEvent::InputMethod && m_finished == true)
    {
        // Typed with a dead key, like ^ and 2 for "²".
        const QString text = static_cast<QInputMethodEvent*>(event)->commitString();
        if (text.isEmpty() == false)
        {
            insert(text);
            return true;
        }
    }
    return CalcPage::eventFilter(watched, event);
}

bool ExpressionPage::handleKey(const QKeyEvent* event)
{
    // The focus is on a button: typing still goes to the calculation.
    if ((event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) != 0) return false;
    switch (event->key())
    {
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Equal:
            commit();
            return true;

        case Qt::Key_Escape:
            clear();
            return true;

        case Qt::Key_Backspace:
            m_edit->backspace();
            m_edit->setFocus();
            return true;

        default:
            break;
    }
    if (event->text().isEmpty() == true || event->text().at(0).isPrint() == false) return false;
    insert(NumpadPoint::textOf(event));
    return true;
}
