#include "sidePanel.h"

#include <QHBoxLayout>
#include <QKeySequence>
#include <QPainter>
#include <QVBoxLayout>

#include "../appConfig.h"
#include "../historyStore.h"
#include "../pages/calcPage.h"
#include "../themeManager.h"
#include "calcButton.h"
#include "recordList.h"

namespace
{
constexpr int PANEL_MARGIN = 6;
constexpr int TAB_LABEL_SIZE = 14;
constexpr qreal SHEET_RADIUS = 8.0;

// The buttons on each number in the memory, in the order they are shown.
enum MemoryAction { RemoveAction, AddAction, SubtractAction };
} // namespace

SidePanel::SidePanel(QWidget* parent)
    : QWidget(parent), m_historyTab(new CalcButton(tr("History"), CalcButton::Role::Subtle, QString(), this)),
      m_memoryTab(new CalcButton(tr("Memory"), CalcButton::Role::Subtle, QString(), this)),
      m_history(new RecordList(tr("There's no history yet."), {{QStringLiteral("@trash3"), tr("Delete")}}, this)),
      m_memory(new RecordList(tr("There's nothing saved in memory."),
                              {{QStringLiteral("MC"), tr("Clear memory item")},
                               {QStringLiteral("M+"), tr("Add to memory item")},
                               {QStringLiteral("M−"), tr("Subtract from memory item")}}, this)),
      m_clear(new CalcButton(QStringLiteral("@trash3"), CalcButton::Role::Subtle, QString(), this))
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(PANEL_MARGIN, PANEL_MARGIN, PANEL_MARGIN, PANEL_MARGIN);
    QHBoxLayout* tabs = new QHBoxLayout;
    for (CalcButton* tab : {m_historyTab, m_memoryTab})
    {
        tab->setCheckable(true);
        tab->setLabelSize(TAB_LABEL_SIZE);
        tab->setBold(true);
        tabs->addWidget(tab);
    }
    tabs->addStretch();
    layout->addLayout(tabs);
    layout->addWidget(m_history, 1);
    layout->addWidget(m_memory, 1);
    layout->addWidget(m_clear, 0, Qt::AlignRight);

    connect(m_historyTab, &QAbstractButton::clicked, this, [this]() { showTab(Tab::History); });
    connect(m_memoryTab, &QAbstractButton::clicked, this, [this]() { showTab(Tab::Memory); });
    connect(m_clear, &QAbstractButton::clicked, this, &SidePanel::clearCurrent);

    connect(m_history, &RecordList::chosen, this, [this](const int index)
    {
        if (m_page == nullptr) return;
        m_page->restoreHistory(index);
        emit chosen();
    });
    connect(m_history, &RecordList::actionTriggered, this, [](const int index, int)
    {
        HistoryStore::instance().remove(index);
    });
    connect(m_memory, &RecordList::chosen, this, [this](const int index)
    {
        if (m_page == nullptr) return;
        m_page->recallMemory(index);
        emit chosen();
    });
    connect(m_memory, &RecordList::actionTriggered, this, [this](const int index, const int action)
    {
        if (m_page == nullptr) return;
        switch (action)
        {
            case RemoveAction:
                m_page->removeMemory(index);
                break;

            case AddAction:
                m_page->addToMemory(index);
                break;

            case SubtractAction:
                m_page->subtractFromMemory(index);
                break;

            default:
                break;
        }
    });
    connect(&HistoryStore::instance(), &HistoryStore::changed, this, &SidePanel::refreshHistory);
    // The number of decimal places shown.
    connect(&AppConfig::instance(), &AppConfig::changed, this, [this]()
    {
        refreshHistory();
        refreshMemory();
    });
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, qOverload<>(&QWidget::update));
    showTab(Tab::History);
}

void SidePanel::setPage(CalcPage* page)
{
    if (m_page != nullptr)
    {
        disconnect(m_page, nullptr, this, nullptr);
    }
    m_page = page;
    if (page == nullptr) return;
    const bool hadHistoryTab = m_tab == Tab::History;
    connect(page, &CalcPage::memoryChanged, this, &SidePanel::refreshMemory);
    m_historyTab->setVisible(page->usesHistory());
    m_memoryTab->setVisible(page->usesMemory());
    if (page->usesHistory() == false)
    {
        showTab(Tab::Memory);
    }
    else if (page->usesMemory() == false || m_lostHistory == true)
    {
        showTab(Tab::History);
    }
    m_lostHistory = page->usesHistory() == false && (hadHistoryTab == true || m_lostHistory == true);
    refreshHistory();
    refreshMemory();
}

void SidePanel::showTab(const Tab tab)
{
    m_tab = tab;
    m_historyTab->setChecked(tab == Tab::History);
    m_memoryTab->setChecked(tab == Tab::Memory);
    m_history->setVisible(tab == Tab::History);
    m_memory->setVisible(tab == Tab::Memory);
    const bool isHistory = tab == Tab::History;
    const QKeySequence shortcut(isHistory == true ? Qt::CTRL | Qt::SHIFT | Qt::Key_D : Qt::CTRL | Qt::Key_L);
    m_clear->setName(isHistory == true ? tr("Clear all history") : tr("Clear all memory"),
                     shortcut.toString(QKeySequence::NativeText));
    refreshHistory();
    refreshMemory();
}

void SidePanel::setSheet(const bool sheet)
{
    m_sheet = sheet;
    update();
}

void SidePanel::refreshHistory()
{
    // Not worth the work while nobody sees it; showEvent() catches up.
    if (isVisible() == false || m_page == nullptr || m_tab != Tab::History) return;
    QList<RecordList::Record> records;
    for (const HistoryStore::Entry& entry : HistoryStore::instance().entries())
    {
        records.append({entry.expression, m_page->formatted(entry.result)});
    }
    m_history->setRecords(records);
    m_clear->setVisible(records.isEmpty() == false);
}

void SidePanel::refreshMemory()
{
    if (isVisible() == false || m_page == nullptr || m_tab != Tab::Memory) return;
    QList<RecordList::Record> records;
    for (const QString& text : m_page->memoryTexts())
    {
        records.append({QString(), text});
    }
    m_memory->setRecords(records);
    m_clear->setVisible(records.isEmpty() == false);
}

void SidePanel::clearCurrent()
{
    if (m_tab == Tab::History)
    {
        HistoryStore::instance().clear();
    }
    else if (m_page != nullptr)
    {
        m_page->clearMemory();
    }
}

void SidePanel::paintEvent(QPaintEvent*)
{
    if (m_sheet == false) return;
    const ThemeColors& colors = ThemeManager::instance().colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(colors.border);
    painter.setBrush(colors.sheet);
    // The lower corners are below the window's edge.
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, SHEET_RADIUS), SHEET_RADIUS, SHEET_RADIUS);
}

void SidePanel::showEvent(QShowEvent* event)
{
    refreshHistory();
    refreshMemory();
    QWidget::showEvent(event);
}
