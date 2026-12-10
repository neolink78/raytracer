#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>
#include <vector>

#include <lodepng.h>

#include "output/png_saver.h"

TEST_CASE("PngSaver writes every pixel as red, green and blue bytes, row by row") {
    Image image(2, 2);
    image.setPixel(1, 0, Colour(1, 0.5, 0));
    std::string path = (std::filesystem::temp_directory_path() / "test_png_saver.png").string();

    PngSaver saver;
    saver.save(image, path);

    std::vector<unsigned char> bytes;
    unsigned width = 0;
    unsigned height = 0;
    unsigned error = lodepng::decode(bytes, width, height, path, LCT_RGB);
    REQUIRE(error == 0);
    REQUIRE(width == 2);
    REQUIRE(height == 2);

    std::vector<int> actual(bytes.begin(), bytes.end());
    // 0.5 × 255 = 127.5, truncated to 127 (RFC part 02, ADR 0024).
    std::vector<int> expected = {0, 0, 0, 255, 127, 0, 0, 0, 0, 0, 0, 0};
    REQUIRE(actual == expected);
}

TEST_CASE("PngSaver keeps colours above 1 at 255 and colours below 0 at 0") {
    Image image(1, 1);
    image.setPixel(0, 0, Colour(1.2, -0.5, 1));
    std::string path =
        (std::filesystem::temp_directory_path() / "test_png_saver_clamp.png").string();

    PngSaver saver;
    saver.save(image, path);

    std::vector<unsigned char> bytes;
    unsigned width = 0;
    unsigned height = 0;
    unsigned error = lodepng::decode(bytes, width, height, path, LCT_RGB);
    REQUIRE(error == 0);

    std::vector<int> actual(bytes.begin(), bytes.end());
    std::vector<int> expected = {255, 0, 255};
    REQUIRE(actual == expected);
}

static std::vector<int> savedBytesOf(const Colour& colour, const std::string& name) {
    Image image(1, 1);
    image.setPixel(0, 0, colour);
    std::string path = (std::filesystem::temp_directory_path() / name).string();
    PngSaver saver;
    saver.save(image, path);

    std::vector<unsigned char> bytes;
    unsigned width = 0;
    unsigned height = 0;
    unsigned error = lodepng::decode(bytes, width, height, path, LCT_RGB);
    REQUIRE(error == 0);
    return std::vector<int>(bytes.begin(), bytes.end());
}

TEST_CASE("PngSaver truncates: the client's sky becomes 114, 158, 216, as in their render") {
    // RFC part 02: 0.45 × 255 = 114.75, 0.62 × 255 = 158.1, 0.85 × 255 = 216.75, fractions dropped.
    // Rounding would give 115, 158, 217.
    std::vector<int> expected = {114, 158, 216};

    REQUIRE(savedBytesOf(Colour(0.45, 0.62, 0.85), "test_png_saver_sky.png") == expected);
}

TEST_CASE("PngSaver clamps, then scales, then truncates") {
    // RFC part 02: (1.2, 0.5, −0.1) is clamped to (1, 0.5, 0), scaled to (255, 127.5, 0), and
    // truncated to (255, 127, 0).
    std::vector<int> expected = {255, 127, 0};

    REQUIRE(savedBytesOf(Colour(1.2, 0.5, -0.1), "test_png_saver_order.png") == expected);
}
