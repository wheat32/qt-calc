#pragma once

#include <QPointer>
#include <QWidget>

// ---------------------------------------------------------------------------
// Flyout - a small sheet over the window with more keys or a list, opened by
// a button. It closes on a click beside it, on Escape and when the window
// changes its size, and then deletes itself and its content.
// ---------------------------------------------------------------------------
class Flyout : public QWidget
{
    Q_OBJECT

public:
    enum class Placement
    {
        Anchor, // below the button, or above it where there is more room
        Fill,   // most of the window, for long lists
    };

    // Opens right away. Takes over `content`.
    Flyout(const QWidget* anchor, QWidget* content, Placement placement = Placement::Anchor);

    void dismiss();

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    // Places the sheet, and the content on it.
    void fit();
    [[nodiscard]] QSize contentSize() const;
    [[nodiscard]] QRect sheetRect() const;

    QPointer<const QWidget> m_anchor;
    QWidget* m_content;
    Placement m_placement;
    QRect m_sheet;
    QPointer<QWidget> m_previousFocus;
    bool m_dismissed = false;
};
