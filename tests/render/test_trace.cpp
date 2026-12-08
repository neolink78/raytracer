#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <optional>

#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "render/camera.h"
#include "render/trace.h"
#include "test_helpers.h"

static const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
static const Material red(Colour(1, 0, 0));

TEST_CASE("trace gives the full colour where the sphere faces the sun") {
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, red));

    requireColoursEqual(trace(ray, scene), Colour(1, 0, 0));
}

TEST_CASE("trace darkens the colour when the sun comes from the side") {
    Scene scene(Vector(0.6, 0, -0.8));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, red));

    requireColoursEqual(trace(ray, scene), Colour(0.8, 0, 0));
}

TEST_CASE("trace darkens the colour where the surface is tilted") {
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(3, 0, 9), 5, red));

    requireColoursEqual(trace(ray, scene), Colour(0.8, 0, 0));
}

TEST_CASE("trace gives black when the ray misses every shape") {
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(6, 0, 9), 5, red));

    requireColoursEqual(trace(ray, scene), Colour(0, 0, 0));
}

TEST_CASE("trace gives the background colour when the ray misses every shape") {
    Scene scene(Vector(0, 0, -1));
    scene.setBackground(Colour(0.45, 0.62, 0.85));
    scene.add(std::make_unique<Sphere>(Vector(6, 0, 9), 5, red));

    requireColoursEqual(trace(ray, scene), Colour(0.45, 0.62, 0.85));
}

static const Ray down(Vector(0, 5, 0), Vector(0, -1, 0));
static const Material grey(Colour(0.5, 0.5, 0.5));

TEST_CASE("trace adds the ambient light to the sun's light") {
    Scene scene(Vector(0, 1, 0));
    scene.setAmbient(0.1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));

    requireColoursEqual(trace(down, scene), Colour(0.55, 0.55, 0.55));
}

TEST_CASE("trace keeps only the ambient light in the shadow of another shape") {
    Scene scene(Vector(0.6, 0.8, 0));
    scene.setAmbient(0.1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));
    scene.add(std::make_unique<Sphere>(Vector(3, 3, 0), 1, red));

    requireColoursEqual(trace(down, scene), Colour(0.05, 0.05, 0.05));
}

TEST_CASE("trace gives black in a shadow when there is no ambient light") {
    Scene scene(Vector(0.6, 0.8, 0));
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));
    scene.add(std::make_unique<Sphere>(Vector(3, 3, 0), 1, red));

    requireColoursEqual(trace(down, scene), Colour(0, 0, 0));
}

TEST_CASE("a shape beside the path to the sun casts no shadow") {
    Scene scene(Vector(-0.6, 0.8, 0));
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));
    scene.add(std::make_unique<Sphere>(Vector(3, 3, 0), 1, red));

    requireColoursEqual(trace(down, scene), Colour(0.4, 0.4, 0.4));
}

TEST_CASE("a shape behind the point, away from the sun, casts no shadow") {
    Scene scene(Vector(0, 1, 0));
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));
    scene.add(std::make_unique<Sphere>(Vector(0, -4, 0), 1, red));

    requireColoursEqual(trace(down, scene), Colour(0.5, 0.5, 0.5));
}

TEST_CASE("a surface facing away from the sun keeps only the ambient light") {
    Scene scene(Vector(0, 0, 1));
    scene.setAmbient(0.1);
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, red));

    requireColoursEqual(trace(ray, scene), Colour(0.1, 0, 0));
}

TEST_CASE("a triangle whose back faces the point still casts a shadow") {
    Ray belowTriangle(Vector(0, 1.5, 0), Vector(0, -1, 0));
    Scene scene(Vector(0, 1, 0));
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));
    scene.add(std::make_unique<Triangle>(Vector(-1, 2, -1), Vector(-1, 2, 2), Vector(2, 2, -1), red));

    requireColoursEqual(trace(belowTriangle, scene), Colour(0, 0, 0));
}

TEST_CASE("a surface in the sun doesn't cast a shadow on itself") {
    Scene scene(Vector(-1, 1, -1));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, red));
    Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2);

    for (int row = 0; row < 30; row++) {
        for (int column = 0; column < 40; column++) {
            Ray pixel = camera.rayThroughPixel(column, row, 40, 30);
            std::optional<Hit> hit = scene.nearestHit(pixel);
            if (hit) {
                requireColoursEqual(trace(pixel, scene), red.shade(hit->normal, scene.toLight()));
            }
        }
    }
}

static const Ray up(Vector(0, -5, 0), Vector(0, 1, 0));

TEST_CASE("a surface seen from behind is lit when the sun is on the side we see") {
    Scene scene(Vector(0, -1, 0));
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));

    requireColoursEqual(trace(up, scene), Colour(0.5, 0.5, 0.5));
}

TEST_CASE("a surface seen from behind keeps only the ambient light when the sun is on the other side") {
    Scene scene(Vector(0, 1, 0));
    scene.setAmbient(0.1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));

    requireColoursEqual(trace(up, scene), Colour(0.05, 0.05, 0.05));
}

// Mirrors (ADR 0019). A polished floor at y = −1 (colour 0.5, reflectivity 0.3), the sun straight
// above, no ambient light unless said: lit by the sun, the floor's own colour is 0.5. The ray
// "down" goes straight down, so it bounces straight up.
static const Material polishedGrey(Colour(0.5, 0.5, 0.5), 0.3);
static const Colour sky(0.4, 0.6, 0.8);

TEST_CASE("a polished surface adds what it reflects, scaled by its reflectivity") {
    // The bounce sees the sky: 0.5 + 0.3 × (0.4, 0.6, 0.8).
    Scene scene(Vector(0, 1, 0));
    scene.setBackground(sky);
    scene.setReflections(1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), polishedGrey));

    requireColoursEqual(trace(down, scene), Colour(0.62, 0.68, 0.74));
}

TEST_CASE("a polished surface reflects nothing when the scene allows no bounce") {
    Scene scene(Vector(0, 1, 0));
    scene.setBackground(sky);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), polishedGrey));

    requireColoursEqual(trace(down, scene), Colour(0.5, 0.5, 0.5));
}

TEST_CASE("a surface that is not polished reflects nothing") {
    Scene scene(Vector(0, 1, 0));
    scene.setBackground(sky);
    scene.setReflections(1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));

    requireColoursEqual(trace(down, scene), Colour(0.5, 0.5, 0.5));
}

TEST_CASE("a polished surface shows the shape it faces") {
    // A matte green ceiling at y = 9, facing down, above the ray's origin. It hides the sun from
    // the floor, and faces away from the sun: both keep only the ambient light 0.2.
    // Floor: 0.2 × 0.5 = 0.1. Ceiling, seen by the bounce: 0.2 × (0, 1, 0) = (0, 0.2, 0).
    // In all: 0.1 + 0.3 × (0, 0.2, 0).
    Scene scene(Vector(0, 1, 0));
    scene.setAmbient(0.2);
    scene.setReflections(1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), polishedGrey));
    scene.add(std::make_unique<Plane>(Vector(0, 9, 0), Vector(0, -1, 0), Material(Colour(0, 1, 0))));

    requireColoursEqual(trace(down, scene), Colour(0.1, 0.16, 0.1));
}

TEST_CASE("a polished surface seen from behind reflects on the side we see") {
    // The ray "up" hits the floor from below. Its normal is turned down, towards the ray: the
    // sun is on the other side (own colour 0), and the bounce goes down, into the sky.
    // In all: 0 + 0.3 × (0.4, 0.6, 0.8).
    Scene scene(Vector(0, 1, 0));
    scene.setBackground(sky);
    scene.setReflections(1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), polishedGrey));

    requireColoursEqual(trace(up, scene), Colour(0.12, 0.18, 0.24));
}

TEST_CASE("a polished ball shows the red ball it faces, lit by the sun on its curved side") {
    // The ray goes along z and hits a polished ball (centre z = 5, radius 1) at z = 4, where the
    // normal is (0, 0, −1): it bounces straight back. Behind the ray's origin, a red ball (centre
    // z = −5, radius 1) is hit at z = −4, where the normal is (0, 0, 1). The sun is towards
    // (0.6, 0, 0.8): the red ball gets N·L = 0.8 there, and its path to the sun passes beside the
    // polished ball. The polished ball faces away from the sun: its own colour is 0.
    // In all: 0 + 0.3 × 0.8 × (1, 0, 0).
    Ray alongZ(Vector(0, 0, 0), Vector(0, 0, 1));
    Scene scene(Vector(0.6, 0, 0.8));
    scene.setReflections(1);
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 5), 1, polishedGrey));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, -5), 1, red));

    requireColoursEqual(trace(alongZ, scene), Colour(0.24, 0, 0));
}

// Two mirrors face each other: a floor at y = −1 and a ceiling at y = 9, both of colour 0.5 and
// reflectivity 0.5, with an ambient light of 1. The ceiling hides the sun from the floor, and
// faces away from it: each surface's own colour is 1 × 0.5 = 0.5.
static const Material halfMirror(Colour(0.5, 0.5, 0.5), 0.5);

static Scene twoMirrors(int reflections) {
    Scene scene(Vector(0, 1, 0));
    scene.setAmbient(1);
    scene.setReflections(reflections);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), halfMirror));
    scene.add(std::make_unique<Plane>(Vector(0, 9, 0), Vector(0, -1, 0), halfMirror));
    return scene;
}

TEST_CASE("between two mirrors, one bounce sees the other mirror's own colour") {
    // 0.5 + 0.5 × 0.5
    requireColoursEqual(trace(down, twoMirrors(1)), Colour(0.75, 0.75, 0.75));
}

TEST_CASE("between two mirrors, each bounce allowed adds a reflection of a reflection") {
    // Two bounces: 0.5 + 0.5 × 0.75. Three bounces: 0.5 + 0.5 × 0.875.
    requireColoursEqual(trace(down, twoMirrors(2)), Colour(0.875, 0.875, 0.875));
    requireColoursEqual(trace(down, twoMirrors(3)), Colour(0.9375, 0.9375, 0.9375));
}
