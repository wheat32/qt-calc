#include "numberField.h"

#include <QStyle>

#include "numpadPoint.h"

namespace
{
constexpr const char* INVALID_PROPERTY = "invalid"; // used in style.qss
} // namespace

NumberField::NumberField(QWidget* parent) : QLineEdit(parent)
{
    setLayoutDirection(Qt::LeftToRight);
    new NumpadPoint(this);
}

// static
void NumberField::setValid(QLineEdit* field, const bool valid)
{
    if (field->property(INVALID_PROPERTY).toBool() == (valid == false)) return;
    field->setProperty(INVALID_PROPERTY, valid == false);
    // The stylesheet looks at properties only then.
    field->style()->unpolish(field);
    field->style()->polish(field);
}
