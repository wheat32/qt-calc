#pragma once

#include <QWidget>

class QBoxLayout;
class QLabel;
class QProgressBar;
class QPushButton;

// What the Updater is doing, with the button for the next step. Shown in the
// settings and behind the update button of the window.
class UpdatePanel : public QWidget
{
    Q_OBJECT

public:
    explicit UpdatePanel(QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void act();
    void arrange();
    void refresh();

    QLabel* m_text;
    QProgressBar* m_progress;
    QPushButton* m_page;
    QPushButton* m_action;
    QBoxLayout* m_layout;    // the status, and beside or below it the buttons
    QBoxLayout* m_buttons;
};
