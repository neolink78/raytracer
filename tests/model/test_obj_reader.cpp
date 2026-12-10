#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#include "geometry/mesh.h"
#include "model/obj_reader.h"
#include "test_helpers.h"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;

static const Material green(Colour(0, 1, 0));
static const Vector noMove(0, 0, 0);

// A ray going straight into the scene (+z) from the point (x, y, 0).
static Ray rayAt(double x, double y) { return Ray(Vector(x, y, 0), Vector(0, 0, 1)); }

static Mesh readText(const std::string& text, const Vector& position = noMove) {
    std::istringstream in(text);
    return readObj(in, position, green);
}

// A right triangle in the plane z = 5, legs of 2, corners clockwise as seen from the eye: its
// normal is (0, 0, −1) (ADR 0014). (0.5, 0.5) is inside, (3, 3) is outside.
static const std::string oneTriangle = "v 0 0 5\n"
                                       "v 0 2 5\n"
                                       "v 2 0 5\n"
                                       "f 1 2 3\n";

TEST_CASE("an OBJ text with no faces gives a mesh hit by nothing") {
    Mesh mesh = readText("v 0 0 5\nv 0 2 5\nv 2 0 5\n");

    REQUIRE(mesh.triangleCount() == 0);
    REQUIRE_FALSE(mesh.hit(rayAt(0.5, 0.5)).has_value());
}

TEST_CASE("an OBJ triangle becomes a triangle of the mesh, with the given material") {
    Mesh mesh = readText(oneTriangle);

    std::optional<Hit> hit = mesh.hit(rayAt(0.5, 0.5));

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
    REQUIRE_FALSE(mesh.hit(rayAt(3, 3)).has_value());
}

TEST_CASE("an OBJ face of n corners is cut into n − 2 triangles") {
    // A hexagon, like the faces some modelling tools export: 6 corners, a fan of 4 triangles.
    Mesh mesh = readText("v 1 0 5\nv 2 0 5\nv 3 1 5\nv 2 2 5\nv 1 2 5\nv 0 1 5\n"
                         "f 1 2 3 4 5 6\n");

    REQUIRE(mesh.triangleCount() == 4);
}

TEST_CASE("an OBJ square is cut into two triangles that keep its normal") {
    // Corners 1 → 2 → 3 → 4 go up, right, down: clockwise as seen from the eye. The fan gives
    // (1, 2, 3), the half above the diagonal y = x, and (1, 3, 4), the half below it.
    Mesh mesh = readText("v 0 0 5\n"
                     "v 0 2 5\n"
                     "v 2 2 5\n"
                     "v 2 0 5\n"
                     "f 1 2 3 4\n");

    REQUIRE(mesh.triangleCount() == 2);
    std::optional<Hit> above = mesh.hit(rayAt(0.5, 1.5));
    std::optional<Hit> below = mesh.hit(rayAt(1.5, 0.5));

    REQUIRE(above.has_value());
    requireVectorsEqual(above->point, Vector(0.5, 1.5, 5));
    requireVectorsEqual(above->normal, Vector(0, 0, -1));
    REQUIRE(below.has_value());
    requireVectorsEqual(below->point, Vector(1.5, 0.5, 5));
    requireVectorsEqual(below->normal, Vector(0, 0, -1));
    REQUIRE_FALSE(mesh.hit(rayAt(2.5, 1)).has_value());
}

TEST_CASE("the position moves every corner of the model") {
    // The triangle is drawn around the origin, in the plane z = 0; moved by (10, 0, 5), it lies
    // in the plane z = 5, with its right angle at (10, 0, 5).
    Mesh mesh = readText("v 0 0 0\n"
                     "v 0 2 0\n"
                     "v 2 0 0\n"
                     "f 1 2 3\n",
                     Vector(10, 0, 5));

    std::optional<Hit> hit = mesh.hit(rayAt(10.5, 0.5));

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(10.5, 0.5, 5));
    REQUIRE_FALSE(mesh.hit(Ray(Vector(0.5, 0.5, -1), Vector(0, 0, 1))).has_value());
}

TEST_CASE("only the corner of each v/vt/vn in a face is read") {
    std::string corners = "v 0 0 5\nv 0 2 5\nv 2 0 5\nvt 0 0\nvt 0 1\nvt 1 0\nvn 0 0 -1\n";

    SECTION("v/vt/vn, as the client's models") {
        Mesh mesh = readText(corners + "f 1/1/1 2/2/1 3/3/1\n");

        REQUIRE(mesh.hit(rayAt(0.5, 0.5)).has_value());
    }
    SECTION("v//vn, with no texture coordinates") {
        Mesh mesh = readText(corners + "f 1//1 2//1 3//1\n");

        REQUIRE(mesh.hit(rayAt(0.5, 0.5)).has_value());
    }
    SECTION("v/vt") {
        Mesh mesh = readText(corners + "f 1/1 2/2 3/3\n");

        REQUIRE(mesh.hit(rayAt(0.5, 0.5)).has_value());
    }
}

TEST_CASE("the lines a model does not need are skipped") {
    // The same lines as the client's files, plus a blank line and a keyword we do not know.
    Mesh mesh = readText("# Blender 4.3.0\n"
                     "mtllib cube.mtl\n"
                     "o Cube\n"
                     "\n"
                     "v 0 0 5\n"
                     "v 0 2 5\n"
                     "v 2 0 5\n"
                     "vn 0 0 -1\n"
                     "vt 0 0\n"
                     "g side\n"
                     "s 0\n"
                     "usemtl Material\n"
                     "f 1 2 3\n");

    std::optional<Hit> hit = mesh.hit(rayAt(0.5, 0.5));

    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
}

TEST_CASE("Windows line endings are read like Unix ones") {
    Mesh mesh = readText("v 0 0 5\r\nv 0 2 5\r\nv 2 0 5\r\nf 1 2 3\r\n");

    REQUIRE(mesh.hit(rayAt(0.5, 0.5)).has_value());
}

TEST_CASE("a wrong OBJ text is refused, with its line number") {
    std::string corners = "v 0 0 5\nv 0 2 5\nv 2 0 5\n";

    SECTION("a face with fewer than three corners") {
        REQUIRE_THROWS_AS(readText(corners + "f 1 2\n"), std::runtime_error);
    }
    SECTION("index 0: OBJ counts from 1") {
        REQUIRE_THROWS_AS(readText(corners + "f 0 1 2\n"), std::runtime_error);
    }
    SECTION("a negative index that goes back beyond the first corner") {
        // Three corners read so far: −1, −2 and −3 name them, −4 names nothing.
        REQUIRE_THROWS_AS(readText(corners + "f -1 -2 -4\n"), std::runtime_error);
    }
    SECTION("an index beyond the corners read so far") {
        REQUIRE_THROWS_AS(readText(corners + "f 1 2 4\n"), std::runtime_error);
    }
    SECTION("a face before its corners") {
        REQUIRE_THROWS_AS(readText("f 1 2 3\n" + corners), std::runtime_error);
    }
    SECTION("an index that is not a number") {
        REQUIRE_THROWS_AS(readText(corners + "f 1 two 3\n"), std::runtime_error);
    }
    SECTION("a corner with a coordinate that is not a number") {
        REQUIRE_THROWS_AS(readText("v 0 zero 5\n"), std::runtime_error);
    }
    SECTION("a corner with fewer than three coordinates") {
        REQUIRE_THROWS_AS(readText("v 0 0\n"), std::runtime_error);
    }
    SECTION("the message gives the line") {
        REQUIRE_THROWS_WITH(readText(corners + "f 1 2 4\n"), ContainsSubstring("line 4"));
    }
}

TEST_CASE("a negative index counts back from the last corner read") {
    // RFC part 01: −3, −2, −1 are the three corners read so far, so this is the face 1 2 3.
    Mesh mesh = readText("v 0 0 5\n"
                         "v 0 2 5\n"
                         "v 2 0 5\n"
                         "f -3 -2 -1\n");

    std::optional<Hit> hit = mesh.hit(rayAt(0.5, 0.5));

    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
}

TEST_CASE("a negative index counts back from the corners read before its face, not after") {
    // The face −1 −2 −3 is read when only three corners exist: it is the face 3 2 1. The corner
    // after it, far away, plays no part. Seen from the eye, 3 → 2 → 1 turns anticlockwise, so its
    // normal points away from the eye (ADR 0014): (B − A) × (C − A) = (0, 0, 4).
    Mesh mesh = readText("v 0 0 5\n"
                         "v 0 2 5\n"
                         "v 2 0 5\n"
                         "f -1 -2 -3\n"
                         "v 100 100 100\n");

    std::optional<Hit> hit = mesh.hit(rayAt(0.5, 0.5));

    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    requireVectorsEqual(hit->normal, Vector(0, 0, 1));
}

TEST_CASE("a fourth number on a corner line is ignored") {
    // RFC part 01: "v x y z", "a fourth number, if any, is ignored" (OBJ's optional weight).
    Mesh mesh = readText("v 0 0 5 1\n"
                         "v 0 2 5 1\n"
                         "v 2 0 5 1\n"
                         "f 1 2 3\n");

    std::optional<Hit> hit = mesh.hit(rayAt(0.5, 0.5));

    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
}

TEST_CASE("loadObj reads a model from a file") {
    std::string path = (std::filesystem::temp_directory_path() / "test_obj_reader.obj").string();
    {
        std::ofstream file(path);
        file << oneTriangle;
    }

    Mesh mesh = loadObj(path, noMove, green);

    std::optional<Hit> hit = mesh.hit(rayAt(0.5, 0.5));
    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    std::filesystem::remove(path);
}

TEST_CASE("loadObj refuses a file that cannot be opened") {
    REQUIRE_THROWS_AS(loadObj("no/such/folder/model.obj", noMove, green), std::runtime_error);
}
