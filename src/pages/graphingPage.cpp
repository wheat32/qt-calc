#include "graphingPage.h"

#include <QCoreApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>

#include "../appConfig.h"
#include "../keyboardInput.h"
#include "../themeManager.h"
#include "../widgets/calcButton.h"
#include "../widgets/graphView.h"
#include "../widgets/numpadPoint.h"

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

// Easy to tell apart, on dark and on light.
constexpr QColor DARK_CURVE_COLORS[] = {
    QColor(0x60, 0xa5, 0xfa), QColor(0xf8, 0x71, 0x71), QColor(0x4a, 0xde, 0x80), QColor(0xfb, 0xbf, 0x24),
    QColor(0xc0, 0x84, 0xfc), QColor(0x2d, 0xd4, 0xbf),
};
constexpr QColor LIGHT_CURVE_COLORS[] = {
    QColor(0x1d, 0x4e, 0xd8), QColor(0xc8, 0x1e, 0x1e), QColor(0x15, 0x80, 0x3d), QColor(0xb4, 0x53, 0x09),
    QColor(0x7e, 0x22, 0xce), QColor(0x0f, 0x76, 0x6e),
};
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
    QLineEdit* m_edit;
    CalcButton* m_visibility;
    CalcButton* m_remove;
    QLabel* m_error;
};

GraphingPage::GraphingPage(QWidget* parent)
    : CalcPage(parent), m_view(new GraphView(this)),
      m_angleButton(new CalcButton(QStringLiteral("RAD"), CalcButton::Role::Subtle, QString(), this)),
      m_side(new QWidget(this)), m_layout(new QBoxLayout(QBoxLayout::TopToBottom, this))
{
    m_layout->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    m_layout->setSpacing(PAGE_SPACING);
    m_layout->addWidget(m_view, GRAPH_STRETCH);
    m_layout->addWidget(m_side, LIST_STRETCH);

    QVBoxLayout* side = new QVBoxLayout(m_side);
    side->setContentsMargins(0, 0, 0, 0);
    side->setSpacing(PAGE_SPACING);
    QHBoxLayout* toolbar = new QHBoxLayout;
    QLabel* hint = new QLabel(tr("Such as y = x^2 or x^2 + y^2 = 9"), m_side);
    hint->setObjectName(QStringLiteral("secondary"));
    hint->setWordWrap(true);
    toolbar->addWidget(hint, 1);
    toolbar->addWidget(m_angleButton);
    side->addLayout(toolbar);
    QWidget* rows = new QWidget;
    m_rowLayout = new QVBoxLayout(rows);
    m_rowLayout->setContentsMargins(0, 0, 0, 0);
    m_rowLayout->setSpacing(PAGE_SPACING);
    m_rowLayout->addStretch();
    QScrollArea* scroll = new QScrollArea(m_side);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(rows);
    side->addWidget(scroll, 1);
    m_side->setMinimumHeight(MIN_LIST_HEIGHT);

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
    m_view->setSection(saved->section);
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
    m_rowLayout->insertWidget(m_rowLayout->count() - 1, row);
    m_rows.append(row);
    connect(row->edit(), &QLineEdit::textChanged, this, &GraphingPage::refresh);
    connect(row->edit(), &QLineEdit::returnPressed, this, [this, row]()
    {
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
    for (EquationRow* row : std::as_const(m_rows))
    {
        const auto equation = GraphMath::Equation::parse(row->edit()->text(), QLocale());
        const bool isLast = row == m_rows.constLast() && row->edit()->text().isEmpty() == true;
        row->removeButton()->setVisible(isLast == false);
        row->visibilityButton()->setVisible(isLast == false);
        if (equation.has_value() == true)
        {
            row->setError(QString());
            if (row->isShown() == true)
            {
                curves.append({*equation, row->color()});
            }
            continue;
        }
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
}

void GraphingPage::resizeEvent(QResizeEvent* event)
{
    const bool wide = width() >= WIDE_WIDTH;
    m_layout->setDirection(wide == true ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    m_side->setFixedWidth(wide == true ? qBound(SIDE_MIN_WIDTH, width() / SIDE_SHARE, SIDE_MAX_WIDTH)
                                       : width() - 2 * PAGE_MARGIN);
    CalcPage::resizeEvent(event);
}
