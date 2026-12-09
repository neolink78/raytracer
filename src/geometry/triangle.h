#pragma once

#include <array>
#include <optional>

#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "material/material.h"
#include "math/vector.h"

// A triangle with corners a, b and c. Corners given clockwise as seen from the eye make the normal
// point towards the eye (ADR 0014).
class Triangle : public Shape {
  public:
    Triangle(const Vector& a, const Vector& b, const Vector& c, const Material& material);

    std::optional<Hit> hit(const Ray& ray) const override;

    // The corners a, b and c, so that a mesh can build the box around its triangles (ADR 0023).
    std::array<Vector, 3> corners() const;

  private:
    Vector _a;
    Vector _edgeAB;
    Vector _edgeAC;
    Vector _normal;
    Material _material;
};
