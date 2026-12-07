#pragma once

#include <istream>
#include <string>

#include "render/camera.h"
#include "scene/scene.h"

// What a scene file describes: the size of the picture in pixels, the camera and the scene.
struct SceneFile {
    int width;
    int height;
    Camera camera;
    Scene scene;
};

// Reads a scene file in the partner studio's JSON format (ADR 0022). Throws std::runtime_error
// when the file is wrong.
SceneFile readSceneFile(std::istream& input);

// Opens the file at path and reads it with readSceneFile. Throws std::runtime_error when the file
// cannot be opened.
SceneFile loadSceneFile(const std::string& path);
