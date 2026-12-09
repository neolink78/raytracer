#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <optional>
#include <vector>

#include "geometry/mesh.h"
#include "geometry/triangle.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

static const Material green(Colour(0, 1, 0));
static const Material red(Colour(1, 0, 0));

// Right triangles with legs of 2, corners clockwise as seen from the eye, so each normal is
// (0, 0, −1) (ADR 0014). A point (x, y) of the plane is inside when x ≥ x0, y ≥ 0 and
// (x − x0) + y ≤ 2, where x0 is the corner of the right angle.
static const Triangle nearTriangle(Vector(0, 0, 5), Vector(0, 2, 5), Vector(2, 0, 5), green);
static const Triangle farTriangle(Vector(0, 0, 8), Vector(0, 2, 8), Vector(2, 0, 8), red);
static const Triangle rightTriangle(Vector(4, 0, 5), Vector(4, 2, 5), Vector(6, 0, 5), red);

TEST_CASE("a mesh counts its triangles") {
    REQUIRE(Mesh(std::vector<Triangle>{}).triangleCount() == 0);
    REQUIRE(Mesh({nearTriangle}).triangleCount() == 1);
    REQUIRE(Mesh({nearTriangle, farTriangle, rightTriangle}).triangleCount() == 3);
}

TEST_CASE("a mesh with no triangles is hit by nothing") {
    Mesh mesh(std::vector<Triangle>{});
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1));

    REQUIRE_FALSE(mesh.hit(ray).has_value());
}

TEST_CASE("a mesh of one triangle gives the same hit as that triangle") {
    Mesh mesh({nearTriangle});
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1));

    std::optional<Hit> hit = mesh.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("a ray through two triangles of a mesh hits the nearest, whatever their order") {
    // The far triangle comes first: a mesh that returned its first hit would answer red, t = 8.
    Mesh mesh({farTriangle, nearTriangle});
    Ray ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1));

    std::optional<Hit> hit = mesh.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("a ray that misses the first triangle of a mesh can hit the next one") {
    Mesh mesh({nearTriangle, rightTriangle});
    Ray ray(Vector(4.5, 0.5, 0), Vector(0, 0, 1));

    std::optional<Hit> hit = mesh.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(4.5, 0.5, 5));
    requireColoursEqual(hit->material.colour(), Colour(1, 0, 0));
}

TEST_CASE("a ray through the gap between two triangles misses the mesh") {
    // x = 3 is beyond the near triangle (x + y ≤ 2) and before the right one (x ≥ 4).
    Mesh mesh({nearTriangle, rightTriangle});
    Ray ray(Vector(3, 0.5, 0), Vector(0, 0, 1));

    REQUIRE_FALSE(mesh.hit(ray).has_value());
}

TEST_CASE("a ray that passes beside the box around a mesh misses the mesh") {
    // The triangles fill x from 0 to 6, y from 0 to 2, z from 5 to 8: y = 3 is above them all.
    Mesh mesh({nearTriangle, farTriangle, rightTriangle});
    Ray ray(Vector(1, 3, 0), Vector(0, 0, 1));

    REQUIRE_FALSE(mesh.hit(ray).has_value());
}

TEST_CASE("a ray from behind a mesh hits the triangle nearest to it") {
    // A ray along −z from z = 10 enters the box at z = 8 and meets the far triangle first.
    Mesh mesh({nearTriangle, farTriangle});
    Ray ray(Vector(0.5, 0.5, 10), Vector(0, 0, -1));

    std::optional<Hit> hit = mesh.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(2, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(1, 0, 0));
}
