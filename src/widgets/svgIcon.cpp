#include "svgIcon.h"

#include <QHash>
#include <QPainter>
#include <QPixmapCache>
#include <QSvgRenderer>

namespace SvgIcon
{
QPixmap pixmap(const QString& name, const int size, const QColor& color, const qreal ratio)
{
    const QString key = QStringLiteral("icon/%1/%2/%3/%4").arg(name).arg(size).arg(color.name(QColor::HexArgb))
        .arg(ratio);
    QPixmap result;
    if (QPixmapCache::find(key, &result) == true)
    {
        return result;
    }
    result = QPixmap(QSize(size, size) * ratio);
    result.setDevicePixelRatio(ratio);
    result.fill(Qt::transparent);
    QSvgRenderer renderer(QStringLiteral(":/assets/%1.svg").arg(name));
    QPainter painter(&result);
    const QRectF area(0, 0, size, size);
    renderer.render(&painter, area);
    // The files are black; keep their shape and change the color.
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(area, color);
    painter.end();
    QPixmapCache::insert(key, result);
    return result;
}

void paint(QPainter* painter, const QRectF& rect, const QString& name, const QColor& color)
{
    const int size = qRound(qMin(rect.width(), rect.height()));
    const QPixmap icon = pixmap(name, size, color, painter->device()->devicePixelRatioF());
    const QPointF topLeft(rect.center().x() - size / 2.0, rect.center().y() - size / 2.0);
    painter->drawPixmap(topLeft, icon);
}
} // namespace SvgIcon
