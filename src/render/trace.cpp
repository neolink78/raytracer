#include "render/trace.h"

#include <optional>

// How far along its direction a shadow ray or a reflected ray starts, so that it does not hit the
// surface it leaves (ADR 0017).
static const double startOffset = 0.000001;

static Ray rayLeaving(const Vector& point, const Vector& direction) {
    Vector unit = direction.normalised();
    return Ray(point + startOffset * unit, unit);
}

// The sun is infinitely far: anything hit on the way to it casts a shadow (ADR 0018).
static bool inShadow(const Vector& point, const Scene& scene) {
    return scene.nearestHit(rayLeaving(point, scene.toLight())).has_value();
}

// The colour of the surface itself: the ambient light, plus the sun's light where it arrives.
static Colour ownColour(const Hit& hit, const Scene& scene) {
    Colour colour = scene.ambient() * hit.material.colour();
    bool facesSun = hit.normal.dot(scene.toLight()) > 0.0;
    if (facesSun && !inShadow(hit.point, scene)) {
        colour = colour + hit.material.shade(hit.normal, scene.toLight());
    }
    return colour;
}

static Colour traceWithBounces(const Ray& ray, const Scene& scene, int bouncesLeft) {
    std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.background();
    }

    Colour colour = ownColour(*hit, scene);
    double reflectivity = hit->material.reflectivity();
    if (reflectivity > 0.0 && bouncesLeft > 0) {
        Ray bounce = rayLeaving(hit->point, ray.direction().reflected(hit->normal));
        colour = colour + reflectivity * traceWithBounces(bounce, scene, bouncesLeft - 1);
    }
    return colour;
}

Colour trace(const Ray& ray, const Scene& scene) {
    return traceWithBounces(ray, scene, scene.reflections());
}
