#include "geometry/mesh.h"

Mesh::Mesh(const std::vector<Triangle>& triangles) : _triangles(triangles) {}

int Mesh::triangleCount() const { return static_cast<int>(_triangles.size()); }

std::optional<Hit> Mesh::hit(const Ray& ray) const {
    std::optional<Hit> nearest;
    for (const Triangle& triangle : _triangles) {
        std::optional<Hit> hit = triangle.hit(ray);
        if (hit && (!nearest || hit->t < nearest->t)) {
            nearest = hit;
        }
    }
    return nearest;
}
