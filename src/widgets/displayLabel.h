#pragma once

#include <QWidget>

// ---------------------------------------------------------------------------
// DisplayLabel - a line of the display: the large result, whose text shrinks
// to fit, or the expression above it. What does not fit even at the smallest
// size can be scrolled with the mouse wheel; the end is shown first.
// ---------------------------------------------------------------------------
class DisplayLabel : public QWidget
{
    Q_OBJECT

public:
    explicit DisplayLabel(QWidget* parent = nullptr);

    void setText(const QString& text);
    [[nodiscard]] QString text() const { return m_text; }

    // The text's size in pixels: as large as `largest` where it fits, and
    // never below `smallest`.
    void setSizes(int smallest, int largest);
    // Whether the text may be even larger in a tall window.
    void setGrows(bool grows);
    void setBold(bool bold);
    // In the secondary color, for the expression.
    void setSecondary(bool secondary);
    // At the right (the default), or with Qt::AlignLeft where lines start.
    void setAlignment(Qt::Alignment alignment);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    [[nodiscard]] QFont fontOf(int pixels) const;
    // The largest size at which the text fits.
    [[nodiscard]] int fittingSize() const;

    QString m_text;
    int m_smallest = 13;
    int m_largest = 13;
    bool m_grows = false;
    bool m_bold = false;
    bool m_secondary = false;
    Qt::Alignment m_alignment = Qt::AlignRight;
    int m_scroll = 0; // pixels hidden at the end
};
