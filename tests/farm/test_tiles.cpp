#include <catch2/catch_test_macros.hpp>

#include "farm/tiles.h"

TEST_CASE("An image that the tile size divides gives equal tiles, left to right then top to bottom") {
    std::vector<Tile> tiles = splitIntoTiles(4, 4, 2);

    REQUIRE(tiles.size() == 4);
    REQUIRE(tiles[0] == Tile{0, 0, 0, 2, 2});
    REQUIRE(tiles[1] == Tile{1, 2, 0, 2, 2});
    REQUIRE(tiles[2] == Tile{2, 0, 2, 2, 2});
    REQUIRE(tiles[3] == Tile{3, 2, 2, 2, 2});
}

TEST_CASE("The last column and the last row of tiles are narrower when the size doesn't divide the image") {
    std::vector<Tile> tiles = splitIntoTiles(5, 3, 2);

    REQUIRE(tiles.size() == 6);
    REQUIRE(tiles[2] == Tile{2, 4, 0, 1, 2});
    REQUIRE(tiles[3] == Tile{3, 0, 2, 2, 1});
    REQUIRE(tiles[5] == Tile{5, 4, 2, 1, 1});
}

TEST_CASE("A tile larger than the image is the whole image") {
    std::vector<Tile> tiles = splitIntoTiles(3, 2, 64);

    REQUIRE(tiles.size() == 1);
    REQUIRE(tiles[0] == Tile{0, 0, 0, 3, 2});
}
