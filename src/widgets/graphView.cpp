#include "graphView.h"

#include <QKeyEvent>
#include <QKeySequence>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

#include <cmath>

#include "../math/contour.h"
#include "../themeManager.h"
#include "calcButton.h"

namespace
{
constexpr double DEFAULT_SCALE = 26.0;
constexpr double MIN_SCALE     = 1e-7;
constexpr double MAX_SCALE     = 1e10;
constexpr double ZOOM_STEP     = 1.35;
constexpr double WHEEL_NOTCH   = 120.0;
constexpr double WHEEL_FACTOR  = 1.2;
constexpr double PAN_KEY_STEP  = 40.0; // pixels

constexpr double MIN_GRID_PIXELS  = 48.0;
constexpr double MINOR_PER_MAJOR  = 5.0;
constexpr int GRID_LABEL_SIZE     = 11;
constexpr int GRID_LABEL_MARGIN   = 4;
constexpr int GRID_LABEL_DIGITS   = 6;
constexpr double GRID_EPSILON     = 1e-9;
constexpr double NUMBER_OUTLINE_WIDTH = 4.0;

constexpr double CURVE_WIDTH = 2.2;
constexpr int CONTOUR_CELL_PIXELS = 4;
constexpr double TRACE_DISTANCE = 24.0;
constexpr double TRACE_RADIUS   = 4.5;
constexpr int TRACE_DIGITS      = 5;
constexpr int TRACE_PADDING     = 6;
constexpr int TRACE_GAP         = 10;
constexpr double PIXEL_LIMIT    = 1e6; // beyond this the painter gets inexact

constexpr int BUTTON_MARGIN = 6;
constexpr qreal AREA_RADIUS = 6.0;
constexpr QSize MINIMUM_SIZE(200, 140);
constexpr QSize PREFERRED_SIZE(320, 280);

QColor backgroundColor()
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    return colors.dark == true ? colors.function.pressed : colors.number.normal;
}
} // namespace

GraphView::GraphView(QWidget* parent)
    : QWidget(parent), m_scale(DEFAULT_SCALE),
      m_zoomIn(new CalcButton(QStringLiteral("@zoom-in"), CalcButton::Role::Function, QString(), this)),
      m_zoomOut(new CalcButton(QStringLiteral("@zoom-out"), CalcButton::Role::Function, QString(), this)),
      m_reset(new CalcButton(QStringLiteral("@fullscreen"), CalcButton::Role::Function, QString(), this))
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setLayoutDirection(Qt::LeftToRight); // x grows to the right in every language
    setAccessibleName(tr("Graph"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::CrossCursor);
    for (CalcButton* button : {m_zoomIn, m_zoomOut, m_reset})
    {
        button->setCursor(Qt::ArrowCursor);
    }
    m_zoomIn->setName(tr("Zoom in"), QKeySequence(Qt::CTRL | Qt::Key_Plus).toString(QKeySequence::NativeText));
    m_zoomOut->setName(tr("Zoom out"), QKeySequence(Qt::CTRL | Qt::Key_Minus).toString(QKeySequence::NativeText));
    m_reset->setName(tr("Reset view"), QKeySequence(Qt::CTRL | Qt::Key_0).toString(QKeySequence::NativeText));
    connect(m_zoomIn, &QAbstractButton::clicked, this, &GraphView::zoomIn);
    connect(m_zoomOut, &QAbstractButton::clicked, this, &GraphView::zoomOut);
    connect(m_reset, &QAbstractButton::clicked, this, &GraphView::resetView);
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, qOverload<>(&QWidget::update));
}

QSize GraphView::sizeHint() const
{
    return PREFERRED_SIZE;
}

QSize GraphView::minimumSizeHint() const
{
    return MINIMUM_SIZE;
}

void GraphView::setCurves(const QList<Curve>& curves)
{
    m_curves = curves;
    viewChanged();
}

void GraphView::setAngleUnit(const AngleUnit unit)
{
    m_angleUnit = unit;
    viewChanged();
}

void GraphView::setNumbersOnTop(const bool onTop)
{
    m_numbersOnTop = onTop;
    update();
}

QRectF GraphView::visibleArea() const
{
    const QPointF topLeft = toPoint(QPointF(0, 0));
    const QSizeF size(width() / m_scale, height() / m_scale);
    // y grows upward in the coordinate system: top() is the smallest y.
    return {QPointF(topLeft.x(), topLeft.y() - size.height()), size};
}

QPointF GraphView::toPixel(const QPointF& point) const
{
    return {width() / 2.0 + (point.x() - m_center.x()) * m_scale,
            height() / 2.0 - (point.y() - m_center.y()) * m_scale};
}

QPointF GraphView::toPoint(const QPointF& pixel) const
{
    return {m_center.x() + (pixel.x() - width() / 2.0) / m_scale,
            m_center.y() - (pixel.y() - height() / 2.0) / m_scale};
}

void GraphView::zoom(const double factor, const QPointF& center)
{
    const double scale = qBound(MIN_SCALE, m_scale * factor, MAX_SCALE);
    const QPointF fixed = toPoint(center);
    m_scale = scale;
    m_center += fixed - toPoint(center);
    viewChanged();
}

void GraphView::resetView()
{
    m_scale = DEFAULT_SCALE;
    m_center = QPointF();
    viewChanged();
}

void GraphView::setSection(const Section& section)
{
    m_center = section.center;
    m_scale = section.scale;
    viewChanged();
}

void GraphView::viewChanged()
{
    m_linesValid = false;
    m_trace.reset();
    update();
}

void GraphView::updateLines()
{
    if (m_linesValid == true) return;
    m_linesValid = true;
    m_lines.clear();
    const QRectF area = visibleArea();
    for (const Curve& curve : std::as_const(m_curves))
    {
        QList<GraphMath::Polyline> found;
        if (curve.equation.isFunction() == true)
        {
            const auto function = [this, &curve](const double x) { return curve.equation.at(x, m_angleUnit); };
            found = GraphMath::curve(function, area, width());
        }
        else
        {
            const auto relation = [this, &curve](const double x, const double y)
            {
                return curve.equation.value(x, y, m_angleUnit);
            };
            found = GraphMath::contour(relation, area, qMax(1, width() / CONTOUR_CELL_PIXELS),
                                       qMax(1, height() / CONTOUR_CELL_PIXELS));
        }
        QList<QPolygonF> lines;
        lines.reserve(found.size());
        for (const GraphMath::Polyline& line : std::as_const(found))
        {
            QPolygonF pixels;
            pixels.reserve(line.size());
            for (const QPointF& point : line)
            {
                const QPointF pixel = toPixel(point);
                pixels.append(QPointF(pixel.x(), qBound(-PIXEL_LIMIT, pixel.y(), PIXEL_LIMIT)));
            }
            lines.append(pixels);
        }
        m_lines.append(lines);
    }
}

void GraphView::paintGrid(QPainter* painter) const
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    const QRectF area = visibleArea();
    const double major = GraphMath::gridStep(area.width(), width(), MIN_GRID_PIXELS);
    const double minor = major / MINOR_PER_MAJOR;
    const QPointF origin = toPixel(QPointF(0, 0));

    painter->setRenderHint(QPainter::Antialiasing, false);
    QColor faint = colors.border;
    faint.setAlphaF(0.4F);
    const auto lines = [this, painter, &area](const double step, const QColor& color)
    {
        painter->setPen(color);
        for (double index = std::ceil(area.left() / step); index * step <= area.right(); ++index)
        {
            const int x = qRound(toPixel(QPointF(index * step, 0)).x());
            painter->drawLine(x, 0, x, height());
        }
        for (double index = std::ceil(area.top() / step); index * step <= area.bottom(); ++index)
        {
            const int y = qRound(toPixel(QPointF(0, index * step)).y());
            painter->drawLine(0, y, width(), y);
        }
    };
    lines(minor, faint);
    lines(major, colors.border);

    painter->setPen(colors.textSecondary);
    painter->drawLine(0, qRound(origin.y()), width(), qRound(origin.y()));
    painter->drawLine(qRound(origin.x()), 0, qRound(origin.x()), height());
}

void GraphView::paintNumbers(QPainter* painter) const
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    const QRectF area = visibleArea();
    const double major = GraphMath::gridStep(area.width(), width(), MIN_GRID_PIXELS);
    const QPointF origin = toPixel(QPointF(0, 0));

    // The numbers stay in sight when their axis is not.
    QFont labelFont = font();
    labelFont.setPixelSize(GRID_LABEL_SIZE);
    painter->setFont(labelFont);
    const QFontMetricsF metrics(labelFont);
    const double labelY = qBound(0.0, origin.y() + GRID_LABEL_MARGIN,
                                 height() - metrics.height() - GRID_LABEL_MARGIN);
    const auto textOf = [major](const double value)
    {
        const double clean = std::abs(value) < major * GRID_EPSILON ? 0.0 : value;
        return QLocale().toString(clean, 'g', GRID_LABEL_DIGITS);
    };
    const auto drawNumber = [this, painter, &colors, &labelFont, &metrics](const QPointF& topLeft, const QString& text)
    {
        const QPointF baseline = topLeft + QPointF(0, metrics.ascent());
        if (m_numbersOnTop == true)
        {
            // An outline in the color of the background, to be readable on a curve.
            QPainterPath outline;
            outline.addText(baseline, labelFont, text);
            painter->strokePath(outline, QPen(backgroundColor(), NUMBER_OUTLINE_WIDTH, Qt::SolidLine, Qt::RoundCap,
                                              Qt::RoundJoin));
        }
        painter->setPen(colors.textSecondary);
        painter->drawText(baseline, text);
    };
    for (double index = std::ceil(area.left() / major); index * major <= area.right(); ++index)
    {
        if (index == 0.0) continue;
        const QString text = textOf(index * major);
        const double textWidth = metrics.horizontalAdvance(text);
        const double x = toPixel(QPointF(index * major, 0)).x() - textWidth / 2.0;
        drawNumber(QPointF(x, labelY), text);
    }
    for (double index = std::ceil(area.top() / major); index * major <= area.bottom(); ++index)
    {
        if (index == 0.0) continue;
        const QString text = textOf(index * major);
        const double textWidth = metrics.horizontalAdvance(text);
        const double x = qBound(static_cast<double>(GRID_LABEL_MARGIN), origin.x() - textWidth - GRID_LABEL_MARGIN,
                                width() - textWidth - GRID_LABEL_MARGIN);
        const double y = toPixel(QPointF(0, index * major)).y() - metrics.height() / 2.0;
        drawNumber(QPointF(x, y), text);
    }
}

void GraphView::paintTrace(QPainter* painter) const
{
    if (m_trace.has_value() == false) return;
    const ThemeColors& colors = ThemeManager::instance().colors();
    painter->setPen(QPen(colors.window, 1.5));
    painter->setBrush(m_trace->color);
    painter->drawEllipse(m_trace->pixel, TRACE_RADIUS, TRACE_RADIUS);

    const QString text = QStringLiteral("(%1; %2)")
        .arg(QLocale().toString(m_trace->value.x(), 'g', TRACE_DIGITS),
             QLocale().toString(m_trace->value.y(), 'g', TRACE_DIGITS));
    QFont labelFont = font();
    labelFont.setPixelSize(GRID_LABEL_SIZE + 1);
    painter->setFont(labelFont);
    const QFontMetricsF metrics(labelFont);
    QRectF box(0, 0, metrics.horizontalAdvance(text) + 2 * TRACE_PADDING, metrics.height() + TRACE_PADDING);
    box.moveBottomLeft(m_trace->pixel + QPointF(TRACE_GAP, -TRACE_GAP));
    if (box.right() > width())
    {
        box.moveRight(m_trace->pixel.x() - TRACE_GAP);
    }
    if (box.top() < 0)
    {
        box.moveTop(m_trace->pixel.y() + TRACE_GAP);
    }
    painter->setPen(colors.border);
    painter->setBrush(colors.sheet);
    painter->drawRoundedRect(box, CURVE_WIDTH, CURVE_WIDTH);
    painter->setPen(colors.text);
    painter->drawText(box, Qt::AlignCenter, text);
}

void GraphView::paintEvent(QPaintEvent*)
{
    updateLines();
    QPainter painter(this);
    // Not the app's direction, which a painter takes by itself.
    painter.setLayoutDirection(layoutDirection());
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect()), AREA_RADIUS, AREA_RADIUS);
    painter.setClipPath(clip);
    painter.fillRect(rect(), backgroundColor());
    paintGrid(&painter);
    if (m_numbersOnTop == false)
    {
        paintNumbers(&painter);
    }
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setBrush(Qt::NoBrush);
    for (int i = 0; i < m_lines.size(); ++i)
    {
        painter.setPen(QPen(m_curves.at(i).color, CURVE_WIDTH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        // Each on its own: a pattern of many lines is slow to draw as one path.
        for (const QPolygonF& line : m_lines.at(i))
        {
            painter.drawPolyline(line);
        }
    }
    if (m_numbersOnTop == true)
    {
        paintNumbers(&painter);
    }
    paintTrace(&painter);
}

void GraphView::resizeEvent(QResizeEvent*)
{
    const QSize size = m_zoomIn->minimumSizeHint();
    const int step = size.height() + 2;
    int y = BUTTON_MARGIN;
    for (CalcButton* button : {m_zoomIn, m_zoomOut, m_reset})
    {
        button->setGeometry(width() - size.width() - BUTTON_MARGIN, y, size.width(), size.height());
        y += step;
    }
    viewChanged();
}

void GraphView::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;
    m_dragStart = event->position();
    setCursor(Qt::ClosedHandCursor);
}

void GraphView::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragStart.has_value() == true)
    {
        const QPointF moved = event->position() - *m_dragStart;
        m_center += QPointF(-moved.x(), moved.y()) / m_scale;
        m_dragStart = event->position();
        viewChanged();
        return;
    }
    m_trace = traceAt(event->position());
    update();
}

void GraphView::mouseReleaseEvent(QMouseEvent*)
{
    m_dragStart.reset();
    setCursor(Qt::CrossCursor);
}

void GraphView::leaveEvent(QEvent*)
{
    m_trace.reset();
    update();
}

void GraphView::zoomIn()
{
    zoom(ZOOM_STEP, QRectF(rect()).center());
}

void GraphView::zoomOut()
{
    zoom(1.0 / ZOOM_STEP, QRectF(rect()).center());
}

void GraphView::wheelEvent(QWheelEvent* event)
{
    zoom(std::pow(WHEEL_FACTOR, event->angleDelta().y() / WHEEL_NOTCH), event->position());
    event->accept();
}

void GraphView::keyPressEvent(QKeyEvent* event)
{
    const double step = PAN_KEY_STEP / m_scale;
    switch (event->key())
    {
        case Qt::Key_Left:
            m_center.rx() -= step;
            break;

        case Qt::Key_Right:
            m_center.rx() += step;
            break;

        case Qt::Key_Up:
            m_center.ry() += step;
            break;

        case Qt::Key_Down:
            m_center.ry() -= step;
            break;

        case Qt::Key_Plus:
        case Qt::Key_Equal:
            zoomIn();
            return;

        case Qt::Key_Minus:
            zoomOut();
            return;

        case Qt::Key_0:
            resetView();
            return;

        default:
            QWidget::keyPressEvent(event);
            return;
    }
    viewChanged();
}

std::optional<GraphView::Trace> GraphView::traceAt(const QPointF& pixel) const
{
    std::optional<Trace> nearest;
    double nearestDistance = TRACE_DISTANCE;
    for (const Curve& curve : m_curves)
    {
        if (curve.equation.isFunction() == false) continue;
        const double x = toPoint(pixel).x();
        const double y = curve.equation.at(x, m_angleUnit);
        if (std::isfinite(y) == false) continue;
        const QPointF onCurve = toPixel(QPointF(x, y));
        const double distance = std::abs(onCurve.y() - pixel.y());
        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            nearest = Trace{onCurve, QPointF(x, y), curve.color};
        }
    }
    return nearest;
}
