#include "output/png_saver.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include <lodepng.h>

// A colour can be above 1 where reflections add up (ADR 0017): it is kept within [0, 1] first.
static unsigned char toByte(double value) {
    double clamped = std::clamp(value, 0.0, 1.0);
    return static_cast<unsigned char>(std::lround(clamped * 255));
}

void PngSaver::save(const Image& image, const std::string& path) const {
    std::vector<unsigned char> bytes;
    for (int row = 0; row < image.height(); row++) {
        for (int column = 0; column < image.width(); column++) {
            Colour colour = image.pixel(column, row);
            bytes.push_back(toByte(colour.r()));
            bytes.push_back(toByte(colour.g()));
            bytes.push_back(toByte(colour.b()));
        }
    }

    unsigned error = lodepng::encode(path, bytes, static_cast<unsigned>(image.width()),
                                     static_cast<unsigned>(image.height()), LCT_RGB);
    if (error != 0) {
        throw std::runtime_error(lodepng_error_text(error));
    }
}
