#include "bitPanel.h"

#include <QMouseEvent>
#include <QPainter>

#include "../themeManager.h"

namespace
{
constexpr int TOTAL_BITS     = 64;
constexpr int BITS_PER_ROW   = 16;
constexpr int BITS_PER_GROUP = 4;
constexpr int ROWS           = TOTAL_BITS / BITS_PER_ROW;
// The space between groups of four, in cells.
constexpr double GROUP_GAP = 0.7;
constexpr double COLUMNS   = BITS_PER_ROW + (BITS_PER_ROW / BITS_PER_GROUP - 1) * GROUP_GAP;

constexpr int MAX_DIGIT_SIZE = 20;
constexpr int INDEX_SIZE     = 10;
constexpr double DIGIT_WIDTH_SHARE = 0.95;
constexpr double DIGIT_HEIGHT_SHARE = 0.4;
constexpr qreal CELL_RADIUS  = 3.0;
constexpr int SIDE_MARGIN    = 6;
constexpr int MIN_ROW_HEIGHT = 36;
} // namespace

BitPanel::BitPanel(QWidget* parent) : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumHeight(ROWS * MIN_ROW_HEIGHT);
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, qOverload<>(&QWidget::update));
}

void BitPanel::setValue(const quint64 value, const int bits)
{
    m_value = value;
    m_bits = bits;
    update();
}

QRectF BitPanel::cell(const int bit) const
{
    const int row = ROWS - 1 - bit / BITS_PER_ROW;
    const int column = BITS_PER_ROW - 1 - bit % BITS_PER_ROW;
    const double cellWidth = (width() - 2 * SIDE_MARGIN) / COLUMNS;
    const double cellHeight = height() / static_cast<double>(ROWS);
    const int group = column / BITS_PER_GROUP;
    return {SIDE_MARGIN + (column + group * GROUP_GAP) * cellWidth, row * cellHeight, cellWidth, cellHeight};
}

int BitPanel::bitAt(const QPointF& position) const
{
    for (int bit = 0; bit < m_bits; ++bit)
    {
        if (cell(bit).contains(position) == true)
        {
            return bit;
        }
    }
    return -1;
}

void BitPanel::paintEvent(QPaintEvent*)
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    QPainter painter(this);
    // Not the app's direction, which a painter takes by itself.
    painter.setLayoutDirection(layoutDirection());
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF first = cell(0);
    QFont digitFont = font();
    digitFont.setPixelSize(qBound(1, qRound(qMin(first.width() / QFontMetricsF(digitFont).horizontalAdvance(
                                                     QLatin1Char('0')) * QFontInfo(digitFont).pixelSize()
                                                     * DIGIT_WIDTH_SHARE,
                                                 first.height() * DIGIT_HEIGHT_SHARE)), MAX_DIGIT_SIZE));
    QFont indexFont = font();
    indexFont.setPixelSize(INDEX_SIZE);
    const qreal digitHeight = QFontMetricsF(digitFont).height();
    const qreal indexHeight = QFontMetricsF(indexFont).height();

    for (int bit = 0; bit < TOTAL_BITS; ++bit)
    {
        const QRectF area = cell(bit);
        const bool isSet = ((m_value >> bit) & 1U) != 0;
        const qreal top = area.center().y() - (digitHeight + indexHeight) / 2.0;
        const QRectF digitArea(area.left(), top, area.width(), digitHeight);
        if (bit == m_hovered)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(colors.subtle.hover);
            painter.drawRoundedRect(digitArea, CELL_RADIUS, CELL_RADIUS);
        }
        digitFont.setWeight(isSet == true ? QFont::Bold : QFont::Normal);
        painter.setFont(digitFont);
        if (bit >= m_bits)
        {
            painter.setPen(colors.textDisabled);
        }
        else
        {
            painter.setPen(isSet == true ? colors.accentOnWindow : colors.textSecondary);
        }
        painter.drawText(digitArea, Qt::AlignCenter, isSet == true && bit < m_bits ? QStringLiteral("1")
                                                                                   : QStringLiteral("0"));
        if (bit % BITS_PER_GROUP == 0)
        {
            painter.setFont(indexFont);
            painter.setPen(bit < m_bits ? colors.textSecondary : colors.textDisabled);
            painter.drawText(area.adjusted(-area.width(), 0, 0, 0).adjusted(0, top + digitHeight - area.top(), 0, 0),
                             Qt::AlignRight | Qt::AlignTop, QString::number(bit) + QChar(QChar::Nbsp));
        }
    }
}

void BitPanel::mouseReleaseEvent(QMouseEvent* event)
{
    const int bit = bitAt(event->position());
    if (event->button() == Qt::LeftButton && bit >= 0)
    {
        emit toggled(bit);
    }
}

void BitPanel::mouseMoveEvent(QMouseEvent* event)
{
    const int bit = bitAt(event->position());
    if (bit == m_hovered) return;
    m_hovered = bit;
    update();
}

void BitPanel::leaveEvent(QEvent*)
{
    m_hovered = -1;
    update();
}
