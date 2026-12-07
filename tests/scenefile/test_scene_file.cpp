#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#include "scenefile/scene_file.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

// The parts of a scene file, in the partner studio's format (ADR 0022). The tests put them
// together, so that each one can leave a part out or change it.
static const std::string image = R"("image": { "width": 4, "height": 2 })";
static const std::string camera = R"("camera": {
    "eye": { "x": 0, "y": 0, "z": -1 },
    "screenCentre": { "x": 0, "y": 0, "z": 0 },
    "screenWidth": 4
  })";
static const std::string ambient = R"("ambient": 0.1)";
static const std::string background = R"("background": { "r": 0.45, "g": 0.62, "b": 0.85 })";
static const std::string sun = R"("sun": { "direction": { "x": 0, "y": -3, "z": 4 } })";
static const std::string ball = R"({
      "type": "sphere",
      "name": "ball",
      "position": { "x": 0, "y": 0, "z": 9 },
      "radius": 5,
      "material": { "colour": { "r": 0.1, "g": 0.4, "b": 0.45 } }
    })";
static const std::string floorPlane = R"({
      "type": "plane",
      "name": "floor",
      "position": { "x": 0, "y": -1, "z": 0 },
      "normal": { "x": 0, "y": 1, "z": 0 },
      "material": { "colour": { "r": 0.5, "g": 0.5, "b": 0.5 } }
    })";

static std::string objects(const std::string& list) { return "\"objects\": [" + list + "]"; }

static std::string documentWith(const std::string& objectList) {
    return "{" + image + "," + camera + "," + ambient + "," + background + "," + sun + "," +
           objects(objectList) + "}";
}

static SceneFile read(const std::string& text) {
    std::istringstream input(text);
    return readSceneFile(input);
}

TEST_CASE("the scene file gives the size of the picture") {
    SceneFile file = read(documentWith(ball));

    REQUIRE(file.width == 4);
    REQUIRE(file.height == 2);
}

TEST_CASE("the scene file gives the camera") {
    SceneFile file = read(documentWith(ball));

    // The screen is 4 wide for 4 columns: pixels are 1 wide. The centre of pixel (0, 0) is at
    // (−1.5, 0.5, 0), and the eye at (0, 0, −1).
    Ray ray = file.camera.rayThroughPixel(0, 0, file.width, file.height);
    requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
    requireVectorsEqual(ray.direction(), Vector(-1.5, 0.5, 1));
}

TEST_CASE("the scene looks towards the sun, against the way its light travels") {
    SceneFile file = read(documentWith(ball));

    // The light travels along (0, −3, 4), of length 5.
    requireVectorsEqual(file.scene.toLight(), Vector(0, 0.6, -0.8));
}

TEST_CASE("the scene file gives the ambient light and the background") {
    SceneFile file = read(documentWith(ball));

    REQUIRE_THAT(file.scene.ambient(), WithinAbs(0.1, tolerance));
    requireColoursEqual(file.scene.background(), Colour(0.45, 0.62, 0.85));
}

TEST_CASE("a sphere of the scene file is in the scene, with its material") {
    SceneFile file = read(documentWith(ball));

    // Centre (0, 0, 9), radius 5: a ray along z from (0, 0, −1) meets it at (0, 0, 4).
    std::optional<Hit> hit = file.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0.1, 0.4, 0.45));
}

TEST_CASE("a plane of the scene file is in the scene, with its material") {
    SceneFile file = read(documentWith(floorPlane));

    // The floor is at y = −1 and faces up: a ray going down from (0, 5, 0) meets it after 6.
    std::optional<Hit> hit = file.scene.nearestHit(Ray(Vector(0, 5, 0), Vector(0, -1, 0)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6, tolerance));
    requireVectorsEqual(hit->normal, Vector(0, 1, 0));
    requireColoursEqual(hit->material.colour(), Colour(0.5, 0.5, 0.5));
}

TEST_CASE("every object of the scene file is in the scene") {
    SceneFile file = read(documentWith(ball + "," + floorPlane));

    REQUIRE(file.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1))).has_value());
    // Far from the ball, straight down onto the floor.
    std::optional<Hit> hit = file.scene.nearestHit(Ray(Vector(50, 5, 0), Vector(0, -1, 0)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6, tolerance));
}

TEST_CASE("a scene file without objects gives an empty scene") {
    SceneFile file = read(documentWith(""));

    REQUIRE_FALSE(file.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1))).has_value());
}

TEST_CASE("fields that we do not read are ignored") {
    std::string polishedBall = R"({
      "type": "sphere",
      "position": { "x": 0, "y": 0, "z": 9 },
      "radius": 5,
      "material": { "colour": { "r": 1, "g": 0, "b": 0 }, "reflectivity": 0.6 }
    })";
    std::string text = "{" + image + "," + camera + "," + ambient + "," + background + "," + sun +
                       R"(, "reflections": 4, "author": "the studio",)" + objects(polishedBall) +
                       "}";

    SceneFile file = read(text);

    REQUIRE(file.width == 4);
    REQUIRE(file.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1))).has_value());
}

TEST_CASE("a scene file that is not JSON is refused") {
    REQUIRE_THROWS_AS(read("this is not JSON"), std::runtime_error);
    REQUIRE_THROWS_AS(read(""), std::runtime_error);
}

TEST_CASE("a scene file with a missing field is refused") {
    std::string list = objects(ball);
    std::string noImage =
        "{" + camera + "," + ambient + "," + background + "," + sun + "," + list + "}";
    std::string noCamera =
        "{" + image + "," + ambient + "," + background + "," + sun + "," + list + "}";
    std::string noAmbient =
        "{" + image + "," + camera + "," + background + "," + sun + "," + list + "}";
    std::string noBackground =
        "{" + image + "," + camera + "," + ambient + "," + sun + "," + list + "}";
    std::string noSun =
        "{" + image + "," + camera + "," + ambient + "," + background + "," + list + "}";
    std::string noObjects =
        "{" + image + "," + camera + "," + ambient + "," + background + "," + sun + "}";
    std::string noRadius = documentWith(R"({
      "type": "sphere",
      "position": { "x": 0, "y": 0, "z": 9 },
      "material": { "colour": { "r": 1, "g": 0, "b": 0 } }
    })");

    REQUIRE_THROWS_AS(read(noImage), std::runtime_error);
    REQUIRE_THROWS_AS(read(noCamera), std::runtime_error);
    REQUIRE_THROWS_AS(read(noAmbient), std::runtime_error);
    REQUIRE_THROWS_AS(read(noBackground), std::runtime_error);
    REQUIRE_THROWS_AS(read(noSun), std::runtime_error);
    REQUIRE_THROWS_AS(read(noObjects), std::runtime_error);
    REQUIRE_THROWS_AS(read(noRadius), std::runtime_error);
}

TEST_CASE("a scene file with a value of the wrong kind is refused") {
    std::string wideImage = R"("image": { "width": "wide", "height": 2 })";
    std::string text = "{" + wideImage + "," + camera + "," + ambient + "," + background + "," +
                       sun + "," + objects(ball) + "}";

    REQUIRE_THROWS_AS(read(text), std::runtime_error);
}

TEST_CASE("a picture without pixels is refused") {
    std::string emptyImage = R"("image": { "width": 0, "height": 2 })";
    std::string text = "{" + emptyImage + "," + camera + "," + ambient + "," + background + "," +
                       sun + "," + objects(ball) + "}";

    REQUIRE_THROWS_AS(read(text), std::runtime_error);
}

TEST_CASE("a picture size that is not a whole number is refused") {
    std::string brokenWidth = R"("image": { "width": 1.9, "height": 2 })";
    std::string brokenHeight = R"("image": { "width": 4, "height": 1.9 })";
    std::string rest =
        "," + camera + "," + ambient + "," + background + "," + sun + "," + objects(ball) + "}";

    REQUIRE_THROWS_AS(read("{" + brokenWidth + rest), std::runtime_error);
    REQUIRE_THROWS_AS(read("{" + brokenHeight + rest), std::runtime_error);
}

TEST_CASE("a sun without a direction is refused") {
    std::string noDirection = R"("sun": { "direction": { "x": 0, "y": 0, "z": 0 } })";
    std::string text = "{" + image + "," + camera + "," + ambient + "," + background + "," +
                       noDirection + "," + objects(ball) + "}";

    REQUIRE_THROWS_AS(read(text), std::runtime_error);
}

TEST_CASE("a sphere whose radius is not above 0 is refused") {
    std::string insideOut = R"({
      "type": "sphere",
      "position": { "x": 0, "y": 0, "z": 9 },
      "radius": -1,
      "material": { "colour": { "r": 1, "g": 0, "b": 0 } }
    })";
    std::string dot = R"({
      "type": "sphere",
      "position": { "x": 0, "y": 0, "z": 9 },
      "radius": 0,
      "material": { "colour": { "r": 1, "g": 0, "b": 0 } }
    })";

    REQUIRE_THROWS_AS(read(documentWith(insideOut)), std::runtime_error);
    REQUIRE_THROWS_AS(read(documentWith(dot)), std::runtime_error);
}

TEST_CASE("an object of a type that we do not know is refused") {
    std::string cone = R"({
      "type": "cone",
      "position": { "x": 0, "y": 0, "z": 9 },
      "material": { "colour": { "r": 1, "g": 0, "b": 0 } }
    })";

    REQUIRE_THROWS_AS(read(documentWith(cone)), std::runtime_error);
}

TEST_CASE("loadSceneFile reads a scene file from its path") {
    std::string path =
        (std::filesystem::temp_directory_path() / "test_scene_file_load.json").string();
    std::ofstream file(path);
    file << documentWith(ball);
    file.close();

    SceneFile loaded = loadSceneFile(path);

    REQUIRE(loaded.width == 4);
    REQUIRE(loaded.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1))).has_value());
}

TEST_CASE("loadSceneFile throws when the file cannot be opened") {
    std::string path =
        (std::filesystem::temp_directory_path() / "no_such_folder" / "set.json").string();

    REQUIRE_THROWS_AS(loadSceneFile(path), std::runtime_error);
}
