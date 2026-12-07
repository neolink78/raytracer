#include "output/jpeg_saver.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

// This file is the only one that compiles stb_image_write's code (ADR 0015).
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

// High enough that the smooth shading of our renders shows no blocks (ADR 0015).
static const int quality = 90;

// A colour can be above 1 where reflections add up (ADR 0017): it is kept within [0, 1] first.
static unsigned char toByte(double value) {
    double clamped = std::clamp(value, 0.0, 1.0);
    return static_cast<unsigned char>(std::lround(clamped * 255));
}

void JpegSaver::save(const Image& image, const std::string& path) const {
    std::vector<unsigned char> bytes;
    for (int row = 0; row < image.height(); row++) {
        for (int column = 0; column < image.width(); column++) {
            Colour colour = image.pixel(column, row);
            bytes.push_back(toByte(colour.r()));
            bytes.push_back(toByte(colour.g()));
            bytes.push_back(toByte(colour.b()));
        }
    }

    int written = stbi_write_jpg(path.c_str(), image.width(), image.height(), 3, bytes.data(),
                                 quality);
    if (written == 0) {
        throw std::runtime_error("cannot write the JPEG file " + path);
    }
}
