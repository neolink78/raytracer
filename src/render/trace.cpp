#include "render/trace.h"

#include <optional>

static const double startOffset = 0.000001;

static Ray leaving(const Hit& hit, const Vector& direction) {
    return Ray(hit.point + startOffset * hit.normal, direction);
}

static bool inShadow(const Hit& hit, const Scene& scene) {
    return scene.nearestHit(leaving(hit, scene.toLight())).has_value();
}

Colour trace(const Ray& ray, const Scene& scene) {
    std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.background();
    }
    if (hit->normal.dot(ray.direction()) > 0.0) {
        hit->normal = -1.0 * hit->normal;
    }

    Colour colour = scene.ambient() * hit->material.colour();
    bool facesSun = hit->normal.dot(scene.toLight()) > 0.0;
    if (facesSun && !inShadow(*hit, scene)) {
        colour = colour + hit->material.shade(hit->normal, scene.toLight());
    }
    return colour;
}
