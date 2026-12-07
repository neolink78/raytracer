#pragma once

#include <optional>
#include <vector>

#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "geometry/triangle.h"

// A model made of triangles, seen by the scene as one shape (ADR 0019).
class Mesh : public Shape {
  public:
    explicit Mesh(const std::vector<Triangle>& triangles);

    int triangleCount() const;
    std::optional<Hit> hit(const Ray& ray) const override;

  private:
    std::vector<Triangle> _triangles;
};
