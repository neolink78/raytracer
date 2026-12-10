#include "model/obj_reader.h"

#include <cstddef>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "geometry/triangle.h"

static std::runtime_error wrongLine(int lineNumber, const std::string& what) {
    return std::runtime_error("OBJ line " + std::to_string(lineNumber) + ": " + what);
}

// "v x y z": a corner, moved by position.
static Vector readCorner(std::istringstream& words, const Vector& position, int lineNumber) {
    double x = 0;
    double y = 0;
    double z = 0;
    if (!(words >> x >> y >> z)) {
        throw wrongLine(lineNumber, "a corner needs three numbers");
    }
    return Vector(x, y, z) + position;
}

// One corner of a face, written "v", "v/vt", "v//vn" or "v/vt/vn": only v is read. OBJ counts the
// corners from 1; a negative index counts back from the last corner read so far: −1 is the last
// one (RFC part 01, ADR 0025).
static Vector readFaceCorner(const std::string& word, const std::vector<Vector>& corners,
                             int lineNumber) {
    std::istringstream number(word.substr(0, word.find('/')));
    int index = 0;
    char extra = 0;
    if (!(number >> index) || (number >> extra)) {
        throw wrongLine(lineNumber, "'" + word + "' is not a corner number");
    }
    int count = static_cast<int>(corners.size());
    int place = index < 0 ? count + index + 1 : index;
    if (place < 1 || place > count) {
        throw wrongLine(lineNumber, "there is no corner " + std::to_string(index));
    }
    return corners[static_cast<std::size_t>(place - 1)];
}

Mesh readObj(std::istream& in, const Vector& position, const Material& material) {
    std::vector<Vector> corners;
    std::vector<Triangle> triangles;
    std::string line;
    int lineNumber = 0;

    while (std::getline(in, line)) {
        ++lineNumber;
        std::istringstream words(line);
        std::string keyword;
        words >> keyword;

        if (keyword == "v") {
            corners.push_back(readCorner(words, position, lineNumber));
        } else if (keyword == "f") {
            std::vector<Vector> face;
            std::string word;
            while (words >> word) {
                face.push_back(readFaceCorner(word, corners, lineNumber));
            }
            if (face.size() < 3) {
                throw wrongLine(lineNumber, "a face needs at least three corners");
            }
            // A fan from the first corner, in the file's order, so that every triangle keeps the
            // face's normal.
            for (std::size_t k = 1; k + 1 < face.size(); ++k) {
                triangles.push_back(Triangle(face[0], face[k], face[k + 1], material));
            }
        }
        // Every other line (comments, vt, vn, o, s, mtllib, usemtl, ...) is skipped (ADR 0020).
    }
    return Mesh(std::move(triangles));
}

Mesh loadObj(const std::string& path, const Vector& position, const Material& material) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open the OBJ file " + path);
    }
    return readObj(file, position, material);
}
