#pragma once

#include "ai/Monster.hpp"
#include "core/Difficulty.hpp"
#include "maze/MazeGraph.hpp"

// All outbound messages carry a region and a revision, including on High.
struct RadioPolicy {
    const MazeGraph& terrain;
    const DifficultySettings& settings;
    int radio_sector_size() const;

    LocationHint widen_hint(LocationHint hint, int padding) const;

    LocationHint make_location_hint(int cell, int sector, std::uint64_t revision, int padding) const;
    int sector_center(const LocationHint& hint) const;

    int clue_anchor(const LocationHint& hint) const;
};
