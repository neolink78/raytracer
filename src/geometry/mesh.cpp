#include "geometry/mesh.h"

#include <utility>

// The box around the corners of every triangle. A mesh with no triangles gets a box at the origin:
// it is never used, since there is no triangle to skip.
static Box boxAround(const std::vector<Triangle>& triangles) {
    std::vector<Vector> corners;
    for (const Triangle& triangle : triangles) {
        for (const Vector& corner : triangle.corners()) {
            corners.push_back(corner);
        }
    }
    if (corners.empty()) {
        return Box(Vector(0, 0, 0), Vector(0, 0, 0));
    }
    return Box::around(corners);
}

Mesh::Mesh(std::vector<Triangle> triangles)
    : _triangles(std::move(triangles)), _box(boxAround(_triangles)) {}

std::optional<Hit> Mesh::hit(const Ray& ray) const {
    if (!_box.isHitBy(ray)) {
        return std::nullopt;
    }
    std::optional<Hit> nearest;
    for (const Triangle& triangle : _triangles) {
        std::optional<Hit> hit = triangle.hit(ray);
        if (hit && (!nearest || hit->t < nearest->t)) {
            nearest = hit;
        }
    }
    return nearest;
}

std::size_t Mesh::triangleCount() const { return _triangles.size(); }
