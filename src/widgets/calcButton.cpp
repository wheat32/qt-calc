#include "calcButton.h"

#include <QFontMetricsF>
#include <QKeyEvent>
#include <QPainter>

#include "../themeManager.h"
#include "svgIcon.h"

namespace
{
constexpr qreal CORNER_RADIUS = 4.0;
constexpr qreal FOCUS_WIDTH   = 1.5;

constexpr int KEY_LABEL_SIZE    = 20;
constexpr int SUBTLE_LABEL_SIZE = 13;
constexpr int MIN_LABEL_SIZE    = 9;
// A key's label takes at most this part of its height.
constexpr double LABEL_HEIGHT_SHARE = 0.46;
constexpr int LABEL_MARGIN = 4;

constexpr int KEY_ICON_SIZE    = 18;
constexpr int SUBTLE_ICON_SIZE = 18;

constexpr int KEY_MIN_WIDTH   = 38;
constexpr int KEY_MIN_HEIGHT  = 26;
constexpr int KEY_WIDTH       = 74;
constexpr int KEY_HEIGHT      = 48;
constexpr int SUBTLE_HEIGHT   = 34;
constexpr int SUBTLE_PADDING  = 10;
constexpr int SUBTLE_MIN_WIDTH = 34;

constexpr int ARROW_SIZE = 12;
constexpr int ARROW_GAP  = 4;

constexpr int CHECKED_LINE_HEIGHT = 3;
constexpr int CHECKED_LINE_WIDTH  = 18;

// Raised and lowered parts: their size, and how far they move, as parts of
// the font's size and height.
constexpr double SMALL_SCALE = 0.68;
constexpr double RAISE_SHARE = 0.36;
constexpr double LOWER_SHARE = 0.16;

struct Run
{
    enum class Position { Normal, Raised, Lowered };

    QString text;
    Position position = Position::Normal;
};

QList<Run> parseMarkup(const QString& markup)
{
    QList<Run> runs;
    QString plain;
    qsizetype i = 0;
    const auto flush = [&runs, &plain]()
    {
        if (plain.isEmpty() == false)
        {
            runs.append({plain, Run::Position::Normal});
        }
        plain.clear();
    };
    while (i < markup.size())
    {
        const QChar c = markup.at(i);
        const bool opens = (c == QLatin1Char('^') || c == QLatin1Char('_')) && i + 1 < markup.size()
            && markup.at(i + 1) == QLatin1Char('{');
        const qsizetype end = opens == true ? markup.indexOf(QLatin1Char('}'), i) : -1;
        if (end < 0)
        {
            plain += c;
            ++i;
            continue;
        }
        flush();
        runs.append({markup.sliced(i + 2, end - i - 2),
                     c == QLatin1Char('^') ? Run::Position::Raised : Run::Position::Lowered});
        i = end + 1;
    }
    flush();
    return runs;
}

QFont fontFor(const Run& run, const QFont& font)
{
    if (run.position == Run::Position::Normal)
    {
        return font;
    }
    QFont small = font;
    small.setPixelSize(qMax(1, qRound(font.pixelSize() * SMALL_SCALE)));
    return small;
}
} // namespace

namespace MarkupText
{
qreal width(const QString& markup, const QFont& font)
{
    qreal total = 0.0;
    for (const Run& run : parseMarkup(markup))
    {
        total += QFontMetricsF(fontFor(run, font)).horizontalAdvance(run.text);
    }
    return total;
}

void paint(QPainter* painter, const QRectF& rect, const QString& markup, const QFont& font,
           const Qt::Alignment alignment)
{
    const QFontMetricsF metrics(font);
    qreal x = rect.left();
    const qreal spare = rect.width() - width(markup, font);
    if (alignment.testFlag(Qt::AlignHCenter) == true)
    {
        x += spare / 2.0;
    }
    else if (alignment.testFlag(Qt::AlignRight) == true)
    {
        x += spare;
    }
    // Centered on the capitals and digits, not on the line with its room for
    // descenders, so labels sit in the middle of their keys.
    const qreal baseline = rect.center().y() + metrics.capHeight() / 2.0;
    for (const Run& run : parseMarkup(markup))
    {
        const QFont runFont = fontFor(run, font);
        qreal y = baseline;
        if (run.position == Run::Position::Raised)
        {
            y -= metrics.height() * RAISE_SHARE;
        }
        else if (run.position == Run::Position::Lowered)
        {
            y += metrics.height() * LOWER_SHARE;
        }
        painter->setFont(runFont);
        painter->drawText(QPointF(x, y), run.text);
        x += QFontMetricsF(runFont).horizontalAdvance(run.text);
    }
}
} // namespace MarkupText

CalcButton::CalcButton(const QString& label, const Role role, const QString& name, QWidget* parent)
    : QAbstractButton(parent), m_label(label), m_role(role),
      m_labelSize(role == Role::Subtle ? SUBTLE_LABEL_SIZE : KEY_LABEL_SIZE)
{
    // A click leaves the keyboard with the page, which reads the digits.
    setFocusPolicy(Qt::TabFocus);
    setAttribute(Qt::WA_Hover);
    if (role == Role::Subtle)
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    }
    else
    {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    setName(name);
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, qOverload<>(&QWidget::update));
}

void CalcButton::setLabel(const QString& label)
{
    if (m_label == label) return;
    m_label = label;
    updateGeometry();
    update();
}

void CalcButton::setName(const QString& name, const QString& shortcut)
{
    setAccessibleName(name.isEmpty() == true ? m_label : name);
    setToolTip(shortcut.isEmpty() == true ? name : QStringLiteral("%1 (%2)").arg(name, shortcut));
}

void CalcButton::setHasMenu(const bool hasMenu)
{
    m_hasMenu = hasMenu;
    updateGeometry();
}

void CalcButton::setLeftAligned(const bool leftAligned)
{
    m_leftAligned = leftAligned;
    update();
}

void CalcButton::setLabelSize(const int pixels)
{
    m_labelSize = pixels;
    updateGeometry();
    update();
}

void CalcButton::setBold(const bool bold)
{
    m_bold = bold;
    update();
}

void CalcButton::setLabelScale(const double scale)
{
    m_labelScale = scale;
    update();
}

void CalcButton::setFilledWhenChecked(const bool filled)
{
    m_filledWhenChecked = filled;
    update();
}

bool CalcButton::isIcon() const
{
    return m_label.size() > 1 && m_label.startsWith(QLatin1Char('@')) == true;
}

QFont CalcButton::labelFont(const int pixels) const
{
    QFont result = font();
    result.setPixelSize(pixels);
    result.setWeight(m_bold == true ? QFont::DemiBold : QFont::Normal);
    return result;
}

QSize CalcButton::sizeHint() const
{
    if (m_role != Role::Subtle)
    {
        return {KEY_WIDTH, KEY_HEIGHT};
    }
    qreal content = isIcon() == true ? SUBTLE_ICON_SIZE : MarkupText::width(m_label, labelFont(m_labelSize));
    if (m_hasMenu == true)
    {
        content += ARROW_GAP + ARROW_SIZE;
    }
    return {qMax(SUBTLE_MIN_WIDTH, qCeil(content) + 2 * SUBTLE_PADDING), SUBTLE_HEIGHT};
}

QSize CalcButton::minimumSizeHint() const
{
    if (m_role != Role::Subtle)
    {
        return {KEY_MIN_WIDTH, KEY_MIN_HEIGHT};
    }
    return {isIcon() == true ? SUBTLE_MIN_WIDTH : KEY_MIN_WIDTH, KEY_MIN_HEIGHT};
}

void CalcButton::paintEvent(QPaintEvent*)
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    const bool filled = m_role == Role::Accent || (m_filledWhenChecked == true && isChecked() == true);
    const ButtonColors* background = &colors.subtle;
    if (filled == true)
    {
        background = &colors.accent;
    }
    else if (m_role == Role::Number)
    {
        background = &colors.number;
    }
    else if (m_role == Role::Function)
    {
        background = &colors.function;
    }

    QColor fill = background->normal;
    QColor text = filled == true ? colors.accentText : colors.text;
    if (isEnabled() == false)
    {
        fill = m_role == Role::Subtle ? QColor(Qt::transparent) : colors.function.normal;
        text = colors.textDisabled;
    }
    else if (isDown() == true)
    {
        fill = background->pressed;
    }
    else if (underMouse() == true)
    {
        fill = background->hover;
    }

    QPainter painter(this);
    // Not the app's direction, which a painter takes by itself.
    painter.setLayoutDirection(layoutDirection());
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    const QRectF area(rect());
    if (fill.alpha() > 0)
    {
        // White keys on a light window need an outline to stand out.
        if (colors.dark == false && m_role != Role::Subtle && filled == false)
        {
            painter.setPen(QPen(colors.border, 1.0));
        }
        painter.setBrush(fill);
        painter.drawRoundedRect(area.adjusted(0.5, 0.5, -0.5, -0.5), CORNER_RADIUS, CORNER_RADIUS);
    }
    if (hasFocus() == true)
    {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(colors.text, FOCUS_WIDTH));
        painter.drawRoundedRect(area.adjusted(1.0, 1.0, -1.0, -1.0), CORNER_RADIUS, CORNER_RADIUS);
    }

    QRectF content = area.adjusted(LABEL_MARGIN, 0, -LABEL_MARGIN, 0);
    if (m_hasMenu == true)
    {
        content.setRight(content.right() - ARROW_GAP - ARROW_SIZE);
    }
    painter.setPen(text);
    if (isIcon() == true)
    {
        const int size = qRound((m_role == Role::Subtle ? SUBTLE_ICON_SIZE : KEY_ICON_SIZE) * m_labelScale);
        const QRectF iconArea(content.center().x() - size / 2.0, content.center().y() - size / 2.0, size, size);
        SvgIcon::paint(&painter, iconArea, m_label.sliced(1), text);
    }
    else
    {
        int size = qRound(m_labelSize * m_labelScale);
        if (m_role != Role::Subtle)
        {
            size = qMin(size, qRound(height() * LABEL_HEIGHT_SHARE));
        }
        while (size > MIN_LABEL_SIZE && MarkupText::width(m_label, labelFont(size)) > content.width())
        {
            --size;
        }
        const Qt::Alignment start = isRightToLeft() == true ? Qt::AlignRight : Qt::AlignLeft;
        const Qt::Alignment alignment = m_leftAligned == true ? start : Qt::AlignHCenter;
        MarkupText::paint(&painter, content, m_label, labelFont(size), alignment);
        if (m_hasMenu == true)
        {
            const qreal used = MarkupText::width(m_label, labelFont(size));
            const qreal labelRight = m_leftAligned == true ? content.left() + used
                                                            : content.center().x() + used / 2.0;
            content.setLeft(labelRight);
        }
    }
    if (m_hasMenu == true)
    {
        const qreal left = isIcon() == true ? content.right() : content.left();
        const QRectF arrow(left + ARROW_GAP, area.center().y() - ARROW_SIZE / 2.0, ARROW_SIZE, ARROW_SIZE);
        SvgIcon::paint(&painter, arrow, QStringLiteral("chevron-down"), text);
    }

    if (isChecked() == true && filled == false)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(colors.accentOnWindow);
        const QRectF line(area.center().x() - CHECKED_LINE_WIDTH / 2.0, area.bottom() - CHECKED_LINE_HEIGHT - 1,
                          CHECKED_LINE_WIDTH, CHECKED_LINE_HEIGHT);
        painter.drawRoundedRect(line, CHECKED_LINE_HEIGHT / 2.0, CHECKED_LINE_HEIGHT / 2.0);
    }
}

void CalcButton::keyPressEvent(QKeyEvent* event)
{
    // Enter is the equals key wherever the focus is; Space presses the button.
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
    {
        event->ignore();
        return;
    }
    QAbstractButton::keyPressEvent(event);
}

void CalcButton::enterEvent(QEnterEvent* event)
{
    update();
    QAbstractButton::enterEvent(event);
}

void CalcButton::leaveEvent(QEvent* event)
{
    update();
    QAbstractButton::leaveEvent(event);
}
