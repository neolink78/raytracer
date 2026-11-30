#pragma once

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

  private:
    Vector _a;
    Vector _edgeAB;
    Vector _edgeAC;
    Vector _normal;
    Material _material;
};
