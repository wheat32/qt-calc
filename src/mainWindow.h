#pragma once

#include <QHash>
#include <QPointer>
#include <QWidget>

#include <any>

#include "appMode.h"

class CalcButton;
class CalcPage;
class DisplayLabel;
class NavigationPane;
class QStackedWidget;
class SidePanel;

// ---------------------------------------------------------------------------
// MainWindow - the header, the page of the current mode, and the history and
// memory: beside the page in a wide window, over its keys in a narrow one.
// ---------------------------------------------------------------------------
class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void showMode(const AppMode& mode);
    [[nodiscard]] CalcPage* currentPage() const;

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    // Makes everything in the window. Texts are set where their widgets are
    // made, so rebuild() makes all of them again for another language.
    void build();
    void buildHeader();
    void rebuild();
    [[nodiscard]] static CalcPage* createPage(const AppMode& mode);
    [[nodiscard]] bool isWide() const;
    // Places everything for the window's size.
    void arrange();
    void openPanel(int tab);
    void closePanel();
    void showUpdate();
    void refreshHeader();
    bool handleShortcut(QKeyEvent* event);
    bool handleWindowKey(const QObject* watched, const QKeyEvent* event);
    bool typeComposed(const QObject* watched, const QEvent* event);

    AppMode m_mode;
    QHash<QString, CalcPage*> m_pages; // by AppMode::id(), made when first shown
    QHash<QString, std::any> m_states; // for the pages that rebuild() removed
    bool m_panelOpen = false;          // the sheet of a narrow window

    QWidget* m_header = nullptr;
    CalcButton* m_menuButton = nullptr;
    DisplayLabel* m_title = nullptr;
    CalcButton* m_undoButton = nullptr;
    CalcButton* m_redoButton = nullptr;
    CalcButton* m_pinButton = nullptr;
    CalcButton* m_updateButton = nullptr;
    CalcButton* m_historyButton = nullptr;
    QStackedWidget* m_stack = nullptr;
    SidePanel* m_panel = nullptr;
    NavigationPane* m_navigation = nullptr;
};
