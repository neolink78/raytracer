#include "scenefile/scene_file.h"

#include <fstream>
#include <memory>
#include <stdexcept>
#include <utility>

// This file is the only one that uses nlohmann/json (ADR 0021).
#include <nlohmann/json.hpp>

#include "colour/colour.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/material.h"
#include "math/vector.h"

using nlohmann::json;

// json::at throws when the field is missing, and get when the value is of the wrong kind.

static Vector vectorFrom(const json& value) {
    return Vector(value.at("x").get<double>(), value.at("y").get<double>(),
                  value.at("z").get<double>());
}

static Colour colourFrom(const json& value) {
    return Colour(value.at("r").get<double>(), value.at("g").get<double>(),
                  value.at("b").get<double>());
}

static Material materialFrom(const json& value) { return Material(colourFrom(value.at("colour"))); }

static Camera cameraFrom(const json& value) {
    return Camera(vectorFrom(value.at("eye")), vectorFrom(value.at("screenCentre")),
                  value.at("screenWidth").get<double>());
}

static std::unique_ptr<Shape> shapeFrom(const json& object) {
    std::string type = object.at("type").get<std::string>();
    Vector position = vectorFrom(object.at("position"));
    Material material = materialFrom(object.at("material"));

    if (type == "sphere") {
        return std::make_unique<Sphere>(position, object.at("radius").get<double>(), material);
    }
    if (type == "plane") {
        return std::make_unique<Plane>(position, vectorFrom(object.at("normal")), material);
    }
    throw std::runtime_error("scene file: unknown type of object '" + type + "'");
}

static SceneFile sceneFileFrom(const json& document) {
    int width = document.at("image").at("width").get<int>();
    int height = document.at("image").at("height").get<int>();
    if (width < 1 || height < 1) {
        throw std::runtime_error("scene file: the picture needs at least one pixel");
    }

    // The file says which way the sunlight travels; the scene wants the way towards the sun.
    Vector sunDirection = vectorFrom(document.at("sun").at("direction"));
    Scene scene(-1.0 * sunDirection);
    scene.setAmbient(document.at("ambient").get<double>());
    scene.setBackground(colourFrom(document.at("background")));
    for (const json& object : document.at("objects")) {
        scene.add(shapeFrom(object));
    }

    return SceneFile{width, height, cameraFrom(document.at("camera")), std::move(scene)};
}

SceneFile readSceneFile(std::istream& input) {
    try {
        return sceneFileFrom(json::parse(input));
    } catch (const json::exception& error) {
        throw std::runtime_error(std::string("scene file: ") + error.what());
    }
}

SceneFile loadSceneFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open the scene file " + path);
    }
    return readSceneFile(file);
}
