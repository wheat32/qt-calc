#pragma once

#include <QColor>
#include <QImage>
#include <QList>
#include <QPointer>
#include <QPolygonF>
#include <QWidget>

#include <optional>

#include "../math/graphMath.h"
#include "../math/keyPoints.h"

class CalcButton;
class QTimer;

// ---------------------------------------------------------------------------
// GraphView - the coordinate system with the curves. Dragging moves it, the
// mouse wheel zooms at the pointer, and the curve under the pointer shows its
// coordinates. Its key points (zeros, intersections, highest and lowest points)
// are marked and attract the pointer.
// ---------------------------------------------------------------------------
class GraphView : public QWidget
{
    Q_OBJECT

public:
    struct Curve
    {
        GraphMath::Equation equation;
        QColor color;
        QString label; // for the list under a picture of the graph
    };

    // The part of the coordinate system in view.
    struct Section
    {
        QPointF center;
        QPointF scale; // pixels per unit along x and y
    };

    explicit GraphView(QWidget* parent = nullptr);

    void setCurves(const QList<Curve>& curves);
    void setAngleUnit(AngleUnit unit);
    // Whether the numbers of the axes are in front of the curves.
    void setNumbersOnTop(bool onTop);
    void setKeyPointsShown(bool shown);

    void zoom(double factor, const QPointF& center);
    void zoomIn();
    void zoomOut();
    void resetView();
    [[nodiscard]] Section section() const { return {m_center, m_scale}; }
    void setSection(const Section& section);
    // Everything in view: top() is the smallest y, as y grows upward.
    [[nodiscard]] QRectF visibleArea() const;
    void setVisibleArea(const QRectF& area);

    // The graph without its buttons, and with a list of its equations.
    [[nodiscard]] QImage picture() const;
    void copyPicture();
    void savePicture();

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    // A point of a curve near the mouse.
    struct Trace
    {
        QPointF pixel;
        QPointF value;
        QColor color;
        QString name; // of a key point
    };
    // What is drawn for a curve, in pixels.
    struct Plot
    {
        QList<QPolygonF> lines;
        QImage area; // of an inequality
    };

    [[nodiscard]] QPointF toPixel(const QPointF& point) const;
    [[nodiscard]] QPointF toPoint(const QPointF& pixel) const;
    void paintGrid(QPainter* painter) const;
    void paintNumbers(QPainter* painter) const;
    void paintPlots(QPainter* painter, const QList<Plot>& plots) const;
    void paintKeyPoints(QPainter* painter) const;
    void paintTrace(QPainter* painter) const;
    void paintNotice(QPainter* painter) const;
    // Everything but what follows the mouse.
    void paintGraph(QPainter* painter, const QList<Plot>& plots) const;
    // Works out the curves. The areas have `ratio` pixels for each of the
    // widget's; `keyPoints` may be null.
    [[nodiscard]] QList<Plot> makePlots(double ratio, QList<GraphMath::KeyPoint>* keyPoints) const;
    void updatePlots();
    void viewChanged();
    // Shows a short text for a moment.
    void showNotice(const QString& text);
    [[nodiscard]] static QString nameOf(GraphMath::KeyPoint::Kind kind);
    [[nodiscard]] std::optional<Trace> traceAt(const QPointF& pixel) const;

    QList<Curve> m_curves;
    QList<Plot> m_plots; // of each curve
    QList<GraphMath::KeyPoint> m_keyPoints;
    bool m_plotsValid = false;
    AngleUnit m_angleUnit = AngleUnit::Radians;
    bool m_numbersOnTop = false;
    bool m_keyPointsShown = true;

    QPointF m_center;    // in the coordinate system
    QPointF m_scale;     // pixels per unit along x and y
    std::optional<QPointF> m_dragStart;
    std::optional<Trace> m_trace;

    CalcButton* m_zoomIn;
    CalcButton* m_zoomOut;
    CalcButton* m_reset;
    CalcButton* m_range;
    CalcButton* m_picture;
    QString m_notice;
    QTimer* m_noticeTimer;
};
