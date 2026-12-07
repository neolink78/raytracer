#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "output/jpeg_saver.h"

// JPEG loses information, so the colours read back are only close to the saved ones (ADR 0015).
static const int byteTolerance = 10;

static void fillBlock(Image& image, int firstColumn, const Colour& colour) {
    for (int row = 0; row < 16; row++) {
        for (int column = firstColumn; column < firstColumn + 16; column++) {
            image.setPixel(column, row, colour);
        }
    }
}

static void requireByteNear(int actual, int expected) {
    REQUIRE(std::abs(actual - expected) <= byteTolerance);
}

TEST_CASE("JpegSaver writes a file that reads back with the same size and close colours") {
    // Two flat blocks of 16×16 pixels: at quality 90, JPEG compresses colour in 16×16 squares, so
    // the centre of each block keeps its colour.
    Image image(32, 16);
    fillBlock(image, 0, Colour(1, 0.5, 0));  // bytes 255, 128, 0
    fillBlock(image, 16, Colour(0, 0, 1));   // bytes 0, 0, 255
    std::string path = (std::filesystem::temp_directory_path() / "test_jpeg_saver.jpg").string();

    JpegSaver saver;
    saver.save(image, path);

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* bytes = stbi_load(path.c_str(), &width, &height, &channels, 3);
    REQUIRE(bytes != nullptr);
    REQUIRE(width == 32);
    REQUIRE(height == 16);
    REQUIRE(channels == 3);

    // Pixel (column 8, row 8), the centre of the left block, then (24, 8), the centre of the right one.
    int left = (8 * 32 + 8) * 3;
    int right = (8 * 32 + 24) * 3;
    int leftRed = bytes[left];
    int leftGreen = bytes[left + 1];
    int leftBlue = bytes[left + 2];
    int rightRed = bytes[right];
    int rightGreen = bytes[right + 1];
    int rightBlue = bytes[right + 2];
    stbi_image_free(bytes);

    requireByteNear(leftRed, 255);
    requireByteNear(leftGreen, 128);
    requireByteNear(leftBlue, 0);
    requireByteNear(rightRed, 0);
    requireByteNear(rightGreen, 0);
    requireByteNear(rightBlue, 255);
}

TEST_CASE("JpegSaver throws when the file cannot be written") {
    Image image(1, 1);
    std::string path =
        (std::filesystem::temp_directory_path() / "no_such_folder" / "image.jpg").string();

    JpegSaver saver;

    REQUIRE_THROWS_AS(saver.save(image, path), std::runtime_error);
}

TEST_CASE("JpegSaver keeps colours above 1 at 255 and colours below 0 at 0") {
    Image image(16, 16);
    fillBlock(image, 0, Colour(1.2, -0.5, 1));  // bytes 255, 0, 255
    std::string path =
        (std::filesystem::temp_directory_path() / "test_jpeg_saver_clamp.jpg").string();

    JpegSaver saver;
    saver.save(image, path);

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* bytes = stbi_load(path.c_str(), &width, &height, &channels, 3);
    REQUIRE(bytes != nullptr);
    int centre = (8 * 16 + 8) * 3;
    int red = bytes[centre];
    int green = bytes[centre + 1];
    int blue = bytes[centre + 2];
    stbi_image_free(bytes);

    requireByteNear(red, 255);
    requireByteNear(green, 0);
    requireByteNear(blue, 255);
}
