#include "numpadPoint.h"

#include <QCoreApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QLocale>

#include "../math/numberFormat.h"

NumpadPoint::NumpadPoint(QLineEdit* edit) : QObject(edit)
{
    edit->installEventFilter(this);
}

// static
QString NumpadPoint::textOf(const QKeyEvent* key)
{
    const bool isDecimalKey = key->modifiers() == Qt::KeypadModifier
        && (key->key() == Qt::Key_Period || key->key() == Qt::Key_Comma);
    return isDecimalKey == true ? NumberFormat::decimalPoint(QLocale()) : key->text();
}

bool NumpadPoint::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::KeyPress)
    {
        const QKeyEvent* key = static_cast<QKeyEvent*>(event);
        const QString text = textOf(key);
        const bool isPrintable = text.isEmpty() == false && text.at(0).isPrint() == true;
        if (isPrintable == true && key->modifiers().testFlags(Qt::KeypadModifier | Qt::ControlModifier) == true)
        {
            event->ignore(); // goes on to the page and the window
            return true;
        }
        if (key->text() != text)
        {
            QKeyEvent typed(QEvent::KeyPress, key->key(), key->modifiers(), text, key->isAutoRepeat());
            QCoreApplication::sendEvent(watched, &typed);
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}
