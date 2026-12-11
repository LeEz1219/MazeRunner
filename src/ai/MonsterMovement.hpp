#pragma once

#include "ai/Monster.hpp"
#include "core/Difficulty.hpp"
#include "maze/MazeGraph.hpp"

// Both prediction and live turns pass an explicit pack and reservation list.
struct MonsterMovement {
    MazeGraph& terrain;
    const DifficultySettings& settings;
    std::vector<int>& retreat_parent;

    int retreat_anchor(const Monster& m) const;

    void plan_retreat(Monster& m, int anchor, const std::vector<Monster>& pack,
                      const std::vector<int>& reserved, bool primary_leg = false);
    static bool is_reserved(const std::vector<int>& reserved, int cell);

    int choose_monster_step(Monster& m, const std::vector<Monster>& pack, const std::vector<int>& reserved);
};
