#pragma once

#include <istream>
#include <string>

#include "geometry/mesh.h"
#include "material/material.h"
#include "math/vector.h"

// Reads a model in the OBJ format: its corners (v) and its faces (f), as in ADR 0020. Every corner
// is moved by position, and every triangle gets the material. A face of more than three corners is
// cut into a fan of triangles; a negative index counts back from the last corner read (ADR 0025).
// Every other line is skipped. A wrong line throws std::runtime_error
// with its line number.
Mesh readObj(std::istream& in, const Vector& position, const Material& material);

// Opens the file at path and reads it with readObj. Throws std::runtime_error if it cannot be
// opened.
Mesh loadObj(const std::string& path, const Vector& position, const Material& material);
