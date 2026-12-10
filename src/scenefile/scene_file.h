#pragma once

#include <istream>
#include <string>
#include <vector>

#include "render/camera.h"
#include "scene/scene.h"

// What a scene file describes: the size of the picture in pixels, the camera and the scene. warnings
// name the fields that were ignored, in a file of a newer minor version (ADR 0025).
struct SceneFile {
    int width;
    int height;
    Camera camera;
    Scene scene;
    std::vector<std::string> warnings;
};

// Reads a scene file in the format of RFC part 01 (ADR 0022, ADR 0025). folder is the folder of the
// scene file: the OBJ files of its meshes are looked for from there. Throws std::runtime_error,
// naming the field, when the file or one of its models is wrong.
SceneFile readSceneFile(std::istream& input, const std::string& folder);

// Opens the file at path and reads it with readSceneFile and the file's own folder. Throws
// std::runtime_error when the file cannot be opened.
SceneFile loadSceneFile(const std::string& path);
