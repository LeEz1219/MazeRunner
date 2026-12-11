#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/RadioPolicy.hpp"
#include "ai/Perception.hpp"
#include "ai/PackCoordinator.hpp"

/// Give a listener only the delivered sector and its own scent deadline.
void Maze::deliver_hint(Monster& m, const LocationHint& hint) {
    m.lost_clue_revision = 0;
    bool was_hunting = m.state == MonsterState::Hunting;
    if (!was_hunting) {
        log_event(monster_name(m) + ": Heard the player, switching " +
                  (m.state == MonsterState::Searching ? "SEARCHING" : "ROAMING") + " -> HUNTING.");
        m.state = MonsterState::Hunting;
        m.search_until = NEVER;
    }
    if (!was_hunting || m.hint.revision != hint.revision) {
        m.hint = hint;
        m.clue_at = now;
        if (m.duty != PackDuty::Withdraw && (!was_hunting || (!m.sighted && m.role == MonsterRole::Chaser &&
                             (!terrain.walkable(m.target) || !hint.contains(terrain.point(m.target)))))) {
            m.target = -1; m.blocked_turns = 0;
        }
    }
    m.return_junction = -1;
    if (!director.hint_padding) observe_footstep(m, hint);
    else clear_heard_route(m);
}

/// Direct a remote patrol to investigate a sector. A report never grants
/// hearing, renews scent, or displaces a live hunt or first-hand sighting.
void Maze::investigate_report(Monster& m, const LocationHint& report) {
    m.lost_clue_revision = 0;
    const bool was_patrolling = m.state == MonsterState::Patrolling;
    if (was_patrolling)
        log_event(monster_name(m) + ": Director radio, switching ROAMING -> SEARCHING.");
    m.state = MonsterState::Searching;
    m.clue_at = now; m.return_junction = -1;
    m.hint = report;
    m.search_until = now + settings.search_ms;
    if (was_patrolling || !terrain.walkable(m.target) || !report.contains(terrain.point(m.target))) {
        m.target = -1;
        m.blocked_turns = 0;
    }
}

/// A real displacement produces local sound and can also trigger an independent
/// map-wide director report. Waiting, blocked input and clock ticks send neither.
void Maze::publish_movement_hint() {
    bool first_movement = idle_deadline == NEVER;
    idle_deadline = now + settings.scent_ms;
    const int radius = hearing_radius();
    std::vector<std::size_t> listeners;
    std::shared_ptr<const MazeGraph::LocalField> sound;
    for (std::size_t i = 0; i < monsters.size(); ++i) {
        const int cell = monsters[i].cell;
        if (terrain.manhattan(cell, player) > radius) continue;  // Corridor distance is at least this large.
        if (!sound) sound = terrain.local_field(player, radius);  // One bounded BFS for all potential listeners.
        if (sound->at(cell) <= radius) listeners.push_back(i);
    }
    // Scent tracks every audible displacement even when the director withholds
    // a location update. No queued report can fire after the player stops.
    const int local_interval = director.hint_padding
        ? std::max(settings.hint_interval_ms, 2 * DIRECTOR_TICK_MS) : settings.hint_interval_ms;
    bool publish = first_movement || !latest_hint.revision || now - last_movement_hint_at >= local_interval;
    const int radio_interval = radio_interval_ms() * (director.hint_padding ? 2 : 1);
    bool radio_due = !director.backstage && !monsters.empty() && now - director.last_report_at >= radio_interval;
    if (publish || radio_due) ++movement_revision;
    if (publish) {
        latest_hint = RadioPolicy{terrain, settings}.make_location_hint(player, settings.hint_area_size, movement_revision, director.hint_padding);
        last_movement_hint_at = now;
        if (!monsters.empty())
            log_event("Movement hint #" + std::to_string(latest_hint.revision) + " | Local footstep area: rows " +
                      std::to_string(latest_hint.min_row) + "-" + std::to_string(latest_hint.max_row) + ", cols " +
                      std::to_string(latest_hint.min_col) + "-" + std::to_string(latest_hint.max_col) +
                      " | Heard by " + std::to_string(listeners.size()) + " of " + std::to_string(monsters.size()));
    }
    for (std::size_t i : listeners) {
        Monster& m = monsters[i];
        m.scent_until = now + settings.scent_ms;
        deliver_hint(m, latest_hint);
    }
    int remote = 0;
    if (radio_due) {
        const RadioPolicy radio{terrain, settings};
        director.last_report = radio.make_location_hint(player, radio.radio_sector_size(),
                                                          movement_revision, director.hint_padding);
        const auto& report = director.last_report;
        for (auto& m : monsters) {
            if (m.state == MonsterState::Hunting) continue;  // Fresh local evidence takes priority.
            investigate_report(m, report);
            ++remote;
        }
        director.last_report_at = now;
        ++director.reports;
    }
    if (publish && !director.hint_padding && !director.backstage) assign_interceptors(listeners);
    coordinate_pack(monsters, terrain, director.backstage, now);
    if (radio_due) {
        const auto& report = director.last_report;
        int leads = 0;
        for (const auto& m : monsters) leads += m.duty == PackDuty::Investigate;
        log_event("Director: REPORT " + std::to_string(director.reports) + " | " + director_phase() +
                  " | Estimated player area: rows " + std::to_string(report.min_row) + "-" +
                  std::to_string(report.max_row) + ", cols " + std::to_string(report.min_col) + "-" +
                  std::to_string(report.max_col) + " | Remote receivers: " + std::to_string(remote) +
                  " | Using local evidence: " + std::to_string(monsters.size() - remote) +
                  " | Lead investigators: " + std::to_string(leads));
    }
}

/// Widen each monster's own evidence, release guards and discard tighter
/// waypoints. Precision recovery affects future reports only. Neither action
/// supplies a fresh position or extends a scent or search deadline.
void Maze::set_director_precision(int padding, const std::string& reason) {
    const int increase = padding - director.hint_padding;
    director.hint_padding = padding;
    int redirected = 0, released = 0;
    if (increase > 0) {
        latest_hint = RadioPolicy{terrain, settings}.widen_hint(latest_hint, increase);
        director.last_report = RadioPolicy{terrain, settings}.widen_hint(director.last_report, increase);
        for (auto& m : monsters) {
            clear_heard_route(m);
            m.lost_clue_revision = 0;
            if (m.role == MonsterRole::Cutter) {
                m.role = MonsterRole::Chaser; m.role_until = NEVER;
                m.target = -1; ++released;
            }
            if (!m.hint.revision || m.state == MonsterState::Patrolling) continue;
            m.hint = RadioPolicy{terrain, settings}.widen_hint(m.hint, increase);
            if (m.duty == PackDuty::Withdraw || (m.sighted && Perception{terrain, settings, player}.sees_player(m))) continue;
            m.sighted = false;
            m.target = -1; m.planned_revision = 0; m.blocked_turns = 0; m.next_replan = now;
            ++redirected;
        }
    }
    log_event("Director: " + reason + " | Radio area: " + radio_area_label() + " | Retasked: " + std::to_string(redirected) +
              " | Interceptors released: " + std::to_string(released));
}
