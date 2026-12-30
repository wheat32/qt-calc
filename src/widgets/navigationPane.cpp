#include "navigationPane.h"

#include <QAbstractButton>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

#include "../modeInfo.h"
#include "../themeManager.h"
#include "calcButton.h"
#include "svgIcon.h"

namespace
{
constexpr int PANE_WIDTH        = 264;
constexpr int PANE_MIN_REST     = 40; // of the window that stays visible
constexpr int PANE_MARGIN       = 4;
constexpr int ITEM_HEIGHT       = 38;
constexpr int ITEM_ICON_SIZE    = 17;
constexpr int ITEM_ICON_LEFT    = 14;
constexpr int ITEM_TEXT_LEFT    = 46;
constexpr int ITEM_FONT_SIZE    = 14;
constexpr qreal ITEM_RADIUS     = 4.0;
constexpr int PILL_WIDTH        = 3;
constexpr int PILL_HEIGHT       = 16;
constexpr int HEADING_FONT_SIZE = 14;
constexpr int HEADING_MARGIN    = 10;
constexpr int SLIDE_DURATION_MS = 150;
constexpr int SCRIM_ALPHA       = 60;
} // namespace

// One mode in the menu.
class NavigationItem : public QAbstractButton
{
public:
    NavigationItem(const AppMode& mode, QWidget* parent) : QAbstractButton(parent), m_mode(mode)
    {
        setText(ModeInfo::title(mode));
        setFixedHeight(ITEM_HEIGHT);
        setFocusPolicy(Qt::TabFocus);
        setAttribute(Qt::WA_Hover);
        setCheckable(true);
    }

    [[nodiscard]] const AppMode& mode() const { return m_mode; }

protected:
    void focusInEvent(QFocusEvent* event) override
    {
        // The menu opens with the focus on the current mode; only someone who
        // moves it with the keyboard needs to see where it is.
        m_outlined = event->reason() == Qt::TabFocusReason || event->reason() == Qt::BacktabFocusReason;
        QAbstractButton::focusInEvent(event);
    }

    void paintEvent(QPaintEvent*) override
    {
        const ThemeColors& colors = ThemeManager::instance().colors();
        QPainter painter(this);
        painter.setLayoutDirection(layoutDirection());
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(hasFocus() == true && m_outlined == true ? QPen(colors.text) : QPen(Qt::NoPen));
        if (isDown() == true)
        {
            painter.setBrush(colors.subtle.pressed);
        }
        else if (underMouse() == true || isChecked() == true)
        {
            painter.setBrush(colors.subtle.hover);
        }
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), ITEM_RADIUS, ITEM_RADIUS);
        if (isChecked() == true)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(colors.accentOnWindow);
            painter.drawRoundedRect(mirrored(QRect(0, (height() - PILL_HEIGHT) / 2, PILL_WIDTH, PILL_HEIGHT)),
                                    PILL_WIDTH / 2.0, PILL_WIDTH / 2.0);
        }
        const QRect icon(ITEM_ICON_LEFT, (height() - ITEM_ICON_SIZE) / 2, ITEM_ICON_SIZE, ITEM_ICON_SIZE);
        SvgIcon::paint(&painter, mirrored(icon), ModeInfo::icon(m_mode), colors.text);
        QFont textFont = font();
        textFont.setPixelSize(ITEM_FONT_SIZE);
        painter.setFont(textFont);
        painter.setPen(colors.text);
        const QRect area = mirrored(rect().adjusted(ITEM_TEXT_LEFT, 0, -PANE_MARGIN, 0));
        painter.drawText(area, Qt::AlignLeft | Qt::AlignVCenter,
                         painter.fontMetrics().elidedText(text(), Qt::ElideRight, area.width()));
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        {
            click();
            return;
        }
        QAbstractButton::keyPressEvent(event);
    }

private:
    // For the languages that are written from right to left.
    [[nodiscard]] QRect mirrored(const QRect& area) const
    {
        return QStyle::visualRect(layoutDirection(), rect(), area);
    }

    AppMode m_mode;
    bool m_outlined = false;
};

NavigationPane::NavigationPane(QWidget* parent)
    : QWidget(parent), m_pane(new QWidget(this)), m_scroll(new QScrollArea(m_pane)),
      m_animation(new QPropertyAnimation(this, "shown", this))
{
    hide();
    QVBoxLayout* layout = new QVBoxLayout(m_pane);
    layout->setContentsMargins(PANE_MARGIN, PANE_MARGIN, PANE_MARGIN, PANE_MARGIN);
    layout->setSpacing(PANE_MARGIN);
    CalcButton* menu = new CalcButton(QStringLiteral("@list"), CalcButton::Role::Subtle, tr("Close menu"), m_pane);
    connect(menu, &QAbstractButton::clicked, this, &NavigationPane::dismiss);
    layout->addWidget(menu, 0, Qt::AlignLeft);

    QWidget* list = new QWidget;
    QVBoxLayout* items = new QVBoxLayout(list);
    items->setContentsMargins(0, 0, 0, 0);
    items->setSpacing(1);
    const auto addHeading = [list, items](const QString& text)
    {
        QLabel* heading = new QLabel(text, list);
        QFont headingFont = heading->font();
        headingFont.setPixelSize(HEADING_FONT_SIZE);
        headingFont.setWeight(QFont::DemiBold);
        heading->setFont(headingFont);
        heading->setMargin(HEADING_MARGIN);
        items->addWidget(heading);
    };
    addHeading(tr("Calculator"));
    bool converters = false;
    for (const AppMode& mode : AppMode::all())
    {
        if (converters == false && mode.kind == AppMode::Kind::Converter)
        {
            converters = true;
            addHeading(tr("Converter"));
        }
        addItem(list, mode);
    }
    items->addStretch();

    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->viewport()->setAutoFillBackground(false);
    m_scroll->setWidget(list);
    // After setWidget(), which turns it on.
    list->setAutoFillBackground(false);
    layout->addWidget(m_scroll, 1);
    addItem(m_pane, AppMode{AppMode::Kind::Settings, {}});

    connect(m_animation, &QPropertyAnimation::finished, this, [this]()
    {
        setVisible(m_shown > 0.0);
    });
}

void NavigationPane::addItem(QWidget* parent, const AppMode& mode)
{
    NavigationItem* item = new NavigationItem(mode, parent);
    parent->layout()->addWidget(item);
    m_items.append(item);
    connect(item, &QAbstractButton::clicked, this, [this, item]()
    {
        dismiss();
        emit modeChosen(item->mode());
    });
}

void NavigationPane::open(const AppMode& current)
{
    setGeometry(parentWidget()->rect());
    show();
    raise();
    for (NavigationItem* item : std::as_const(m_items))
    {
        const bool isCurrent = item->mode() == current;
        item->setChecked(isCurrent);
        if (isCurrent == true)
        {
            // For the arrow keys, without the outline a Tab press would show.
            m_scroll->ensureWidgetVisible(item);
            item->setFocus(Qt::OtherFocusReason);
        }
    }
    m_animation->stop();
    m_animation->setDuration(style()->styleHint(QStyle::SH_Widget_Animation_Duration) > 0 ? SLIDE_DURATION_MS : 0);
    m_animation->setEasingCurve(QEasingCurve::OutCubic);
    m_animation->setStartValue(m_shown);
    m_animation->setEndValue(1.0);
    m_animation->start();
}

void NavigationPane::dismiss()
{
    if (isVisible() == false) return;
    m_animation->stop();
    m_animation->setStartValue(m_shown);
    m_animation->setEndValue(0.0);
    m_animation->start();
}

void NavigationPane::setShown(const qreal shown)
{
    m_shown = shown;
    arrange();
    update();
}

int NavigationPane::paneWidth() const
{
    return qMin(PANE_WIDTH, width() - PANE_MIN_REST);
}

void NavigationPane::arrange()
{
    const int paneSize = paneWidth();
    const QRect area(qRound(paneSize * (m_shown - 1.0)), 0, paneSize, height());
    m_pane->setGeometry(QStyle::visualRect(layoutDirection(), rect(), area));
}

void NavigationPane::paintEvent(QPaintEvent*)
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    QPainter painter(this);
    painter.fillRect(rect(), QColor(0, 0, 0, qRound(SCRIM_ALPHA * m_shown)));
    painter.fillRect(m_pane->geometry(), colors.sheet);
    const QRect pane = m_pane->geometry();
    painter.fillRect(QRect(isRightToLeft() == true ? pane.left() : pane.right(), 0, 1, height()), colors.border);
}

void NavigationPane::resizeEvent(QResizeEvent*)
{
    arrange();
}

void NavigationPane::mousePressEvent(QMouseEvent* event)
{
    if (m_pane->geometry().contains(event->position().toPoint()) == false)
    {
        dismiss();
    }
}

void NavigationPane::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape)
    {
        dismiss();
    }
    // Everything else stops here: the calculator is behind the menu.
}
