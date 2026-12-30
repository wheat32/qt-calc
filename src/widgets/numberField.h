#pragma once

#include <QLineEdit>

// A small text field for a number in the Graphing mode, which can also be
// typed as a calculation (see GraphMath::numberFrom()).
class NumberField : public QLineEdit
{
    Q_OBJECT

public:
    explicit NumberField(QWidget* parent = nullptr);

    // Whether the field looks as if there is something wrong with its text.
    static void setValid(QLineEdit* field, bool valid);
};
