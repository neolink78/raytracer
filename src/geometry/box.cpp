#include "geometry/box.h"

#include <algorithm>
#include <limits>
#include <utility>

Box::Box(const Vector& smallest, const Vector& largest) : _smallest(smallest), _largest(largest) {}

Box Box::around(const std::vector<Vector>& points) {
    double minX = points[0].x();
    double minY = points[0].y();
    double minZ = points[0].z();
    double maxX = minX;
    double maxY = minY;
    double maxZ = minZ;
    for (const Vector& point : points) {
        minX = std::min(minX, point.x());
        minY = std::min(minY, point.y());
        minZ = std::min(minZ, point.z());
        maxX = std::max(maxX, point.x());
        maxY = std::max(maxY, point.y());
        maxZ = std::max(maxZ, point.z());
    }
    return Box(Vector(minX, minY, minZ), Vector(maxX, maxY, maxZ));
}

// On one axis, the ray is between the box's two planes for t from enter to leave. Keeps in [first,
// last] only the times in that interval too, and says whether any are left.
static bool narrow(double origin, double direction, double smallest, double largest, double& first,
                   double& last) {
    if (direction == 0.0) {
        // The ray does not move along this axis: it is between the planes always, or never.
        return origin >= smallest && origin <= largest;
    }
    double enter = (smallest - origin) / direction;
    double leave = (largest - origin) / direction;
    if (enter > leave) {
        std::swap(enter, leave);  // the ray goes towards the smaller coordinates
    }
    first = std::max(first, enter);
    last = std::min(last, leave);
    return first <= last;
}

// The "slab" method: the ray meets the box when its three intervals overlap, in front of its
// origin (ADR 0023).
bool Box::isHitBy(const Ray& ray) const {
    Vector origin = ray.origin();
    Vector direction = ray.direction();
    double first = 0.0;
    double last = std::numeric_limits<double>::infinity();
    return narrow(origin.x(), direction.x(), _smallest.x(), _largest.x(), first, last) &&
           narrow(origin.y(), direction.y(), _smallest.y(), _largest.y(), first, last) &&
           narrow(origin.z(), direction.z(), _smallest.z(), _largest.z(), first, last);
}
