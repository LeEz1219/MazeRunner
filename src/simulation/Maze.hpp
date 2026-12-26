#pragma once

#include "ai/Director.hpp"
#include "ai/MonsterAI.hpp"
#include "solver/RoutePlanner.hpp"
#include <iostream>

// Authoritative session. The desktop, CLI and tests use the same event loop.
class Maze {
public:
    MazeGraph terrain;
    int player;
    std::vector<Monster> monsters;
    std::vector<Point> solution_overlay;
    bool overlay_avoids_monsters = true;
    std::ostream* log_output;
    bool verbose_logs = false;
    Outcome outcome = Outcome::Playing;
    bool auto_solve = false;
    bool timer_started = false;
    int manual_steps = 0, automatic_steps = 0;
    Millis now = 0, timer_start = 0, elapsed_ms = 0, next_auto = NEVER;
    std::uint32_t seed;
    const Difficulty difficulty;
    const DifficultySettings settings;

    explicit Maze(int r, int c, std::uint32_t random_seed, std::ostream* logs = &std::cout,
         Difficulty level = Difficulty::Medium);
    // Rebuild after fixture edits to terrain.grid to invalidate every dependent cache.
    void rebuild_graph();
    void reset_game();
    void spawn_monsters(int count);
    void advance_to(Millis destination);
    void check_outcome();
    void generate(int count);
    bool route_diversity_met() const;
    void add_connections_until_diverse();

    // Diagnostics are observations only.
    std::string configuration_summary() const;
    int director_hint_width() const;
    const char* director_phase() const;
    int menace() const;
    bool withdrawing() const;
    int withdrawal_episodes() const;
    int withdrawal_steps() const;
    int junction_scans() const;
    std::uint64_t director_reports() const;
    std::string radio_area_label() const;
    int route_progress_percent() const;
    int radio_interval_ms() const;
    int auto_recovery_target() const;
    int hearing_radius() const;
    int auto_boldness() const;
    bool pack_learned(Lesson lesson) const;
    int lesson_evidence(Lesson lesson) const;
    void log_status() const;

    void update_monsters();
    void set_auto_solve(bool enabled);
    bool move_player(int dr, int dc);
    bool begin_held_move(int dr, int dc);
    void release_held_move(int dr, int dc);
    void prioritize_held_move(Point step);
    void cancel_held_move();
    Forecast forecast_monsters(int horizon = AUTO_HORIZON);
    void refresh_solution_overlay();
    std::vector<int> plan_auto_route();
    void auto_step();

private:
    SearchMemory search;
    RoutePlanner planner;
    std::mt19937 rng;
    std::vector<int> retreat_parent;  // Scratch for one bounded outward route at a time.
    std::vector<int> guide_distances, guide_occupancy, guide_next;
    std::uint64_t movement_revision = 0;
    Millis idle_deadline = NEVER;
    Millis next_manual_repeat = NEVER;
    std::vector<Point> held_directions;  // Directions still down, oldest first.
    Point last_held_step{0, 0};
    Millis last_movement_hint_at = -NEVER;
    bool overlay_dirty = true, overlay_reported = false, last_auto_wait = false;
    bool planned_wait_for_idle = false;
    bool route_open_at_action = false;  // Sampled on auto activation and after each solver action.
    std::size_t priority_rotation = 0;
    std::deque<int> player_history;
    DirectorState director;
    std::vector<VisitMemory> visits;
    Millis blocked_since = NEVER, clear_route_since = NEVER, next_recovery_attempt = 0;
    Millis navigation_progress_at = 0, recovery_deadline = NEVER, recovery_progress_at = 0;
    Millis recovery_pause_until = 0;
    int best_exit_distance = INF_DISTANCE, recovery_target = -1, recovery_best_distance = INF_DISTANCE;
    std::vector<int> recovery_guidance, recovery_occupancy;
    std::deque<std::pair<int, Millis>> tried_recovery_goals;
    LocationHint latest_hint;
    std::deque<Millis> detour_history;
    int last_reported_boldness = 0;

    std::string cell_label(int cell) const;
    void log_event(const std::string& message) const;
    static std::string monster_name(const Monster& m);
    void note_evidence(Lesson lesson, std::uint64_t revision);
    void unlock_lessons();
    static void clear_heard_route(Monster& m);
    bool sector_circuit(const Monster& m, const LocationHint& hint) const;
    void observe_footstep(Monster& m, const LocationHint& hint);

    void deliver_hint(Monster& m, const LocationHint& hint);
    void investigate_report(Monster& m, const LocationHint& report);
    void publish_movement_hint();
    void set_director_precision(int padding, const std::string& reason);
    std::vector<std::pair<int, int>> exit_chokepoints(int from, const LocationHint& area) const;
    void assign_interceptors(const std::vector<std::size_t>& listeners);
    void pace_encounter();
    void update_director();
    Millis next_monster_state_change() const;
    void expire_monster_states();
    void mark_region(int cell);
    void inspect_cell(Monster& m, int cell, Millis at) const;
    bool scan_junction(Monster& m, Millis at, bool live);
    static void remember(std::deque<int>& history, int cell, std::size_t limit);
    void repeat_held_move();
    void start_timer();
    void update_elapsed();
    bool commit_player_move(int destination, bool automatic);

    const std::vector<int>& route_guidance();
    int terrain_exit_step(int cell) const;
    int choose_horizon();
    std::vector<int> recovery_distance_field(int goal) const;
    void finish_recovery(const std::string& reason);
    bool begin_recovery(const Forecast& forecast);
    void update_recovery();
    int recovery_step(const Forecast& forecast) const;
};
