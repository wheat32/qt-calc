#pragma once

#include <QWidget>

#include <functional>

#include "calcButton.h"

class QGridLayout;

// A grid of equally large keys that fills the space it gets. The labels grow
// with the keys.
class Keypad : public QWidget
{
    Q_OBJECT

public:
    explicit Keypad(QWidget* parent = nullptr);

    // Adds a key that runs `action` when pressed. `name` says what it does;
    // digits and operators whose label says it all need none.
    CalcButton* addKey(int row, int column, const QString& label, CalcButton::Role role, const QString& name,
                       const std::function<void()>& action);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    QGridLayout* m_grid;
};
