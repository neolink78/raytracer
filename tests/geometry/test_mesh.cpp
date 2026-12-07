#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <optional>
#include <vector>

#include "geometry/mesh.h"
#include "geometry/triangle.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

static const Material green(Colour(0, 1, 0));
static const Material blue(Colour(0, 0, 1));

// Two right triangles facing the eye (corners clockwise as seen from it, ADR 0014): a green one
// in the plane z = 5 and a larger blue one behind it, in the plane z = 8.
static const Triangle nearTriangle(Vector(0, 0, 5), Vector(0, 2, 5), Vector(2, 0, 5), green);
static const Triangle farTriangle(Vector(0, 0, 8), Vector(0, 4, 8), Vector(4, 0, 8), blue);

TEST_CASE("a mesh says how many triangles it holds") {
    Mesh mesh({nearTriangle, farTriangle});

    REQUIRE(mesh.triangleCount() == 2);
}

TEST_CASE("a ray through one triangle of a mesh hits the mesh there") {
    Mesh mesh({nearTriangle, farTriangle});
    // Through (1.5, 1.5): outside the near triangle (1.5 + 1.5 > 2), inside the far one.
    Ray ray(Vector(1.5, 1.5, 0), Vector(0, 0, 1));

    std::optional<Hit> hit = mesh.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(8, tolerance));
    requireVectorsEqual(hit->point, Vector(1.5, 1.5, 8));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0, 0, 1));
}

TEST_CASE("the nearest triangle of a mesh wins even when it comes last") {
    Mesh mesh({farTriangle, nearTriangle});
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1));

    std::optional<Hit> hit = mesh.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("the nearest triangle of a mesh wins when it comes first") {
    Mesh mesh({nearTriangle, farTriangle});
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1));

    std::optional<Hit> hit = mesh.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("a ray beside every triangle of a mesh misses the mesh") {
    Mesh mesh({nearTriangle, farTriangle});
    Ray ray(Vector(5, 5, 0), Vector(0, 0, 1));

    REQUIRE_FALSE(mesh.hit(ray).has_value());
}

TEST_CASE("a mesh without triangles is never hit") {
    Mesh mesh({});
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1));

    REQUIRE(mesh.triangleCount() == 0);
    REQUIRE_FALSE(mesh.hit(ray).has_value());
}
