#pragma once

#include <QString>
#include <QStringList>
#include <QWidget>

#include <any>

#include "../math/number.h"
#include "../widgets/recordList.h"

class CalcButton;
class QKeyEvent;

// ---------------------------------------------------------------------------
// CalcPage - what the window needs to know about the page of a mode: the
// keys it understands, its result, and whether it has a history, a memory
// and undo. A page says what it has and overrides the matching functions.
// ---------------------------------------------------------------------------
class CalcPage : public QWidget
{
    Q_OBJECT

public:
    explicit CalcPage(QWidget* parent = nullptr);

    // Acts on a key pressed on the keyboard. Returns whether the page uses it.
    virtual bool handleKey(const QKeyEvent* event);

    // The result as it is shown, for copying and for the window's title.
    [[nodiscard]] virtual QString resultText() const { return QString(); }
    virtual void paste(const QString& text);

    [[nodiscard]] virtual bool usesHistory() const { return false; }
    // The part of the HistoryStore that belongs to this page: the calculations,
    // unless it says otherwise. The functions with an index are about one of
    // these records.
    [[nodiscard]] virtual QList<RecordList::Record> historyRecords() const;
    virtual void removeHistory(int index);
    virtual void clearHistory();
    // Goes back to it.
    virtual void restoreHistory(int index);
    // A number the way this page shows results.
    [[nodiscard]] virtual QString formatted(const Number& value) const;

    [[nodiscard]] virtual bool usesMemory() const { return false; }
    [[nodiscard]] virtual QStringList memoryTexts() const { return QStringList(); }
    virtual void storeMemory() {}
    virtual void recallMemory(int index);
    virtual void addToMemory(int index);
    virtual void subtractFromMemory(int index);
    virtual void removeMemory(int index);
    virtual void clearMemory() {}

    [[nodiscard]] virtual bool usesUndo() const { return false; }
    [[nodiscard]] virtual bool canUndo() const { return false; }
    [[nodiscard]] virtual bool canRedo() const { return false; }
    virtual void undo() {}
    virtual void redo() {}

    // What the page holds beyond the settings, for the page that replaces it
    // when the language changes. setState() gets what state() returned.
    [[nodiscard]] virtual std::any state() const { return {}; }
    virtual void setState(const std::any& state);

    // Where the space below the display starts, which a sheet may cover.
    [[nodiscard]] virtual int sheetTop() const { return 0; }
    // Whether the history and memory stay open beside the page in a wide window.
    // A page that needs the space itself gets them as a sheet there too, over
    // the part from sheetLeft() on (from the right in right-to-left languages).
    [[nodiscard]] virtual bool docksPanel() const { return true; }
    [[nodiscard]] virtual int sheetLeft() const { return 0; }

    // Whether the button is there that asks for the list of stored numbers.
    void setMemoryListVisible(bool visible);

    [[nodiscard]] static QString errorText(MathError error);

signals:
    // The result, or what can be undone, is different now.
    void changed();
    void memoryChanged();
    // The M button: show the list of stored numbers.
    void memoryListRequested();

protected:
    // Copy, paste, undo and redo for the display.
    void contextMenuEvent(QContextMenuEvent* event) override;

    // The row of memory buttons, MC to M.
    [[nodiscard]] QWidget* createMemoryRow();

    CalcButton* m_memoryList = nullptr; // the M button, in the pages that have one
};
