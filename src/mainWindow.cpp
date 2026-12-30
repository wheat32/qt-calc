#include "mainWindow.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QStackedWidget>
#include <QStyle>
#include <QTimer>

#include "appConfig.h"
#include "debug.h"
#include "keyboardInput.h"
#include "localization.h"
#include "modeInfo.h"
#include "pages/calculatorPage.h"
#include "pages/converterPage.h"
#include "pages/datePage.h"
#include "pages/expressionPage.h"
#include "pages/graphingPage.h"
#include "pages/programmerPage.h"
#include "pages/settingsPage.h"
#include "pages/statisticsPage.h"
#include "platform/keepOnTop.h"
#include "update/updater.h"
#include "widgets/calcButton.h"
#include "widgets/displayLabel.h"
#include "widgets/flyout.h"
#include "widgets/navigationPane.h"
#include "widgets/sidePanel.h"
#include "widgets/updatePanel.h"

namespace
{
constexpr QSize MINIMUM_SIZE(320, 500);
constexpr QSize DEFAULT_SIZE(400, 640);
// From this width on, the history is beside the page.
constexpr int WIDE_WIDTH        = 560;
constexpr double PANEL_SHARE    = 240.0 / 560.0;
constexpr int PANEL_MIN_WIDTH   = 240;
constexpr int PANEL_MAX_WIDTH   = 320;

constexpr int HEADER_HEIGHT     = 42;
constexpr int HEADER_MARGIN     = 4;
constexpr int TITLE_MIN_SIZE    = 13;
constexpr int TITLE_SIZE        = 20;
constexpr int UPDATE_PANEL_WIDTH = 270;

// Not while the window is still being put on the screen.
constexpr int UPDATE_CHECK_DELAY_MS = 2000;

// Asks the desktop only once.
bool canKeepOnTop()
{
    static const bool SUPPORTED = KeepOnTop::isSupported();
    return SUPPORTED;
}
} // namespace

MainWindow::MainWindow(QWidget* parent) : QWidget(parent)
{
    setMinimumSize(MINIMUM_SIZE);
    const QSize saved = AppConfig::instance().windowSize();
    resize(saved.isEmpty() == true ? DEFAULT_SIZE : saved.expandedTo(MINIMUM_SIZE));
    build();

    connect(&AppConfig::instance(), &AppConfig::changed, this, &MainWindow::refreshHeader);
    connect(&Updater::instance(), &Updater::changed, this, &MainWindow::refreshHeader);
    // Later, as the box where the language was chosen is replaced as well.
    connect(&Localization::instance(), &Localization::changed, this, &MainWindow::rebuild, Qt::QueuedConnection);
    // A click outside of the sheet closes it, wherever it lands.
    qApp->installEventFilter(this);

    showMode(AppMode::fromId(AppConfig::instance().mode()));
    if (AppConfig::instance().checkForUpdates() == true)
    {
        QTimer::singleShot(UPDATE_CHECK_DELAY_MS, &Updater::instance(), &Updater::check);
    }
    else
    {
        DBG_UPDATE(QStringLiteral("Not checking for updates, as the settings say"));
    }
    DBG_APP(QStringLiteral("Window: %1 x %2, mode: %3").arg(width()).arg(height()).arg(m_mode.id()));
}

void MainWindow::build()
{
    m_header = new QWidget(this);
    m_stack = new QStackedWidget(this);
    m_panel = new SidePanel(this);
    m_navigation = new NavigationPane(this);
    buildHeader();
    connect(m_navigation, &NavigationPane::modeChosen, this, &MainWindow::showMode);
    connect(m_panel, &SidePanel::chosen, this, &MainWindow::closePanel);
}

void MainWindow::rebuild()
{
    for (auto it = m_pages.cbegin(); it != m_pages.cend(); ++it)
    {
        m_states.insert(it.key(), it.value()->state());
    }
    const bool onTop = m_pinButton->isChecked();
    m_pages.clear();
    m_panelOpen = false;
    for (QWidget* part : {static_cast<QWidget*>(m_navigation), static_cast<QWidget*>(m_panel),
                          static_cast<QWidget*>(m_stack), m_header})
    {
        delete part;
    }

    build();
    m_pinButton->setChecked(onTop);
    showMode(m_mode);
    m_header->show();
    m_stack->show();
}

void MainWindow::buildHeader()
{
    const auto addButton = [this](const QString& label,
                                  const CalcButton::Role role = CalcButton::Role::Subtle)
    {
        return new CalcButton(label, role, QString(), m_header);
    };
    m_menuButton = addButton(QStringLiteral("@list"));
    m_title = new DisplayLabel(m_header);
    m_undoButton = addButton(QStringLiteral("@arrow-counterclockwise"));
    m_redoButton = addButton(QStringLiteral("@arrow-clockwise"));
    m_pinButton = addButton(QStringLiteral("@pin-angle"));
    m_updateButton = addButton(QStringLiteral("@arrow-up-circle"), CalcButton::Role::Accent);
    m_historyButton = addButton(QStringLiteral("@clock-history"));

    QHBoxLayout* layout = new QHBoxLayout(m_header);
    layout->setContentsMargins(HEADER_MARGIN, HEADER_MARGIN, HEADER_MARGIN, 0);
    layout->setSpacing(1);
    m_title->setSizes(TITLE_MIN_SIZE, TITLE_SIZE);
    m_title->setBold(true);
    m_title->setAlignment(Qt::AlignLeft);
    m_updateButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_updateButton->setFixedSize(m_historyButton->sizeHint());
    layout->addWidget(m_menuButton);
    layout->addWidget(m_title, 1);
    for (CalcButton* button : {m_undoButton, m_redoButton, m_pinButton, m_updateButton, m_historyButton})
    {
        layout->addWidget(button);
    }

    m_menuButton->setName(tr("Open menu"), QKeySequence(Qt::ALT | Qt::Key_H).toString(QKeySequence::NativeText));
    m_pinButton->setName(tr("Keep on top"), QKeySequence(Qt::ALT | Qt::Key_Up).toString(QKeySequence::NativeText));
    m_undoButton->setName(tr("Undo"), QKeySequence(QKeySequence::Undo).toString(QKeySequence::NativeText));
    m_redoButton->setName(tr("Redo"), QKeySequence(QKeySequence::Redo).toString(QKeySequence::NativeText));
    m_historyButton->setName(tr("History"), QKeySequence(Qt::CTRL | Qt::Key_H).toString(QKeySequence::NativeText));
    m_pinButton->setCheckable(true);
    m_pinButton->hide();
    m_updateButton->hide();

    connect(m_menuButton, &QAbstractButton::clicked, this, [this]()
    {
        closePanel();
        m_navigation->open(m_mode);
    });
    connect(m_undoButton, &QAbstractButton::clicked, this, [this]() { currentPage()->undo(); });
    connect(m_redoButton, &QAbstractButton::clicked, this, [this]() { currentPage()->redo(); });
    connect(m_pinButton, &QAbstractButton::toggled, this, [this](const bool on)
    {
        m_pinButton->setLabel(on == true ? QStringLiteral("@pin-angle-fill") : QStringLiteral("@pin-angle"));
        KeepOnTop::set(this, on);
    });
    connect(m_updateButton, &QAbstractButton::clicked, this, &MainWindow::showUpdate);
    connect(m_historyButton, &QAbstractButton::clicked, this, [this]()
    {
        if (m_panelOpen == true)
        {
            closePanel();
            return;
        }
        openPanel(static_cast<int>(currentPage()->usesHistory() == true ? SidePanel::Tab::History
                                                                        : SidePanel::Tab::Memory));
    });
}

// static
CalcPage* MainWindow::createPage(const AppMode& mode)
{
    switch (mode.kind)
    {
        case AppMode::Kind::Scientific:
            return new CalculatorPage(CalculatorPage::Kind::Scientific);

        case AppMode::Kind::Expression:
            return new ExpressionPage;

        case AppMode::Kind::Graphing:
            return new GraphingPage;

        case AppMode::Kind::Programmer:
            return new ProgrammerPage;

        case AppMode::Kind::Date:
            return new DatePage;

        case AppMode::Kind::Statistics:
            return new StatisticsPage;

        case AppMode::Kind::Converter:
            return new ConverterPage(mode.category);

        case AppMode::Kind::Settings:
            return new SettingsPage;

        default:
            return new CalculatorPage(CalculatorPage::Kind::Standard);
    }
}

CalcPage* MainWindow::currentPage() const
{
    return static_cast<CalcPage*>(m_stack->currentWidget());
}

void MainWindow::showMode(const AppMode& mode)
{
    closePanel();
    m_mode = mode;
    CalcPage*& page = m_pages[mode.id()];
    if (page == nullptr)
    {
        page = createPage(mode);
        m_stack->addWidget(page);
        connect(page, &CalcPage::changed, this, &MainWindow::refreshHeader);
        connect(page, &CalcPage::memoryListRequested, this, [this]()
        {
            openPanel(static_cast<int>(SidePanel::Tab::Memory));
        });
        page->setState(m_states.take(mode.id()));
    }
    m_stack->setCurrentWidget(page);
    page->setFocus();
    m_title->setText(ModeInfo::title(mode));
    m_panel->setPage(page->usesHistory() == true || page->usesMemory() == true ? page : nullptr);
    // The settings are not where someone wants to start next time.
    if (mode.kind != AppMode::Kind::Settings)
    {
        AppConfig::instance().setMode(mode.id());
    }
    arrange();
    refreshHeader();
}

bool MainWindow::isWide() const
{
    return width() >= WIDE_WIDTH;
}

void MainWindow::arrange()
{
    CalcPage* page = currentPage();
    if (page == nullptr) return;
    const bool hasPanel = page->usesHistory() == true || page->usesMemory() == true;
    const bool docked = hasPanel == true && isWide() == true && page->docksPanel() == true;
    const int panelWidth = docked == true ? qBound(PANEL_MIN_WIDTH, qRound(width() * PANEL_SHARE), PANEL_MAX_WIDTH)
                                          : 0;
    const int pageWidth = width() - panelWidth;
    // Mirrored for the languages that are written from right to left.
    const auto place = [this](QWidget* part, const QRect& area)
    {
        part->setGeometry(QStyle::visualRect(layoutDirection(), rect(), area));
    };
    place(m_header, QRect(0, 0, pageWidth, HEADER_HEIGHT));
    place(m_stack, QRect(0, HEADER_HEIGHT, pageWidth, height() - HEADER_HEIGHT));
    m_panel->setSheet(docked == false);
    if (docked == true)
    {
        m_panelOpen = false;
        place(m_panel, QRect(pageWidth, 0, panelWidth, height()));
    }
    else
    {
        const int top = HEADER_HEIGHT + page->sheetTop();
        const int left = page->sheetLeft();
        place(m_panel, QRect(left, top, width() - left, height() - top));
    }
    m_panel->setVisible(docked == true || (hasPanel == true && m_panelOpen == true));
    m_panel->raise();
    page->setMemoryListVisible(docked == false); // it is there already
    // In Programmer there is no history, and its memory has a button.
    m_historyButton->setVisible(docked == false && page->usesHistory() == true);
    if (m_navigation->isVisible() == true)
    {
        m_navigation->setGeometry(rect());
        m_navigation->raise();
    }
}

void MainWindow::openPanel(const int tab)
{
    m_panel->showTab(static_cast<SidePanel::Tab>(tab));
    m_panelOpen = isWide() == false || currentPage()->docksPanel() == false;
    arrange();
}

void MainWindow::closePanel()
{
    if (m_panelOpen == false) return;
    m_panelOpen = false;
    arrange();
}

void MainWindow::showUpdate()
{
    UpdatePanel* panel = new UpdatePanel;
    panel->setFixedWidth(UPDATE_PANEL_WIDTH);
    new Flyout(m_updateButton, panel);
    // One click is all it takes.
    if (Updater::instance().state() == Updater::State::Available)
    {
        Updater::instance().update();
    }
}

void MainWindow::refreshHeader()
{
    const CalcPage* page = currentPage();
    if (page == nullptr) return;
    m_undoButton->setVisible(page->usesUndo());
    m_redoButton->setVisible(page->usesUndo());
    m_undoButton->setEnabled(page->canUndo());
    m_redoButton->setEnabled(page->canRedo());

    const bool showPin = canKeepOnTop() == true && AppConfig::instance().showPinButton() == true;
    if (showPin == false && m_pinButton->isVisibleTo(m_header) == true)
    {
        // Or the window would stay on top without a button to change it.
        m_pinButton->setChecked(false);
    }
    m_pinButton->setVisible(showPin);

    const Updater& updater = Updater::instance();
    const bool hasUpdate = updater.state() == Updater::State::Available
        || updater.state() == Updater::State::Downloading || updater.state() == Updater::State::Ready
        || updater.state() == Updater::State::UpdateFailed;
    m_updateButton->setVisible(hasUpdate);
    if (hasUpdate == true)
    {
        m_updateButton->setName(tr("Update to version %1").arg(updater.release().version));
    }

    const QString result = AppConfig::instance().resultInTitle() == true ? page->resultText() : QString();
    // The desktop adds the app's name to a title that is something else.
    setWindowTitle(result.isEmpty() == true ? QGuiApplication::applicationDisplayName() : result);
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (handleShortcut(event) == true || currentPage()->handleKey(event) == true) return;
    QWidget::keyPressEvent(event);
}

// What has to do with the window rather than with the calculation. These keys
// come here first, as a text field would take Alt and a digit for a digit.
bool MainWindow::handleWindowKey(const QObject* watched, const QKeyEvent* event)
{
    const QWidget* widget = qobject_cast<const QWidget*>(watched);
    if (widget == nullptr || widget->window() != this) return false;
    if (event->key() == Qt::Key_Escape && m_panelOpen == true)
    {
        closePanel();
        return true;
    }

    const int key = KeyboardInput::key(*event);
    const Qt::KeyboardModifiers modifiers = event->modifiers() & ~Qt::KeypadModifier;
    if (modifiers == (Qt::ControlModifier | Qt::ShiftModifier) && key == Qt::Key_D
        && currentPage()->usesHistory() == true && m_navigation->isVisible() == false)
    {
        currentPage()->clearHistory();
        return true;
    }
    if (modifiers != Qt::AltModifier) return false;

    if (key == Qt::Key_H)
    {
        if (m_navigation->isVisible() == true)
        {
            m_navigation->dismiss();
        }
        else
        {
            m_menuButton->click();
        }
        return true;
    }
    if (key == Qt::Key_Up || key == Qt::Key_Down)
    {
        // Also without the button.
        if (canKeepOnTop() == true)
        {
            m_pinButton->setChecked(key == Qt::Key_Up);
        }
        return true;
    }
    // Alt and a digit switch to the modes in the menu's order.
    const int number = KeyboardInput::numberKey(*event).value_or(0);
    if (number == 0) return false;
    const AppMode mode = AppMode::all().value(number - 1);
    if (mode.kind != AppMode::Kind::Converter)
    {
        m_navigation->dismiss();
        showMode(mode);
    }
    return true;
}

bool MainWindow::handleShortcut(QKeyEvent* event)
{
    CalcPage* page = currentPage();
    if (event->matches(QKeySequence::Copy) == true)
    {
        if (page->resultText().isEmpty() == false)
        {
            QApplication::clipboard()->setText(page->resultText());
        }
        return true;
    }
    if (event->matches(QKeySequence::Paste) == true)
    {
        page->paste(QApplication::clipboard()->text());
        return true;
    }
    if (page->usesUndo() == true && event->matches(QKeySequence::Undo) == true)
    {
        page->undo();
        return true;
    }
    const bool isRedo = event->matches(QKeySequence::Redo) == true
        || event->keyCombination() == QKeyCombination(Qt::CTRL, Qt::Key_Y);
    if (page->usesUndo() == true && isRedo == true)
    {
        page->redo();
        return true;
    }

    if ((event->modifiers() & ~Qt::KeypadModifier) != Qt::ControlModifier) return false;
    if (event->key() == Qt::Key_H && page->usesHistory() == true)
    {
        if (m_panelOpen == true)
        {
            closePanel();
        }
        else
        {
            openPanel(static_cast<int>(SidePanel::Tab::History));
        }
        return true;
    }
    if (page->usesMemory() == false) return false;
    switch (event->key())
    {
        case Qt::Key_M:
            page->storeMemory();
            return true;

        case Qt::Key_R:
            page->recallMemory(0);
            return true;

        case Qt::Key_P:
            page->addToMemory(0);
            return true;

        case Qt::Key_Q:
            page->subtractFromMemory(0);
            return true;

        case Qt::Key_L:
            page->clearMemory();
            return true;

        default:
            return false;
    }
}

void MainWindow::mousePressEvent(QMouseEvent* event)
{
    currentPage()->setFocus();
    QWidget::mousePressEvent(event);
}

// A dead key, like the ^ of many keyboards, arrives with the key after it as one
// text: ^ and 2 are "²". Widgets that are no text fields never get to see it.
bool MainWindow::typeComposed(const QObject* watched, const QEvent* event)
{
    const QWidget* widget = qobject_cast<const QWidget*>(watched);
    if (event->type() != QEvent::InputMethod || widget == nullptr || widget->window() != this) return false;
    if (widget->testAttribute(Qt::WA_InputMethodEnabled) == true) return false;
    for (const QChar typed : static_cast<const QInputMethodEvent*>(event)->commitString())
    {
        QKeyEvent key(QEvent::KeyPress, typed.toUpper().unicode(), Qt::NoModifier, QString(typed));
        keyPressEvent(&key);
    }
    return true;
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (typeComposed(watched, event) == true) return true;
    if (event->type() == QEvent::KeyPress && handleWindowKey(watched, static_cast<QKeyEvent*>(event)) == true)
    {
        return true;
    }
    if (m_panelOpen == true && event->type() == QEvent::MouseButtonPress)
    {
        const QWidget* widget = qobject_cast<QWidget*>(watched);
        const bool isInside = widget != nullptr && widget->window() == this;
        const bool isPanel = widget == m_panel || (widget != nullptr && m_panel->isAncestorOf(widget) == true);
        if (isInside == true && isPanel == false && widget != m_historyButton && widget != this)
        {
            closePanel();
            return true; // the click only closes the sheet
        }
    }
    return QWidget::eventFilter(watched, event);
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    arrange();
    QWidget::resizeEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (isMaximized() == false && isFullScreen() == false)
    {
        AppConfig::instance().setWindowSize(size());
    }
    QWidget::closeEvent(event);
}
