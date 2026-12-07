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

    // How much of its colour a surface keeps where the sun does not reach it: 0 at first
    // (ADR 0018).
    double ambient() const;
    void setAmbient(double ambient);

    // The colour of a ray that hits nothing: black at first (ADR 0018).
    Colour background() const;
    void setBackground(const Colour& background);

    // How many times a ray may bounce off polished surfaces: 0 at first (ADR 0017).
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
