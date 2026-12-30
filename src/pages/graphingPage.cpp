#include "graphingPage.h"

#include <QCoreApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

#include "../appConfig.h"
#include "../keyboardInput.h"
#include "../themeManager.h"
#include "../widgets/calcButton.h"
#include "../widgets/graphView.h"
#include "../widgets/numpadPoint.h"
#include "../widgets/parameterRow.h"

namespace
{
constexpr int PAGE_MARGIN     = 8;
constexpr int PAGE_SPACING    = 6;
constexpr int WIDE_WIDTH      = 560; // from here on the list is beside the graph
constexpr int SIDE_MIN_WIDTH  = 270;
constexpr int SIDE_MAX_WIDTH  = 420;
constexpr int SIDE_SHARE      = 3; // it takes a third of the page
constexpr int MIN_LIST_HEIGHT = 150;
constexpr int GRAPH_STRETCH   = 3;
constexpr int LIST_STRETCH    = 2;
constexpr int MAX_EQUATIONS   = 12;
constexpr int COLOR_KEY_WIDTH = 4;
constexpr qreal COLOR_KEY_RADIUS = 2.0;
constexpr int ERROR_TEXT_SIZE = 12;
// Letters get their sliders after a pause this long: "s" and "si" are only the
// beginning of "sin".
constexpr int LETTER_DELAY_MS = 500;
// The history gets the values of the sliders once they stay for this long.
constexpr int HISTORY_DELAY_MS = 800;

// Easy to tell apart, on dark and on light.
constexpr QColor DARK_CURVE_COLORS[] = {
    QColor(0x60, 0xa5, 0xfa), QColor(0xf8, 0x71, 0x71), QColor(0x4a, 0xde, 0x80), QColor(0xfb, 0xbf, 0x24),
    QColor(0xc0, 0x84, 0xfc), QColor(0x2d, 0xd4, 0xbf),
};
constexpr QColor LIGHT_CURVE_COLORS[] = {
    QColor(0x1d, 0x4e, 0xd8), QColor(0xc8, 0x1e, 0x1e), QColor(0x15, 0x80, 0x3d), QColor(0xb4, 0x53, 0x09),
    QColor(0x7e, 0x22, 0xce), QColor(0x0f, 0x76, 0x6e),
};

// "a = 2; b = 0.5"
QString valuesText(const QMap<QString, double>& values)
{
    QStringList texts;
    for (auto it = values.cbegin(); it != values.cend(); ++it)
    {
        texts.append(QStringLiteral("%1 = %2").arg(it.key(), GraphMath::textOf(it.value(), QLocale())));
    }
    return texts.join(QStringLiteral("; "));
}
} // namespace

// One equation: its color, its text and what is wrong with it.
class EquationRow : public QWidget
{
public:
    EquationRow(const int colorIndex, QWidget* parent)
        : QWidget(parent), m_colorIndex(colorIndex), m_edit(new QLineEdit(this)),
          m_visibility(new CalcButton(QStringLiteral("@eye"), CalcButton::Role::Subtle, QString(), this)),
          m_remove(new CalcButton(QStringLiteral("@x-lg"), CalcButton::Role::Subtle,
                                  QCoreApplication::translate("GraphingPage", "Remove equation"), this)),
          m_error(new QLabel(this))
    {
        setLayoutDirection(Qt::LeftToRight); // equations, in every language
        QVBoxLayout* layout = new QVBoxLayout(this);
        layout->setContentsMargins(COLOR_KEY_WIDTH + PAGE_SPACING, 0, 0, 0);
        layout->setSpacing(1);
        QHBoxLayout* line = new QHBoxLayout;
        line->setSpacing(1);
        line->addWidget(m_edit, 1);
        line->addWidget(m_visibility);
        line->addWidget(m_remove);
        layout->addLayout(line);
        QFont errorFont = m_error->font();
        errorFont.setPixelSize(ERROR_TEXT_SIZE);
        m_error->setFont(errorFont);
        m_error->setObjectName(QStringLiteral("error"));
        m_error->hide();
        layout->addWidget(m_error);
        m_edit->setPlaceholderText(QCoreApplication::translate("GraphingPage", "Enter an equation"));
        new NumpadPoint(m_edit);
        setShown(true);
    }

    [[nodiscard]] QLineEdit* edit() const { return m_edit; }
    [[nodiscard]] CalcButton* visibilityButton() const { return m_visibility; }
    [[nodiscard]] CalcButton* removeButton() const { return m_remove; }
    [[nodiscard]] int colorIndex() const { return m_colorIndex; }
    [[nodiscard]] bool isShown() const { return m_shown; }

    // What the history already has of this equation.
    [[nodiscard]] const HistoryStore::Equation& remembered() const { return m_remembered; }
    void setRemembered(const HistoryStore::Equation& equation) { m_remembered = equation; }

    void setShown(const bool shown)
    {
        m_shown = shown;
        m_visibility->setLabel(shown == true ? QStringLiteral("@eye") : QStringLiteral("@eye-slash"));
        m_visibility->setName(shown == true ? QCoreApplication::translate("GraphingPage", "Hide equation")
                                            : QCoreApplication::translate("GraphingPage", "Show equation"));
        update();
    }

    void setError(const QString& error)
    {
        m_error->setText(error);
        m_error->setVisible(error.isEmpty() == false);
    }

    [[nodiscard]] QColor color() const
    {
        const auto& palette = ThemeManager::instance().colors().dark == true ? DARK_CURVE_COLORS : LIGHT_CURVE_COLORS;
        return palette[m_colorIndex % std::size(palette)];
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(m_shown == true ? color() : ThemeManager::instance().colors().textDisabled);
        painter.drawRoundedRect(QRectF(0, 1, COLOR_KEY_WIDTH, m_edit->height() - 2), COLOR_KEY_RADIUS,
                                COLOR_KEY_RADIUS);
    }

private:
    int m_colorIndex;
    bool m_shown = true;
    HistoryStore::Equation m_remembered;
    QLineEdit* m_edit;
    CalcButton* m_visibility;
    CalcButton* m_remove;
    QLabel* m_error;
};

GraphingPage::GraphingPage(QWidget* parent)
    : CalcPage(parent), m_view(new GraphView(this)),
      m_angleButton(new CalcButton(QStringLiteral("RAD"), CalcButton::Role::Subtle, QString(), this)),
      m_side(new QWidget(this)), m_layout(new QBoxLayout(QBoxLayout::TopToBottom, this)),
      m_letterTimer(new QTimer(this)), m_historyTimer(new QTimer(this))
{
    m_layout->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    m_layout->setSpacing(PAGE_SPACING);
    m_layout->addWidget(m_view, GRAPH_STRETCH);
    m_layout->addWidget(m_side, LIST_STRETCH);

    QVBoxLayout* side = new QVBoxLayout(m_side);
    side->setContentsMargins(0, 0, 0, 0);
    side->setSpacing(PAGE_SPACING);
    QHBoxLayout* toolbar = new QHBoxLayout;
    QLabel* hint = new QLabel(tr("Such as y = a*x^2 or x^2 + y^2 < 9"), m_side);
    hint->setObjectName(QStringLiteral("secondary"));
    hint->setWordWrap(true);
    toolbar->addWidget(hint, 1);
    toolbar->addWidget(m_angleButton);
    side->addLayout(toolbar);
    QWidget* rows = new QWidget;
    QVBoxLayout* list = new QVBoxLayout(rows);
    list->setContentsMargins(0, 0, 0, 0);
    list->setSpacing(PAGE_SPACING);
    m_rowLayout = new QVBoxLayout;
    m_parameterLayout = new QVBoxLayout;
    for (QVBoxLayout* part : {m_rowLayout, m_parameterLayout})
    {
        part->setSpacing(PAGE_SPACING);
        list->addLayout(part);
    }
    list->addStretch();
    QScrollArea* scroll = new QScrollArea(m_side);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(rows);
    side->addWidget(scroll, 1);
    m_side->setMinimumHeight(MIN_LIST_HEIGHT);

    m_letterTimer->setSingleShot(true);
    m_letterTimer->setInterval(LETTER_DELAY_MS);
    connect(m_letterTimer, &QTimer::timeout, this, &GraphingPage::updateParameterRows);
    m_historyTimer->setSingleShot(true);
    m_historyTimer->setInterval(HISTORY_DELAY_MS);
    connect(m_historyTimer, &QTimer::timeout, this, &GraphingPage::rememberAll);
    connect(m_angleButton, &QAbstractButton::clicked, this, &GraphingPage::cycleAngleUnit);
    connect(&AppConfig::instance(), &AppConfig::changed, this, &GraphingPage::refreshSettings);
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, &GraphingPage::refresh);
    refresh(); // makes the first line
    setFocusProxy(m_rows.constFirst()->edit());
    refreshSettings();
}

bool GraphingPage::handleKey(const QKeyEvent* event)
{
    // The view's keys while an equation is being typed.
    if ((event->modifiers() & ~(Qt::KeypadModifier | Qt::ShiftModifier)) != Qt::ControlModifier) return false;
    switch (KeyboardInput::key(*event))
    {
        case Qt::Key_Plus:
        case Qt::Key_Equal: // the same key on many layouts
            m_view->zoomIn();
            return true;

        case Qt::Key_Minus:
            m_view->zoomOut();
            return true;

        case Qt::Key_S:
            m_view->savePicture();
            return true;

        default:
            break;
    }
    if (KeyboardInput::numberKey(*event) != 0) return false;
    m_view->resetView();
    return true;
}

std::any GraphingPage::state() const
{
    State state;
    state.section = m_view->section();
    state.parameters = m_parameters;
    for (const EquationRow* row : m_rows)
    {
        state.equations.append({row->edit()->text(), row->isShown()});
    }
    return state;
}

void GraphingPage::setState(const std::any& state)
{
    const State* saved = std::any_cast<State>(&state);
    if (saved == nullptr) return;
    for (const EquationState& equation : saved->equations)
    {
        // Filling the last line makes the next one; an empty line stays last.
        EquationRow* row = m_rows.constLast();
        row->setShown(equation.shown);
        row->edit()->setText(equation.text);
    }
    m_parameters = saved->parameters;
    updateParameterRows();
    for (EquationRow* row : std::as_const(m_rows))
    {
        row->setRemembered(entryOf(row));
    }
    m_view->setSection(saved->section);
}

QList<RecordList::Record> GraphingPage::historyRecords() const
{
    QList<RecordList::Record> records;
    for (const HistoryStore::Equation& equation : HistoryStore::instance().equations())
    {
        records.append({valuesText(equation.parameters), equation.text});
    }
    return records;
}

void GraphingPage::removeHistory(const int index)
{
    HistoryStore::instance().removeEquation(index);
}

void GraphingPage::clearHistory()
{
    HistoryStore::instance().clearEquations();
}

void GraphingPage::restoreHistory(const int index)
{
    const HistoryStore::Equation equation = HistoryStore::instance().equations().value(index);
    if (equation.text.isEmpty() == true) return;
    // Where it already is, or into the empty line at the end. Without one it
    // replaces the last equation, which the history has as well.
    const auto there = std::ranges::find_if(m_rows, [&equation](const EquationRow* row)
    {
        return row->edit()->text().trimmed() == equation.text;
    });
    EquationRow* target = there != m_rows.cend() ? *there : m_rows.constLast();
    remember(target);
    target->setShown(true);
    target->edit()->setText(equation.text);
    // With its values, except for letters that other equations have too.
    QStringList taken;
    for (const EquationRow* row : std::as_const(m_rows))
    {
        taken += row == target ? QStringList() : lettersIn(row);
    }
    for (auto it = equation.parameters.cbegin(); it != equation.parameters.cend(); ++it)
    {
        if (taken.contains(it.key()) == true) continue;
        m_parameters[it.key()].setValue(it.value());
        ParameterRow* row = parameterRow(it.key());
        if (row != nullptr)
        {
            row->setParameter(m_parameters.value(it.key()));
        }
    }
    updateParameterRows();
    target->setRemembered(entryOf(target));
    target->edit()->setFocus();
}

EquationRow* GraphingPage::addRow()
{
    // The first color no other equation has.
    int colorIndex = 0;
    const auto isUsed = [this](const int index)
    {
        return std::ranges::any_of(m_rows, [index](const EquationRow* row) { return row->colorIndex() == index; });
    };
    while (isUsed(colorIndex) == true)
    {
        ++colorIndex;
    }
    EquationRow* row = new EquationRow(colorIndex, m_side);
    m_rowLayout->addWidget(row);
    m_rows.append(row);
    connect(row->edit(), &QLineEdit::textChanged, this, &GraphingPage::refresh);
    connect(row->edit(), &QLineEdit::editingFinished, this, [this, row]() { remember(row); });
    connect(row->edit(), &QLineEdit::returnPressed, this, [this, row]()
    {
        updateParameterRows();
        // On to the next equation.
        const qsizetype next = m_rows.indexOf(row) + 1;
        if (next < m_rows.size())
        {
            m_rows.at(next)->edit()->setFocus();
        }
    });
    connect(row->visibilityButton(), &QAbstractButton::clicked, this, [this, row]()
    {
        row->setShown(row->isShown() == false);
        refresh();
    });
    connect(row->removeButton(), &QAbstractButton::clicked, this, [this, row]() { removeRow(row); });
    return row;
}

void GraphingPage::removeRow(EquationRow* row)
{
    remember(row);
    m_rows.removeOne(row);
    m_rowLayout->removeWidget(row);
    row->hide();
    row->deleteLater();
    refresh();
    setFocusProxy(m_rows.constLast()->edit());
    m_rows.constLast()->edit()->setFocus();
}

void GraphingPage::refresh()
{
    // There is always an empty line for the next equation.
    if (m_rows.isEmpty() == true
        || (m_rows.constLast()->edit()->text().trimmed().isEmpty() == false && m_rows.size() < MAX_EQUATIONS))
    {
        addRow();
    }
    QList<GraphView::Curve> curves;
    m_letters.clear();
    m_isTyping = false;
    for (EquationRow* row : std::as_const(m_rows))
    {
        const QString text = row->edit()->text();
        auto equation = GraphMath::Equation::parse(text, QLocale());
        const bool isLast = row == m_rows.constLast() && text.isEmpty() == true;
        row->removeButton()->setVisible(isLast == false);
        row->visibilityButton()->setVisible(isLast == false);
        if (equation.has_value() == true)
        {
            row->setError(QString());
            bool hasSliders = true;
            QMap<QString, double> values;
            for (const QString& letter : equation->parameters())
            {
                m_letters.append(letter);
                hasSliders = hasSliders == true && parameterRow(letter) != nullptr;
                values.insert(letter, m_parameters.value(letter).value);
                equation->setParameter(letter, values.value(letter));
            }
            if (row->isShown() == true && hasSliders == true)
            {
                const QString label = values.isEmpty() == true
                    ? text.trimmed() : QStringLiteral("%1   (%2)").arg(text.trimmed(), valuesText(values));
                curves.append({*equation, row->color(), label});
            }
            continue;
        }
        m_isTyping = m_isTyping == true || equation.error().kind != Expression::ParseErrorKind::Empty;
        switch (equation.error().kind)
        {
            case Expression::ParseErrorKind::Syntax:
                row->setError(tr("This is not an equation"));
                break;

            case Expression::ParseErrorKind::UnknownName:
                row->setError(tr("Unknown name: %1").arg(equation.error().detail));
                break;

            default:
                row->setError(QString()); // still being typed
                break;
        }
    }
    m_view->setCurves(curves);

    m_letters.removeDuplicates();
    m_letters.sort(Qt::CaseInsensitive);
    const bool needsMore = std::ranges::any_of(m_letters, [this](const QString& letter)
    {
        return parameterRow(letter) == nullptr;
    });
    if (needsMore == true || (m_isTyping == false && m_parameterRows.size() > m_letters.size()))
    {
        m_letterTimer->start();
    }
    else
    {
        m_letterTimer->stop();
    }
}

void GraphingPage::updateParameterRows()
{
    m_letterTimer->stop();
    bool isChanged = false;
    const QList<ParameterRow*> old = m_parameterRows;
    for (ParameterRow* row : old)
    {
        if (m_isTyping == true || m_letters.contains(row->name()) == true) continue;
        m_parameterRows.removeOne(row);
        m_parameterLayout->removeWidget(row);
        row->hide();
        row->deleteLater();
        isChanged = true;
    }
    for (const QString& letter : std::as_const(m_letters))
    {
        if (parameterRow(letter) != nullptr) continue;
        ParameterRow* row = new ParameterRow(letter, m_parameters[letter], m_side);
        connect(row, &ParameterRow::changed, this, [this, row]()
        {
            m_parameters[row->name()] = row->parameter();
            refresh();
        });
        connect(row, &ParameterRow::finished, m_historyTimer, qOverload<>(&QTimer::start));
        // In the order of the alphabet.
        const auto next = std::ranges::find_if(m_parameterRows, [&letter](const ParameterRow* other)
        {
            return other->name().compare(letter, Qt::CaseInsensitive) > 0;
        });
        const int index = static_cast<int>(next - m_parameterRows.begin());
        m_parameterRows.insert(index, row);
        m_parameterLayout->insertWidget(index, row);
        isChanged = true;
    }
    if (isChanged == true)
    {
        refresh();
    }
}

ParameterRow* GraphingPage::parameterRow(const QString& name) const
{
    const auto found = std::ranges::find_if(m_parameterRows, [&name](const ParameterRow* row)
    {
        return row->name() == name;
    });
    return found == m_parameterRows.cend() ? nullptr : *found;
}

// static
QStringList GraphingPage::lettersIn(const EquationRow* row)
{
    const auto equation = GraphMath::Equation::parse(row->edit()->text(), QLocale());
    return equation.has_value() == true ? equation->parameters() : QStringList();
}

HistoryStore::Equation GraphingPage::entryOf(const EquationRow* row) const
{
    HistoryStore::Equation entry;
    const auto equation = GraphMath::Equation::parse(row->edit()->text(), QLocale());
    if (equation.has_value() == false)
    {
        return entry;
    }
    entry.text = row->edit()->text().trimmed();
    for (const QString& letter : equation->parameters())
    {
        entry.parameters.insert(letter, m_parameters.value(letter).value);
    }
    return entry;
}

void GraphingPage::remember(EquationRow* row)
{
    const HistoryStore::Equation entry = entryOf(row);
    if (entry.text.isEmpty() == true || entry == row->remembered()) return;
    row->setRemembered(entry);
    HistoryStore::instance().addEquation(entry);
}

void GraphingPage::rememberAll()
{
    m_historyTimer->stop();
    for (EquationRow* row : std::as_const(m_rows))
    {
        remember(row);
    }
}

void GraphingPage::cycleAngleUnit()
{
    AppConfig& config = AppConfig::instance();
    switch (config.graphAngleUnit())
    {
        case AngleUnit::Radians:
            config.setGraphAngleUnit(AngleUnit::Degrees);
            break;

        case AngleUnit::Degrees:
            config.setGraphAngleUnit(AngleUnit::Gradians);
            break;

        case AngleUnit::Gradians:
            config.setGraphAngleUnit(AngleUnit::Radians);
            break;
    }
}

void GraphingPage::refreshSettings()
{
    const AngleUnit unit = AppConfig::instance().graphAngleUnit();
    switch (unit)
    {
        case AngleUnit::Radians:
            m_angleButton->setLabel(QStringLiteral("RAD"));
            m_angleButton->setName(tr("Angles in radians"));
            break;

        case AngleUnit::Degrees:
            m_angleButton->setLabel(QStringLiteral("DEG"));
            m_angleButton->setName(tr("Angles in degrees"));
            break;

        case AngleUnit::Gradians:
            m_angleButton->setLabel(QStringLiteral("GRAD"));
            m_angleButton->setName(tr("Angles in gradians"));
            break;
    }
    m_view->setAngleUnit(unit);
    m_view->setNumbersOnTop(AppConfig::instance().graphNumbersOnTop());
    m_view->setKeyPointsShown(AppConfig::instance().graphKeyPoints());
}

bool GraphingPage::isWide() const
{
    return width() >= WIDE_WIDTH;
}

int GraphingPage::sideWidth() const
{
    return isWide() == true ? qBound(SIDE_MIN_WIDTH, width() / SIDE_SHARE, SIDE_MAX_WIDTH)
                            : width() - 2 * PAGE_MARGIN;
}

int GraphingPage::sheetLeft() const
{
    return isWide() == true ? width() - sideWidth() - PAGE_MARGIN - PAGE_SPACING / 2 : 0;
}

void GraphingPage::resizeEvent(QResizeEvent* event)
{
    m_layout->setDirection(isWide() == true ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    m_side->setFixedWidth(sideWidth());
    CalcPage::resizeEvent(event);
}

void GraphingPage::hideEvent(QHideEvent* event)
{
    // Another mode, or the end of the app: also what is still being typed.
    rememberAll();
    CalcPage::hideEvent(event);
}
