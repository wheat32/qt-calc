#pragma once

#include <QPointer>
#include <QWidget>

class CalcButton;
class CalcPage;
class RecordList;

// The history and the memory of the current page: beside the keys in a wide
// window, and as a sheet over them in a narrow one.
class SidePanel : public QWidget
{
    Q_OBJECT

public:
    enum class Tab { History, Memory };

    explicit SidePanel(QWidget* parent = nullptr);

    // Null for a page without either.
    void setPage(CalcPage* page);
    void showTab(Tab tab);
    [[nodiscard]] Tab tab() const { return m_tab; }
    // As a sheet the panel has a background and rounded corners.
    void setSheet(bool sheet);

signals:
    // An entry was put back into the calculator.
    void chosen();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void refreshHistory();
    void refreshMemory();
    void clearCurrent();

    QPointer<CalcPage> m_page;
    Tab m_tab = Tab::History;
    // Memory is only shown because the page has no history: the next page that
    // has one shows it again.
    bool m_lostHistory = false;
    bool m_sheet = false;
    CalcButton* m_historyTab;
    CalcButton* m_memoryTab;
    RecordList* m_history;
    RecordList* m_memory;
    CalcButton* m_clear;
};
