#include "simulation/Maze.hpp"
#include <algorithm>
#include <stdexcept>

/// Validate dimensions, round upward to odd values, and allocate a solid grid.
Maze::Maze(int r, int c, std::uint32_t random_seed, std::ostream* logs,
     Difficulty level)
    : terrain(r, c), player(terrain.entrance), log_output(logs), seed(random_seed),
      difficulty(level), settings(difficulty_settings(level)), rng(random_seed) {
}

/// Terrain changes invalidate the graph and all session-sized scratch buffers.
void Maze::rebuild_graph() {
    terrain.rebuild_graph();
    const int n = static_cast<int>(terrain.grid.size());
    search.sweep_stamp.assign(n, 0); search.sweep_epoch = 0;
    guide_distances.clear(); guide_occupancy.clear();
    overlay_dirty = true;
    planner.beam_seen.assign(n, 0); planner.beam_index.resize(n); planner.beam_epoch = 0;
    visits.assign(n, {});
    recovery_target = -1; recovery_guidance.clear(); recovery_occupancy.clear();
    search.region_cols = (terrain.cols + PATROL_REGION - 1) / PATROL_REGION;
    search.region_seen.assign(static_cast<std::size_t>(search.region_cols) * ((terrain.rows + PATROL_REGION - 1) / PATROL_REGION), 0);
}

/// Reset runtime state, movement hints, idle deadlines, and route visualization.
void Maze::reset_game() {
    player = terrain.entrance;
    monsters.clear(); solution_overlay.clear(); player_history.clear();
    outcome = Outcome::Playing; auto_solve = false; timer_started = false;
    manual_steps = automatic_steps = 0;
    now = timer_start = elapsed_ms = 0; next_auto = NEVER;
    cancel_held_move();
    movement_revision = 0; idle_deadline = NEVER; last_movement_hint_at = -NEVER;
    overlay_dirty = true; overlay_reported = false; overlay_avoids_monsters = true;
    last_auto_wait = false; planned_wait_for_idle = false; route_open_at_action = false;
    priority_rotation = 0;
    guide_distances.clear(); guide_occupancy.clear();
    director = {};
    visits.assign(terrain.grid.size(), {}); tried_recovery_goals.clear();
    recovery_target = -1; recovery_guidance.clear(); recovery_occupancy.clear();
    blocked_since = clear_route_since = NEVER; next_recovery_attempt = 0;
    navigation_progress_at = recovery_progress_at = 0;
    best_exit_distance = recovery_best_distance = INF_DISTANCE;
    recovery_deadline = NEVER;
    recovery_pause_until = 0;
    latest_hint = {};
    detour_history.clear(); last_reported_boldness = 0;
    std::fill(search.region_seen.begin(), search.region_seen.end(), 0);
}

/// Place unique monsters, preferring cells at a substantial corridor distance.
void Maze::spawn_monsters(int count) {
    monsters.clear();
    auto from_player = terrain.distance_field(player);
    std::vector<int> candidates;
    for (int u : terrain.open_cells) if (u != player && u != terrain.exit_cell) candidates.push_back(u);
    std::shuffle(candidates.begin(), candidates.end(), rng);
    const int preferred_distance = std::min(terrain.rows, terrain.cols) / 2;
    std::stable_partition(candidates.begin(), candidates.end(), [&](int u) {
        return (*from_player)[u] > preferred_distance;
    });
    // The entrance has a single neighbor. A monster frozen on it would turn the
    // first possible step into a capture. Filtering after the shuffle keeps every
    // seed's layout and spawns unchanged unless that cell would have been used.
    candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [&](int u) {
        return (*from_player)[u] <= 1;
    }), candidates.end());
    count = std::min(std::max(0, count), std::min(MAX_MONSTERS, static_cast<int>(candidates.size())));
    for (int i = 0; i < count; ++i) {
        Monster m;
        m.id = i; m.cell = candidates[i];
        // Offsets are relative to spawn. Monsters stay frozen until the player's
        // first input; start_timer() shifts these deadlines to that moment.
        m.next_move = now + 1 + static_cast<int>(rng() % settings.monster_move_ms);
        m.last_moved_at = now;
        monsters.push_back(m);
        mark_region(m.cell);
        log_event("Monster " + std::to_string(m.id + 1) + " spawned at " + cell_label(m.cell) + " | ROAMING");
    }
    overlay_dirty = true;
    log_event("Player spawned at " + cell_label(player) + " | Exit " + cell_label(terrain.exit_cell));
}

/// Advance all events chronologically. On ties monsters move before the player.
/// Occupancy is checked after every move, so exchanges cannot bypass capture.
/// Monsters stay frozen until the player's first move or auto-solve toggle.
void Maze::advance_to(Millis destination) {
    if (destination < now) throw std::runtime_error("Simulation time cannot go backward.");
    terrain.verify_graph();
    while (outcome == Outcome::Playing) {
        Millis event = std::min(auto_solve ? next_auto : NEVER, idle_deadline);
        event = std::min(event, next_manual_repeat);
        event = std::min(event, director.next_update);
        if (timer_started) {
            event = std::min(event, next_monster_state_change());
            for (const auto& m : monsters) event = std::min(event, m.next_move);
        }
        if (event > destination || event == NEVER) break;
        now = event;
        expire_monster_states();
        update_director();
        update_monsters();
        if (outcome != Outcome::Playing) break;
        if (auto_solve && next_auto <= now) {
            auto_step();
            next_auto = auto_solve ? now + AUTO_SOLVE_SPEED_MS : NEVER;
        } else if (next_manual_repeat <= now) {
            repeat_held_move();
        }
    }
    if (outcome == Outcome::Playing) now = destination;
    update_elapsed();
    refresh_solution_overlay();
}

/// Resolve capture before victory, including occupied exits and manual movement.
void Maze::check_outcome() {
    if (outcome != Outcome::Playing) return;
    for (const auto& m : monsters) if (m.cell == player) {
        outcome = Outcome::Caught;
        break;
    }
    if (outcome == Outcome::Playing && player == terrain.exit_cell) outcome = Outcome::Won;
    if (outcome != Outcome::Playing) {
        update_elapsed();
        cancel_held_move();
        auto_solve = false; next_auto = NEVER; solution_overlay.clear();
        idle_deadline = NEVER;
        director.next_update = NEVER;
        for (auto& m : monsters) { m.scent_until = m.search_until = NEVER; }
        log_event(std::string("Player ") + (outcome == Outcome::Caught ? "CAUGHT BY A MONSTER" : "REACHED THE EXIT") +
                  " at " + cell_label(player));
        log_status();
    }
}
