#define VZ_WITH_QT
#include "../../core/render/illustrations.hpp"
#include <algorithm>
#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QRectF>
#include <QString>
#include <cmath>

namespace vz::render {
void drawIllustration(QPainter &painter, const QRectF &bounds, const QColor &color,
                      const QString &id, qreal progress) {
    const auto icon = makeIllustration(id.toStdString(), static_cast<double>(progress));
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, std::max<qreal>(1.0, bounds.width() * 0.035), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    const auto mapPoint = [&bounds](const Point &p) { return QPointF(bounds.left() + p.x * bounds.width(), bounds.top() + p.y * bounds.height()); };
    for (const auto &primitive : icon.primitives) {
        if (primitive.points.empty()) continue;
        QPainterPath path;
        path.moveTo(mapPoint(primitive.points.front()));
        if (primitive.kind == PrimitiveKind::Ellipse) {
            const auto a=primitive.points.front(), b=primitive.points.back();
            const QRectF r(bounds.left()+a.x*bounds.width(),bounds.top()+a.y*bounds.height(),(b.x-a.x)*bounds.width(),(b.y-a.y)*bounds.height());
            if (primitive.filled) { painter.setBrush(color); painter.drawEllipse(r); painter.setBrush(Qt::NoBrush); }
            else painter.drawEllipse(r);
            continue;
        }
        if (primitive.kind == PrimitiveKind::Rectangle) {
            const auto a=primitive.points.front(), b=primitive.points.back();
            const QRectF r(bounds.left()+a.x*bounds.width(),bounds.top()+a.y*bounds.height(),(b.x-a.x)*bounds.width(),(b.y-a.y)*bounds.height());
            if (primitive.filled) { painter.setBrush(color); painter.drawRect(r); painter.setBrush(Qt::NoBrush); }
            else painter.drawRect(r);
            continue;
        }
        for (std::size_t i=1;i<primitive.points.size();++i) path.lineTo(mapPoint(primitive.points[i]));
        if (primitive.kind == PrimitiveKind::Polygon && primitive.filled) { path.closeSubpath(); painter.setBrush(color); }
        painter.drawPath(path);
        painter.setBrush(Qt::NoBrush);
    }
    painter.restore();
}
} // namespace vz::render
