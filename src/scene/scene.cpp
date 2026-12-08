#include "scene/scene.h"

#include <utility>

Scene::Scene(const Vector& toLight)
    : _toLight(toLight.normalised()), _ambient(0.0), _background(0, 0, 0), _reflections(0) {}

Vector Scene::toLight() const { return _toLight; }

double Scene::ambient() const { return _ambient; }

void Scene::setAmbient(double ambient) { _ambient = ambient; }

Colour Scene::background() const { return _background; }

void Scene::setBackground(const Colour& background) { _background = background; }

int Scene::reflections() const { return _reflections; }

void Scene::setReflections(int reflections) { _reflections = reflections; }

void Scene::add(std::unique_ptr<Shape> shape) { _shapes.push_back(std::move(shape)); }

std::optional<Hit> Scene::nearestHit(const Ray& ray) const {
    std::optional<Hit> nearest;
    for (const std::unique_ptr<Shape>& shape : _shapes) {
        std::optional<Hit> hit = shape->hit(ray);
        if (hit && (!nearest || hit->t < nearest->t)) {
            nearest = hit;
        }
    }
    return nearest;
}
