#include "geometry/mesh.h"

#include <utility>

Mesh::Mesh(std::vector<Triangle> triangles) : _triangles(std::move(triangles)) {}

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

std::size_t Mesh::triangleCount() const { return _triangles.size(); }
