#include "displayLabel.h"

#include <QFontMetricsF>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include "../themeManager.h"

namespace
{
constexpr int SIDE_MARGIN = 6;
constexpr int VERTICAL_MARGIN = 2;
constexpr int FADE_WIDTH = 24;
constexpr double LINE_HEIGHT = 1.3;
// From this height of the window on, results are larger.
constexpr int TALL_WINDOW = 800;
constexpr double GROWTH = 1.5;
} // namespace

DisplayLabel::DisplayLabel(QWidget* parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, qOverload<>(&QWidget::update));
}

void DisplayLabel::setText(const QString& text)
{
    if (m_text == text) return;
    m_text = text;
    m_scroll = 0;
    setAccessibleName(text);
    update();
}

void DisplayLabel::setSizes(const int smallest, const int largest)
{
    m_smallest = smallest;
    m_largest = largest;
    updateGeometry();
    update();
}

void DisplayLabel::setGrows(const bool grows)
{
    m_grows = grows;
    update();
}

void DisplayLabel::setBold(const bool bold)
{
    m_bold = bold;
    update();
}

void DisplayLabel::setSecondary(const bool secondary)
{
    m_secondary = secondary;
    update();
}

void DisplayLabel::setAlignment(const Qt::Alignment alignment)
{
    m_alignment = alignment;
    update();
}

QFont DisplayLabel::fontOf(const int pixels) const
{
    QFont result = font();
    result.setPixelSize(pixels);
    result.setWeight(m_bold == true ? QFont::DemiBold : QFont::Normal);
    return result;
}

int DisplayLabel::fittingSize() const
{
    const int available = width() - 2 * SIDE_MARGIN;
    const bool isTall = m_grows == true && window()->height() >= TALL_WINDOW;
    const int largest = isTall == true ? qRound(m_largest * GROWTH) : m_largest;
    int size = qBound(m_smallest, qRound((height() - 2 * VERTICAL_MARGIN) / LINE_HEIGHT), largest);
    while (size > m_smallest && QFontMetricsF(fontOf(size)).horizontalAdvance(m_text) > available)
    {
        --size;
    }
    return size;
}

QSize DisplayLabel::sizeHint() const
{
    return {0, qRound(m_largest * LINE_HEIGHT) + 2 * VERTICAL_MARGIN};
}

QSize DisplayLabel::minimumSizeHint() const
{
    return {0, qRound(m_smallest * LINE_HEIGHT) + 2 * VERTICAL_MARGIN};
}

void DisplayLabel::paintEvent(QPaintEvent*)
{
    if (m_text.isEmpty() == true) return;
    const ThemeColors& colors = ThemeManager::instance().colors();
    QPainter painter(this);
    const QFont textFont = fontOf(fittingSize());
    const QFontMetricsF metrics(textFont);
    const QRectF area = QRectF(rect()).adjusted(SIDE_MARGIN, 0, -SIDE_MARGIN, 0);
    const qreal textWidth = metrics.horizontalAdvance(m_text);
    const qreal overflow = qMax(0.0, textWidth - area.width());
    m_scroll = qBound(0, m_scroll, qCeil(overflow));

    // Numbers read from left to right in every language.
    painter.setLayoutDirection(Qt::LeftToRight);
    painter.setFont(textFont);
    painter.setPen(m_secondary == true ? colors.textSecondary : colors.text);
    qreal x = area.right() - textWidth + m_scroll;
    if (overflow == 0.0 && m_alignment.testFlag(Qt::AlignLeft) == true && isRightToLeft() == false)
    {
        x = area.left();
    }
    const qreal baseline = area.center().y() + metrics.capHeight() / 2.0;
    painter.drawText(QPointF(x, baseline), m_text);

    // Fade out the sides where there is more.
    const auto fade = [&painter, &colors, this](const qreal from, const qreal to)
    {
        QColor clear = colors.window;
        clear.setAlpha(0);
        QLinearGradient gradient(from, 0, to, 0);
        gradient.setColorAt(0, colors.window);
        gradient.setColorAt(1, clear);
        painter.fillRect(QRectF(qMin(from, to), 0, FADE_WIDTH, height()), gradient);
    };
    if (overflow - m_scroll > 0.0)
    {
        fade(0, FADE_WIDTH);
    }
    if (m_scroll > 0)
    {
        fade(width(), width() - FADE_WIDTH);
    }
}

void DisplayLabel::wheelEvent(QWheelEvent* event)
{
    const QPoint delta = event->angleDelta();
    m_scroll += delta.x() != 0 ? delta.x() : delta.y();
    update();
    event->accept();
}

void DisplayLabel::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && rect().contains(event->position().toPoint()) == true)
    {
        emit clicked();
    }
    QWidget::mouseReleaseEvent(event);
}
