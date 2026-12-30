#pragma once

#include <QWidget>

class GraphView;
class QLineEdit;

// The contents of the flyouts that the buttons on a graph open.

// Four fields for which part of the graph is in view. The graph follows while
// they are typed.
class ViewRangePanel : public QWidget
{
    Q_OBJECT

public:
    explicit ViewRangePanel(GraphView* view);

signals:
    void done();

private:
    void apply();

    GraphView* m_view;
    QLineEdit* m_left;
    QLineEdit* m_right;
    QLineEdit* m_bottom;
    QLineEdit* m_top;
};

// What can be done with a picture of the graph.
class PicturePanel : public QWidget
{
    Q_OBJECT

public:
    explicit PicturePanel(QWidget* parent = nullptr);

signals:
    void copyChosen();
    void saveChosen();
    // After either of them.
    void done();
};
