#include "scenefile/scene_file.h"

#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <utility>

// This file is the only one that uses nlohmann/json (ADR 0021).
#include <nlohmann/json.hpp>

#include "colour/colour.h"
#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/material.h"
#include "math/vector.h"
#include "model/obj_reader.h"

using nlohmann::json;

// json::at throws when the field is missing, and get when the value is of the wrong kind.

static std::runtime_error wrongFile(const std::string& what) {
    return std::runtime_error("scene file: " + what);
}

static Vector vectorFrom(const json& value) {
    return Vector(value.at("x").get<double>(), value.at("y").get<double>(),
                  value.at("z").get<double>());
}

static Colour colourFrom(const json& value) {
    return Colour(value.at("r").get<double>(), value.at("g").get<double>(),
                  value.at("b").get<double>());
}

// get<int> would cut 1.9 down to 1 without an error: a count must be a whole number.
static int wholeNumberFrom(const json& value, const std::string& name) {
    if (!value.is_number_integer()) {
        throw wrongFile("'" + name + "' must be a whole number");
    }
    return value.get<int>();
}

static Material materialFrom(const json& value) {
    double reflectivity = value.at("reflectivity").get<double>();
    if (reflectivity < 0.0 || reflectivity > 1.0) {
        throw wrongFile("the reflectivity of a material must be between 0 and 1");
    }
    return Material(colourFrom(value.at("colour")), reflectivity);
}

static Camera cameraFrom(const json& value) {
    return Camera(vectorFrom(value.at("eye")), vectorFrom(value.at("screenCentre")),
                  value.at("screenWidth").get<double>());
}

static std::unique_ptr<Shape> shapeFrom(const json& object, const std::string& folder) {
    std::string type = object.at("type").get<std::string>();
    Vector position = vectorFrom(object.at("position"));
    Material material = materialFrom(object.at("material"));

    if (type == "sphere") {
        double radius = object.at("radius").get<double>();
        if (radius <= 0.0) {
            throw wrongFile("the radius of a sphere must be above 0");
        }
        return std::make_unique<Sphere>(position, radius, material);
    }
    if (type == "plane") {
        Vector normal = vectorFrom(object.at("normal"));
        if (normal.length() == 0.0) {
            throw wrongFile("the normal of a plane cannot be (0, 0, 0)");
        }
        return std::make_unique<Plane>(position, normal, material);
    }
    if (type == "mesh") {
        // The path of the model is written from the folder of the scene file.
        std::string obj = object.at("obj").get<std::string>();
        std::string path = (std::filesystem::path(folder) / obj).string();
        return std::make_unique<Mesh>(loadObj(path, position, material));
    }
    throw wrongFile("unknown type of object '" + type + "'");
}

static SceneFile sceneFileFrom(const json& document, const std::string& folder) {
    int width = wholeNumberFrom(document.at("image").at("width"), "width");
    int height = wholeNumberFrom(document.at("image").at("height"), "height");
    if (width < 1 || height < 1) {
        throw wrongFile("the picture needs at least one pixel");
    }

    // The file says which way the sunlight travels; the scene wants the way towards the sun.
    Vector sunDirection = vectorFrom(document.at("sun").at("direction"));
    if (sunDirection.length() == 0.0) {
        throw wrongFile("the direction of the sun cannot be (0, 0, 0)");
    }
    Scene scene(-1.0 * sunDirection);

    int reflections = wholeNumberFrom(document.at("reflections"), "reflections");
    if (reflections < 0) {
        throw wrongFile("'reflections' cannot be below 0");
    }
    scene.setReflections(reflections);
    scene.setAmbient(document.at("ambient").get<double>());
    scene.setBackground(colourFrom(document.at("background")));
    // A JSON object can be walked through too, value by value: it must be refused by hand.
    const json& objects = document.at("objects");
    if (!objects.is_array()) {
        throw wrongFile("'objects' must be a list");
    }
    for (const json& object : objects) {
        scene.add(shapeFrom(object, folder));
    }

    return SceneFile{width, height, cameraFrom(document.at("camera")), std::move(scene)};
}

SceneFile readSceneFile(std::istream& input, const std::string& folder) {
    try {
        return sceneFileFrom(json::parse(input), folder);
    } catch (const json::exception& error) {
        throw wrongFile(error.what());
    }
}

SceneFile loadSceneFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open the scene file " + path);
    }
    return readSceneFile(file, std::filesystem::path(path).parent_path().string());
}
