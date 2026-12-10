#include "scenefile/scene_file.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

// nlohmann/json is used here and in src/protocol/ only (ADR 0021, ADR 0026).
#include <nlohmann/json.hpp>

#include "colour/colour.h"
#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/material.h"
#include "math/vector.h"
#include "model/obj_reader.h"

using nlohmann::json;

// The file follows part 01 of the RFC (ADR 0022, ADR 0025). json::at throws when a field is
// missing; the checks below refuse what the RFC refuses, and name the field.

static std::runtime_error wrongFile(const std::string& what) {
    return std::runtime_error("scene file: " + what);
}

// What the reader learns from the file's version, and the warnings it gathers on the way.
struct Reading {
    // The file's minor version is above 0: a field we do not know is ignored, with a warning.
    bool newerMinor = false;
    std::vector<std::string> warnings;
};

// Refuses a value that is not an object, or that holds a field not in known. In a file of a newer
// minor version, an unknown field is only a warning.
static void checkFields(const json& value, const std::vector<std::string>& known,
                        const std::string& where, Reading& reading) {
    if (!value.is_object()) {
        throw wrongFile("'" + where + "' must be an object");
    }
    for (const auto& field : value.items()) {
        if (std::find(known.begin(), known.end(), field.key()) != known.end()) {
            continue;
        }
        std::string message = "unknown field '" + field.key() + "' in '" + where + "'";
        if (!reading.newerMinor) {
            throw wrongFile(message);
        }
        reading.warnings.push_back(message + ", ignored: the file's minor version is newer");
    }
}

// The name of a field for messages: "camera.eye", or just "ambient" at the top of the file.
static std::string fieldName(const std::string& where, const std::string& field) {
    return where.empty() ? field : where + "." + field;
}

// get<double> would turn true into 1: a number must be written as a number.
static double numberFrom(const json& object, const std::string& field, const std::string& where) {
    const json& value = object.at(field);
    if (!value.is_number()) {
        throw wrongFile("'" + fieldName(where, field) + "' must be a number");
    }
    return value.get<double>();
}

static double numberBetween0And1(const json& object, const std::string& field,
                                 const std::string& where) {
    double number = numberFrom(object, field, where);
    if (number < 0.0 || number > 1.0) {
        throw wrongFile("'" + fieldName(where, field) + "' must be between 0 and 1");
    }
    return number;
}

// Every number is a double: an integer field must hold a whole number, such as 4 or 4.0.
static int wholeNumberFrom(const json& object, const std::string& field,
                           const std::string& where) {
    double number = numberFrom(object, field, where);
    if (number != std::floor(number) || number < std::numeric_limits<int>::min() ||
        number > std::numeric_limits<int>::max()) {
        throw wrongFile("'" + fieldName(where, field) + "' must be a whole number");
    }
    return static_cast<int>(number);
}

static Vector vectorFrom(const json& object, const std::string& field, const std::string& where,
                         Reading& reading) {
    std::string name = fieldName(where, field);
    const json& value = object.at(field);
    checkFields(value, {"x", "y", "z"}, name, reading);
    return Vector(numberFrom(value, "x", name), numberFrom(value, "y", name),
                  numberFrom(value, "z", name));
}

// A colour in a scene file is between 0 and 1: a value above 1 is refused, not clamped.
static Colour colourFrom(const json& object, const std::string& field, const std::string& where,
                         Reading& reading) {
    std::string name = fieldName(where, field);
    const json& value = object.at(field);
    checkFields(value, {"r", "g", "b"}, name, reading);
    return Colour(numberBetween0And1(value, "r", name), numberBetween0And1(value, "g", name),
                  numberBetween0And1(value, "b", name));
}

static Material materialFrom(const json& object, const std::string& where, Reading& reading) {
    std::string name = where + ".material";
    const json& value = object.at("material");
    checkFields(value, {"colour", "reflectivity"}, name, reading);
    return Material(colourFrom(value, "colour", name, reading),
                    numberBetween0And1(value, "reflectivity", name));
}

static Camera cameraFrom(const json& document, Reading& reading) {
    const json& value = document.at("camera");
    checkFields(value, {"eye", "screenCentre", "screenWidth"}, "camera", reading);
    Vector eye = vectorFrom(value, "eye", "camera", reading);
    Vector screenCentre = vectorFrom(value, "screenCentre", "camera", reading);
    double screenWidth = numberFrom(value, "screenWidth", "camera");
    if (screenWidth <= 0.0) {
        throw wrongFile("'camera.screenWidth' must be above 0");
    }
    Vector looking = screenCentre - eye;
    if (looking.length() == 0.0) {
        throw wrongFile("'camera.screenCentre' cannot be the eye: the camera would look nowhere");
    }
    // The screen is level, perpendicular to y: looking straight up or down, level means nothing.
    if (looking.x() == 0.0 && looking.z() == 0.0) {
        throw wrongFile("the camera cannot look straight up or down");
    }
    return Camera(eye, screenCentre, screenWidth);
}

// RFC part 01: a relative path with / between folders, that stays in the scene's folder.
static void checkModelPath(const std::string& obj, const std::string& where) {
    bool absolute = (!obj.empty() && (obj[0] == '/' || obj[0] == '\\')) ||
                    (obj.size() >= 2 && obj[1] == ':');
    if (absolute) {
        throw wrongFile("'" + where + ".obj' must be a path relative to the scene file");
    }
    std::istringstream folders(obj);
    std::string folder;
    while (std::getline(folders, folder, '/')) {
        if (folder == "..") {
            throw wrongFile("'" + where + ".obj' cannot go up a folder with '..'");
        }
    }
}

static std::unique_ptr<Shape> shapeFrom(const json& object, const std::string& where,
                                        const std::string& folder, Reading& reading) {
    if (!object.is_object()) {
        throw wrongFile("'" + where + "' must be an object");
    }
    const json& typeValue = object.at("type");
    if (!typeValue.is_string()) {
        throw wrongFile("'" + where + ".type' must be a string");
    }
    // An unknown type is refused whatever the version: leaving it out would change the picture.
    std::string type = typeValue.get<std::string>();
    std::vector<std::string> known = {"type", "name", "position", "material"};
    if (type == "sphere") {
        known.push_back("radius");
    } else if (type == "plane") {
        known.push_back("normal");
    } else if (type == "mesh") {
        known.push_back("obj");
    } else {
        throw wrongFile("unknown type of object '" + type + "' in '" + where + "'");
    }
    checkFields(object, known, where, reading);
    if (object.contains("name") && !object.at("name").is_string()) {
        throw wrongFile("'" + where + ".name' must be a string");
    }
    Vector position = vectorFrom(object, "position", where, reading);
    Material material = materialFrom(object, where, reading);

    if (type == "sphere") {
        double radius = numberFrom(object, "radius", where);
        if (radius <= 0.0) {
            throw wrongFile("the radius of a sphere must be above 0");
        }
        return std::make_unique<Sphere>(position, radius, material);
    }
    if (type == "plane") {
        Vector normal = vectorFrom(object, "normal", where, reading);
        if (normal.length() == 0.0) {
            throw wrongFile("the normal of a plane cannot be (0, 0, 0)");
        }
        return std::make_unique<Plane>(position, normal, material);
    }
    // A mesh: the path of the model is written from the folder of the scene file.
    const json& objValue = object.at("obj");
    if (!objValue.is_string()) {
        throw wrongFile("'" + where + ".obj' must be a string");
    }
    std::string obj = objValue.get<std::string>();
    checkModelPath(obj, where);
    std::string path = (std::filesystem::path(folder) / obj).string();
    return std::make_unique<Mesh>(loadObj(path, position, material));
}

static bool isDigits(const std::string& text) {
    return !text.empty() && text.find_first_not_of("0123456789") == std::string::npos;
}

// "MAJOR.MINOR", "1.0" when missing. Only major 1 is known; a higher minor only adds optional
// fields, so its unknown fields are ignored (RFC part 01, ADR 0025).
static void readVersion(const json& document, Reading& reading) {
    if (!document.contains("version")) {
        return;
    }
    const json& value = document.at("version");
    if (!value.is_string()) {
        throw wrongFile("'version' must be a string such as \"1.0\"");
    }
    std::string version = value.get<std::string>();
    std::size_t dot = version.find('.');
    std::string major = version.substr(0, dot);
    std::string minor = dot == std::string::npos ? "" : version.substr(dot + 1);
    if (!isDigits(major) || !isDigits(minor)) {
        throw wrongFile("'version' must be MAJOR.MINOR, such as \"1.0\", not \"" + version + "\"");
    }
    if (major != "1") {
        throw wrongFile("version \"" + version + "\" is unknown: this reader knows version 1");
    }
    reading.newerMinor = minor.find_first_not_of('0') != std::string::npos;
}

static SceneFile sceneFileFrom(const json& document, const std::string& folder) {
    Reading reading;
    if (!document.is_object()) {
        throw wrongFile("the file must hold a JSON object");
    }
    readVersion(document, reading);
    checkFields(document,
                {"version", "image", "camera", "reflections", "ambient", "background", "sun",
                 "objects"},
                "the file", reading);

    const json& image = document.at("image");
    checkFields(image, {"width", "height"}, "image", reading);
    int width = wholeNumberFrom(image, "width", "image");
    int height = wholeNumberFrom(image, "height", "image");
    if (width < 1 || height < 1) {
        throw wrongFile("the picture needs at least one pixel");
    }

    Camera camera = cameraFrom(document, reading);

    // The file says which way the sunlight travels; the scene wants the way towards the sun.
    const json& sun = document.at("sun");
    checkFields(sun, {"direction"}, "sun", reading);
    Vector sunDirection = vectorFrom(sun, "direction", "sun", reading);
    if (sunDirection.length() == 0.0) {
        throw wrongFile("the direction of the sun cannot be (0, 0, 0)");
    }
    Scene scene(-1.0 * sunDirection);

    int reflections = wholeNumberFrom(document, "reflections", "");
    if (reflections < 0) {
        throw wrongFile("'reflections' cannot be below 0");
    }
    scene.setReflections(reflections);
    scene.setAmbient(numberBetween0And1(document, "ambient", ""));
    scene.setBackground(colourFrom(document, "background", "", reading));

    // A JSON object can be walked through too, value by value: it must be refused by hand.
    const json& objects = document.at("objects");
    if (!objects.is_array()) {
        throw wrongFile("'objects' must be a list");
    }
    for (std::size_t i = 0; i < objects.size(); i++) {
        std::string where = "objects[" + std::to_string(i) + "]";
        scene.add(shapeFrom(objects[i], where, folder, reading));
    }

    return SceneFile{width, height, camera, std::move(scene), std::move(reading.warnings)};
}

// nlohmann/json keeps one copy of a repeated field without a word: the parser's callback sees
// every key as it is read, so each open object keeps the list of its keys (ADR 0025).
static json parseRefusingRepeatedFields(std::istream& input) {
    std::vector<std::set<std::string>> keysOfOpenObjects;
    return json::parse(input, [&keysOfOpenObjects](int, json::parse_event_t event, json& parsed) {
        if (event == json::parse_event_t::object_start) {
            keysOfOpenObjects.push_back({});
        } else if (event == json::parse_event_t::object_end) {
            keysOfOpenObjects.pop_back();
        } else if (event == json::parse_event_t::key) {
            std::string key = parsed.get<std::string>();
            if (!keysOfOpenObjects.back().insert(key).second) {
                throw wrongFile("the field '" + key + "' appears twice in the same object");
            }
        }
        return true;
    });
}

SceneFile readSceneFile(std::istream& input, const std::string& folder) {
    try {
        return sceneFileFrom(parseRefusingRepeatedFields(input), folder);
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
