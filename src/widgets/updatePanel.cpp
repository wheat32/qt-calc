#include "updatePanel.h"

#include <QBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QStyle>

#include "../appVersion.h"
#include "../browser.h"
#include "../update/updater.h"

namespace
{
constexpr int PANEL_SPACING  = 12;
constexpr int INNER_SPACING  = 8;
// The buttons may take this much of the width beside the text.
constexpr double MAX_BUTTON_SHARE = 0.5;
constexpr int BUTTON_COUNT = 2;
constexpr int PROGRESS_STEPS = 1000;
} // namespace

UpdatePanel::UpdatePanel(QWidget* parent)
    : QWidget(parent), m_text(new QLabel(this)), m_progress(new QProgressBar(this)),
      m_page(new QPushButton(tr("What's new"), this)), m_action(new QPushButton(this))
{
    m_text->setWordWrap(true);
    m_progress->setRange(0, PROGRESS_STEPS);
    m_progress->setTextVisible(false);
    QVBoxLayout* status = new QVBoxLayout;
    status->setSpacing(INNER_SPACING);
    status->addWidget(m_text);
    status->addWidget(m_progress);
    m_buttons = new QBoxLayout(QBoxLayout::LeftToRight);
    m_buttons->setSpacing(INNER_SPACING);
    m_buttons->addWidget(m_page, 1);
    m_buttons->addWidget(m_action, 1);
    m_layout = new QBoxLayout(QBoxLayout::LeftToRight, this);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(PANEL_SPACING);
    m_layout->addLayout(status, 1);
    m_layout->addLayout(m_buttons);

    connect(m_page, &QPushButton::clicked, this, [this]()
    {
        Browser::open(Updater::instance().release().url, this);
    });
    connect(m_action, &QPushButton::clicked, this, &UpdatePanel::act);
    connect(&Updater::instance(), &Updater::changed, this, &UpdatePanel::refresh);
    refresh();
}

void UpdatePanel::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    arrange();
}

// The buttons are beside the text like the controls of the other settings,
// and below it over the full width where there is no room for that.
void UpdatePanel::arrange()
{
    int needed = m_action->sizeHint().width();
    if (m_page->isHidden() == false)
    {
        // They are equally wide.
        needed = BUTTON_COUNT * qMax(needed, m_page->sizeHint().width()) + INNER_SPACING;
    }
    const auto direction = [](const bool fits)
    {
        return fits == true ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom;
    };
    m_layout->setDirection(direction(needed <= width() * MAX_BUTTON_SHARE));
    m_buttons->setDirection(direction(needed <= width()));
}

void UpdatePanel::act()
{
    Updater& updater = Updater::instance();
    switch (updater.state())
    {
        case Updater::State::Available:
        case Updater::State::UpdateFailed:
            if (updater.canInstall() == true)
            {
                updater.update();
            }
            else
            {
                Browser::open(updater.release().url, this);
            }
            break;

        case Updater::State::Downloading:
            updater.cancel();
            break;

        case Updater::State::Ready:
            updater.restart();
            break;

        default:
            updater.check();
            break;
    }
}

void UpdatePanel::refresh()
{
    const Updater& updater = Updater::instance();
    const QString version = updater.release().version;
    QString text;
    QString action;
    bool isPrimary = false;
    bool hasRelease = false;
    switch (updater.state())
    {
        case Updater::State::Idle:
            text = tr("You have version %1.").arg(AppVersion::embedded().fullVersion());
            action = tr("Check for updates");
            break;

        case Updater::State::Checking:
            text = tr("Checking for updates…");
            action = tr("Check for updates");
            break;

        case Updater::State::UpToDate:
            text = tr("You have the newest version, %1.").arg(AppVersion::embedded().fullVersion());
            action = tr("Check for updates");
            break;

        case Updater::State::CheckFailed:
            text = tr("Could not check for updates.");
            action = tr("Try again");
            break;

        case Updater::State::Available:
            text = tr("Version %1 is available. You have version %2.")
                       .arg(version, AppVersion::embedded().fullVersion());
            action = updater.canInstall() == true ? tr("Update") : tr("Download page");
            isPrimary = true;
            hasRelease = updater.canInstall();
            break;

        case Updater::State::Downloading:
            text = tr("Downloading version %1…").arg(version);
            action = tr("Cancel");
            break;

        case Updater::State::Ready:
            text = tr("Version %1 is installed. Restart the calculator to use it.").arg(version);
            action = tr("Restart");
            isPrimary = true;
            hasRelease = true;
            break;

        case Updater::State::UpdateFailed:
            text = updater.error();
            action = updater.canInstall() == true ? tr("Try again") : tr("Download page");
            hasRelease = updater.canInstall();
            break;
    }
    m_text->setText(text);
    m_action->setText(action);
    m_action->setEnabled(updater.state() != Updater::State::Checking);
    const QString look = isPrimary == true ? QStringLiteral("primary") : QString();
    if (m_action->objectName() != look)
    {
        m_action->setObjectName(look);
        m_action->style()->unpolish(m_action);
        m_action->style()->polish(m_action);
    }
    m_page->setVisible(hasRelease);
    m_progress->setVisible(updater.state() == Updater::State::Downloading);
    m_progress->setValue(qRound(updater.progress() * PROGRESS_STEPS));
    arrange();
}
