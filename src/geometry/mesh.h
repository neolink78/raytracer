#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "geometry/triangle.h"

// An object made of many triangles, such as a model read from an OBJ file (ADR 0020).
class Mesh : public Shape {
  public:
    explicit Mesh(std::vector<Triangle> triangles);

    // The nearest hit among all the triangles, or nothing.
    std::optional<Hit> hit(const Ray& ray) const override;

    // How many triangles the mesh holds: the client asks for it when a render is timed.
    std::size_t triangleCount() const;

  private:
    std::vector<Triangle> _triangles;
};
