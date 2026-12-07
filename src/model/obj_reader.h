#pragma once

#include <istream>
#include <string>

#include "geometry/mesh.h"
#include "material/material.h"
#include "math/vector.h"

// Reads a model in the OBJ format: the corners (v) and the faces (f); every other line is skipped
// (ADR 0019). position is added to every corner, and every triangle gets the material.
// Throws std::runtime_error, with the line number, when the model is wrong.
Mesh readObj(std::istream& input, const Vector& position, const Material& material);

// Opens the file at path and reads it with readObj. Throws std::runtime_error when the file
// cannot be opened.
Mesh loadObj(const std::string& path, const Vector& position, const Material& material);
