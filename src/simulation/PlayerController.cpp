#include "simulation/Maze.hpp"
#include <algorithm>

/// Toggle assistance; include waiting time even when the initial route is blocked.
void Maze::set_auto_solve(bool enabled) {
    if (outcome != Outcome::Playing) return;
    cancel_held_move();
    auto_solve = enabled;
    solution_overlay.clear();
    overlay_dirty = true; overlay_reported = false; last_auto_wait = false; planned_wait_for_idle = false;
    next_auto = enabled ? now + AUTO_SOLVE_SPEED_MS : NEVER;
    recovery_target = -1; recovery_guidance.clear(); recovery_occupancy.clear();
    blocked_since = clear_route_since = NEVER;
    navigation_progress_at = now; next_recovery_attempt = now;
    recovery_pause_until = 0;
    if (enabled) start_timer();
    log_event(std::string("Auto-solve ") + (enabled ? "activated." : "deactivated."));
    refresh_solution_overlay();
    route_open_at_action = enabled && !guide_distances.empty() && guide_distances[player] != INF_DISTANCE;
}

/// Apply one cardinal manual move through the same rules as automatic movement.
bool Maze::move_player(int dr, int dc) {
    if (auto_solve || std::abs(dr) + std::abs(dc) != 1) return false;
    terrain.verify_graph();
    Point p = terrain.point(player);
    solution_overlay.clear();
    return commit_player_move(terrain.id({p.r + dr, p.c + dc}), false);
}

/// Apply the first keypress immediately. Later repeats share the monster and auto-solver clock.
/// A blocked press leaves an earlier direction walking and is retried at every repeat, so
/// a turn pressed slightly early is taken at the corner instead of stopping the player.
bool Maze::begin_held_move(int dr, int dc) {
    if (outcome != Outcome::Playing || auto_solve || std::abs(dr) + std::abs(dc) != 1) return false;
    const Point step{dr, dc};
    held_directions.erase(std::remove(held_directions.begin(), held_directions.end(), step), held_directions.end());
    held_directions.push_back(step);
    if (!move_player(dr, dc) || outcome != Outcome::Playing) return false;
    last_held_step = step;
    next_manual_repeat = now + MANUAL_HOLD_DELAY_MS;
    return true;
}

/// Walk the newest held direction that is open. An older key may take over at a wall,
/// but never by reversing the last step, which would jitter between opposite keys.
void Maze::repeat_held_move() {
    if (held_directions.empty()) { next_manual_repeat = NEVER; return; }
    const Point p = terrain.point(player), newest = held_directions.back();
    Point step = newest;
    for (auto it = held_directions.rbegin(); it != held_directions.rend(); ++it) {
        if (*it != newest && it->r == -last_held_step.r && it->c == -last_held_step.c) continue;
        if (terrain.walkable(terrain.id({p.r + it->r, p.c + it->c}))) { step = *it; break; }
    }
    const bool moved = move_player(step.r, step.c);
    if (moved) last_held_step = step;
    next_manual_repeat = moved && outcome == Outcome::Playing ? now + MANUAL_HOLD_REPEAT_MS : NEVER;
}

/// Lift one direction. Another key that is still down continues on the repeat cadence.
void Maze::release_held_move(int dr, int dc) {
    const Point step{dr, dc};
    held_directions.erase(std::remove(held_directions.begin(), held_directions.end(), step), held_directions.end());
    // Once the opposite key is up, its last step must not suppress a fallback.
    if (step == last_held_step) last_held_step = {0, 0};
    if (held_directions.empty()) next_manual_repeat = NEVER;
    else if (next_manual_repeat == NEVER) next_manual_repeat = now + MANUAL_HOLD_REPEAT_MS;
}

/// Restore the priority of a surviving key without a step or a new repeat delay.
void Maze::prioritize_held_move(Point step) {
    auto it = std::find(held_directions.begin(), held_directions.end(), step);
    if (it != held_directions.end()) std::rotate(it, it + 1, held_directions.end());
}

/// Disarm the repeat when a menu opens, focus is lost, or the input mode changes.
void Maze::cancel_held_move() {
    next_manual_repeat = NEVER;
    held_directions.clear();
    last_held_step = {0, 0};
}

/// Maintain a bounded history without unbounded per-entity memory growth.
void Maze::remember(std::deque<int>& history, int cell, std::size_t limit) {
    history.push_back(cell);
    if (history.size() > limit) history.pop_front();
}

/// Start the gameplay clock once, regardless of which input mode starts play.
void Maze::start_timer() {
    if (!timer_started) {
        timer_started = true; timer_start = now;
        // Release the frozen monsters with their spawn-relative staggering intact.
        for (auto& m : monsters) {
            if (m.next_move < NEVER) m.next_move += now;
            m.last_moved_at = now;
        }
        if (!monsters.empty()) log_event("Player started | Monsters released.");
        director.samples.push_back({now, player});
        director.next_update = now + DIRECTOR_TICK_MS;
        director.next_lesson_at = now + LESSON_SPACING_MS;
        best_exit_distance = (*terrain.exit_distances)[player];
        navigation_progress_at = now;
        visits[player] = {now, 1.0};
    }
}

/// Sample elapsed simulation time before final state is frozen by advance_to.
void Maze::update_elapsed() { if (timer_started) elapsed_ms = now - timer_start; }

/// Commit one move or wait and resolve collision/victory atomically. Only a
/// successful displacement publishes a movement hint; waits do not prolong hunting.
bool Maze::commit_player_move(int destination, bool automatic) {
    if (outcome != Outcome::Playing || !terrain.walkable(destination) ||
        terrain.manhattan(player, destination) > 1) {
        if (!automatic && outcome == Outcome::Playing)
            log_event("Player move blocked at " + cell_label(player));
        return false;
    }
    start_timer();
    if (destination != player) {
        int previous = player;
        player = destination;
        if (automatic) ++automatic_steps; else ++manual_steps;
        overlay_dirty = true;
        last_auto_wait = false;
        double heat = visit_heat(visits[player], now);
        if (visits[player].heat == 0 || (*terrain.exit_distances)[player] < best_exit_distance) navigation_progress_at = now;
        best_exit_distance = std::min(best_exit_distance, (*terrain.exit_distances)[player]);
        visits[player] = {now, std::min(6.0, heat + 1.0)};
        log_event(std::string("Player ") + (automatic ? "AUTO" : "MANUAL") + ": " +
                  cell_label(previous) + " -> " + cell_label(player));
        publish_movement_hint();
    } else if (automatic && !last_auto_wait) {
        log_event("Auto-solve: WAITING at " + cell_label(player) + " for a safer move.");
        last_auto_wait = true;
    }
    remember(player_history, player, 32);
    update_elapsed();
    check_outcome();
    refresh_solution_overlay();
    if (automatic && auto_solve)
        route_open_at_action = !guide_distances.empty() && guide_distances[player] != INF_DISTANCE;
    return true;
}
