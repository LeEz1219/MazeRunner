#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/Perception.hpp"
#include "ai/RadioPolicy.hpp"

/// Record that a monster has covered a coarse patrol region.
void Maze::mark_region(int cell) {
    if (search.region_seen.empty() || !terrain.walkable(cell)) return;
    Point p = terrain.point(cell);
    search.region_seen[static_cast<std::size_t>((p.r / PATROL_REGION) * search.region_cols + p.c / PATROL_REGION)] = now;
}

void Maze::inspect_cell(Monster& m, int cell, Millis at) const {
    if (m.lost_clue_revision && m.lost_clue_revision == m.hint.revision &&
        m.duty == PackDuty::Investigate && terrain.degrees[cell] == 1 && terrain.dead_end_depth[cell] > 0 &&
        m.hint.contains(terrain.point(cell))) m.inspected_alcove = true;
    auto seen = std::find_if(m.inspected.begin(), m.inspected.end(),
                             [cell](const auto& step) { return step.cell == cell; });
    if (seen != m.inspected.end()) m.inspected.erase(seen);
    if (m.inspected.size() >= 40) m.inspected.erase(m.inspected.begin());
    m.inspected.push_back({cell, at});
}

/// Rank fresh arms by the corridor route to the clue and how far each arm
/// opens. A glance is remembered separately from a physical or visual inspection.
bool Maze::scan_junction(Monster& m, Millis at, bool live) {
    if (m.state != MonsterState::Searching || m.duty != PackDuty::Investigate ||
        m.role == MonsterRole::Cutter || terrain.degrees[m.cell] < 3 || m.scanned_junction == m.cell) return false;
    if (!m.hint.contains(terrain.point(m.cell)) &&
        (!terrain.walkable(m.last_seen) || terrain.manhattan(m.cell, m.last_seen) > SWEEP_SPREAD)) return false;
    int focus = m.target;
    if (terrain.walkable(m.last_seen) && m.last_seen_at >= m.clue_at) focus = m.last_seen;
    else if (!terrain.walkable(focus) || focus == m.cell) focus = RadioPolicy{terrain, settings}.clue_anchor(m.hint);
    constexpr int look_radius = 6, focus_radius = 2 * look_radius;
    std::shared_ptr<const MazeGraph::LocalField> toward;
    if (terrain.walkable(focus) && terrain.manhattan(focus, m.cell) <= focus_radius)
        toward = terrain.local_field(focus, focus_radius);
    int direction = -1, best_score = -1;
    for (int arm = 0; arm < 4; ++arm) {
        const int d = (m.id + m.cell + arm) % 4;  // Distribute exact ties reproducibly.
        const int v = terrain.adjacency[m.cell][d];
        if (v < 0 || recently_inspected(m, v, at) ||
            std::find(m.recent_cells.begin(), m.recent_cells.end(), v) != m.recent_cells.end()) continue;
        bool already_looked = std::any_of(m.recent_looks.begin(), m.recent_looks.end(), [&](const auto& look) {
            return look.junction == m.cell && look.arm == d && at - look.at < INSPECTION_MEMORY_MS;
        });
        if (already_looked) continue;
        int reach = 1, tip = v;
        while (reach < look_radius && terrain.adjacency[tip][d] >= 0) { tip = terrain.adjacency[tip][d]; ++reach; }
        int score = 2 * reach;
        if (toward && toward->at(v) < toward->at(m.cell)) score += 12;
        if (director.lessons[AlcoveSweep] && terrain.dead_end_depth[v] > 0) score += 8;
        if (score > best_score) { best_score = score; direction = d; }
    }
    m.scanned_junction = m.last_junction = m.cell;
    if (direction < 0) return false;
    m.gaze = direction; m.scan_until = at + move_period(m, settings);
    std::rotate(m.recent_looks.begin(), m.recent_looks.begin() + 1, m.recent_looks.end());
    m.recent_looks.back() = {m.cell, direction, at};
    inspect_cell(m, m.cell, at);
    int v = m.cell;
    for (int steps = 1; steps <= settings.sight_cells; ++steps) {
        v = terrain.adjacency[v][direction];
        if (v < 0) break;
        if (steps >= SIGHT_MIN_CELLS) inspect_cell(m, v, at);
    }
    if (live && verbose_logs) log_event(monster_name(m) + ": SCANNING at " + cell_label(m.cell));
    return true;
}
