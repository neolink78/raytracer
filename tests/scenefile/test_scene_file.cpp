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
static const std::string reflections = R"("reflections": 4)";
static const std::string ambient = R"("ambient": 0.1)";
static const std::string background = R"("background": { "r": 0.45, "g": 0.62, "b": 0.85 })";
static const std::string sun = R"("sun": { "direction": { "x": 0, "y": -3, "z": 4 } })";
static const std::string ball = R"({
      "type": "sphere",
      "name": "ball",
      "position": { "x": 0, "y": 0, "z": 9 },
      "radius": 5,
      "material": { "colour": { "r": 0.1, "g": 0.4, "b": 0.45 }, "reflectivity": 0.6 }
    })";
static const std::string floorPlane = R"({
      "type": "plane",
      "name": "floor",
      "position": { "x": 0, "y": -1, "z": 0 },
      "normal": { "x": 0, "y": 1, "z": 0 },
      "material": { "colour": { "r": 0.5, "g": 0.5, "b": 0.5 }, "reflectivity": 0.3 }
    })";
static const std::string matteRed = R"("material": { "colour": { "r": 1, "g": 0, "b": 0 },
                                                      "reflectivity": 0 })";

static std::string objects(const std::string& list) { return "\"objects\": [" + list + "]"; }

// A whole scene file made of the given parts.
static std::string documentOf(const std::string& imagePart, const std::string& cameraPart,
                              const std::string& reflectionsPart, const std::string& ambientPart,
                              const std::string& backgroundPart, const std::string& sunPart,
                              const std::string& objectsPart) {
    return "{" + imagePart + "," + cameraPart + "," + reflectionsPart + "," + ambientPart + "," +
           backgroundPart + "," + sunPart + "," + objectsPart + "}";
}

static std::string documentWith(const std::string& objectList) {
    return documentOf(image, camera, reflections, ambient, background, sun, objects(objectList));
}

// Reads a scene file whose models, if any, are in folder.
static SceneFile read(const std::string& text, const std::string& folder = "") {
    std::istringstream input(text);
    return readSceneFile(input, folder);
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

TEST_CASE("the scene file gives how many times a ray may bounce") {
    SceneFile file = read(documentWith(ball));

    REQUIRE(file.scene.reflections() == 4);
}

TEST_CASE("a sphere of the scene file is in the scene, with its material") {
    SceneFile file = read(documentWith(ball));

    // Centre (0, 0, 9), radius 5: a ray along z from (0, 0, −1) meets it at (0, 0, 4).
    std::optional<Hit> hit = file.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0.1, 0.4, 0.45));
    REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.6, tolerance));
}

TEST_CASE("a plane of the scene file is in the scene, with its material") {
    SceneFile file = read(documentWith(floorPlane));

    // The floor is at y = −1 and faces up: a ray going down from (0, 5, 0) meets it after 6.
    std::optional<Hit> hit = file.scene.nearestHit(Ray(Vector(0, 5, 0), Vector(0, -1, 0)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6, tolerance));
    requireVectorsEqual(hit->normal, Vector(0, 1, 0));
    requireColoursEqual(hit->material.colour(), Colour(0.5, 0.5, 0.5));
    REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.3, tolerance));
}

// A folder for a set, with one model in models/triangle.obj: a right triangle with legs of 2,
// drawn around its own origin in the plane z = 0, corners clockwise as seen from the eye.
static std::string folderWithATriangleModel(const std::string& name) {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / name;
    std::filesystem::create_directories(folder / "models");
    std::ofstream model(folder / "models" / "triangle.obj");
    model << "v 0 0 0\nv 0 2 0\nv 2 0 0\nf 1 2 3\n";
    return folder.string();
}

static const std::string triangleModel = R"({
      "type": "mesh",
      "name": "triangle",
      "obj": "models/triangle.obj",
      "position": { "x": 10, "y": 0, "z": 5 },
      "material": { "colour": { "r": 0.85, "g": 0.65, "b": 0.3 }, "reflectivity": 0.2 }
    })";

TEST_CASE("a mesh of the scene file is read from its OBJ file, at its position") {
    std::string folder = folderWithATriangleModel("test_scene_file_mesh");

    SceneFile file = read(documentWith(triangleModel), folder);

    // Moved by (10, 0, 5), the triangle is in the plane z = 5 with its right angle at
    // (10, 0, 5): a ray along z from (10.5, 0.5, −1) meets it after 6.
    std::optional<Hit> hit = file.scene.nearestHit(Ray(Vector(10.5, 0.5, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6, tolerance));
    requireVectorsEqual(hit->point, Vector(10.5, 0.5, 5));
    requireColoursEqual(hit->material.colour(), Colour(0.85, 0.65, 0.3));
    REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.2, tolerance));
    // Nothing is left around the origin, where the model was drawn.
    REQUIRE_FALSE(file.scene.nearestHit(Ray(Vector(0.5, 0.5, -1), Vector(0, 0, 1))).has_value());
}

TEST_CASE("a mesh whose OBJ file is not in the folder of the scene file is refused") {
    std::string folder = folderWithATriangleModel("test_scene_file_mesh_missing");
    std::string emptyFolder =
        (std::filesystem::temp_directory_path() / "test_scene_file_no_models").string();
    std::filesystem::create_directories(emptyFolder);

    REQUIRE_THROWS_AS(read(documentWith(triangleModel), emptyFolder), std::runtime_error);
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
    std::string shinyBall = R"({
      "type": "sphere",
      "position": { "x": 0, "y": 0, "z": 9 },
      "radius": 5,
      "material": { "colour": { "r": 1, "g": 0, "b": 0 }, "reflectivity": 0, "shininess": 8 }
    })";
    std::string text = documentOf(image, camera, reflections, ambient, background, sun,
                                  R"("author": "the studio",)" + objects(shinyBall));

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
    // An empty part would leave two commas, which is not JSON: a field we do not read stands in.
    std::string nothing = R"("nothing": 0)";

    SECTION("no image") {
        std::string text = documentOf(nothing, camera, reflections, ambient, background, sun, list);
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("no camera") {
        std::string text = documentOf(image, nothing, reflections, ambient, background, sun, list);
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("no reflections") {
        std::string text = documentOf(image, camera, nothing, ambient, background, sun, list);
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("no ambient") {
        std::string text = documentOf(image, camera, reflections, nothing, background, sun, list);
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("no background") {
        std::string text = documentOf(image, camera, reflections, ambient, nothing, sun, list);
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("no sun") {
        std::string text =
            documentOf(image, camera, reflections, ambient, background, nothing, list);
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("no objects") {
        std::string text =
            documentOf(image, camera, reflections, ambient, background, sun, nothing);
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("a sphere with no radius") {
        std::string noRadius = R"({
          "type": "sphere",
          "position": { "x": 0, "y": 0, "z": 9 },)" + matteRed + "}";
        REQUIRE_THROWS_AS(read(documentWith(noRadius)), std::runtime_error);
    }
    SECTION("a plane with no normal") {
        std::string noNormal = R"({
          "type": "plane",
          "position": { "x": 0, "y": -1, "z": 0 },)" + matteRed + "}";
        REQUIRE_THROWS_AS(read(documentWith(noNormal)), std::runtime_error);
    }
    SECTION("a mesh with no obj") {
        std::string noObj = R"({
          "type": "mesh",
          "position": { "x": 0, "y": 0, "z": 9 },)" + matteRed + "}";
        REQUIRE_THROWS_AS(read(documentWith(noObj)), std::runtime_error);
    }
    SECTION("a material with no reflectivity") {
        std::string noReflectivity = R"({
          "type": "sphere",
          "position": { "x": 0, "y": 0, "z": 9 },
          "radius": 5,
          "material": { "colour": { "r": 1, "g": 0, "b": 0 } }
        })";
        REQUIRE_THROWS_AS(read(documentWith(noReflectivity)), std::runtime_error);
    }
}

TEST_CASE("a scene file with a value of the wrong kind is refused") {
    std::string wideImage = R"("image": { "width": "wide", "height": 2 })";
    std::string text =
        documentOf(wideImage, camera, reflections, ambient, background, sun, objects(ball));

    REQUIRE_THROWS_AS(read(text), std::runtime_error);
}

TEST_CASE("objects that are not a list are refused") {
    SECTION("an empty JSON object") {
        std::string text = documentOf(image, camera, reflections, ambient, background, sun,
                                      R"("objects": {})");
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
    SECTION("objects given by name") {
        std::string text = documentOf(image, camera, reflections, ambient, background, sun,
                                      R"("objects": { "ball": )" + ball + "}");
        REQUIRE_THROWS_AS(read(text), std::runtime_error);
    }
}

TEST_CASE("a picture without pixels is refused") {
    std::string emptyImage = R"("image": { "width": 0, "height": 2 })";
    std::string text =
        documentOf(emptyImage, camera, reflections, ambient, background, sun, objects(ball));

    REQUIRE_THROWS_AS(read(text), std::runtime_error);
}

TEST_CASE("a picture size that is not a whole number is refused") {
    std::string brokenWidth = R"("image": { "width": 1.9, "height": 2 })";
    std::string brokenHeight = R"("image": { "width": 4, "height": 1.9 })";
    std::string list = objects(ball);

    REQUIRE_THROWS_AS(
        read(documentOf(brokenWidth, camera, reflections, ambient, background, sun, list)),
        std::runtime_error);
    REQUIRE_THROWS_AS(
        read(documentOf(brokenHeight, camera, reflections, ambient, background, sun, list)),
        std::runtime_error);
}

TEST_CASE("a number of reflections that is not a whole number, or is below 0, is refused") {
    std::string half = R"("reflections": 1.5)";
    std::string negative = R"("reflections": -1)";
    std::string list = objects(ball);

    REQUIRE_THROWS_AS(read(documentOf(image, camera, half, ambient, background, sun, list)),
                      std::runtime_error);
    REQUIRE_THROWS_AS(read(documentOf(image, camera, negative, ambient, background, sun, list)),
                      std::runtime_error);
}

TEST_CASE("a scene file may allow no reflection at all") {
    std::string none = R"("reflections": 0)";

    SceneFile file = read(documentOf(image, camera, none, ambient, background, sun, objects(ball)));

    REQUIRE(file.scene.reflections() == 0);
}

TEST_CASE("a reflectivity outside 0 to 1 is refused") {
    std::string start = R"({
      "type": "sphere",
      "position": { "x": 0, "y": 0, "z": 9 },
      "radius": 5,
      "material": { "colour": { "r": 1, "g": 0, "b": 0 }, "reflectivity": )";

    REQUIRE_THROWS_AS(read(documentWith(start + "-0.1 } }")), std::runtime_error);
    REQUIRE_THROWS_AS(read(documentWith(start + "1.5 } }")), std::runtime_error);
    // The ends of the range are allowed: not polished at all, and a perfect mirror.
    REQUIRE_NOTHROW(read(documentWith(start + "0 } }")));
    REQUIRE_NOTHROW(read(documentWith(start + "1 } }")));
}

TEST_CASE("a sun without a direction is refused") {
    std::string noDirection = R"("sun": { "direction": { "x": 0, "y": 0, "z": 0 } })";
    std::string text =
        documentOf(image, camera, reflections, ambient, background, noDirection, objects(ball));

    REQUIRE_THROWS_AS(read(text), std::runtime_error);
}

TEST_CASE("a plane without a direction for its normal is refused") {
    std::string flat = R"({
      "type": "plane",
      "position": { "x": 0, "y": -1, "z": 0 },
      "normal": { "x": 0, "y": 0, "z": 0 },)" + matteRed + "}";

    REQUIRE_THROWS_AS(read(documentWith(flat)), std::runtime_error);
}

TEST_CASE("a sphere whose radius is not above 0 is refused") {
    std::string start = R"({
      "type": "sphere",
      "position": { "x": 0, "y": 0, "z": 9 },)" + matteRed + R"(, "radius": )";

    REQUIRE_THROWS_AS(read(documentWith(start + "-1 }")), std::runtime_error);
    REQUIRE_THROWS_AS(read(documentWith(start + "0 }")), std::runtime_error);
}

TEST_CASE("an object of a type that we do not know is refused") {
    std::string cone = R"({
      "type": "cone",
      "position": { "x": 0, "y": 0, "z": 9 },)" + matteRed + "}";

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

TEST_CASE("loadSceneFile finds the models from the folder of the scene file") {
    // The scene file is beside models/, and the program is started from somewhere else.
    std::string folder = folderWithATriangleModel("test_scene_file_load_mesh");
    std::string path = (std::filesystem::path(folder) / "set.json").string();
    std::ofstream file(path);
    file << documentWith(triangleModel);
    file.close();

    SceneFile loaded = loadSceneFile(path);

    std::optional<Hit> hit = loaded.scene.nearestHit(Ray(Vector(10.5, 0.5, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(6, tolerance));
}

TEST_CASE("loadSceneFile throws when the file cannot be opened") {
    std::string path =
        (std::filesystem::temp_directory_path() / "no_such_folder" / "set.json").string();

    REQUIRE_THROWS_AS(loadSceneFile(path), std::runtime_error);
}
