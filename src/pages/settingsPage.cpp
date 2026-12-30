#include "settingsPage.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>

#include "../appConfig.h"
#include "../appVersion.h"
#include "../browser.h"
#include "../historyStore.h"
#include "../localization.h"
#include "../modeInfo.h"
#include "../platform/keepOnTop.h"
#include "../platform/packageUtils.h"
#include "../themeManager.h"
#include "../widgets/toggleSwitch.h"
#include "../widgets/updatePanel.h"

namespace
{
constexpr int PAGE_MARGIN     = 10;
constexpr int CARD_MARGIN     = 12;
constexpr int CARD_SPACING    = 12;
constexpr int SECTION_SPACING = 6;
constexpr int HEADING_GAP     = 8;
constexpr int MAX_WIDTH       = 640;
constexpr int NAME_TEXT_SIZE  = 16;
constexpr int APP_ICON_SIZE   = 40;
// Characters of the chosen language that are always in sight.
constexpr int LANGUAGE_LENGTH = 17;
constexpr int LANGUAGE_ROWS   = 14;
constexpr int LANGUAGE_MARGIN = 24;
// Boxes become narrower than their longest entry when the window has no room.
constexpr int MIN_BOX_WIDTH   = 120;

const QString SOURCE_URL = QStringLiteral("https://github.com/wheat32/qt-calc");
const QString ISSUES_URL = QStringLiteral("https://github.com/wheat32/qt-calc/issues");

// A name with a smaller description under it.
QVBoxLayout* createText(const QString& name, const QString& description)
{
    QVBoxLayout* layout = new QVBoxLayout;
    layout->setSpacing(1);
    QLabel* nameLabel = new QLabel(name);
    nameLabel->setWordWrap(true);
    layout->addWidget(nameLabel);
    if (description.isEmpty() == false)
    {
        QLabel* descriptionLabel = new QLabel(description);
        descriptionLabel->setObjectName(QStringLiteral("secondary"));
        descriptionLabel->setWordWrap(true);
        layout->addWidget(descriptionLabel);
    }
    return layout;
}
} // namespace

SettingsPage::SettingsPage(QWidget* parent)
    : CalcPage(parent), m_language(new QComboBox), m_theme(new QComboBox), m_decimals(new QComboBox),
      m_scroll(new QScrollArea(this))
{
    QWidget* content = new QWidget;
    content->setMaximumWidth(MAX_WIDTH);
    QVBoxLayout* page = new QVBoxLayout(content);
    page->setContentsMargins(PAGE_MARGIN, 0, PAGE_MARGIN, PAGE_MARGIN);
    page->setSpacing(SECTION_SPACING);

    AppConfig& config = AppConfig::instance();

    QVBoxLayout* appearance = addCard(page, tr("Appearance"));
    int widest = 0;
    for (const Localization::Language& language : Localization::instance().languages())
    {
        m_language->addItem(language.label, language.code);
        widest = qMax(widest, m_language->fontMetrics().horizontalAdvance(language.label));
    }
    m_language->setCurrentIndex(m_language->findData(config.language()));
    // The names of some variants are long; the list is as wide as they need.
    m_language->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_language->setMinimumContentsLength(LANGUAGE_LENGTH);
    // In the narrowest window it gets smaller, so that the page still fits.
    m_language->setMinimumWidth(MIN_BOX_WIDTH);
    m_language->setObjectName(QStringLiteral("longList"));
    m_language->setMaxVisibleItems(LANGUAGE_ROWS);
    m_language->view()->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_language->view()->setMinimumWidth(widest + LANGUAGE_MARGIN + style()->pixelMetric(QStyle::PM_ScrollBarExtent));
    connect(m_language, &QComboBox::activated, this, [this]()
    {
        AppConfig::instance().setLanguage(m_language->currentData().toString());
    });
    addRow(appearance, tr("Language"), QString(), m_language);
    m_theme->addItem(tr("Use system setting"), static_cast<int>(AppConfig::Theme::System));
    //: The light color theme.
    m_theme->addItem(tr("Light"), static_cast<int>(AppConfig::Theme::Light));
    //: The dark color theme.
    m_theme->addItem(tr("Dark"), static_cast<int>(AppConfig::Theme::Dark));
    m_theme->setCurrentIndex(m_theme->findData(static_cast<int>(config.theme())));
    connect(m_theme, &QComboBox::activated, this, [this]()
    {
        AppConfig::instance().setTheme(static_cast<AppConfig::Theme>(m_theme->currentData().toInt()));
    });
    m_theme->setMinimumWidth(MIN_BOX_WIDTH);
    addRow(appearance, tr("Theme"), QString(), m_theme);
    connect(addToggle(appearance, tr("Result in the title bar"), tr("Also shows it in the task switcher."),
                      config.resultInTitle()),
            &ToggleSwitch::toggled, &config, &AppConfig::setResultInTitle);
    if (KeepOnTop::isSupported() == true)
    {
        //: The button at the top of the window that keeps the window above all others.
        connect(addToggle(appearance, tr("Pin button"), tr("Keeps the window on top of the others."),
                          config.showPinButton()),
                &ToggleSwitch::toggled, &config, &AppConfig::setShowPinButton);
    }

    //: The heading over the settings about how the app calculates.
    QVBoxLayout* calculation = addCard(page, tr("Calculation"));
    m_decimals->addItem(tr("Automatic"), AppConfig::DECIMALS_AUTO);
    for (int decimals = 0; decimals <= AppConfig::DECIMALS_MAX; ++decimals)
    {
        m_decimals->addItem(QLocale().toString(decimals), decimals);
    }
    m_decimals->setCurrentIndex(m_decimals->findData(config.decimals()));
    connect(m_decimals, &QComboBox::activated, this, [this]()
    {
        AppConfig::instance().setDecimals(m_decimals->currentData().toInt());
    });
    addRow(calculation, tr("Decimal places"), tr("Only rounds what is shown."), m_decimals);
    connect(addToggle(calculation, tr("Constant keys"),
                      tr("Shows the keys C1 to C6 in the Scientific mode, for numbers of your own."),
                      config.showConstantKeys()),
            &ToggleSwitch::toggled, &config, &AppConfig::setShowConstantKeys);
    connect(addToggle(calculation, tr("Keep the history"), tr("The history is still there after a restart."),
                      config.keepHistory()),
            &ToggleSwitch::toggled, this, [](const bool on)
    {
        AppConfig::instance().setKeepHistory(on);
        HistoryStore::instance().setPersistent(on);
    });

    QVBoxLayout* graphing = addCard(page, ModeInfo::title(AppMode{AppMode::Kind::Graphing, {}}));
    //: The points of a graph that are worth knowing: zeros, intersections, highest and lowest points.
    connect(addToggle(graphing, tr("Key points"),
                      tr("Marks where curves cross the axes or each other, and their highest and lowest points."),
                      config.graphKeyPoints()),
            &ToggleSwitch::toggled, &config, &AppConfig::setGraphKeyPoints);
    //: The numbers along the axes of a graph, and whether its lines cover them.
    connect(addToggle(graphing, tr("Axis numbers on top"),
                      tr("Shows the numbers of the axes in front of the graph's lines."), config.graphNumbersOnTop()),
            &ToggleSwitch::toggled, &config, &AppConfig::setGraphNumbersOnTop);

    QVBoxLayout* updates = addCard(page, tr("Updates"));
    updates->addWidget(new UpdatePanel);
    connect(addToggle(updates, tr("Check for updates at startup"), QString(), config.checkForUpdates()),
            &ToggleSwitch::toggled, &config, &AppConfig::setCheckForUpdates);

    addAbout(page);
    page->addStretch();

    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->viewport()->setAutoFillBackground(false);
    m_scroll->setWidget(content);
    // In the middle of a window that is wider than the settings get.
    m_scroll->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_scroll);
}

std::any SettingsPage::state() const
{
    return m_scroll->verticalScrollBar()->value();
}

void SettingsPage::setState(const std::any& state)
{
    const int* saved = std::any_cast<int>(&state);
    if (saved == nullptr) return;
    // Once the page has its size, and with it something to scroll.
    QTimer::singleShot(0, this, [this, position = *saved]()
    {
        m_scroll->verticalScrollBar()->setValue(position);
    });
}

QVBoxLayout* SettingsPage::addCard(QVBoxLayout* page, const QString& heading)
{
    if (page->count() > 0)
    {
        page->addSpacing(HEADING_GAP);
    }
    QLabel* label = new QLabel(heading);
    QFont font = label->font();
    font.setWeight(QFont::DemiBold);
    label->setFont(font);
    page->addWidget(label);
    QFrame* card = new QFrame;
    card->setObjectName(QStringLiteral("card"));
    QVBoxLayout* rows = new QVBoxLayout(card);
    rows->setContentsMargins(CARD_MARGIN, CARD_MARGIN, CARD_MARGIN, CARD_MARGIN);
    rows->setSpacing(CARD_SPACING);
    page->addWidget(card);
    return rows;
}

void SettingsPage::addRow(QVBoxLayout* card, const QString& name, const QString& description, QWidget* control)
{
    QHBoxLayout* row = new QHBoxLayout;
    row->setSpacing(CARD_SPACING);
    row->addLayout(createText(name, description), 1);
    row->addWidget(control, 0, Qt::AlignVCenter);
    control->setAccessibleName(name);
    card->addLayout(row);
}

ToggleSwitch* SettingsPage::addToggle(QVBoxLayout* card, const QString& name, const QString& description,
                                      const bool on)
{
    ToggleSwitch* toggle = new ToggleSwitch;
    toggle->setOn(on, false);
    addRow(card, name, description, toggle);
    return toggle;
}

void SettingsPage::addAbout(QVBoxLayout* page)
{
    QVBoxLayout* about = addCard(page, tr("About"));
    QHBoxLayout* app = new QHBoxLayout;
    app->setSpacing(CARD_SPACING);
    QLabel* icon = new QLabel;
    icon->setPixmap(QIcon(QStringLiteral(":/assets/app.svg")).pixmap(QSize(APP_ICON_SIZE, APP_ICON_SIZE),
                                                                      devicePixelRatioF()));
    app->addWidget(icon);
    //: How the app is packaged: for this system alone, so neither as an AppImage nor as a Flatpak.
    const QString package = packageType() == PackageType::Native ? tr("Native") : packageTypeName();
    //: %1 is the version, %2 how the app is packaged: AppImage, Flatpak or Native.
    QVBoxLayout* text = createText(QGuiApplication::applicationDisplayName(),
                                   tr("Version %1 (%2)").arg(AppVersion::embedded().fullVersion(),
                                                             package));
    QLabel* name = qobject_cast<QLabel*>(text->itemAt(0)->widget());
    QFont nameFont = name->font();
    nameFont.setPixelSize(NAME_TEXT_SIZE);
    nameFont.setWeight(QFont::DemiBold);
    name->setFont(nameFont);
    app->addLayout(text, 1);
    about->addLayout(app);

    const auto link = [](const QString& url, const QString& title)
    {
        return QStringLiteral("<a href=\"%1\">%2</a>").arg(url, title);
    };
    QLabel* links = new QLabel(link(SOURCE_URL, tr("Source code")) + QStringLiteral(" &nbsp; ")
                               + link(ISSUES_URL, tr("Report a problem")));
    QLabel* credits = new QLabel(
        tr("Made with %1, %2, %3 and %4.")
            .arg(link(QStringLiteral("https://www.qt.io/"), QStringLiteral("Qt")),
                 link(QStringLiteral("https://www.mpfr.org/"), QStringLiteral("GNU MPFR")),
                 link(QStringLiteral("https://gmplib.org/"), QStringLiteral("GMP")),
                 link(QStringLiteral("https://icons.getbootstrap.com/"), QStringLiteral("Bootstrap Icons"))));
    credits->setObjectName(QStringLiteral("secondary"));
    for (QLabel* label : {links, credits})
    {
        label->setWordWrap(true);
        connect(label, &QLabel::linkActivated, this, [this](const QString& url) { Browser::open(url, this); });
        about->addWidget(label);
        // A link keeps the color it was made with, until the text is set again.
        connect(&ThemeManager::instance(), &ThemeManager::changed, label, [label]()
        {
            const QString content = label->text();
            label->clear();
            label->setText(content);
        });
    }
}
