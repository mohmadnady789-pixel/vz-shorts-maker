#pragma once

#include <string>
#include <vector>

namespace vz::render {

enum class PrimitiveKind { Line, Rectangle, Ellipse, Polygon };
struct Point { double x = 0.0; double y = 0.0; };
struct Primitive {
    PrimitiveKind kind = PrimitiveKind::Line;
    std::vector<Point> points;
    double stroke = 0.035;
    bool filled = false;
};
struct Illustration {
    std::string id;
    std::vector<Primitive> primitives;
};

const std::vector<std::string> &registeredIllustrations();
bool isRegisteredIllustration(const std::string &id);
Illustration makeIllustration(const std::string &id, double progress = 1.0);

} // namespace vz::render

#ifdef VZ_WITH_QT
class QPainter;
class QRectF;
class QColor;
#include <QString>
namespace vz::render {
void drawIllustration(QPainter &painter, const QRectF &bounds, const QColor &color,
                      const QString &id, qreal progress = 1.0);
}
#endif
