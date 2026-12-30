#include "graphPanels.h"

#include <QGridLayout>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QVBoxLayout>

#include <cmath>

#include "../math/graphMath.h"
#include "calcButton.h"
#include "graphView.h"
#include "numberField.h"

namespace
{
constexpr int PANEL_MARGIN  = 6;
constexpr int PANEL_SPACING = 6;
constexpr int FIELD_WIDTH   = 96;
constexpr int BUTTON_TEXT_SIZE = 14;
constexpr double DECIMAL = 10.0;

// A place on an axis, without the digits that make less than a tenth of a
// pixel. `pixel` is the size of one in the graph.
double rounded(const double value, const double pixel)
{
    const double step = std::pow(DECIMAL, std::floor(std::log10(pixel)) - 1.0);
    return std::round(value / step) * step;
}
} // namespace

ViewRangePanel::ViewRangePanel(GraphView* view)
    : m_view(view), m_left(new NumberField(this)), m_right(new NumberField(this)), m_bottom(new NumberField(this)),
      m_top(new NumberField(this))
{
    setLayoutDirection(Qt::LeftToRight); // from the smaller to the larger number, in every language
    QGridLayout* layout = new QGridLayout(this);
    layout->setContentsMargins(PANEL_MARGIN, PANEL_MARGIN, PANEL_MARGIN, PANEL_MARGIN);
    layout->setSpacing(PANEL_SPACING);
    const QStringList headings = {tr("Minimum"), tr("Maximum")};
    for (int column = 0; column < headings.size(); ++column)
    {
        QLabel* heading = new QLabel(headings.at(column), this);
        heading->setObjectName(QStringLiteral("secondary"));
        heading->setAlignment(Qt::AlignLeft | Qt::AlignAbsolute); // over the numbers, in every language
        layout->addWidget(heading, 0, column + 1);
    }
    const auto addLine = [this, layout, &headings](const int row, const QString& axis, QLineEdit* from, QLineEdit* to)
    {
        layout->addWidget(new QLabel(axis, this), row, 0);
        layout->addWidget(from, row, 1);
        layout->addWidget(to, row, 2);
        from->setAccessibleName(QStringLiteral("%1 (%2)").arg(headings.constFirst(), axis));
        to->setAccessibleName(QStringLiteral("%1 (%2)").arg(headings.constLast(), axis));
    };
    addLine(1, QStringLiteral("x"), m_left, m_right);
    addLine(2, QStringLiteral("y"), m_bottom, m_top);

    const QRectF area = view->visibleArea();
    const double pixelX = area.width() / view->width();
    const double pixelY = area.height() / view->height();
    m_left->setText(GraphMath::textOf(rounded(area.left(), pixelX), QLocale()));
    m_right->setText(GraphMath::textOf(rounded(area.right(), pixelX), QLocale()));
    m_bottom->setText(GraphMath::textOf(rounded(area.top(), pixelY), QLocale()));
    m_top->setText(GraphMath::textOf(rounded(area.bottom(), pixelY), QLocale()));
    for (QLineEdit* field : {m_left, m_right, m_bottom, m_top})
    {
        field->setMinimumWidth(FIELD_WIDTH);
        field->setCursorPosition(0);
        // Only what the user types: the texts above are rounded.
        connect(field, &QLineEdit::textEdited, this, &ViewRangePanel::apply);
        connect(field, &QLineEdit::returnPressed, this, &ViewRangePanel::done);
    }
    setFocusProxy(m_left);
    m_left->selectAll();
}

void ViewRangePanel::apply()
{
    const auto read = [](QLineEdit* from, QLineEdit* to) -> std::optional<std::pair<double, double>>
    {
        const std::optional<double> first = GraphMath::numberFrom(from->text(), QLocale());
        const std::optional<double> second = GraphMath::numberFrom(to->text(), QLocale());
        const bool isRange = first.has_value() == true && second.has_value() == true && *first < *second;
        NumberField::setValid(from, isRange == true || (first.has_value() == true && second.has_value() == false));
        NumberField::setValid(to, isRange == true || (second.has_value() == true && first.has_value() == false));
        if (isRange == false)
        {
            return std::nullopt;
        }
        return std::pair(*first, *second);
    };
    const auto across = read(m_left, m_right);
    const auto up = read(m_bottom, m_top);
    // Each axis on its own, and only the one that was changed: the other one's
    // texts are rounded.
    QRectF area = m_view->visibleArea();
    if (across.has_value() == true && (m_left->isModified() == true || m_right->isModified() == true))
    {
        area.setLeft(across->first);
        area.setRight(across->second);
    }
    if (up.has_value() == true && (m_bottom->isModified() == true || m_top->isModified() == true))
    {
        area.setTop(up->first);
        area.setBottom(up->second);
    }
    m_view->setVisibleArea(area);
}

PicturePanel::PicturePanel(QWidget* parent) : QWidget(parent)
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    const auto add = [this, layout](const QString& text, const QKeySequence& shortcut, void (PicturePanel::*chosen)())
    {
        CalcButton* button = new CalcButton(text, CalcButton::Role::Subtle, QString(), this);
        button->setName(text, shortcut.toString(QKeySequence::NativeText));
        button->setLabelSize(BUTTON_TEXT_SIZE);
        button->setLeftAligned(true);
        layout->addWidget(button);
        connect(button, &QAbstractButton::clicked, this, [this, chosen]()
        {
            emit (this->*chosen)();
            emit done();
        });
    };
    add(tr("Copy picture"), QKeySequence(QKeySequence::Copy), &PicturePanel::copyChosen);
    add(tr("Save picture"), QKeySequence(Qt::CTRL | Qt::Key_S), &PicturePanel::saveChosen);
}
