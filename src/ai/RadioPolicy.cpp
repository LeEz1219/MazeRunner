#include "ai/RadioPolicy.hpp"
#include <algorithm>

/// On a small board a normal radio sector still identifies part of the maze.
int RadioPolicy::radio_sector_size() const {
    return std::min(settings.report_area_size, std::max(settings.hint_area_size, (2 * std::max(terrain.rows, terrain.cols) + 1) / 3));
}

/// Grow a remembered rectangle on the map without looking up the player.
LocationHint RadioPolicy::widen_hint(LocationHint hint, int padding) const {
    if (!hint.revision || !padding) return hint;
    int height = std::min(terrain.rows, hint.max_row - hint.min_row + 1 + 2 * padding);
    int width = std::min(terrain.cols, hint.max_col - hint.min_col + 1 + 2 * padding);
    hint.min_row = std::clamp(hint.min_row - padding, 0, terrain.rows - height);
    hint.min_col = std::clamp(hint.min_col - padding, 0, terrain.cols - width);
    hint.max_row = hint.min_row + height - 1;
    hint.max_col = hint.min_col + width - 1;
    return hint;
}

/// Quantize a successful step into a fixed sector before applying relief.
LocationHint RadioPolicy::make_location_hint(int cell, int sector, std::uint64_t revision, int padding) const {
    Point p = terrain.point(cell);
    int height = std::min(terrain.rows, sector), width = std::min(terrain.cols, sector);
    int row = std::min(p.r / sector * sector, terrain.rows - height);
    int col = std::min(p.c / sector * sector, terrain.cols - width);
    return widen_hint({row, row + height - 1, col, col + width - 1, revision}, padding);
}

/// The rectangle center is determined entirely by the delivered clue.
int RadioPolicy::sector_center(const LocationHint& hint) const {
    return terrain.id(hint.center());
}

/// A deterministic walkable representative for corridor-distance estimates.
int RadioPolicy::clue_anchor(const LocationHint& hint) const {
    if (!hint.revision) return -1;
    const int middle = sector_center(hint);
    if (terrain.walkable(middle)) return middle;
    int best = -1, distance = INF_DISTANCE;
    for (int r = hint.min_row; r <= hint.max_row; ++r)
        for (int c = hint.min_col; c <= hint.max_col; ++c) {
            int v = terrain.id({r,c});
            if (terrain.walkable(v) && terrain.manhattan(v,middle) < distance) {
                best = v; distance = terrain.manhattan(v,middle);
            }
        }
    return best;
}
