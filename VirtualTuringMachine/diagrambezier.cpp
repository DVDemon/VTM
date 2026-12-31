#include "diagrambezier.h"

#include <QPainterPathStroker>

#include <algorithm>
#include <cmath>

namespace DiagramBezier {

namespace {

std::vector<QPointF> cleanRoutePoints(const std::vector<QPoint>& points)
{
    std::vector<QPointF> result;
    for (const QPoint& point : points) {
        if (result.empty() || result.back() != QPointF(point)) {
            result.push_back(QPointF(point));
        }
    }

    // Remove collinear intermediate grid points. They otherwise create tiny
    // tangents and make the fitted spline wobble along straight segments.
    for (size_t i = 1; i + 1 < result.size();) {
        const QPointF a = result[i - 1];
        const QPointF b = result[i];
        const QPointF c = result[i + 1];
        const QPointF ab = b - a;
        const QPointF bc = c - b;
        const qreal cross = ab.x() * bc.y() - ab.y() * bc.x();
        const qreal dot = ab.x() * bc.x() + ab.y() * bc.y();
        if (std::abs(cross) < 0.01 && dot >= 0.0) {
            result.erase(result.begin() + static_cast<std::ptrdiff_t>(i));
        } else {
            ++i;
        }
    }
    return result;
}

} // namespace

void snapPortHeights(std::vector<QPoint>& points)
{
    if (points.size() < 2) {
        return;
    }

    const int startY = points.front().y();
    const int endY = points.back().y();

    points.front().setY(startY);
    points.back().setY(endY);

    if (points.size() >= 2) {
        points[1].setY(startY);
    }
    if (points.size() >= 3) {
        points[points.size() - 2].setY(endY);
    }
}

QPainterPath buildConnectorPath(const std::vector<QPoint>& points)
{
    QPainterPath path;
    if (points.empty()) {
        return path;
    }

    if (points.size() == 1) {
        path.moveTo(points.front());
        return path;
    }

    const std::vector<QPointF> route = cleanRoutePoints(points);
    if (route.empty()) {
        return path;
    }
    path.moveTo(route.front());
    if (route.size() == 2) {
        path.lineTo(route.back());
        return path;
    }

    // Round the orthogonal routing corners instead of interpolating through
    // every grid point. The curve stays inside the routed corridor, keeps the
    // horizontal right/left port tangents and never overshoots into a node.
    constexpr qreal kCornerRadius = 16.0;
    constexpr qreal kCornerHandle = 0.58;
    for (size_t i = 1; i + 1 < route.size(); ++i) {
        const QPointF previous = route[i - 1];
        const QPointF corner = route[i];
        const QPointF next = route[i + 1];
        const QPointF v1 = previous - corner;
        const QPointF v2 = next - corner;
        const qreal len1 = std::hypot(v1.x(), v1.y());
        const qreal len2 = std::hypot(v2.x(), v2.y());
        if (len1 < 0.001 || len2 < 0.001) {
            path.lineTo(corner);
            continue;
        }
        const qreal radius = std::min(kCornerRadius, std::min(len1, len2) * 0.45);
        const QPointF enter = corner + v1 / len1 * radius;
        const QPointF leave = corner + v2 / len2 * radius;
        path.lineTo(enter);
        const QPointF c1 = enter + (corner - enter) * kCornerHandle;
        const QPointF c2 = leave + (corner - leave) * kCornerHandle;
        path.cubicTo(c1, c2, leave);
    }
    path.lineTo(route.back());
    return path;
}

std::vector<QPoint> flattenPath(const QPainterPath& path, qreal maxSegmentLength)
{
    std::vector<QPoint> samples;
    if (path.isEmpty()) {
        return samples;
    }

    const qreal length = path.length();
    if (length <= 0.0) {
        samples.push_back(path.currentPosition().toPoint());
        return samples;
    }

    const qreal step = std::max(maxSegmentLength, 1.0);
    const int steps = std::max(2, static_cast<int>(std::ceil(length / step)));
    samples.reserve(static_cast<size_t>(steps + 1));

    for (int i = 0; i <= steps; ++i) {
        const qreal t = static_cast<qreal>(i) / steps;
        samples.push_back(path.pointAtPercent(t).toPoint());
    }

    return samples;
}

bool isPointNearStroke(const QPainterPath& path, const QPoint& point, qreal tolerance)
{
    if (path.isEmpty()) {
        return false;
    }

    QPainterPathStroker stroker;
    stroker.setWidth(std::max(2.0 * tolerance, 2.0));
    stroker.setCapStyle(Qt::RoundCap);
    stroker.setJoinStyle(Qt::RoundJoin);

    const QPainterPath stroke = stroker.createStroke(path);
    return stroke.contains(point);
}

} // namespace DiagramBezier
