#pragma once

#include <vector>

#include "geometry/ray.h"
#include "math/vector.h"

// A box whose faces are parallel to the axes, from its smallest corner to its largest. A mesh tests
// it before its triangles: a ray that misses the box misses them all (ADR 0023).
class Box {
  public:
    Box(const Vector& smallest, const Vector& largest);

    // The smallest box around the points; there must be at least one.
    static Box around(const std::vector<Vector>& points);

    // Whether the ray meets the box in front of its origin, or starts inside it. Faces count as
    // inside.
    bool isHitBy(const Ray& ray) const;

  private:
    Vector _smallest;
    Vector _largest;
};
