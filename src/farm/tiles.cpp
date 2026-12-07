#include "farm/tiles.h"

#include <algorithm>

std::vector<Tile> splitIntoTiles(int width, int height, int size) {
    std::vector<Tile> tiles;
    for (int y = 0; y < height; y += size) {
        for (int x = 0; x < width; x += size) {
            int id = static_cast<int>(tiles.size());
            tiles.push_back({id, x, y, std::min(size, width - x), std::min(size, height - y)});
        }
    }
    return tiles;
}
