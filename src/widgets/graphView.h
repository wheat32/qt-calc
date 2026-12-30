#pragma once

#include <QColor>
#include <QList>
#include <QPainterPath>
#include <QPointer>
#include <QWidget>

#include <optional>

#include "../math/graphMath.h"

class CalcButton;

// ---------------------------------------------------------------------------
// GraphView - the coordinate system with the curves. Dragging moves it, the
// mouse wheel zooms at the pointer, and the curve under the pointer shows its
// coordinates.
// ---------------------------------------------------------------------------
class GraphView : public QWidget
{
    Q_OBJECT

public:
    struct Curve
    {
        GraphMath::Equation equation;
        QColor color;
    };

    // The part of the coordinate system in view.
    struct Section
    {
        QPointF center;
        double scale; // pixels per unit, the same for both axes
    };

    explicit GraphView(QWidget* parent = nullptr);

    void setCurves(const QList<Curve>& curves);
    void setAngleUnit(AngleUnit unit);

    void zoom(double factor, const QPointF& center);
    void zoomIn();
    void zoomOut();
    void resetView();
    [[nodiscard]] Section section() const { return {m_center, m_scale}; }
    void setSection(const Section& section);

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
    };

    [[nodiscard]] QRectF visibleArea() const;
    [[nodiscard]] QPointF toPixel(const QPointF& point) const;
    [[nodiscard]] QPointF toPoint(const QPointF& pixel) const;
    void paintGrid(QPainter* painter) const;
    void paintTrace(QPainter* painter) const;
    void updatePaths();
    void viewChanged();
    [[nodiscard]] std::optional<Trace> traceAt(const QPointF& pixel) const;

    QList<Curve> m_curves;
    QList<QPainterPath> m_paths; // of the curves, in pixels
    bool m_pathsValid = false;
    AngleUnit m_angleUnit = AngleUnit::Radians;

    QPointF m_center;    // in the coordinate system
    double m_scale;      // pixels per unit, the same for both axes
    std::optional<QPointF> m_dragStart;
    std::optional<Trace> m_trace;

    CalcButton* m_zoomIn;
    CalcButton* m_zoomOut;
    CalcButton* m_reset;
};
