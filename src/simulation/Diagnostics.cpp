#include "simulation/Maze.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>
#include "ai/RadioPolicy.hpp"

/// Describe the chosen balance and reproduction inputs in the startup terminal.
std::string Maze::configuration_summary() const {
    std::ostringstream text;
    text << MAZERUNNER_TITLE << " | Difficulty: " << settings.name << " | seed=" << seed
         << " | " << terrain.rows << 'x' << terrain.cols << " | Monsters: " << monsters.size()
         << "\nMonster interval: " << settings.monster_move_ms << " ms | Player interval: "
         << AUTO_SOLVE_SPEED_MS << " ms | Scent timeout: " << settings.scent_ms << " ms"
         << " | Search sweep: " << settings.search_ms << " ms"
         << "\nNormal hint: up to " << settings.hint_area_size << 'x' << settings.hint_area_size
         << " | Moving updates: ";
    if (settings.hint_interval_ms) text << "at most every " << settings.hint_interval_ms << " ms";
    else text << "every successful move";
    text << " | Hearing radius: " << hearing_radius() << " corridor steps | Interceptors: " << settings.cutters
         << " | Corridor sight: ";
    if (settings.sight_cells) text << settings.sight_cells << " cells"; else text << "off";
    text << "\nDirector radio: first successful step, then every " << radio_interval_ms() << " ms near the entrance, "
         << settings.report_interval_ms << " ms from " << RADIO_FULL_PROGRESS_PERCENT
         << "% of the route, on a successful step | Normal radio area: " << std::min(terrain.rows, RadioPolicy{terrain, settings}.radio_sector_size())
         << 'x' << std::min(terrain.cols, RadioPolicy{terrain, settings}.radio_sector_size()) << " | Remote monsters investigate without gaining scent.";
    text << "\nMonsters wait for the first move or auto-solve | Director confinement: "
         << settings.confinement_ms << " ms | Relief hold: " << settings.relief_ms
         << " ms | Minimum maze solutions: " << settings.minimum_solutions
         << " | Extra-connection budget: " << settings.loop_density_percent << "% of base";
    return text.str();
}

/// Expose director precision for diagnostics; edge clipping can reduce the area.
int Maze::director_hint_width() const { return settings.hint_area_size + 2 * director.hint_padding; }

const char* Maze::director_phase() const { return director.hint_padding ? "RELIEF" : "NORMAL"; }

int Maze::menace() const { return director.menace; }

bool Maze::withdrawing() const { return director.backstage; }

int Maze::withdrawal_episodes() const { return director.withdrawal_episodes; }

int Maze::withdrawal_steps() const { return director.withdrawal_steps; }

int Maze::junction_scans() const { return director.junction_scans; }

std::uint64_t Maze::director_reports() const { return director.reports; }

/// Actual radio footprint on this map, including any current relief.
std::string Maze::radio_area_label() const {
    int size = RadioPolicy{terrain, settings}.radio_sector_size() + 2 * director.hint_padding;
    return std::to_string(std::min(terrain.rows, size)) + "x" + std::to_string(std::min(terrain.cols, size));
}

/// Best share of the entrance-to-exit corridor distance covered so far, 0-100.
/// Monotonic: a detour or backtrack never lowers the stakes again.
int Maze::route_progress_percent() const {
    if (!terrain.exit_distances || best_exit_distance == INF_DISTANCE) return 0;
    const int start = (*terrain.exit_distances)[terrain.entrance];
    if (start <= 0 || start == INF_DISTANCE) return 100;
    return std::clamp(100 * (start - best_exit_distance) / start, 0, 100);
}

/// Radio cooldown before relief doubling. The early interval is long enough that a
/// remote search (search_ms) lapses for part of each cycle; it shortens linearly to the
/// profile's full rate once the player is RADIO_FULL_PROGRESS_PERCENT of the way out.
int Maze::radio_interval_ms() const {
    const int full = settings.report_interval_ms;
    const int early = std::max(full, settings.search_ms * 100 / RADIO_EARLY_UPTIME_PERCENT);
    const int ramp = std::min(100, route_progress_percent() * 100 / RADIO_FULL_PROGRESS_PERCENT);
    return early + (full - early) * ramp / 100;
}

/// Expose the committed detour endpoint, or -1 during ordinary exit planning.
int Maze::auto_recovery_target() const { return recovery_target; }

/// Walkable distance within which a monster hears a player step. Larger maps
/// widen it so difficulty does not collapse as monster density falls.
int Maze::hearing_radius() const {
    return settings.hearing_cells + settings.hearing_per_100 * std::max(terrain.rows, terrain.cols) / 100;
}

/// Expose solver escalation for diagnostics: recent detours raise it.
int Maze::auto_boldness() const {
    int recent = 0;
    for (Millis at : detour_history) recent += now - at < AUTO_LOOP_WINDOW_MS;
    return std::min(AUTO_MAX_BOLDNESS, std::max(0, recent - 1));
}

bool Maze::pack_learned(Lesson lesson) const { return director.lessons[lesson]; }

int Maze::lesson_evidence(Lesson lesson) const { return static_cast<int>(director.evidence[lesson].size()); }

/// Format one cell for terminal diagnostics without exposing it to monster AI.
std::string Maze::cell_label(int cell) const {
    if (!terrain.walkable(cell)) return "none";
    Point p = terrain.point(cell);
    return "(" + std::to_string(p.r) + "," + std::to_string(p.c) + ")";
}

/// Append a complete timestamped line; avoid overwriting earlier state messages.
void Maze::log_event(const std::string& message) const {
    if (!log_output) return;
    std::ostringstream line;
    line << '[' << std::fixed << std::setprecision(3) << now / 1000.0 << "s] " << message << '\n';
    *log_output << line.str();
}

/// Provide an explicit status snapshot for the terminal while preserving history.
void Maze::log_status() const {
    std::ostringstream text;
    int hunting = 0, searching = 0;
    for (const auto& m : monsters) {
        hunting += m.state == MonsterState::Hunting;
        searching += m.state == MonsterState::Searching;
    }
    text << "Player " << cell_label(player) << " | Manual steps: " << manual_steps
         << " | Auto steps: " << automatic_steps << " | Time: " << std::fixed
         << std::setprecision(2) << elapsed_ms / 1000.0 << " s | Auto-solve: " << (auto_solve ? "ON" : "OFF")
         << " | Difficulty: " << settings.name
         << " | Director: " << director_phase() << " | Menace: " << director.menace
         << (director.backstage ? " BACKSTAGE" : "") << " | Radio reports: " << director.reports
         << " | Radio area: " << radio_area_label()
         << " | Hint width: " << director_hint_width()
         << " | Hunting: " << hunting << " | Searching: " << searching;
    log_event(text.str());
}

std::string Maze::monster_name(const Monster& m) { return "Monster " + std::to_string(m.id + 1); }
