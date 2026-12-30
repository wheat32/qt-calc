#include "graphView.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFileDialog>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStandardPaths>
#include <QTimer>
#include <QWheelEvent>

#include <cmath>

#include "../debug.h"
#include "../math/contour.h"
#include "../math/region.h"
#include "../themeManager.h"
#include "calcButton.h"
#include "flyout.h"
#include "graphPanels.h"

namespace
{
constexpr QPointF DEFAULT_SCALE(26.0, 26.0);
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
constexpr double NUMBER_OUTLINE_WIDTH = 4.0;

constexpr double CURVE_WIDTH = 2.2;
constexpr int CONTOUR_CELL_PIXELS = 4;
// The edge of an inequality that it does not include, in widths of the line.
const QList<qreal> DASHES = {4.0, 3.0};
constexpr double AREA_OPACITY = 0.2;
constexpr double TRACE_DISTANCE = 24.0;
constexpr double TRACE_RADIUS   = 4.5;
constexpr int TRACE_DIGITS      = 5;
constexpr int TRACE_PADDING     = 6;
constexpr int TRACE_GAP         = 10;
constexpr double KEY_POINT_RADIUS = 3.5;
constexpr double KEY_POINT_LINE   = 1.6;
constexpr double KEY_POINT_REACH  = 14.0; // the pointer is on it from here
constexpr int KEY_POINT_DIGITS    = 7;
constexpr double ROUNDING = 1e-9; // of what is in view, is taken for 0
constexpr double PIXEL_LIMIT    = 1e6; // beyond this the painter gets inexact

constexpr int BUTTON_MARGIN = 6;
constexpr qreal AREA_RADIUS = 6.0;
constexpr QSize MINIMUM_SIZE(200, 190);
constexpr QSize PREFERRED_SIZE(320, 280);

constexpr int NOTICE_MS      = 2500;
constexpr int NOTICE_PADDING = 8;
constexpr int NOTICE_MARGIN  = 12;

// The picture of a graph has this many pixels for each one on the screen, to be
// sharp in a document.
constexpr double PICTURE_RATIO = 2.0;
constexpr int LEGEND_TEXT_SIZE  = 13;
constexpr int LEGEND_LINE       = 22;
constexpr int LEGEND_MARGIN     = 12;
constexpr int LEGEND_KEY_WIDTH  = 4;
constexpr int LEGEND_KEY_HEIGHT = 14;
constexpr qreal LEGEND_KEY_RADIUS = 2.0;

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
      m_reset(new CalcButton(QStringLiteral("@fullscreen"), CalcButton::Role::Function, QString(), this)),
      m_range(new CalcButton(QStringLiteral("@aspect-ratio"), CalcButton::Role::Function, QString(), this)),
      m_picture(new CalcButton(QStringLiteral("@image"), CalcButton::Role::Function, QString(), this)),
      m_noticeTimer(new QTimer(this))
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setLayoutDirection(Qt::LeftToRight); // x grows to the right in every language
    setAccessibleName(tr("Graph"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCursor(Qt::CrossCursor);
    for (CalcButton* button : {m_zoomIn, m_zoomOut, m_reset, m_range, m_picture})
    {
        button->setCursor(Qt::ArrowCursor);
    }
    m_zoomIn->setName(tr("Zoom in"), QKeySequence(Qt::CTRL | Qt::Key_Plus).toString(QKeySequence::NativeText));
    m_zoomOut->setName(tr("Zoom out"), QKeySequence(Qt::CTRL | Qt::Key_Minus).toString(QKeySequence::NativeText));
    m_reset->setName(tr("Reset view"), QKeySequence(Qt::CTRL | Qt::Key_0).toString(QKeySequence::NativeText));
    connect(m_zoomIn, &QAbstractButton::clicked, this, &GraphView::zoomIn);
    connect(m_zoomOut, &QAbstractButton::clicked, this, &GraphView::zoomOut);
    connect(m_reset, &QAbstractButton::clicked, this, &GraphView::resetView);
    //: The button for typing which part of the graph is shown: from which x to which x, and the same for y.
    m_range->setName(tr("View range"));
    connect(m_range, &QAbstractButton::clicked, this, [this]()
    {
        ViewRangePanel* panel = new ViewRangePanel(this);
        const Flyout* flyout = new Flyout(m_range, panel);
        connect(panel, &ViewRangePanel::done, flyout, &Flyout::dismiss);
    });
    //: The button for copying or saving a picture of the graph.
    m_picture->setName(tr("Picture"));
    connect(m_picture, &QAbstractButton::clicked, this, [this]()
    {
        PicturePanel* panel = new PicturePanel;
        const Flyout* flyout = new Flyout(m_picture, panel);
        connect(panel, &PicturePanel::copyChosen, this, &GraphView::copyPicture);
        connect(panel, &PicturePanel::saveChosen, this, &GraphView::savePicture);
        connect(panel, &PicturePanel::done, flyout, &Flyout::dismiss);
    });
    m_noticeTimer->setSingleShot(true);
    m_noticeTimer->setInterval(NOTICE_MS);
    connect(m_noticeTimer, &QTimer::timeout, this, [this]()
    {
        m_notice.clear();
        update();
    });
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

void GraphView::setKeyPointsShown(const bool shown)
{
    if (m_keyPointsShown == shown) return;
    m_keyPointsShown = shown;
    viewChanged();
}

QRectF GraphView::visibleArea() const
{
    const QPointF topLeft = toPoint(QPointF(0, 0));
    const QSizeF size(width() / m_scale.x(), height() / m_scale.y());
    // y grows upward in the coordinate system: top() is the smallest y.
    return {QPointF(topLeft.x(), topLeft.y() - size.height()), size};
}

void GraphView::setVisibleArea(const QRectF& area)
{
    if (area.width() <= 0.0 || area.height() <= 0.0) return;
    m_center = area.center();
    m_scale = QPointF(qBound(MIN_SCALE, width() / area.width(), MAX_SCALE),
                      qBound(MIN_SCALE, height() / area.height(), MAX_SCALE));
    viewChanged();
}

QPointF GraphView::toPixel(const QPointF& point) const
{
    return {width() / 2.0 + (point.x() - m_center.x()) * m_scale.x(),
            height() / 2.0 - (point.y() - m_center.y()) * m_scale.y()};
}

QPointF GraphView::toPoint(const QPointF& pixel) const
{
    return {m_center.x() + (pixel.x() - width() / 2.0) / m_scale.x(),
            m_center.y() - (pixel.y() - height() / 2.0) / m_scale.y()};
}

void GraphView::zoom(const double factor, const QPointF& center)
{
    // Both axes by the same, also when one of them has reached its limit.
    const double smallest = qMin(m_scale.x(), m_scale.y());
    const double largest = qMax(m_scale.x(), m_scale.y());
    const double possible = qBound(qMin(1.0, MIN_SCALE / smallest), factor, qMax(1.0, MAX_SCALE / largest));
    const QPointF fixed = toPoint(center);
    m_scale *= possible;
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
    m_plotsValid = false;
    m_trace.reset();
    update();
}

void GraphView::updatePlots()
{
    if (m_plotsValid == true) return;
    m_plotsValid = true;
    m_keyPoints.clear();
    m_plots = makePlots(devicePixelRatioF(), m_keyPointsShown == true ? &m_keyPoints : nullptr);
}

QList<GraphView::Plot> GraphView::makePlots(const double ratio, QList<GraphMath::KeyPoint>* keyPoints) const
{
    const QRectF area = visibleArea();
    QList<Plot> plots;
    QList<GraphMath::CurveShape> shapes;
    for (const Curve& curve : m_curves)
    {
        const GraphMath::Equation& equation = curve.equation;
        const AngleUnit unit = m_angleUnit;
        GraphMath::CurveShape shape;
        shape.relation = [&equation, unit](const double x, const double y) { return equation.value(x, y, unit); };
        QList<GraphMath::Polyline> found;
        if (equation.isFunction() == true)
        {
            shape.function = [&equation, unit](const double x) { return equation.at(x, unit); };
            found = GraphMath::curve(shape.function, area, width());
        }
        else
        {
            found = GraphMath::contour(shape.relation, area, qMax(1, width() / CONTOUR_CELL_PIXELS),
                                       qMax(1, height() / CONTOUR_CELL_PIXELS));
            shape.lines = found;
        }

        Plot plot;
        plot.lines.reserve(found.size());
        for (const GraphMath::Polyline& line : std::as_const(found))
        {
            QPolygonF pixels;
            pixels.reserve(line.size());
            for (const QPointF& point : line)
            {
                const QPointF pixel = toPixel(point);
                pixels.append(QPointF(pixel.x(), qBound(-PIXEL_LIMIT, pixel.y(), PIXEL_LIMIT)));
            }
            plot.lines.append(pixels);
        }
        if (equation.isInequality() == true)
        {
            const auto isTrue = [&equation, unit](const double x, const double y)
            {
                return equation.isTrue(x, y, unit);
            };
            const QImage share = GraphMath::region(isTrue, area, (QSizeF(size()) * ratio).toSize(), found);
            plot.area = QImage(share.size(), QImage::Format_ARGB32_Premultiplied);
            plot.area.fill(curve.color);
            QPainter painter(&plot.area);
            painter.setCompositionMode(QPainter::CompositionMode_DestinationIn);
            painter.drawImage(0, 0, share);
        }
        plots.append(plot);
        shapes.append(shape);
    }
    if (keyPoints != nullptr)
    {
        *keyPoints = GraphMath::keyPoints(shapes, area, size());
    }
    return plots;
}

void GraphView::paintGrid(QPainter* painter) const
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    const QRectF area = visibleArea();
    // From the scales, so that equal ones get equal steps to the last digit.
    const QPointF major(GraphMath::gridStep(1.0 / m_scale.x(), 1.0, MIN_GRID_PIXELS),
                        GraphMath::gridStep(1.0 / m_scale.y(), 1.0, MIN_GRID_PIXELS));
    const QPointF origin = toPixel(QPointF(0, 0));

    painter->setRenderHint(QPainter::Antialiasing, false);
    QColor faint = colors.border;
    faint.setAlphaF(0.4F);
    const auto lines = [this, painter, &area](const QPointF& step, const QColor& color)
    {
        painter->setPen(color);
        for (double index = std::ceil(area.left() / step.x()); index * step.x() <= area.right(); ++index)
        {
            const int x = qRound(toPixel(QPointF(index * step.x(), 0)).x());
            painter->drawLine(x, 0, x, height());
        }
        for (double index = std::ceil(area.top() / step.y()); index * step.y() <= area.bottom(); ++index)
        {
            const int y = qRound(toPixel(QPointF(0, index * step.y())).y());
            painter->drawLine(0, y, width(), y);
        }
    };
    lines(major / MINOR_PER_MAJOR, faint);
    lines(major, colors.border);

    painter->setPen(colors.textSecondary);
    painter->drawLine(0, qRound(origin.y()), width(), qRound(origin.y()));
    painter->drawLine(qRound(origin.x()), 0, qRound(origin.x()), height());
}

void GraphView::paintNumbers(QPainter* painter) const
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    const QRectF area = visibleArea();
    const double majorX = GraphMath::gridStep(1.0 / m_scale.x(), 1.0, MIN_GRID_PIXELS);
    const double majorY = GraphMath::gridStep(1.0 / m_scale.y(), 1.0, MIN_GRID_PIXELS);
    const QPointF origin = toPixel(QPointF(0, 0));

    // The numbers stay in sight when their axis is not.
    QFont labelFont = font();
    labelFont.setPixelSize(GRID_LABEL_SIZE);
    painter->setFont(labelFont);
    const QFontMetricsF metrics(labelFont);
    const double labelY = qBound(0.0, origin.y() + GRID_LABEL_MARGIN,
                                 height() - metrics.height() - GRID_LABEL_MARGIN);
    const auto textOf = [](const double value)
    {
        return QLocale().toString(value, 'g', GRID_LABEL_DIGITS);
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
    for (double index = std::ceil(area.left() / majorX); index * majorX <= area.right(); ++index)
    {
        if (index == 0.0) continue;
        const QString text = textOf(index * majorX);
        const double textWidth = metrics.horizontalAdvance(text);
        // Whole also at the edges of the view.
        const double x = qBound(static_cast<double>(GRID_LABEL_MARGIN),
                                toPixel(QPointF(index * majorX, 0)).x() - textWidth / 2.0,
                                width() - textWidth - GRID_LABEL_MARGIN);
        drawNumber(QPointF(x, labelY), text);
    }
    for (double index = std::ceil(area.top() / majorY); index * majorY <= area.bottom(); ++index)
    {
        if (index == 0.0) continue;
        const QString text = textOf(index * majorY);
        const double textWidth = metrics.horizontalAdvance(text);
        const double x = qBound(static_cast<double>(GRID_LABEL_MARGIN), origin.x() - textWidth - GRID_LABEL_MARGIN,
                                width() - textWidth - GRID_LABEL_MARGIN);
        const double y = qBound(0.0, toPixel(QPointF(0, index * majorY)).y() - metrics.height() / 2.0,
                                height() - metrics.height());
        drawNumber(QPointF(x, y), text);
    }
}

void GraphView::paintPlots(QPainter* painter, const QList<Plot>& plots) const
{
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(Qt::NoBrush);
    for (qsizetype i = 0; i < plots.size(); ++i)
    {
        const Curve& curve = m_curves.at(i);
        QPen pen(curve.color, CURVE_WIDTH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        if (curve.equation.isInequality() == true && curve.equation.includesCurve() == false)
        {
            pen.setDashPattern(DASHES);
            pen.setCapStyle(Qt::FlatCap);
        }
        painter->setPen(pen);
        // Each on its own: a pattern of many lines is slow to draw as one path.
        for (const QPolygonF& line : plots.at(i).lines)
        {
            painter->drawPolyline(line);
        }
    }
}

void GraphView::paintKeyPoints(QPainter* painter) const
{
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setBrush(backgroundColor());
    for (const GraphMath::KeyPoint& point : m_keyPoints)
    {
        painter->setPen(QPen(m_curves.at(point.curve).color, KEY_POINT_LINE));
        painter->drawEllipse(toPixel(point.point), KEY_POINT_RADIUS, KEY_POINT_RADIUS);
    }
}

void GraphView::paintTrace(QPainter* painter) const
{
    if (m_trace.has_value() == false) return;
    const ThemeColors& colors = ThemeManager::instance().colors();
    painter->setPen(QPen(colors.window, 1.5));
    painter->setBrush(m_trace->color);
    painter->drawEllipse(m_trace->pixel, TRACE_RADIUS, TRACE_RADIUS);

    const bool isKeyPoint = m_trace->name.isEmpty() == false;
    const int digits = isKeyPoint == true ? KEY_POINT_DIGITS : TRACE_DIGITS;
    const QString text = QStringLiteral("(%1; %2)")
        .arg(QLocale().toString(m_trace->value.x(), 'g', digits), QLocale().toString(m_trace->value.y(), 'g', digits));
    QFont labelFont = font();
    labelFont.setPixelSize(GRID_LABEL_SIZE + 1);
    painter->setFont(labelFont);
    const QFontMetricsF metrics(labelFont);
    const double textWidth = qMax(metrics.horizontalAdvance(text), metrics.horizontalAdvance(m_trace->name));
    const double nameHeight = isKeyPoint == true ? metrics.height() : 0.0;
    QRectF box(0, 0, textWidth + 2 * TRACE_PADDING, metrics.height() + nameHeight + TRACE_PADDING);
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
    QRectF textArea = box.adjusted(0, TRACE_PADDING / 2.0, 0, -TRACE_PADDING / 2.0);
    if (isKeyPoint == true)
    {
        painter->setPen(colors.textSecondary);
        painter->drawText(textArea, Qt::AlignHCenter | Qt::AlignTop, m_trace->name);
        textArea.setTop(textArea.top() + nameHeight);
    }
    painter->setPen(colors.text);
    painter->drawText(textArea, Qt::AlignCenter, text);
}

void GraphView::paintNotice(QPainter* painter) const
{
    if (m_notice.isEmpty() == true) return;
    const ThemeColors& colors = ThemeManager::instance().colors();
    painter->setFont(font());
    const int widest = width() - 2 * (NOTICE_MARGIN + NOTICE_PADDING);
    const QRect text = QFontMetrics(font()).boundingRect(QRect(0, 0, widest, height()),
                                                         Qt::AlignHCenter | Qt::TextWordWrap, m_notice);
    QRectF box(0, 0, text.width() + 2 * NOTICE_PADDING, text.height() + 2 * NOTICE_PADDING);
    box.moveCenter(QPointF(width() / 2.0, 0));
    box.moveBottom(height() - NOTICE_MARGIN);
    painter->setPen(colors.border);
    painter->setBrush(colors.sheet);
    painter->drawRoundedRect(box, AREA_RADIUS, AREA_RADIUS);
    painter->setPen(colors.text);
    painter->drawText(box, Qt::AlignCenter | Qt::TextWordWrap, m_notice);
}

void GraphView::paintGraph(QPainter* painter, const QList<Plot>& plots) const
{
    painter->fillRect(rect(), backgroundColor());
    // Under the grid, which is still to be read inside them.
    painter->setOpacity(AREA_OPACITY);
    for (const Plot& plot : plots)
    {
        if (plot.area.isNull() == true) continue;
        painter->drawImage(QRectF(rect()), plot.area);
    }
    painter->setOpacity(1.0);
    paintGrid(painter);
    if (m_numbersOnTop == false)
    {
        paintNumbers(painter);
    }
    paintPlots(painter, plots);
    if (m_numbersOnTop == true)
    {
        paintNumbers(painter);
    }
    paintKeyPoints(painter);
}

void GraphView::paintEvent(QPaintEvent*)
{
    updatePlots();
    QPainter painter(this);
    // Not the app's direction, which a painter takes by itself.
    painter.setLayoutDirection(layoutDirection());
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect()), AREA_RADIUS, AREA_RADIUS);
    painter.setClipPath(clip);
    paintGraph(&painter, m_plots);
    paintTrace(&painter);
    paintNotice(&painter);
}

QImage GraphView::picture() const
{
    const int legendHeight = m_curves.isEmpty() == true
        ? 0 : static_cast<int>(m_curves.size()) * LEGEND_LINE + 2 * LEGEND_MARGIN;
    const QSize size(width(), height() + legendHeight);
    QImage image((QSizeF(size) * PICTURE_RATIO).toSize(), QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(PICTURE_RATIO);
    image.fill(backgroundColor());
    QPainter painter(&image);
    painter.setLayoutDirection(Qt::LeftToRight);
    painter.setClipRect(rect());
    paintGraph(&painter, makePlots(PICTURE_RATIO, nullptr));
    painter.setClipping(false);

    const ThemeColors& colors = ThemeManager::instance().colors();
    QFont legendFont = font();
    legendFont.setPixelSize(LEGEND_TEXT_SIZE);
    painter.setFont(legendFont);
    const QFontMetrics metrics(legendFont);
    QRect line(LEGEND_MARGIN, height() + LEGEND_MARGIN, width() - 2 * LEGEND_MARGIN, LEGEND_LINE);
    for (const Curve& curve : m_curves)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(curve.color);
        painter.drawRoundedRect(QRectF(line.left(), line.center().y() - LEGEND_KEY_HEIGHT / 2.0, LEGEND_KEY_WIDTH,
                                       LEGEND_KEY_HEIGHT), LEGEND_KEY_RADIUS, LEGEND_KEY_RADIUS);
        const QRect text = line.adjusted(LEGEND_KEY_WIDTH + LEGEND_MARGIN, 0, 0, 0);
        painter.setPen(colors.text);
        painter.drawText(text, Qt::AlignLeft | Qt::AlignVCenter,
                         metrics.elidedText(curve.label, Qt::ElideRight, text.width()));
        line.translate(0, LEGEND_LINE);
    }
    return image;
}

void GraphView::copyPicture()
{
    QApplication::clipboard()->setImage(picture());
    showNotice(tr("Picture copied"));
}

void GraphView::savePicture()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QFileDialog* dialog = new QFileDialog(this, tr("Save picture"), folder, QStringLiteral("PNG (*.png)"));
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setAcceptMode(QFileDialog::AcceptSave);
    dialog->setDefaultSuffix(QStringLiteral("png"));
    dialog->selectFile(tr("Graph") + QStringLiteral(".png"));
    connect(dialog, &QFileDialog::fileSelected, this, [this](const QString& path)
    {
        const bool saved = picture().save(path, "PNG");
        DBG_APP((saved == true ? QStringLiteral("Saved a picture of the graph: ")
                               : QStringLiteral("Failed to save a picture of the graph: ")) + path);
        if (saved == false)
        {
            showNotice(tr("The picture could not be saved."));
        }
    });
    dialog->open();
}

void GraphView::showNotice(const QString& text)
{
    m_notice = text;
    m_noticeTimer->start();
    update();
}

void GraphView::resizeEvent(QResizeEvent*)
{
    const QSize size = m_zoomIn->minimumSizeHint();
    const int step = size.height() + 2;
    int y = BUTTON_MARGIN;
    for (CalcButton* button : {m_zoomIn, m_zoomOut, m_reset, m_range, m_picture})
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
        m_center += QPointF(-moved.x() / m_scale.x(), moved.y() / m_scale.y());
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
    if (event->matches(QKeySequence::Copy) == true)
    {
        copyPicture();
        return;
    }
    const QPointF step(PAN_KEY_STEP / m_scale.x(), PAN_KEY_STEP / m_scale.y());
    switch (event->key())
    {
        case Qt::Key_Left:
            m_center.rx() -= step.x();
            break;

        case Qt::Key_Right:
            m_center.rx() += step.x();
            break;

        case Qt::Key_Up:
            m_center.ry() += step.y();
            break;

        case Qt::Key_Down:
            m_center.ry() -= step.y();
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
    double nearestDistance = KEY_POINT_REACH;
    for (const GraphMath::KeyPoint& point : m_keyPoints)
    {
        const QPointF place = toPixel(point.point);
        const double distance = std::hypot(place.x() - pixel.x(), place.y() - pixel.y());
        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            // Without the tiny remains of a calculation that should give 0.
            const auto clean = [](const double value, const double range)
            {
                return std::abs(value) < range * ROUNDING ? 0.0 : value;
            };
            const QRectF area = visibleArea();
            nearest = Trace{place, QPointF(clean(point.point.x(), area.width()), clean(point.point.y(), area.height())),
                            m_curves.at(point.curve).color, nameOf(point.kind)};
        }
    }
    if (nearest.has_value() == true)
    {
        return nearest;
    }
    nearestDistance = TRACE_DISTANCE;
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
            nearest = Trace{onCurve, QPointF(x, y), curve.color, QString()};
        }
    }
    return nearest;
}

// static
QString GraphView::nameOf(const GraphMath::KeyPoint::Kind kind)
{
    switch (kind)
    {
        case GraphMath::KeyPoint::Kind::Intersection:
            //: A point where two curves of a graph meet.
            return tr("Intersection");

        case GraphMath::KeyPoint::Kind::Maximum:
            //: The highest point of a curve.
            return tr("Maximum");

        case GraphMath::KeyPoint::Kind::Minimum:
            //: The lowest point of a curve.
            return tr("Minimum");

        case GraphMath::KeyPoint::Kind::Zero:
            //: A point where a curve crosses the x axis (a zero of the function, also called a root).
            return tr("Zero");

        case GraphMath::KeyPoint::Kind::YIntercept:
            //: The point where a curve crosses the y axis.
            return tr("Y-intercept");
    }
    return QString();
}
