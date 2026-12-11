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
bool Maze::begin_held_move(int dr, int dc) {
    cancel_held_move();
    if (!move_player(dr, dc) || outcome != Outcome::Playing) return false;
    held_direction = {dr, dc};
    next_manual_repeat = now + MANUAL_HOLD_DELAY_MS;
    return true;
}

/// Disarm the repeat when a key is released, a menu opens, or the input mode changes.
void Maze::cancel_held_move() { next_manual_repeat = NEVER; }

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
    return true;
}
