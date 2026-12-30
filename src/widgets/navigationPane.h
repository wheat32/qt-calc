#pragma once

#include <QList>
#include <QWidget>

#include "../appMode.h"

class QPropertyAnimation;
class QScrollArea;

// ---------------------------------------------------------------------------
// NavigationPane - the menu behind the button at the top left, with every
// mode. It slides in over the window; a click beside it closes it again.
// ---------------------------------------------------------------------------
class NavigationPane : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal shown READ shown WRITE setShown)

public:
    explicit NavigationPane(QWidget* parent);

    void open(const AppMode& current);
    void dismiss();

    // How far the pane has slid in, from 0 to 1.
    [[nodiscard]] qreal shown() const { return m_shown; }
    void setShown(qreal shown);

signals:
    void modeChosen(const AppMode& mode);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void addItem(QWidget* parent, const AppMode& mode);
    void arrange();
    [[nodiscard]] int paneWidth() const;

    QWidget* m_pane;
    QScrollArea* m_scroll;
    QList<class NavigationItem*> m_items;
    QPropertyAnimation* m_animation;
    qreal m_shown = 0.0;
};
