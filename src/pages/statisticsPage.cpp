#include "statisticsPage.h"

#include <QApplication>
#include <QClipboard>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

#include "../appConfig.h"
#include "../math/numberFormat.h"
#include "../math/statistics.h"
#include "../widgets/numpadPoint.h"
#include "../widgets/recordList.h"

namespace
{
constexpr int PAGE_MARGIN     = 10;
constexpr int PAGE_SPACING    = 8;
constexpr int RESULT_SPACING  = 5;
constexpr int DATA_TEXT_SIZE  = 15;
constexpr int MIN_LIST_HEIGHT = 90;
constexpr int MAX_UNDO_STEPS  = 100;
// From this width on the results are beside the numbers.
constexpr int WIDE_WIDTH        = 560;
constexpr double RESULTS_SHARE  = 0.42;
constexpr int RESULTS_MIN_WIDTH = 270;
constexpr int COLUMN_SPACING    = 24;
// In a wider window the page is in the middle.
constexpr int MAX_WIDTH         = 1000;
// More rows than this would make the list slow, and nobody reads them.
constexpr int MAX_ROWS_SHOWN  = 500;

QString shown(const std::optional<Number>& value, const CalcPage* page)
{
    return value.has_value() == true ? page->formatted(*value) : QStringLiteral("—");
}
} // namespace

StatisticsPage::StatisticsPage(QWidget* parent)
    : CalcPage(parent), m_layout(new QBoxLayout(QBoxLayout::TopToBottom, this)), m_side(new QWidget(this)),
      m_edit(new QLineEdit(this)), m_add(new QPushButton(this)),
      m_error(new QLabel(this)),
      m_list(new RecordList(tr("The numbers you add are listed here."),
                            {{QStringLiteral("@trash3"), tr("Remove")}}, this)),
      m_clear(new QPushButton(tr("Clear"), this)), m_copy(new QPushButton(tr("Copy results"), this))
{
    QVBoxLayout* layout = new QVBoxLayout;
    layout->setSpacing(PAGE_SPACING);
    m_layout->addLayout(layout, 1);

    QHBoxLayout* entry = new QHBoxLayout;
    m_edit->setPlaceholderText(tr("One or more numbers"));
    m_edit->setAccessibleName(tr("Numbers to add"));
    new NumpadPoint(m_edit);
    m_edit->setToolTip(tr("Separate several numbers with spaces, or paste a column of a spreadsheet."));
    //: Puts the numbers typed beside it on the list.
    m_add->setText(tr("Add"));
    m_add->setObjectName(QStringLiteral("primary"));
    entry->addWidget(m_edit, 1);
    entry->addWidget(m_add);
    layout->addLayout(entry);
    m_error->setObjectName(QStringLiteral("error"));
    m_error->setWordWrap(true);
    m_error->hide();
    layout->addWidget(m_error);

    m_list->setTextSize(DATA_TEXT_SIZE);
    m_list->setMinimumHeight(MIN_LIST_HEIGHT);
    layout->addWidget(m_list, 1);

    QVBoxLayout* side = new QVBoxLayout(m_side);
    side->setContentsMargins(0, 0, 0, 0);
    side->setSpacing(PAGE_SPACING);
    m_layout->addWidget(m_side);
    QGridLayout* results = new QGridLayout;
    results->setVerticalSpacing(RESULT_SPACING);
    results->setColumnStretch(0, 1);
    for (int row = 0; row < Rows; ++row)
    {
        QLabel* name = new QLabel(this);
        name->setObjectName(QStringLiteral("secondary"));
        name->setWordWrap(true);
        QLabel* value = new QLabel(this);
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        // The number itself reads from left to right in every language.
        value->setAlignment(isRightToLeft() == true ? Qt::AlignLeft : Qt::AlignRight);
        value->setLayoutDirection(Qt::LeftToRight);
        results->addWidget(name, row, 0);
        results->addWidget(value, row, 1);
        m_names.append(name);
        m_results.append(value);
    }
    m_names[Count]->setText(tr("Count"));
    m_names[Sum]->setText(tr("Sum"));
    //: The arithmetic mean, the average.
    m_names[Mean]->setText(tr("Mean"));
    m_names[Median]->setText(tr("Median"));
    m_names[Minimum]->setText(tr("Minimum"));
    m_names[Maximum]->setText(tr("Maximum"));
    m_names[SampleDeviation]->setText(tr("Standard deviation (sample)"));
    m_names[PopulationDeviation]->setText(tr("Standard deviation (population)"));
    m_names[SumOfSquares]->setText(tr("Sum of squares"));
    side->addLayout(results);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(m_clear);
    buttons->addStretch();
    buttons->addWidget(m_copy);
    side->addLayout(buttons);
    side->addStretch();

    setFocusProxy(m_edit);
    m_edit->installEventFilter(this);
    connect(m_edit, &QLineEdit::textChanged, m_error, &QWidget::hide);
    connect(m_add, &QPushButton::clicked, this, &StatisticsPage::add);
    connect(m_clear, &QPushButton::clicked, this, [this]() { setData({}); });
    connect(m_copy, &QPushButton::clicked, this, &StatisticsPage::copySummary);
    connect(m_list, &RecordList::actionTriggered, this, [this](const int index, int)
    {
        QList<Number> data = m_data;
        data.removeAt(data.size() - 1 - index); // the newest is at the top
        setData(data);
    });
    connect(&AppConfig::instance(), &AppConfig::changed, this, &StatisticsPage::refresh);
    refresh();
}

void StatisticsPage::add()
{
    const auto numbers = Statistics::parseList(m_edit->text(), QLocale());
    if (numbers.has_value() == false)
    {
        m_error->setText(tr("“%1” is not a number.").arg(numbers.error()));
        m_error->show();
        return;
    }
    if (numbers->isEmpty() == true) return;
    setData(m_data + *numbers);
    m_edit->clear();
    m_edit->setFocus();
}

void StatisticsPage::paste(const QString& text)
{
    m_edit->insert(text.simplified());
    m_edit->setFocus();
}

void StatisticsPage::setData(const QList<Number>& data)
{
    m_undo.append(m_data);
    if (m_undo.size() > MAX_UNDO_STEPS)
    {
        m_undo.removeFirst();
    }
    m_redo.clear();
    m_data = data;
    refresh();
}

void StatisticsPage::undo()
{
    if (canUndo() == false) return;
    m_redo.append(m_data);
    m_data = m_undo.takeLast();
    refresh();
}

void StatisticsPage::redo()
{
    if (canRedo() == false) return;
    m_undo.append(m_data);
    m_data = m_redo.takeLast();
    refresh();
}

std::any StatisticsPage::state() const
{
    return State{m_edit->text(), m_data, m_undo, m_redo};
}

void StatisticsPage::setState(const std::any& state)
{
    const State* saved = std::any_cast<State>(&state);
    if (saved == nullptr) return;
    m_edit->setText(saved->text);
    m_data = saved->data;
    m_undo = saved->undo;
    m_redo = saved->redo;
    refresh();
}

void StatisticsPage::copySummary() const
{
    QStringList lines;
    for (int row = 0; row < Rows; ++row)
    {
        // With a tab, so a spreadsheet takes it as two columns.
        lines.append(m_names.at(row)->text() + QLatin1Char('\t') + m_results.at(row)->text());
    }
    QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
}

void StatisticsPage::refresh()
{
    QList<RecordList::Record> records;
    for (qsizetype i = m_data.size() - 1; i >= 0 && records.size() < MAX_ROWS_SHOWN; --i)
    {
        records.append({QString(), formatted(m_data.at(i))});
    }
    m_list->setRecords(records);
    m_clear->setEnabled(m_data.isEmpty() == false);
    m_copy->setEnabled(m_data.isEmpty() == false);

    const auto summary = Statistics::summarize(m_data);
    if (summary.has_value() == false)
    {
        for (QLabel* result : std::as_const(m_results))
        {
            result->setText(errorText(summary.error()));
        }
        arrange();
        emit changed();
        return;
    }
    m_results[Count]->setText(QLocale().toString(summary->count));
    m_results[Sum]->setText(formatted(summary->sum));
    m_results[Mean]->setText(shown(summary->mean, this));
    m_results[Median]->setText(shown(summary->median, this));
    m_results[Minimum]->setText(shown(summary->minimum, this));
    m_results[Maximum]->setText(shown(summary->maximum, this));
    m_results[SampleDeviation]->setText(shown(summary->sampleDeviation, this));
    m_results[PopulationDeviation]->setText(shown(summary->populationDeviation, this));
    m_results[SumOfSquares]->setText(formatted(summary->sumOfSquares));
    arrange();
    emit changed();
}

bool StatisticsPage::eventFilter(QObject* watched, QEvent* event)
{
    // The field would type an equals sign, which is part of no number.
    if (event->type() == QEvent::KeyPress && static_cast<QKeyEvent*>(event)->key() == Qt::Key_Equal)
    {
        event->ignore(); // goes on to the page
        return true;
    }
    return CalcPage::eventFilter(watched, event);
}

bool StatisticsPage::handleKey(const QKeyEvent* event)
{
    if ((event->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) != 0) return false;
    switch (event->key())
    {
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Equal:
            add();
            return true;

        case Qt::Key_Escape:
            m_edit->selectAll();
            m_edit->del(); // unlike clear(), this can be undone
            m_edit->setFocus();
            return true;

        case Qt::Key_Backspace:
            m_edit->backspace();
            m_edit->setFocus();
            return true;

        default:
            break;
    }
    if (event->text().isEmpty() == true || event->text().at(0).isPrint() == false) return false;
    m_edit->insert(NumpadPoint::textOf(event));
    m_edit->setFocus();
    return true;
}

void StatisticsPage::arrange()
{
    const bool wide = width() >= WIDE_WIDTH;
    const int contentWidth = qMin(width() - 2 * PAGE_MARGIN, MAX_WIDTH);
    const int margin = (width() - contentWidth) / 2;
    m_layout->setContentsMargins(margin, 0, margin, PAGE_MARGIN);
    m_layout->setDirection(wide == true ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    m_layout->setSpacing(wide == true ? COLUMN_SPACING : PAGE_SPACING);
    // Long words and numbers get more room than the results' share of the page.
    const int resultsWidth =
        std::max({RESULTS_MIN_WIDTH, qRound(contentWidth * RESULTS_SHARE), m_side->layout()->minimumSize().width()});
    m_side->setFixedWidth(wide == true ? resultsWidth : contentWidth);
}

void StatisticsPage::resizeEvent(QResizeEvent* event)
{
    arrange();
    CalcPage::resizeEvent(event);
}
