#pragma once

#include <QWidget>

// The Programmer mode's bits: 64 zeros and ones that can be clicked. The
// ones beyond the word size are grayed out.
class BitPanel : public QWidget
{
    Q_OBJECT

public:
    explicit BitPanel(QWidget* parent = nullptr);

    // Shows the low `bits` of `value`.
    void setValue(quint64 value, int bits);

signals:
    void toggled(int bit);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    [[nodiscard]] QRectF cell(int bit) const;
    [[nodiscard]] int bitAt(const QPointF& position) const; // -1 for none

    quint64 m_value = 0;
    int m_bits = 0;
    int m_hovered = -1;
};
