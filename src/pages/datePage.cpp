#include "datePage.h"

#include <QCalendarWidget>
#include <QComboBox>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

#include "../localization.h"
#include "../math/dateDifference.h"

namespace
{
constexpr int PAGE_MARGIN      = 10;
constexpr int SECTION_SPACING  = 14;
constexpr int LABEL_SPACING    = 4;
constexpr int RESULT_TEXT_SIZE = 20;
constexpr int MAX_AMOUNT       = 999;
constexpr int MIN_FIELD_WIDTH  = 190;
// In a wider window the page is in the middle.
constexpr int MAX_WIDTH        = 480;

QLabel* createLabel(const QString& text)
{
    QLabel* label = new QLabel(text);
    label->setObjectName(QStringLiteral("secondary"));
    return label;
}

QLabel* createResult()
{
    QLabel* label = new QLabel;
    QFont font = label->font();
    font.setPixelSize(RESULT_TEXT_SIZE);
    font.setWeight(QFont::DemiBold);
    label->setFont(font);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

QDateEdit* createDateEdit(const QString& name)
{
    QDateEdit* edit = new QDateEdit(QDate::currentDate());
    edit->setCalendarPopup(true);
    const QLocale locale = Localization::instance().dateLocale();
    edit->setLocale(locale);
    edit->calendarWidget()->setLocale(locale);
    QString format = locale.dateFormat(QLocale::ShortFormat);
    if (format.contains(QLatin1String("yyyy")) == false)
    {
        format.replace(QLatin1String("yy"), QLatin1String("yyyy"));
    }
    edit->setDisplayFormat(format);
    edit->calendarWidget()->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    edit->setMinimumWidth(MIN_FIELD_WIDTH);
    edit->setAccessibleName(name);
    return edit;
}

// A label with its field under it.
void addField(QVBoxLayout* layout, const QString& text, QWidget* field)
{
    QVBoxLayout* group = new QVBoxLayout;
    group->setSpacing(LABEL_SPACING);
    group->addWidget(createLabel(text));
    group->addWidget(field);
    layout->addLayout(group);
}
} // namespace

DatePage::DatePage(QWidget* parent) : CalcPage(parent), m_task(new QComboBox), m_stack(new QStackedWidget)
{
    QHBoxLayout* page = new QHBoxLayout(this);
    page->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    QWidget* content = new QWidget;
    content->setMaximumWidth(MAX_WIDTH);
    page->addWidget(content);
    QVBoxLayout* layout = new QVBoxLayout(content);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(SECTION_SPACING);
    m_task->addItem(tr("Difference between dates"));
    m_task->addItem(tr("Add or subtract time"));
    m_task->setAccessibleName(tr("What to calculate"));
    layout->addWidget(m_task);
    m_stack->addWidget(createDifference());
    m_stack->addWidget(createMove());
    layout->addWidget(m_stack, 1);

    connect(m_task, &QComboBox::currentIndexChanged, this, [this](const int index)
    {
        m_stack->setCurrentIndex(index);
        refresh();
    });
    for (const QDateEdit* edit : {m_from, m_to, m_start})
    {
        connect(edit, &QDateEdit::dateChanged, this, &DatePage::refresh);
    }
    connect(m_direction, &QComboBox::currentIndexChanged, this, &DatePage::refresh);
    for (const QSpinBox* amount : {m_years, m_months, m_days})
    {
        connect(amount, &QSpinBox::valueChanged, this, &DatePage::refresh);
    }
    refresh();
}

QWidget* DatePage::createDifference()
{
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(SECTION_SPACING);
    //: The first of two dates.
    m_from = createDateEdit(tr("From"));
    //: The second of two dates.
    m_to = createDateEdit(tr("To"));
    addField(layout, tr("From"), m_from);
    addField(layout, tr("To"), m_to);

    QVBoxLayout* result = new QVBoxLayout;
    result->setSpacing(LABEL_SPACING);
    //: The time between two dates.
    result->addWidget(createLabel(tr("Difference")));
    m_difference = createResult();
    m_totalDays = createLabel(QString());
    result->addWidget(m_difference);
    result->addWidget(m_totalDays);
    layout->addLayout(result);
    layout->addStretch();
    return page;
}

QWidget* DatePage::createMove()
{
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(SECTION_SPACING);
    m_start = createDateEdit(tr("From"));
    addField(layout, tr("From"), m_start);
    m_direction = new QComboBox;
    //: Adds years, months and days to a date.
    m_direction->addItem(tr("Add"));
    //: Takes years, months and days off a date.
    m_direction->addItem(tr("Subtract"));
    m_direction->setAccessibleName(tr("Add or subtract"));
    layout->addWidget(m_direction);

    QHBoxLayout* amounts = new QHBoxLayout;
    const auto addAmount = [amounts](const QString& name)
    {
        QSpinBox* amount = new QSpinBox;
        amount->setRange(0, MAX_AMOUNT);
        amount->setAccessibleName(name);
        amount->setButtonSymbols(QAbstractSpinBox::NoButtons);
        QVBoxLayout* group = new QVBoxLayout;
        group->setSpacing(LABEL_SPACING);
        group->addWidget(createLabel(name));
        group->addWidget(amount);
        amounts->addLayout(group, 1);
        return amount;
    };
    m_years = addAmount(tr("Years"));
    m_months = addAmount(tr("Months"));
    m_days = addAmount(tr("Days"));
    layout->addLayout(amounts);

    QVBoxLayout* result = new QVBoxLayout;
    result->setSpacing(LABEL_SPACING);
    result->addWidget(createLabel(tr("Date")));
    m_moved = createResult();
    result->addWidget(m_moved);
    layout->addLayout(result);
    layout->addStretch();
    return page;
}

void DatePage::refresh()
{
    const DateDifference::Difference difference = DateDifference::between(m_from->date(), m_to->date());
    QStringList parts;
    if (difference.years > 0)
    {
        parts.append(difference.years == 1 ? tr("1 year") : tr("%n years", nullptr, difference.years));
    }
    if (difference.months > 0)
    {
        parts.append(difference.months == 1 ? tr("1 month") : tr("%n months", nullptr, difference.months));
    }
    if (difference.weeks > 0)
    {
        parts.append(difference.weeks == 1 ? tr("1 week") : tr("%n weeks", nullptr, difference.weeks));
    }
    if (difference.days > 0)
    {
        parts.append(difference.days == 1 ? tr("1 day") : tr("%n days", nullptr, difference.days));
    }
    const qint64 total = difference.totalDays;
    m_difference->setText(total == 0 ? tr("Same dates") : parts.join(tr(", ", "between the parts of a duration")));
    // The same again in days alone, unless that is what it says already.
    m_totalDays->setVisible(parts.size() > 1 || (total > 1 && difference.days == 0));
    m_totalDays->setText(tr("%L1 days").arg(total));

    const bool subtract = m_direction->currentIndex() == 1;
    const QDate moved = DateDifference::moved(m_start->date(), m_years->value(), m_months->value(), m_days->value(),
                                              subtract);
    m_moved->setText(moved.isValid() == true ? Localization::instance().dateLocale().toString(moved, QLocale::LongFormat)
                                             : tr("This date is out of range"));
    emit changed();
}

QString DatePage::resultText() const
{
    return m_task->currentIndex() == Difference ? m_difference->text() : m_moved->text();
}

std::any DatePage::state() const
{
    return State{m_task->currentIndex(), m_from->date(), m_to->date(), m_start->date(), m_direction->currentIndex(),
                 m_years->value(), m_months->value(), m_days->value()};
}

void DatePage::setState(const std::any& state)
{
    const State* saved = std::any_cast<State>(&state);
    if (saved == nullptr) return;
    m_task->setCurrentIndex(saved->task);
    m_from->setDate(saved->from);
    m_to->setDate(saved->to);
    m_start->setDate(saved->start);
    m_direction->setCurrentIndex(saved->direction);
    m_years->setValue(saved->years);
    m_months->setValue(saved->months);
    m_days->setValue(saved->days);
}
