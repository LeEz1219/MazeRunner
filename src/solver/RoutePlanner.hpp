#pragma once

#include "maze/MazeGraph.hpp"

// Time-based memory distinguishes actual progress from repeated moves and waits.
struct VisitMemory {
    Millis at = -NEVER;
    double heat = 0;
};

// Intent predictions are estimates: new movement hints/replanning can change them.
struct Forecast {
    int horizon = AUTO_HORIZON;
    std::vector<std::vector<int>> positions;
    std::vector<std::shared_ptr<const MazeGraph::LocalField>> distances;
    std::vector<Millis> first_move_delay;
    int fastest_step_ms = 0;  // Physical reach uses the fastest legal gait for this profile.
};

Millis earliest_arrival(const Forecast& forecast, std::size_t monster, int cell);
double visit_heat(const VisitMemory& visit, Millis now);

struct RoutePlanner {
    std::vector<int> beam_index;
    std::vector<std::uint32_t> beam_seen;
    std::uint32_t beam_epoch = 0;
    bool evaluate_action(const MazeGraph& terrain, const Forecast& forecast, int cell, int depth, bool conservative,
                         double& risk) const;

    // Each surviving node stores a parent in the bounded search tree for recovery.
    struct PlanNode {
        int cell, parent, depth;
        double cost, rank;
    };
    std::vector<int> beam_plan(const MazeGraph& terrain, int player, const std::deque<int>& player_history,
                               const std::vector<VisitMemory>& visits, Millis now, const Forecast& forecast, bool conservative, const std::vector<int>& guidance);
};
