#pragma once

#include "ai/Monster.hpp"
#include "core/Difficulty.hpp"
#include "maze/MazeGraph.hpp"

struct Perception {
    const MazeGraph& terrain;
    const DifficultySettings& settings;
    int player;
    bool sees_player(const Monster& m) const;
    bool line_of_sight(int from, int to, int min_cells = SIGHT_MIN_CELLS) const;
    /// One sight check per monster move, shared by play and solver forecasts so both
    /// apply the same reaction beat. A charging monster keeps tracking. Any other one
    /// must hold the player in view on SIGHT_NOTICE_TICKS consecutive moves; the
    /// earlier ones are spent stopping and facing the player (a readable tell).
    enum class Sight { None, Noticing, Charge };
    Sight sight_check(Monster& m, Millis at) const;
};

int move_period(const Monster& m, const DifficultySettings& settings);
bool recently_inspected(const Monster& m, int v, Millis at);
