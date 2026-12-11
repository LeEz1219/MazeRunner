#pragma once

#include "ai/Monster.hpp"
#include "core/Difficulty.hpp"
#include "maze/MazeGraph.hpp"
#include <random>

struct SearchMemory {
    std::vector<std::uint32_t> sweep_stamp;
    std::uint32_t sweep_epoch = 0;
    std::vector<int> sweep_cells;
    std::vector<Millis> region_seen;
    int region_cols = 1;
};

// The investigator has no player coordinate, Director samples, or live simulation handle.
struct MonsterAI {
    MazeGraph& terrain;
    const DifficultySettings& settings;
    const std::vector<Monster>& monsters;
    const std::array<bool, LESSON_COUNT>& lessons;
    SearchMemory& memory;
    std::mt19937& rng;
    Millis now;

    Millis region_age(int cell) const;
    int junction_ahead(const Monster& m);

    bool target_claimed(const Monster& m, int cell) const;
    int sweep_target(const Monster& m);

    int choose_target(const Monster& m);
};
