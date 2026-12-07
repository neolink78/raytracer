#include "render/trace.h"

#include <optional>

static const double startOffset = 0.000001;

static bool inShadow(const Vector& point, const Scene& scene) {
    Ray towardsSun(point + startOffset * scene.toLight(), scene.toLight());
    return scene.nearestHit(towardsSun).has_value();
}

Colour trace(const Ray& ray, const Scene& scene) {
    std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.background();
    }

    Colour colour = scene.ambient() * hit->material.colour();
    bool facesSun = hit->normal.dot(scene.toLight()) > 0.0;
    if (facesSun && !inShadow(hit->point, scene)) {
        colour = colour + hit->material.shade(hit->normal, scene.toLight());
    }
    return colour;
}
