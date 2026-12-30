#include "flyout.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

#include "../themeManager.h"

namespace
{
constexpr int WINDOW_MARGIN = 6;
constexpr int SHEET_PADDING = 6;
constexpr int ANCHOR_GAP    = 2;
constexpr qreal SHEET_RADIUS = 7.0;
// A soft shadow of this many rings, each a little fainter.
constexpr int SHADOW_SIZE  = 6;
constexpr int SHADOW_ALPHA = 5;
constexpr int MAX_FILL_WIDTH = 420;
} // namespace

Flyout::Flyout(const QWidget* anchor, QWidget* content, const Placement placement)
    : QWidget(anchor->window()), m_anchor(anchor), m_content(content), m_placement(placement),
      m_previousFocus(QApplication::focusWidget())
{
    setFocusPolicy(Qt::StrongFocus);
    setGeometry(parentWidget()->rect());
    content->setParent(this);
    fit();
    parentWidget()->installEventFilter(this);
    show();
    raise();
    // The content's first field when it has one, so typing goes there.
    setFocus();
    if (content->focusProxy() != nullptr)
    {
        content->setFocus();
    }
}

void Flyout::fit()
{
    m_sheet = sheetRect();
    m_content->setGeometry(m_sheet.adjusted(SHEET_PADDING, SHEET_PADDING, -SHEET_PADDING, -SHEET_PADDING));
    update();
}

QSize Flyout::contentSize() const
{
    QSize size = m_content->sizeHint().expandedTo(m_content->minimumSize()).boundedTo(m_content->maximumSize());
    if (m_content->hasHeightForWidth() == true)
    {
        size.setHeight(m_content->heightForWidth(size.width()));
    }
    return size;
}

QRect Flyout::sheetRect() const
{
    const QRect area = rect().adjusted(WINDOW_MARGIN, WINDOW_MARGIN, -WINDOW_MARGIN, -WINDOW_MARGIN);
    if (m_placement == Placement::Fill)
    {
        QRect sheet = area;
        sheet.setWidth(qMin(sheet.width(), MAX_FILL_WIDTH));
        sheet.moveCenter(area.center());
        return sheet;
    }

    const QRect button(m_anchor->mapTo(parentWidget(), QPoint(0, 0)), m_anchor->size());
    const QSize wanted = contentSize() + QSize(2 * SHEET_PADDING, 2 * SHEET_PADDING);
    const int below = area.bottom() - button.bottom() - ANCHOR_GAP;
    const int above = button.top() - area.top() - ANCHOR_GAP;
    const bool goesBelow = wanted.height() <= below || below >= above;
    const int height = qMin(wanted.height(), qMax(below, above));
    const int width = qMin(wanted.width(), area.width());
    const int x = qBound(area.left(), button.left(), area.right() - width + 1);
    const int y = goesBelow == true ? button.bottom() + 1 + ANCHOR_GAP : button.top() - ANCHOR_GAP - height;
    return {x, y, width, height};
}

void Flyout::dismiss()
{
    if (m_dismissed == true) return;
    m_dismissed = true;
    hide();
    if (m_previousFocus != nullptr)
    {
        m_previousFocus->setFocus();
    }
    deleteLater();
}

bool Flyout::event(QEvent* event)
{
    // The content wants another size, e.g. for a longer text.
    if (event->type() == QEvent::LayoutRequest && m_anchor != nullptr)
    {
        fit();
    }
    return QWidget::event(event);
}

void Flyout::paintEvent(QPaintEvent*)
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, SHADOW_ALPHA));
    for (int ring = SHADOW_SIZE; ring > 0; --ring)
    {
        painter.drawRoundedRect(m_sheet.adjusted(-ring, -ring + 1, ring, ring + 1), SHEET_RADIUS + ring,
                                SHEET_RADIUS + ring);
    }
    painter.setPen(colors.border);
    painter.setBrush(colors.sheet);
    painter.drawRoundedRect(QRectF(m_sheet).adjusted(0.5, 0.5, -0.5, -0.5), SHEET_RADIUS, SHEET_RADIUS);
}

void Flyout::mousePressEvent(QMouseEvent* event)
{
    if (m_sheet.contains(event->position().toPoint()) == false)
    {
        dismiss();
    }
}

void Flyout::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape)
    {
        dismiss();
        return;
    }
    // The calculator's keys still work while more of them are shown, but not
    // while something is typed into the flyout.
    if (m_content->focusProxy() == nullptr)
    {
        QWidget::keyPressEvent(event);
    }
}

bool Flyout::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Resize)
    {
        dismiss();
    }
    return QWidget::eventFilter(watched, event);
}
