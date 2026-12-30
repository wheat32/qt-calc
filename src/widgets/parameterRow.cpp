#include "parameterRow.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QVBoxLayout>
#include <QWheelEvent>

#include "../math/graphMath.h"
#include "calcButton.h"
#include "numberField.h"

namespace
{
constexpr int ROW_SPACING = 6;
constexpr int ROW_INDENT  = 10; // below the equations' texts
constexpr int VALUE_WIDTH = 76;
constexpr int HEADING_SIZE = 12;
constexpr int PAGE_STEPS  = 10;
constexpr int HANDLE_WIDTH = 14; // as in style.qss
} // namespace

// A slider that goes where it is clicked.
class ParameterSlider : public QSlider
{
public:
    explicit ParameterSlider(QWidget* parent) : QSlider(Qt::Horizontal, parent)
    {
        setPageStep(PAGE_STEPS);
        setLayoutDirection(Qt::LeftToRight);
    }

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton)
        {
            const int place = qRound(event->position().x()) - HANDLE_WIDTH / 2;
            setValue(QStyle::sliderValueFromPosition(minimum(), maximum(), place, width() - HANDLE_WIDTH));
        }
        QSlider::mousePressEvent(event); // takes hold of the handle, which is there now
    }

    void wheelEvent(QWheelEvent* event) override
    {
        event->ignore(); // scrolls the list
    }
};

ParameterRow::ParameterRow(const QString& name, const GraphParameter& parameter, QWidget* parent)
    : QWidget(parent), m_name(name), m_parameter(parameter), m_value(new NumberField(this)),
      m_slider(new ParameterSlider(this))
{
    setLayoutDirection(Qt::LeftToRight); // as the equations
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(ROW_INDENT, 0, 0, 0);
    layout->setSpacing(ROW_SPACING);
    QHBoxLayout* line = new QHBoxLayout;
    line->setSpacing(ROW_SPACING);
    line->addWidget(new QLabel(name + QStringLiteral(" ="), this));
    m_value->setFixedWidth(VALUE_WIDTH);
    m_value->setAccessibleName(name);
    line->addWidget(m_value);
    m_slider->setAccessibleName(name);
    line->addWidget(m_slider, 1);
    //: %1 is a letter in an equation. The button shows from where to where its slider goes.
    CalcButton* rangeButton = new CalcButton(QStringLiteral("@chevron-down"), CalcButton::Role::Subtle,
                                             tr("Range of %1").arg(name), this);
    rangeButton->setCheckable(true);
    line->addWidget(rangeButton);
    layout->addLayout(line);
    QWidget* range = new QWidget(this);
    createRange(range);
    range->hide();
    layout->addWidget(range);

    connect(rangeButton, &QAbstractButton::toggled, range, &QWidget::setVisible);
    connect(m_slider, &QSlider::valueChanged, this, [this](const int position)
    {
        m_parameter.moveTo(position);
        refresh();
        emit changed();
        if (m_slider->isSliderDown() == false)
        {
            emit finished(); // moved with the keyboard
        }
    });
    connect(m_slider, &QSlider::sliderReleased, this, &ParameterRow::finished);
    connect(m_value, &QLineEdit::textEdited, this, [this](const QString& text)
    {
        const std::optional<double> value = GraphMath::numberFrom(text, QLocale());
        NumberField::setValid(m_value, value.has_value());
        if (value.has_value() == false) return;
        m_parameter.setValue(*value);
        refresh();
        emit changed();
    });
    connect(m_value, &QLineEdit::editingFinished, this, [this]()
    {
        if (m_value->isModified() == false) return;
        m_value->setModified(false);
        refresh();
        emit finished();
    });
    refresh();
}

void ParameterRow::createRange(QWidget* range)
{
    QGridLayout* layout = new QGridLayout(range);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setHorizontalSpacing(ROW_SPACING);
    layout->setVerticalSpacing(1);
    int column = 0;
    const auto add = [this, range, layout, &column](const QString& heading, void (ParameterRow::*read)())
    {
        QLabel* label = new QLabel(heading, range);
        label->setObjectName(QStringLiteral("secondary"));
        QFont headingFont = label->font();
        headingFont.setPixelSize(HEADING_SIZE);
        label->setFont(headingFont);
        // Long texts must not make the list wider.
        label->setWordWrap(true);
        label->setAlignment(Qt::AlignLeft | Qt::AlignAbsolute); // over the number, in every language
        QSizePolicy policy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        policy.setHeightForWidth(true);
        label->setSizePolicy(policy);
        NumberField* field = new NumberField(range);
        field->setMinimumWidth(1);
        field->setAccessibleName(QStringLiteral("%1 (%2)").arg(heading, m_name));
        layout->addWidget(label, 0, column, Qt::AlignBottom);
        layout->addWidget(field, 1, column);
        layout->setColumnStretch(column, 1);
        ++column;
        connect(field, &QLineEdit::textEdited, this, read);
        connect(field, &QLineEdit::editingFinished, this, [this, field]()
        {
            if (field->isModified() == false) return;
            field->setModified(false);
            refresh();
            emit finished();
        });
        return field;
    };
    m_minimum = add(tr("Minimum"), &ParameterRow::readRange);
    //: By how much a slider changes its value: 0.1 for 1, 1.1, 1.2 and so on.
    m_step = add(tr("Step"), &ParameterRow::readStep);
    m_maximum = add(tr("Maximum"), &ParameterRow::readRange);
}

void ParameterRow::readRange()
{
    const std::optional<double> minimum = GraphMath::numberFrom(m_minimum->text(), QLocale());
    const std::optional<double> maximum = GraphMath::numberFrom(m_maximum->text(), QLocale());
    const bool isRange = minimum.has_value() == true && maximum.has_value() == true && *minimum < *maximum;
    NumberField::setValid(m_minimum, isRange);
    NumberField::setValid(m_maximum, isRange);
    if (isRange == false) return;
    m_parameter.setRange(*minimum, *maximum);
    refresh();
    emit changed();
}

void ParameterRow::readStep()
{
    const std::optional<double> step = GraphMath::numberFrom(m_step->text(), QLocale());
    const bool isStep = step.has_value() == true && *step > 0.0 && *step <= m_parameter.maximum - m_parameter.minimum;
    NumberField::setValid(m_step, isStep);
    if (isStep == false) return;
    m_parameter.setStep(*step);
    refresh();
    emit changed();
}

void ParameterRow::setParameter(const GraphParameter& parameter)
{
    m_parameter = parameter;
    refresh();
}

void ParameterRow::refresh()
{
    const QSignalBlocker blocker(m_slider);
    m_slider->setRange(0, m_parameter.positions());
    m_slider->setValue(m_parameter.position());
    const auto show = [](NumberField* field, const double value)
    {
        if (field->hasFocus() == true && field->isModified() == true) return;
        const QString text = GraphMath::textOf(value, QLocale());
        if (field->text() != text)
        {
            field->setText(text);
            field->setCursorPosition(0);
        }
        NumberField::setValid(field, true);
    };
    show(m_value, m_parameter.value);
    show(m_minimum, m_parameter.minimum);
    show(m_step, m_parameter.step);
    show(m_maximum, m_parameter.maximum);
}
