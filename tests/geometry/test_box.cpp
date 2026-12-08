#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "geometry/box.h"
#include "geometry/ray.h"

// The cube from (0, 0, 0) to (1, 1, 1) (ADR 0023).
static const Box box(Vector(0, 0, 0), Vector(1, 1, 1));

TEST_CASE("a ray straight at the box hits it") {
    Ray ray(Vector(0.5, 0.5, -5), Vector(0, 0, 1));

    REQUIRE(box.isHitBy(ray));
}

TEST_CASE("a ray that passes beside the box misses it") {
    Ray ray(Vector(2, 0.5, -5), Vector(0, 0, 1));

    REQUIRE_FALSE(box.isHitBy(ray));
}

TEST_CASE("a box behind the ray's origin is missed") {
    Ray ray(Vector(0.5, 0.5, 5), Vector(0, 0, 1));

    REQUIRE_FALSE(box.isHitBy(ray));
}

TEST_CASE("a ray that starts inside the box hits it") {
    Ray ray(Vector(0.5, 0.5, 0.5), Vector(0, 0, 1));

    REQUIRE(box.isHitBy(ray));
}

TEST_CASE("a ray that crosses each pair of planes, but at different times, misses the box") {
    // Along (1, −1, 0) from (−0.5, 3, 0.5): x is within [0, 1] for t in [0.5, 1.5], y for t in
    // [2, 3]. The ray passes above the corner (1, 1): at t = 1.5 it is at (1, 1.5).
    Ray ray(Vector(-0.5, 3, 0.5), Vector(1, -1, 0));

    REQUIRE_FALSE(box.isHitBy(ray));
}

TEST_CASE("a ray at an angle through the box hits it") {
    // Along (1, −1, 0) from (−0.5, 1.5, 0.5): x is within [0, 1] for t in [0.5, 1.5], y for t in
    // [0.5, 1.5]. At t = 1 it is at (0.5, 0.5, 0.5), the centre of the box.
    Ray ray(Vector(-0.5, 1.5, 0.5), Vector(1, -1, 0));

    REQUIRE(box.isHitBy(ray));
}

TEST_CASE("a ray that does not move along an axis must start between that axis's planes") {
    // The direction has no x: the ray stays at x = 0.5, between the planes, or at x = 2, outside.
    REQUIRE(box.isHitBy(Ray(Vector(0.5, 0.5, -5), Vector(0, 0, 1))));
    REQUIRE_FALSE(box.isHitBy(Ray(Vector(2, 0.5, -5), Vector(0, 0, 1))));
}

TEST_CASE("a ray along a face of the box hits it, as faces count as inside") {
    // x = 1 is the box's right face.
    Ray ray(Vector(1, 0.5, -5), Vector(0, 0, 1));

    REQUIRE(box.isHitBy(ray));
}

TEST_CASE("a flat box, around points in one plane, is hit by a ray through it") {
    // The points all have z = 5: the box is from (0, 0, 5) to (2, 2, 5), no thicker than a sheet.
    Box flat = Box::around({Vector(0, 0, 5), Vector(0, 2, 5), Vector(2, 0, 5)});
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1));

    REQUIRE(flat.isHitBy(ray));
}

TEST_CASE("the box around points goes from their smallest to their largest coordinates") {
    // x from −1 to 3, y from −2 to 4, z from 0 to 5.
    Box around = Box::around({Vector(3, -2, 0), Vector(-1, 4, 5), Vector(0, 0, 1)});

    REQUIRE(around.isHitBy(Ray(Vector(2.9, 3.9, -1), Vector(0, 0, 1))));
    REQUIRE(around.isHitBy(Ray(Vector(-0.9, -1.9, -1), Vector(0, 0, 1))));
    REQUIRE_FALSE(around.isHitBy(Ray(Vector(3.1, 0, -1), Vector(0, 0, 1))));
    REQUIRE_FALSE(around.isHitBy(Ray(Vector(-1.1, 0, -1), Vector(0, 0, 1))));
    REQUIRE_FALSE(around.isHitBy(Ray(Vector(0, 4.1, -1), Vector(0, 0, 1))));
    REQUIRE_FALSE(around.isHitBy(Ray(Vector(0, -2.1, -1), Vector(0, 0, 1))));
    // Along +x at z = 5.1, just past the far side; at z = 4.9, just inside it.
    REQUIRE_FALSE(around.isHitBy(Ray(Vector(-5, 0, 5.1), Vector(1, 0, 0))));
    REQUIRE(around.isHitBy(Ray(Vector(-5, 0, 4.9), Vector(1, 0, 0))));
}
