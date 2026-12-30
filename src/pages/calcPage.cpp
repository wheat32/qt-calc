#include "calcPage.h"

#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QMenu>

#include "../appConfig.h"
#include "../historyStore.h"
#include "../math/numberFormat.h"
#include "../widgets/calcButton.h"

namespace
{
QString nativeText(const QKeySequence& sequence)
{
    return sequence.toString(QKeySequence::NativeText);
}
} // namespace

CalcPage::CalcPage(QWidget* parent) : QWidget(parent)
{
    // So a click beside the buttons brings the keyboard back to the page.
    setFocusPolicy(Qt::StrongFocus);
}

bool CalcPage::handleKey(const QKeyEvent*)
{
    return false;
}

void CalcPage::paste(const QString&) {}
void CalcPage::restoreHistory(int) {}
void CalcPage::recallMemory(int) {}
void CalcPage::addToMemory(int) {}
void CalcPage::subtractFromMemory(int) {}
void CalcPage::removeMemory(int) {}
void CalcPage::setState(const std::any&) {}

QList<RecordList::Record> CalcPage::historyRecords() const
{
    QList<RecordList::Record> records;
    for (const HistoryStore::Entry& entry : HistoryStore::instance().entries())
    {
        records.append({entry.expression, formatted(entry.result)});
    }
    return records;
}

void CalcPage::removeHistory(const int index)
{
    HistoryStore::instance().remove(index);
}

void CalcPage::clearHistory()
{
    HistoryStore::instance().clear();
}

QString CalcPage::formatted(const Number& value) const
{
    NumberFormat::Options options;
    options.decimals = AppConfig::instance().decimals();
    return NumberFormat::format(value, options, QLocale());
}

void CalcPage::setMemoryListVisible(const bool visible)
{
    if (m_memoryList == nullptr) return;
    m_memoryList->setVisible(visible);
}

// static
QString CalcPage::errorText(const MathError error)
{
    switch (error)
    {
        case MathError::DivideByZero:
            return tr("Cannot divide by zero");

        case MathError::Undefined:
            return tr("Result is undefined");

        case MathError::InvalidInput:
            return tr("Invalid input");

        case MathError::Overflow:
            //: Shown in place of a result that is too large.
            return tr("Overflow");
    }
    return QString();
}

void CalcPage::contextMenuEvent(QContextMenuEvent* event)
{
    if (resultText().isEmpty() == true && usesUndo() == false) return;
    QMenu* menu = new QMenu(this);
    menu->setLayoutDirection(QGuiApplication::layoutDirection()); // the page may have its own
    menu->setAttribute(Qt::WA_DeleteOnClose);
    QAction* copy = menu->addAction(tr("Copy"), this, [this]()
    {
        QApplication::clipboard()->setText(resultText());
    });
    copy->setShortcut(QKeySequence::Copy);
    copy->setEnabled(resultText().isEmpty() == false);
    QAction* pasteAction = menu->addAction(tr("Paste"), this, [this]()
    {
        paste(QApplication::clipboard()->text());
    });
    pasteAction->setShortcut(QKeySequence::Paste);
    pasteAction->setEnabled(QApplication::clipboard()->text().isEmpty() == false);
    if (usesUndo() == true)
    {
        menu->addSeparator();
        QAction* undoAction = menu->addAction(tr("Undo"), this, &CalcPage::undo);
        undoAction->setShortcut(QKeySequence::Undo);
        undoAction->setEnabled(canUndo());
        QAction* redoAction = menu->addAction(tr("Redo"), this, &CalcPage::redo);
        redoAction->setShortcut(QKeySequence::Redo);
        redoAction->setEnabled(canRedo());
    }
    menu->popup(event->globalPos());
}

QWidget* CalcPage::createMemoryRow()
{
    QWidget* row = new QWidget(this);
    QHBoxLayout* layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    const auto add = [this, row, layout](const QString& label, const QString& name, const QKeySequence& shortcut,
                                         const std::function<void()>& action)
    {
        CalcButton* button = new CalcButton(label, CalcButton::Role::Subtle, QString(), row);
        button->setName(name, nativeText(shortcut));
        layout->addWidget(button, 1);
        connect(button, &QAbstractButton::clicked, this, action);
        return button;
    };
    CalcButton* clear = add(QStringLiteral("MC"), tr("Clear all memory"), Qt::CTRL | Qt::Key_L,
                            [this]() { clearMemory(); });
    CalcButton* recall = add(QStringLiteral("MR"), tr("Memory recall"), Qt::CTRL | Qt::Key_R,
                             [this]() { recallMemory(0); });
    add(QStringLiteral("M+"), tr("Memory add"), Qt::CTRL | Qt::Key_P, [this]() { addToMemory(0); });
    add(QStringLiteral("M−"), tr("Memory subtract"), Qt::CTRL | Qt::Key_Q, [this]() { subtractFromMemory(0); });
    add(QStringLiteral("MS"), tr("Memory store"), Qt::CTRL | Qt::Key_M, [this]() { storeMemory(); });
    m_memoryList = add(QStringLiteral("M"), tr("Show memory"), QKeySequence(),
                       [this]() { emit memoryListRequested(); });
    m_memoryList->setHasMenu(true);

    const auto refresh = [this, clear, recall]()
    {
        const bool hasMemory = memoryTexts().isEmpty() == false;
        clear->setEnabled(hasMemory);
        recall->setEnabled(hasMemory);
        m_memoryList->setEnabled(hasMemory);
    };
    connect(this, &CalcPage::memoryChanged, row, refresh);
    clear->setEnabled(false);
    recall->setEnabled(false);
    m_memoryList->setEnabled(false);
    return row;
}
