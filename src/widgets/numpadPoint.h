#pragma once

#include <QObject>

class QKeyEvent;
class QLineEdit;

// Makes the numpad's decimal key type the decimal point of the user's numbers
// in a text field. What the key types by itself depends on the keyboard layout,
// and a "." among numbers like 1.234,5 would be read as their grouping. It also
// keeps shortcuts with the numpad, like Ctrl and +, from being typed as text.
class NumpadPoint : public QObject
{
public:
    // Belongs to the field. Of several event filters, the last one made is the
    // first to see a key.
    explicit NumpadPoint(QLineEdit* edit);

    // What a key types, with the right decimal point.
    [[nodiscard]] static QString textOf(const QKeyEvent* key);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
};
