#include "render/trace.h"

#include <optional>

static const double startOffset = 0.000001;

// A shadow ray or a reflected ray starts a little off the surface, on the side of the normal, so
// that it does not hit the surface it leaves (ADR 0018, ADR 0017).
static Ray leaving(const Hit& hit, const Vector& direction) {
    return Ray(hit.point + startOffset * hit.normal, direction);
}

static bool inShadow(const Hit& hit, const Scene& scene) {
    return scene.nearestHit(leaving(hit, scene.toLight())).has_value();
}

// The colour of the surface itself: the ambient light, plus the sun's light where it arrives.
static Colour ownColour(const Hit& hit, const Scene& scene) {
    Colour colour = scene.ambient() * hit.material.colour();
    bool facesSun = hit.normal.dot(scene.toLight()) > 0.0;
    if (facesSun && !inShadow(hit, scene)) {
        colour = colour + hit.material.shade(hit.normal, scene.toLight());
    }
    return colour;
}

// bouncesLeft: how many more times the ray may bounce off a polished surface.
static Colour traceBouncing(const Ray& ray, const Scene& scene, int bouncesLeft) {
    std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.background();
    }
    if (hit->normal.dot(ray.direction()) > 0.0) {
        hit->normal = -1.0 * hit->normal;
    }

    Colour colour = ownColour(*hit, scene);
    double reflectivity = hit->material.reflectivity();
    if (reflectivity > 0.0 && bouncesLeft > 0) {
        Ray bounce = leaving(*hit, ray.direction().reflected(hit->normal));
        colour = colour + reflectivity * traceBouncing(bounce, scene, bouncesLeft - 1);
    }
    return colour;
}

Colour trace(const Ray& ray, const Scene& scene) {
    return traceBouncing(ray, scene, scene.reflections());
}
