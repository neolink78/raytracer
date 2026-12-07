#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#include "geometry/mesh.h"
#include "model/obj_reader.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

static const Material green(Colour(0, 1, 0));
static const Vector origin(0, 0, 0);

// The right triangle of the Triangle tests, in the plane z = 5, facing the eye:
// (B − A) × (C − A) = (0, 2, 0) × (2, 0, 0) = (0, 0, −4).
static const std::string triangleModel = "v 0 0 5\n"
                                         "v 0 2 5\n"
                                         "v 2 0 5\n"
                                         "f 1 2 3\n";

static Mesh read(const std::string& text, const Vector& position) {
    std::istringstream input(text);
    return readObj(input, position, green);
}

static void requireHitAtDepth5(const Mesh& mesh, double x, double y) {
    std::optional<Hit> hit = mesh.hit(Ray(Vector(x, y, 0), Vector(0, 0, 1)));

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
}

TEST_CASE("three corners and one face make a mesh of one triangle") {
    Mesh mesh = read(triangleModel, origin);

    REQUIRE(mesh.triangleCount() == 1);
    std::optional<Hit> hit = mesh.hit(Ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(0.5, 0.5, 5));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("the position moves every corner of the model") {
    Mesh mesh = read(triangleModel, Vector(10, 0, 1));

    // The triangle is now at x from 10 to 12, in the plane z = 6.
    std::optional<Hit> hit = mesh.hit(Ray(Vector(10.5, 0.5, 0), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6, tolerance));
    REQUIRE_FALSE(mesh.hit(Ray(Vector(0.5, 0.5, 0), Vector(0, 0, 1))).has_value());
}

TEST_CASE("a face with four corners is cut into two triangles") {
    // A square from (0, 0) to (2, 2): the fan gives (1, 2, 3), above the diagonal y = x, and
    // (1, 3, 4), below it.
    Mesh mesh = read("v 0 0 5\n"
                     "v 0 2 5\n"
                     "v 2 2 5\n"
                     "v 2 0 5\n"
                     "f 1 2 3 4\n",
                     origin);

    REQUIRE(mesh.triangleCount() == 2);
    requireHitAtDepth5(mesh, 0.5, 1.5);
    requireHitAtDepth5(mesh, 1.5, 0.5);
}

TEST_CASE("a face with five corners is cut into three triangles") {
    // A house: the square from (0, 0) to (2, 2) with a roof up to (1, 3). The fan from the first
    // corner gives (1, 2, 3), left of the line y = 3x; (1, 3, 4), between y = 3x and y = x; and
    // (1, 4, 5), below y = x.
    Mesh mesh = read("v 0 0 5\n"
                     "v 0 2 5\n"
                     "v 1 3 5\n"
                     "v 2 2 5\n"
                     "v 2 0 5\n"
                     "f 1 2 3 4 5\n",
                     origin);

    REQUIRE(mesh.triangleCount() == 3);
    requireHitAtDepth5(mesh, 0.3, 1.5);
    requireHitAtDepth5(mesh, 1, 2);
    requireHitAtDepth5(mesh, 1.5, 0.5);
}

TEST_CASE("texture and normal numbers after a slash are skipped") {
    REQUIRE(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1/7/9 2/8/9 3/9/9\n", origin).triangleCount() == 1);
    REQUIRE(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1//9 2//9 3//9\n", origin).triangleCount() == 1);
    REQUIRE(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1/7 2/8 3/9\n", origin).triangleCount() == 1);
    requireHitAtDepth5(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1/7/9 2/8/9 3/9/9\n", origin), 0.5, 0.5);
}

TEST_CASE("lines that are not corners or faces are skipped") {
    Mesh mesh = read("# Blender 4.3.0\n"
                     "mtllib cube.mtl\n"
                     "o Cube\n"
                     "\n"
                     "v 0 0 5\n"
                     "v 0 2 5\n"
                     "v 2 0 5\n"
                     "vn 0 0 -1\n"
                     "vt 0.5 0.5\n"
                     "s 0\n"
                     "usemtl Material\n"
                     "f 1 2 3\n",
                     origin);

    REQUIRE(mesh.triangleCount() == 1);
    requireHitAtDepth5(mesh, 0.5, 0.5);
}

TEST_CASE("Windows line endings are accepted") {
    Mesh mesh = read("v 0 0 5\r\nv 0 2 5\r\nv 2 0 5\r\nf 1 2 3\r\n", origin);

    REQUIRE(mesh.triangleCount() == 1);
    requireHitAtDepth5(mesh, 0.5, 0.5);
}

TEST_CASE("a model without faces is an empty mesh") {
    REQUIRE(read("v 0 0 5\n", origin).triangleCount() == 0);
    REQUIRE(read("", origin).triangleCount() == 0);
}

TEST_CASE("a corner without three numbers is refused") {
    REQUIRE_THROWS_AS(read("v 0 0\n", origin), std::runtime_error);
    REQUIRE_THROWS_AS(read("v 0 zero 5\n", origin), std::runtime_error);
}

TEST_CASE("a face with fewer than three corners is refused") {
    REQUIRE_THROWS_AS(read("v 0 0 5\nv 0 2 5\nf 1 2\n", origin), std::runtime_error);
}

TEST_CASE("a face that names a corner the model does not have is refused") {
    REQUIRE_THROWS_AS(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1 2 4\n", origin), std::runtime_error);
    REQUIRE_THROWS_AS(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 0 1 2\n", origin), std::runtime_error);
    REQUIRE_THROWS_AS(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf -3 -2 -1\n", origin), std::runtime_error);
}

TEST_CASE("a face whose corner is not a number is refused") {
    REQUIRE_THROWS_AS(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1 2 three\n", origin),
                      std::runtime_error);
    REQUIRE_THROWS_AS(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1 2 3x\n", origin), std::runtime_error);
    REQUIRE_THROWS_AS(read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1 2 /3\n", origin), std::runtime_error);
}

TEST_CASE("the error says which line of the model is wrong") {
    try {
        read("v 0 0 5\nv 0 2 5\nv 2 0 5\nf 1 2 4\n", origin);
        FAIL("readObj did not throw");
    } catch (const std::runtime_error& error) {
        std::string message = error.what();
        REQUIRE(message.find("line 4") != std::string::npos);
    }
}

TEST_CASE("loadObj reads a model from a file") {
    std::string path = (std::filesystem::temp_directory_path() / "test_obj_reader.obj").string();
    std::ofstream file(path);
    file << triangleModel;
    file.close();

    Mesh mesh = loadObj(path, origin, green);

    REQUIRE(mesh.triangleCount() == 1);
    requireHitAtDepth5(mesh, 0.5, 0.5);
}

TEST_CASE("loadObj throws when the file cannot be opened") {
    std::string path =
        (std::filesystem::temp_directory_path() / "no_such_folder" / "model.obj").string();

    REQUIRE_THROWS_AS(loadObj(path, origin, green), std::runtime_error);
}
