#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/MonsterMovement.hpp"
#include <queue>

/// Construct a complete distance field around the current occupied cells.
/// Recovery uses its own field so the highlighted route always targets the exit.
std::vector<int> Maze::recovery_distance_field(int goal) const {
    std::vector<int> distance(terrain.grid.size(), INF_DISTANCE), queue, blocked;
    for (const auto& m : monsters) blocked.push_back(m.cell);
    if (terrain.walkable(goal) && !MonsterMovement::is_reserved(blocked, goal)) { distance[goal] = 0; queue.push_back(goal); }
    for (std::size_t head = 0; head < queue.size(); ++head) {
        int u = queue[head];
        for (int v : terrain.adjacency[u]) if (v >= 0 && distance[v] == INF_DISTANCE && !MonsterMovement::is_reserved(blocked, v)) {
            distance[v] = distance[u] + 1; queue.push_back(v);
        }
    }
    return distance;
}

/// Retire a waypoint and remember its neighborhood long enough to avoid
/// alternating between the same two retreat destinations on successive plans.
void Maze::finish_recovery(const std::string& reason) {
    if (recovery_target < 0) return;
    log_event("Auto-solve: Detour " + reason + " at " + cell_label(player) +
              " | Previous waypoint " + cell_label(recovery_target));
    tried_recovery_goals.emplace_back(recovery_target, now + AUTO_VISIT_MEMORY_MS);
    if (tried_recovery_goals.size() > 16) tried_recovery_goals.pop_front();
    recovery_target = -1; recovery_guidance.clear(); recovery_occupancy.clear();
    next_recovery_attempt = now + 400;
}

/// Search reachable alternatives, including cells farther from the exit.
/// Favor unvisited junctions and room to maneuver; penalize recently tried
/// neighborhoods and blind branches. Work is bounded on maximum-sized mazes.
/// Each recent detour raises boldness, which weights exit progress more.
bool Maze::begin_recovery(const Forecast& forecast) {
    next_recovery_attempt = now + 400;
    while (!tried_recovery_goals.empty() && tried_recovery_goals.front().second <= now)
        tried_recovery_goals.pop_front();
    const double progress_weight = 1.5 + 1.0 * auto_boldness();
    std::vector<int> blocked;
    for (const auto& m : monsters) blocked.push_back(m.cell);
    std::vector<int> distance(terrain.grid.size(), INF_DISTANCE), queue{player};
    distance[player] = 0;
    int best = -1;
    double best_score = -std::numeric_limits<double>::infinity();
    for (std::size_t head = 0; head < queue.size() && head < 4096; ++head) {
        int u = queue[head], d = distance[u];
        if (d > 0) {
            Millis clearance = NEVER;
            for (std::size_t i = 0; i < monsters.size(); ++i)
                clearance = std::min(clearance, earliest_arrival(forecast, i, u));
            // A static occupancy gap alone is insufficient if a monster can
            // close it before arrival. The next action is checked separately.
            if (d >= 4 && clearance > d * AUTO_SOLVE_SPEED_MS + settings.monster_move_ms) {
                double score = 2.0 * std::min(d, 16) + double(std::min<Millis>(clearance, 20 * settings.monster_move_ms)) / settings.monster_move_ms
                               - 4.0 * visit_heat(visits[u], now) - 0.6 * terrain.dead_end_depth[u]
                               - progress_weight * ((*terrain.exit_distances)[u] - (*terrain.exit_distances)[player]);
                if (terrain.degrees[u] >= 3) score += 6.0;
                if (u == terrain.entrance) score -= 12.0;
                for (const auto& tried : tried_recovery_goals)
                    if (terrain.manhattan(u, tried.first) <= 3) score -= 24.0;
                if (score > best_score) { best_score = score; best = u; }
            }
        }
        if (d >= 32) continue;
        for (int v : terrain.adjacency[u]) if (v >= 0 && distance[v] == INF_DISTANCE && !MonsterMovement::is_reserved(blocked, v)) {
            if (d == 0) {
                double risk;
                if (!planner.evaluate_action(terrain, forecast, v, 0, true, risk)) continue;
            }
            distance[v] = d + 1; queue.push_back(v);
        }
    }
    if (best < 0) return false;
    recovery_target = best;
    recovery_guidance = recovery_distance_field(best);
    recovery_occupancy.clear();
    for (const auto& m : monsters) recovery_occupancy.push_back(m.cell);
    recovery_best_distance = recovery_guidance[player];
    recovery_progress_at = now; recovery_deadline = now + AUTO_RECOVERY_COMMIT_MS;
    detour_history.push_back(now);
    while (!detour_history.empty() && now - detour_history.front() >= AUTO_LOOP_WINDOW_MS) detour_history.pop_front();
    log_event(std::string("Auto-solve: ") +
              ((*terrain.exit_distances)[best] > (*terrain.exit_distances)[player] ? "BACKTRACK" : "DETOUR") +
              " committed toward " + cell_label(best) + " | " +
              std::to_string(recovery_best_distance) + " steps | Rechecking safety every action.");
    return true;
}

/// Keep a chosen escape goal across actions. Rebuild only when occupancy
/// changes; retire goals that are reached, cut off, or no longer making progress.
void Maze::update_recovery() {
    if (recovery_target < 0) return;
    if (player == recovery_target) {
        finish_recovery("reached");
        // A retreat should create a chance to lose the scent, rather than
        // immediately reversing and continuously re-alerting every monster.
        recovery_pause_until = now + settings.scent_ms + settings.monster_move_ms;
        next_recovery_attempt = recovery_pause_until;
        return;
    }
    std::vector<int> occupancy;
    for (const auto& m : monsters) occupancy.push_back(m.cell);
    if (occupancy != recovery_occupancy) {
        recovery_occupancy = occupancy;
        recovery_guidance = recovery_distance_field(recovery_target);
    }
    if (recovery_guidance[player] == INF_DISTANCE) { finish_recovery("cut off"); return; }
    if (recovery_guidance[player] < recovery_best_distance) {
        recovery_best_distance = recovery_guidance[player]; recovery_progress_at = now;
    }
    if (now >= recovery_deadline || now - recovery_progress_at >= (2 * settings.scent_ms))
        finish_recovery("timed out; selecting another branch");
}

/// Follow the committed global detour one verified action at a time. A safe
/// retreat may temporarily increase exit distance. If no step toward the goal
/// is safe, the temporal planner remains free to wait or evade nearby threats.
int Maze::recovery_step(const Forecast& forecast) const {
    int best = -1;
    double best_score = std::numeric_limits<double>::infinity();
    for (int v : terrain.adjacency[player]) {
        if (v < 0 || recovery_guidance[v] >= recovery_guidance[player]) continue;
        double risk;
        if (!planner.evaluate_action(terrain, forecast, v, 0, true, risk)) continue;
        double score = risk + 0.2 * visit_heat(visits[v], now);
        if (score < best_score) { best_score = score; best = v; }
    }
    return best;
}
