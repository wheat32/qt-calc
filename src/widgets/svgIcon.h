#pragma once

// svgIcon.h
// The icons in :/assets, drawn in any color and sharp at any scale.

#include <QColor>
#include <QIcon>
#include <QPixmap>
#include <QRectF>
#include <QString>

class QPainter;

namespace SvgIcon
{
// `name` is the file's name without its ending: "history".
void paint(QPainter* painter, const QRectF& rect, const QString& name, const QColor& color);

[[nodiscard]] QPixmap pixmap(const QString& name, int size, const QColor& color, qreal ratio);
} // namespace SvgIcon
