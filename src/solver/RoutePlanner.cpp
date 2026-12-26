#include "solver/RoutePlanner.hpp"
#include <algorithm>

/// Decay revisit cost by elapsed time. Waiting does not add visits or erase
/// the evidence of a loop, unlike a history truncated after a few actions.
double visit_heat(const VisitMemory& visit, Millis now) {
    return visit.heat * std::max(0.0, 1.0 - double(now - visit.at) / AUTO_VISIT_MEMORY_MS);
}

/// Earliest possible arrival using corridor distance and the next due move.
/// A monster can wait, so this bounds possibility, not capture probability.
Millis earliest_arrival(const Forecast& forecast, std::size_t monster, int cell) {
    int distance = forecast.distances[monster]->at(cell);
    if (distance == 0) return 0;
    return forecast.first_move_delay[monster] + (distance - 1) * forecast.fastest_step_ms;
}

/// Score time-indexed actions. For the first interval, prefer excluding all
/// reachable threats; later intervals use soft risk to avoid total paralysis.
bool RoutePlanner::evaluate_action(const MazeGraph& terrain, const Forecast& forecast, int cell, int depth, bool conservative,
                     double& risk) const {
    risk = 0;
    const Millis end = (depth + 1) * AUTO_SOLVE_SPEED_MS;
    for (std::size_t i = 0; i < forecast.distances.size(); ++i) {
        // Arrival at the exit terminates play immediately after occupancy checks.
        if (forecast.positions[depth][i] == cell) return false;
        if (cell != terrain.exit_cell && forecast.positions[depth + 1][i] == cell) return false;
        Millis arrival = earliest_arrival(forecast, i, cell);
        if (depth == 0 && conservative && cell != terrain.exit_cell && arrival <= end) return false;
        Millis margin = arrival - (cell == terrain.exit_cell ? depth * AUTO_SOLVE_SPEED_MS : end);
        if (margin <= 0) risk += 5.0;
        else if (margin < forecast.fastest_step_ms) risk += 2.0 * (1.0 - double(margin) / forecast.fastest_step_ms);
        // A deep branch can look safe locally while its only mouth is cut off.
        // Compare the fastest return to that mouth with a monster's arrival.
        if (terrain.branch_gate[cell] >= 0 && cell != terrain.exit_cell) {
            Millis return_time = (depth + terrain.dead_end_depth[cell]) * AUTO_SOLVE_SPEED_MS;
            if (earliest_arrival(forecast, i, terrain.branch_gate[cell]) <= return_time + forecast.fastest_step_ms)
                risk += 3.0 + std::min(terrain.dead_end_depth[cell], 12) * 0.2;
        }
    }
    return true;
}

/// Search (cell, action time) with a fixed beam and depth budget. Keep the
/// deepest survivable frontier, then prefer lower risk, fewer repeats, and exit
/// progress. This bounded search is deliberately not an optimality guarantee.
std::vector<int> RoutePlanner::beam_plan(const MazeGraph& terrain, int player, const std::deque<int>& player_history,
                           const std::vector<VisitMemory>& visits, Millis now, const Forecast& forecast, bool conservative, const std::vector<int>& guidance) {
    std::vector<PlanNode> tree{{player, -1, 0, 0, double(guidance[player])}};
    std::vector<int> frontier{0};
    std::vector<PlanNode> candidates;
    int chosen = -1;
    const auto better = [](const PlanNode& a, const PlanNode& b) {
        if (a.rank != b.rank) return a.rank < b.rank;
        if (a.cell != b.cell) return a.cell < b.cell;
        return a.parent < b.parent;
    };
    if (++beam_epoch == 0) {
        std::fill(beam_seen.begin(), beam_seen.end(), 0); ++beam_epoch;
    }
    beam_cells.clear();
    const auto memo = [&](int v) -> CellMemo& {
        if (beam_seen[v] != beam_epoch) {
            beam_seen[v] = beam_epoch; beam_index[v] = static_cast<int>(beam_cells.size());
            CellMemo fresh;
            fresh.repeat_cost = 0.1 * static_cast<int>(std::count(player_history.begin(), player_history.end(), v));
            fresh.heat_cost = 0.5 * visit_heat(visits[v], now);
            beam_cells.push_back(fresh);
        }
        return beam_cells[beam_index[v]];
    };
    for (int depth = 0; depth < forecast.horizon; ++depth) {
        candidates.clear();
        candidates.reserve(frontier.size() * 5);
        for (int parent : frontier) {
            const PlanNode& previous = tree[parent];
            std::array<int, 5> moves{previous.cell, -1, -1, -1, -1};
            std::copy(terrain.adjacency[previous.cell].begin(), terrain.adjacency[previous.cell].end(), moves.begin() + 1);
            for (int v : moves) {
                if (v < 0 || guidance[v] == INF_DISTANCE) continue;
                CellMemo& cell = memo(v);
                if (cell.action_depth != depth) {
                    cell.action_depth = depth;
                    cell.allowed = evaluate_action(terrain, forecast, v, depth, conservative, cell.danger);
                }
                if (!cell.allowed) continue;
                const double danger = cell.danger;
                double cost = previous.cost + 1.0 + 2.0 * danger + cell.repeat_cost + cell.heat_cost;
                if (v == previous.cell) cost += 0.35;
                if (previous.parent >= 0 && tree[previous.parent].cell == v) cost += 0.8;
                // Penalize entering deep branches only while a threat is nearby.
                if (danger > 0) cost += std::min(terrain.dead_end_depth[v], 12) * 0.2;
                // Prefer a junction over a blind branch when danger is comparable.
                if (danger > 0 && terrain.degrees[v] < 2 && v != terrain.exit_cell) cost += 2.0;
                PlanNode candidate{v, parent, depth + 1, cost, cost + guidance[v]};
                if (cell.candidate_depth == depth) {
                    auto& old = candidates[cell.candidate];
                    if (better(candidate, old)) old = candidate;
                } else {
                    cell.candidate_depth = depth; cell.candidate = static_cast<int>(candidates.size());
                    candidates.push_back(candidate);
                }
            }
        }
        if (candidates.empty()) break;
        // Preserve a feasible goal even if many low-cost partial paths fill the beam.
        auto goal = std::find_if(candidates.begin(), candidates.end(), [&](const PlanNode& n) {
            return n.cell == terrain.exit_cell;
        });
        if (goal != candidates.end()) {
            chosen = static_cast<int>(tree.size()); tree.push_back(*goal); break;
        }
        int keep = std::min(AUTO_BEAM_WIDTH, static_cast<int>(candidates.size()));
        std::partial_sort(candidates.begin(), candidates.begin() + keep, candidates.end(), better);
        frontier.clear();
        for (int i = 0; i < keep; ++i) {
            frontier.push_back(static_cast<int>(tree.size())); tree.push_back(candidates[i]);
        }
        chosen = frontier.front();
    }
    std::vector<int> result;
    for (int node = chosen; node >= 0; node = tree[node].parent) result.push_back(tree[node].cell);
    std::reverse(result.begin(), result.end());
    return result;
}
