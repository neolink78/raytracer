#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "colour/colour.h"
#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "math/vector.h"

class Scene {
  public:
    // toLight is the direction towards the sun; the scene keeps it as a unit vector.
    explicit Scene(const Vector& toLight);

    Vector toLight() const;

    double ambient() const;
    void setAmbient(double ambient);

    Colour background() const;
    void setBackground(const Colour& background);

    // How many times a ray may bounce off a polished surface (ADR 0017); 0 by default.
    int reflections() const;
    void setReflections(int reflections);

    void add(std::unique_ptr<Shape> shape);
    std::optional<Hit> nearestHit(const Ray& ray) const;

  private:
    Vector _toLight;
    double _ambient;
    Colour _background;
    int _reflections;
    std::vector<std::unique_ptr<Shape>> _shapes;
};
