#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/MonsterMovement.hpp"
#include <queue>

/// Show the complete current-to-exit route independently of tactical lookahead.
/// Trace the chosen weighted successors. Amber indicates an occupied cell on
/// the displayed route. A fully blocked field falls back to the terrain route.
void Maze::refresh_solution_overlay() {
    if (!auto_solve || outcome != Outcome::Playing || !overlay_dirty) return;
    const auto& guidance = route_guidance();
    overlay_dirty = false;
    std::vector<Point> route;
    const bool guided = guide_distances[player] != INF_DISTANCE;
    bool avoids_monsters = guided;
    int current = player;
    if (guidance[current] != INF_DISTANCE) {
        route.push_back(terrain.point(current));
        while (current != terrain.exit_cell) {
            int next = guided && !monsters.empty() ? guide_next[current] : terrain_exit_step(current);
            if (next < 0) { route.clear(); break; }
            if (avoids_monsters)
                for (const auto& m : monsters) if (m.cell == next) avoids_monsters = false;
            route.push_back(terrain.point(next)); current = next;
        }
    }
    if (route.empty()) avoids_monsters = false;
    bool changed = route != solution_overlay || avoids_monsters != overlay_avoids_monsters;
    if (!overlay_reported || avoids_monsters != overlay_avoids_monsters || (verbose_logs && changed)) {
        if (route.empty()) log_event("Auto-solve: No terrain route to the exit.");
        else if (avoids_monsters)
            log_event("Auto-solve: Full path to exit updated | " + std::to_string(route.size() - 1) +
                      " steps | Current monster cells avoided.");
        else
            log_event("Auto-solve: Path crosses monster(s) | Full route shown in AMBER | Evasion active.");
    }
    solution_overlay = std::move(route);
    overlay_avoids_monsters = avoids_monsters;
    overlay_reported = true;
}

/// Plan a short safe route, including waits. If conservative avoidance has no
/// action, relax uncertain threats; if every prediction fails, maximize time
/// before contact among currently unoccupied neighbors. No survival guarantee.
std::vector<int> Maze::plan_auto_route() {
    planned_wait_for_idle = false;
    if (monsters.empty()) {
        // Without threats, a reverse BFS gradient gives exact shortest movement.
        std::vector<int> route{player};
        int u = player;
        for (int step = 0; step < AUTO_HORIZON && u != terrain.exit_cell; ++step) {
            int best = terrain_exit_step(u);
            if (best < 0) break;
            route.push_back(best); u = best;
        }
        return route;
    }
    // Loop detection: several detours in a short window mean waiting is not
    // working, so wait less (and begin_recovery favors exit progress more).
    // An all-out "press on" mode was measured and rejected: it turned
    // timeouts into captures rather than escapes.
    const int boldness = auto_boldness();
    if (boldness > 0 && boldness != last_reported_boldness)
        log_event("Auto-solve: " + std::to_string(boldness + 1) + " detours in " +
                  std::to_string(AUTO_LOOP_WINDOW_MS / 1000) + " s | Boldness " + std::to_string(boldness) +
                  " | Shorter waits, detours favor exit progress.");
    last_reported_boldness = boldness;
    const Millis wait_budget = std::max<Millis>(settings.scent_ms,
                                                2 * settings.scent_ms - boldness * settings.scent_ms / 2);
    Forecast forecast = forecast_monsters(choose_horizon());
    const auto& guidance = route_guidance();
    bool blocked = guide_distances[player] == INF_DISTANCE;
    if (blocked) {
        clear_route_since = NEVER;
        if (blocked_since == NEVER) blocked_since = now;
    } else {
        if (clear_route_since == NEVER) clear_route_since = now;
        // Brief gaps at a bottleneck do not repeatedly grant a fresh wait budget.
        if (now - clear_route_since >= settings.scent_ms) blocked_since = NEVER;
    }
    update_recovery();
    if (recovery_target >= 0 && !blocked && now - clear_route_since >= DIRECTOR_TICK_MS) {
        for (int v : terrain.adjacency[player]) {
            if (v < 0 || guidance[v] >= guidance[player]) continue;
            double risk;
            if (planner.evaluate_action(terrain, forecast, v, 0, true, risk) && risk < 1.0) {
                finish_recovery("cancelled; exit route reopened");
                break;
            }
        }
    }
    // Stand still long enough to shed the movement scent, but never restart
    // this allowance on each auto tick. Imminent danger still overrides waiting.
    // Never idle for scent loss while a monster is within one step of arrival.
    Millis nearest_arrival = NEVER;
    for (std::size_t i = 0; i < monsters.size(); ++i)
        nearest_arrival = std::min(nearest_arrival, earliest_arrival(forecast, i, player));
    if (blocked && recovery_target < 0 &&
        nearest_arrival > AUTO_SOLVE_SPEED_MS + settings.monster_move_ms &&
        (now - blocked_since < wait_budget || now < recovery_pause_until)) {
        double risk = 0;
        if (planner.evaluate_action(terrain, forecast, player, 0, true, risk)) {
            planned_wait_for_idle = true;
            return {player, player};
        }
    }
    bool stalled = now - navigation_progress_at >= AUTO_STALL_MS;
    if (recovery_target < 0 && now >= next_recovery_attempt &&
        ((blocked && now - blocked_since >= wait_budget) || stalled))
        begin_recovery(forecast);
    if (recovery_target >= 0) {
        int next = recovery_step(forecast);
        if (next >= 0) return {player, next};
    }
    const auto& tactical_guidance = recovery_target >= 0 ? recovery_guidance : guidance;
    auto route = planner.beam_plan(terrain, player, player_history, visits, now, forecast, true, tactical_guidance);
    if (route.size() > 1) return route;
    route = planner.beam_plan(terrain, player, player_history, visits, now, forecast, false, tactical_guidance);
    if (route.size() > 1) return route;
    int best = player;
    double best_score = -std::numeric_limits<double>::infinity();
    std::array<int, 5> candidates{player, -1, -1, -1, -1};
    std::copy(terrain.adjacency[player].begin(), terrain.adjacency[player].end(), candidates.begin() + 1);
    for (int v : candidates) {
        if (v < 0) continue;
        bool occupied = false;
        Millis margin = NEVER;
        for (std::size_t i = 0; i < monsters.size(); ++i) {
            if (monsters[i].cell == v) occupied = true;
            margin = std::min(margin, earliest_arrival(forecast, i, v));
        }
        if (occupied) continue;
        double score = std::min<Millis>(margin, 2000) - (*terrain.exit_distances)[v] * 0.3 + terrain.degrees[v] * 2;
        if (v == terrain.exit_cell) score += 10000;
        if (score > best_score) { best_score = score; best = v; }
    }
    return {player, best};
}

/// Execute one tactical action, then independently refresh the full exit route.
void Maze::auto_step() {
    if (!auto_solve || outcome != Outcome::Playing) return;
    auto route = plan_auto_route();
    if (planned_wait_for_idle && !last_auto_wait)
        log_event("Auto-solve: All exit routes blocked; standing still so monsters lose the movement hint. Bounded wait; then try a detour or backtrack.");
    if (route.size() < 2) { commit_player_move(player, true); return; }
    int next = route[1];
    if (next != player && !solution_overlay.empty() && solution_overlay.size() > 1 &&
        terrain.point(next) != solution_overlay[1]) {
        log_event("Auto-solve: EVADING toward " + cell_label(next) + "; replanning full exit path.");
    }
    commit_player_move(next, true);
}
