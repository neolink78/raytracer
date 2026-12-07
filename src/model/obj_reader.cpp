#include "model/obj_reader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "geometry/triangle.h"

static std::runtime_error errorAt(int lineNumber, const std::string& problem) {
    return std::runtime_error("OBJ line " + std::to_string(lineNumber) + ": " + problem);
}

// A corner of a face is written 3, 3/1, 3//2 or 3/1/2: the first number says which corner of the
// model it is, counting from 1. The texture and normal numbers after it are skipped.
static Vector cornerOfFace(const std::string& word, const std::vector<Vector>& corners,
                           int lineNumber) {
    std::istringstream firstNumber(word.substr(0, word.find('/')));
    int number = 0;
    if (!(firstNumber >> number) || !firstNumber.eof()) {
        throw errorAt(lineNumber, "'" + word + "' is not a corner number");
    }
    if (number < 1 || number > static_cast<int>(corners.size())) {
        throw errorAt(lineNumber, "there is no corner " + std::to_string(number));
    }
    return corners[number - 1];
}

Mesh readObj(std::istream& input, const Vector& position, const Material& material) {
    std::vector<Vector> corners;
    std::vector<Triangle> triangles;

    std::string line;
    int lineNumber = 0;
    while (std::getline(input, line)) {
        lineNumber++;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();  // a file written on Windows
        }
        std::istringstream words(line);
        std::string keyword;
        words >> keyword;

        if (keyword == "v") {
            double x = 0;
            double y = 0;
            double z = 0;
            if (!(words >> x >> y >> z)) {
                throw errorAt(lineNumber, "a corner needs three numbers");
            }
            corners.push_back(position + Vector(x, y, z));
        } else if (keyword == "f") {
            std::vector<Vector> face;
            std::string word;
            while (words >> word) {
                face.push_back(cornerOfFace(word, corners, lineNumber));
            }
            if (face.size() < 3) {
                throw errorAt(lineNumber, "a face needs at least three corners");
            }
            // A fan from the first corner: (1, 2, 3), (1, 3, 4), ...
            for (std::size_t i = 1; i + 1 < face.size(); i++) {
                triangles.push_back(Triangle(face[0], face[i], face[i + 1], material));
            }
        }
    }
    return Mesh(triangles);
}

Mesh loadObj(const std::string& path, const Vector& position, const Material& material) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open the OBJ file " + path);
    }
    return readObj(file, position, material);
}
