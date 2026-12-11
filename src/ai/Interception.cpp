#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/RadioPolicy.hpp"
#include "ai/MonsterMovement.hpp"

/// Every route from `from` to the exit passes these cells. Each entry is the
/// chokepoint and its exact corridor distance from `from`.
std::vector<std::pair<int, int>> Maze::exit_chokepoints(int from, const LocationHint& area) const {
    std::vector<std::pair<int, int>> result;
    int previous = from, c = terrain.exit_parent[from];
    for (int steps = 0; c >= 0 && c != terrain.exit_cell && steps < CUTTER_SEARCH_STEPS; ++steps) {
        if (terrain.exit_cut_above[previous] && !area.contains(terrain.point(c))) {
            int ahead = (*terrain.exit_distances)[from] - (*terrain.exit_distances)[c];
            if (ahead >= 4) result.emplace_back(c, ahead);
        }
        previous = c; c = terrain.exit_parent[c];
    }
    return result;
}

/// Send up to settings.cutters hunters to chokepoints that every route from the
/// clue area to the exit must pass. Uses the area and terrain only: the walk
/// starts from the area cell nearest the exit, never from the player cell.
void Maze::assign_interceptors(const std::vector<std::size_t>& listeners) {
    if (settings.cutters <= 0 || listeners.empty() || monsters.size() == 1) return;
    int from = -1;
    for (int r = latest_hint.min_row; r <= latest_hint.max_row; ++r)
        for (int c = latest_hint.min_col; c <= latest_hint.max_col; ++c) {
            int v = terrain.id({r, c});
            if (terrain.walkable(v) && (from < 0 || (*terrain.exit_distances)[v] < (*terrain.exit_distances)[from])) from = v;
        }
    if (from < 0) return;
    auto chokepoints = exit_chokepoints(from, latest_hint);
    // Every eligible listener can nominate a junction. A cell-ID tie break keeps
    // the nomination independent of spawn order. The allocator still checks arrival time.
    if (director.lessons[JunctionAmbush]) {
        int junction = -1, nearest = 5;
        for (std::size_t i : listeners) {
            const auto& m = monsters[i];
            if (m.sighted || m.duty == PackDuty::Withdraw || !m.hint.revision) continue;
            auto distances = terrain.local_field(m.cell, 4);
            for (int v : distances->queue) {
                const int d = distances->at(v);
                if (d > nearest) break;  // BFS visits cells by increasing distance.
                if (terrain.degrees[v] < 3 || terrain.dead_end_depth[v] || !m.hint.contains(terrain.point(v))) continue;
                if (d < nearest || v < junction) { nearest = d; junction = v; }
            }
        }
        if (junction >= 0) chokepoints.insert(chokepoints.begin(), {junction, 8});
    }
    std::vector<std::size_t> pool;
    std::vector<int> reserved_chokes;
    for (std::size_t i = 0; i < monsters.size(); ++i) {
        const Monster& m = monsters[i];
        if (m.sighted || m.duty == PackDuty::Withdraw || m.state != MonsterState::Hunting) continue;
        if (std::find(listeners.begin(), listeners.end(), i) != listeners.end()) {
            pool.push_back(i);
        } else if (m.role == MonsterRole::Cutter) {
            // This hunter heard no new clue. Its assignment still consumes a slot.
            reserved_chokes.push_back(m.target);
        }
    }
    std::vector<std::size_t> cutters;
    const auto limit = std::min<std::size_t>(settings.cutters, monsters.size() - 1);
    for (const auto& choke : chokepoints) {
        if (reserved_chokes.size() >= limit) break;
        if (MonsterMovement::is_reserved(reserved_chokes, choke.first)) continue;
        std::size_t best = monsters.size();
        int best_distance = THREAT_RADIUS + 1;
        for (std::size_t i : pool) {
            if (std::find(cutters.begin(), cutters.end(), i) != cutters.end()) continue;
            if (latest_hint.contains(terrain.point(choke.first)) && !director.lessons[JunctionAmbush]) continue;
            int d = terrain.local_field(monsters[i].cell)->at(choke.first);
            // Only a monster that can plausibly arrive first is worth sending.
            if (d > THREAT_RADIUS || Millis(d) * settings.monster_move_ms > Millis(choke.second) * CUTTER_PACE_MS) continue;
            if (d < best_distance) { best_distance = d; best = i; }
        }
        if (best == monsters.size()) continue;
        Monster& m = monsters[best];
        if (m.role != MonsterRole::Cutter || m.target != choke.first) {
            m.role = MonsterRole::Cutter; m.target = choke.first; m.blocked_turns = 0;
            m.role_until = now + CUTTER_CAMP_MS + Millis(best_distance) * settings.monster_move_ms;
            m.planned_revision = latest_hint.revision; m.next_replan = now + MONSTER_REPLAN_MS;
            log_event(monster_name(m) + (latest_hint.contains(terrain.point(choke.first))
                      ? " | AMBUSH at a revisited sector junction " : " | INTERCEPTING at chokepoint ") + cell_label(choke.first));
        }
        cutters.push_back(best);
        reserved_chokes.push_back(choke.first);
    }
    // Hunters not chosen this time return to closing in on the area.
    for (std::size_t i : pool) if (monsters[i].role == MonsterRole::Cutter &&
                                   std::find(cutters.begin(), cutters.end(), i) == cutters.end()) {
        monsters[i].role = MonsterRole::Chaser; monsters[i].target = -1; monsters[i].role_until = NEVER;
    }
}
