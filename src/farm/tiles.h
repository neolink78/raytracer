#pragma once

#include <vector>

struct Tile {
    int id;
    int x;
    int y;
    int width;
    int height;

    bool operator==(const Tile&) const = default;
};

std::vector<Tile> splitIntoTiles(int width, int height, int size);
