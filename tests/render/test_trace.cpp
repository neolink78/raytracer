#include <catch2/catch_test_macros.hpp>

#include <memory>

#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "render/trace.h"
#include "test_helpers.h"

static const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
static const Material red(Colour(1, 0, 0));
static const Material green(Colour(0, 1, 0));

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

// A floor at y = −1 facing up, seen from above by a ray that goes straight down onto (0, −1, 0).
static const Ray down(Vector(0, 5, 0), Vector(0, -1, 0));
static const Material grey(Colour(0.5, 0.5, 0.5));

TEST_CASE("trace adds the ambient light to the sun's light") {
    // The sun is straight above: N·L = 1, so the floor gets (0.1 + 1) × 0.5.
    Scene scene(Vector(0, 1, 0));
    scene.setAmbient(0.1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));

    requireColoursEqual(trace(down, scene), Colour(0.55, 0.55, 0.55));
}

TEST_CASE("trace keeps only the ambient light in the shadow of another shape") {
    // A ball hangs between the floor and the sun, beside the ray: 0.1 × 0.5.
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
    // The same ball, but the sun is on the other side: N·L = 0.8, so 0.8 × 0.5.
    Scene scene(Vector(-0.6, 0.8, 0));
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));
    scene.add(std::make_unique<Sphere>(Vector(3, 3, 0), 1, red));

    requireColoursEqual(trace(down, scene), Colour(0.4, 0.4, 0.4));
}

TEST_CASE("a shape behind the point, away from the sun, casts no shadow") {
    // The ball is under the floor: the shadow ray goes up and never meets it.
    Scene scene(Vector(0, 1, 0));
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), grey));
    scene.add(std::make_unique<Sphere>(Vector(0, -4, 0), 1, red));

    requireColoursEqual(trace(down, scene), Colour(0.5, 0.5, 0.5));
}

TEST_CASE("a surface facing away from the sun keeps only the ambient light") {
    // The ray meets the ball at (0, 0, 4), where the normal is (0, 0, −1); the sun is behind it.
    Scene scene(Vector(0, 0, 1));
    scene.setAmbient(0.1);
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, red));

    requireColoursEqual(trace(ray, scene), Colour(0.1, 0, 0));
}

// A polished floor (reflectivity 0.3) under a sky, with the sun straight above and no ambient
// light: its own colour is 0.5, and the ray that goes straight down bounces straight up.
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

TEST_CASE("a polished surface reflects nothing when the scene allows no reflection") {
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

TEST_CASE("a polished surface shows the shape above it") {
    // A matte ceiling at y = 9 facing down, colour (0, 1, 0), above the ray's origin. It faces
    // away from the sun, so it only gets the ambient light 0.2: the bounce sees (0, 0.2, 0).
    // The ceiling shades the floor, whose own colour is 0.2 × 0.5 = 0.1.
    // In all: 0.1 + 0.3 × (0, 0.2, 0).
    Scene scene(Vector(0, 1, 0));
    scene.setAmbient(0.2);
    scene.setReflections(1);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), polishedGrey));
    scene.add(std::make_unique<Plane>(Vector(0, 9, 0), Vector(0, -1, 0), green));

    requireColoursEqual(trace(down, scene), Colour(0.1, 0.16, 0.1));
}

// Two mirrors face each other: a floor at y = −1 and a ceiling at y = 9, both with colour 0.5 and
// reflectivity 0.5, lit only by an ambient light of 1 (the sun is hidden from the floor by the
// ceiling, and the ceiling faces away from it). Each surface's own colour is 0.5.
static const Material halfMirror(Colour(0.5, 0.5, 0.5), 0.5);

static Scene twoMirrors(int reflections) {
    Scene scene(Vector(0, 1, 0));
    scene.setAmbient(1);
    scene.setReflections(reflections);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0), halfMirror));
    scene.add(std::make_unique<Plane>(Vector(0, 9, 0), Vector(0, -1, 0), halfMirror));
    return scene;
}

TEST_CASE("a ray bounces between two mirrors as many times as the scene allows") {
    // One bounce: 0.5 + 0.5 × 0.5 = 0.75.
    requireColoursEqual(trace(down, twoMirrors(1)), Colour(0.75, 0.75, 0.75));
    // Two bounces: 0.5 + 0.5 × 0.75 = 0.875.
    requireColoursEqual(trace(down, twoMirrors(2)), Colour(0.875, 0.875, 0.875));
    // Three bounces: 0.5 + 0.5 × 0.875 = 0.9375.
    requireColoursEqual(trace(down, twoMirrors(3)), Colour(0.9375, 0.9375, 0.9375));
}
