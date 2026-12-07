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
