#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <array>
#include <optional>

#include "geometry/triangle.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

static const Material green(Colour(0, 1, 0));

// A right triangle in the plane z = 5. Seen from the eye (looking towards +z), A → B → C turns
// clockwise, so the normal points back towards the eye: (B − A) × (C − A) = (0, 0, −4) (ADR 0014).
static const Triangle triangle(Vector(0, 0, 5), Vector(0, 2, 5), Vector(2, 0, 5), green);

TEST_CASE("a ray through the inside of the triangle hits it") {
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 2));

    std::optional<Hit> hit = triangle.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(2.5, tolerance));
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("a ray beside the triangle misses it") {
    Ray ray(Vector(3, 3, 0), Vector(0, 0, 1));

    REQUIRE_FALSE(triangle.hit(ray).has_value());
}

TEST_CASE("a triangle behind the ray is not hit") {
    Ray ray(Vector(0.5, 0.5, 10), Vector(0, 0, 1));

    REQUIRE_FALSE(triangle.hit(ray).has_value());
}

TEST_CASE("a ray parallel to the triangle never hits it") {
    Ray ray(Vector(0.5, 0.5, 0), Vector(1, 0, 0));

    REQUIRE_FALSE(triangle.hit(ray).has_value());
}

TEST_CASE("a ray through an edge of the triangle hits it") {
    Ray ray(Vector(0, 1, 0), Vector(0, 0, 1));

    std::optional<Hit> hit = triangle.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(0, 1, 5));
}

TEST_CASE("a triangle seen from behind keeps its normal") {
    Ray ray(Vector(0.5, 0.5, 10), Vector(0, 0, -1));

    std::optional<Hit> hit = triangle.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
}

TEST_CASE("a triangle gives back its three corners, so that a mesh can build its box") {
    std::array<Vector, 3> corners = triangle.corners();

    requireVectorsEqual(corners[0], Vector(0, 0, 5));
    requireVectorsEqual(corners[1], Vector(0, 2, 5));
    requireVectorsEqual(corners[2], Vector(2, 0, 5));
}
