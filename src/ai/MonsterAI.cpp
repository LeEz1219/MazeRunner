#include "ai/MonsterAI.hpp"
#include "ai/RadioPolicy.hpp"
#include "ai/Perception.hpp"
#include <algorithm>

Millis MonsterAI::region_age(int cell) const {
    if (memory.region_seen.empty()) return 0;
    Point p = terrain.point(cell);
    return now - memory.region_seen[static_cast<std::size_t>((p.r / PATROL_REGION) * memory.region_cols + p.c / PATROL_REGION)];
}

/// Learned heading: the nearest junction just past the clue's leading edge, so the lead
/// heads off a player who keeps fleeing one way. Reads only the clue and heard heading.
int MonsterAI::junction_ahead(const Monster& m) {
    const int anchor = RadioPolicy{terrain, settings}.clue_anchor(m.hint);
    if (anchor < 0 || m.heading < 0) return -1;
    const Point dir = terrain.directions[m.heading];
    const int span = std::max(m.hint.max_row - m.hint.min_row, m.hint.max_col - m.hint.min_col) + 1;
    auto field = terrain.local_field(anchor, std::min(2 * span, THREAT_RADIUS));
    for (int v : field->queue) {  // Breadth-first order: the first match is nearest.
        const Point p = terrain.point(v);
        const bool beyond = dir.r ? (dir.r > 0 ? p.r > m.hint.max_row : p.r < m.hint.min_row)
                                  : (dir.c > 0 ? p.c > m.hint.max_col : p.c < m.hint.min_col);
        if (beyond && terrain.degrees[v] >= 3 && !terrain.dead_end_depth[v]) return v;
    }
    return -1;
}

/// Avoid concentrating every monster on one candidate inside the hinted area.
bool MonsterAI::target_claimed(const Monster& m, int cell) const {
    for (const auto& other : monsters)
        if (other.id != m.id && other.state == m.state && other.target == cell) return true;
    return false;
}

/// Expand a multi-source clue through corridors, with bounded time and memory.
int MonsterAI::sweep_target(const Monster& m) {
    auto area = m.hint;
    Millis since = m.clue_at;
    if (terrain.walkable(m.last_seen) && m.last_seen_at >= since) {
        Point p = terrain.point(m.last_seen);
        area = {p.r,p.r,p.c,p.c,1}; since = m.last_seen_at;
    }
    if (!area.revision) return m.cell;
    if (++memory.sweep_epoch == 0) { std::fill(memory.sweep_stamp.begin(), memory.sweep_stamp.end(), 0); memory.sweep_epoch = 1; }
    memory.sweep_cells.clear();
    auto add = [&](int v) {
        if (v >= 0 && memory.sweep_stamp[v] != memory.sweep_epoch) { memory.sweep_stamp[v] = memory.sweep_epoch; memory.sweep_cells.push_back(v); }
    };
    for (int r = area.min_row; r <= area.max_row; ++r)
        for (int c = area.min_col; c <= area.max_col; ++c) {
            int v = terrain.id({r,c});
            if (terrain.walkable(v)) add(v);
        }
    std::size_t begin = 0;
    const int spread = static_cast<int>(std::min<Millis>(SWEEP_SPREAD, (now - since) / 180));
    for (int layer = 0; layer < spread; ++layer) {
        const auto end = memory.sweep_cells.size();
        while (begin < end) {
            const int cell = memory.sweep_cells[begin++];
            for (int neighbor : terrain.adjacency[cell]) add(neighbor);
        }
    }
    auto distances = terrain.local_field(m.cell);
    int best = m.cell, value = -INF_DISTANCE;
    for (int v : memory.sweep_cells) {
        if (v == m.cell || (*terrain.exit_distances)[v] == INF_DISTANCE) continue;
        int score = -2 * distances->at(v) - (recently_inspected(m, v, now) ? 45 : 0)
                    - (target_claimed(m, v) ? 12 : 0);
        bool mouth = false;
        for (int arm : terrain.adjacency[v]) if (arm >= 0 && terrain.branch_gate[arm] == v) mouth = true;
        if (terrain.degrees[v] >= 3 || mouth) score += 7;
        if (terrain.degrees[v] == 1 && terrain.dead_end_depth[v]) score += lessons[AlcoveSweep] ? 16 : 4;
        if (score > value) { value = score; best = v; }
    }
    return best;
}

/// Resolve firsthand sight, interception, sweep and patrol intentions.
/// Only a firsthand sighting supplies an exact player cell. Keep a usable goal
/// until arrival so a stream of similar movement reports does not cause jitter.
/// Roaming prefers regions no monster has covered recently and avoids crowding.
int MonsterAI::choose_target(const Monster& m) {
    if (m.sighted && terrain.walkable(m.target) && m.target != m.cell) return m.target;
    if (m.role == MonsterRole::Cutter && terrain.walkable(m.target)) return m.target;
    if (m.return_junction >= 0 && !m.departure_steps) return m.return_junction;
    if (m.return_junction >= 0 && (!terrain.walkable(m.target) || m.cell == m.target)) {
        auto nearby = terrain.local_field(m.cell, m.departure_steps);
        int away = m.cell;
        for (int v : nearby->queue)
            if (terrain.manhattan(v, m.return_junction) > terrain.manhattan(away, m.return_junction)) away = v;
        return away == m.cell ? m.return_junction : away;
    }
    if (m.state == MonsterState::Searching && m.duty == PackDuty::Investigate) {
        if (terrain.walkable(m.target) && m.target != m.cell && m.blocked_turns < 2 &&
            !recently_inspected(m, m.target, now)) return m.target;
        return sweep_target(m);
    }
    // Learned heading: a lead on a sustained heard heading runs ahead to cut the player off.
    if (lessons[CorridorHeading] && m.state == MonsterState::Hunting &&
        m.duty == PackDuty::Investigate && m.heading_streak >= 2) {
        const int ahead = junction_ahead(m);
        if (ahead >= 0 && ahead != m.cell) return ahead;
    }
    bool area_mode = (m.state == MonsterState::Hunting || m.state == MonsterState::Searching) && m.hint.revision != 0;
    if (terrain.walkable(m.target) && m.target != m.cell && m.blocked_turns < 2 &&
        (!area_mode || m.hint.contains(terrain.point(m.target)))) return m.target;
    auto from_self = terrain.local_field(m.cell);
    if (area_mode) {
        const bool searching = m.state == MonsterState::Searching;
        std::vector<int> candidates;
        std::vector<double> weights;
        int nearest_side = INF_DISTANCE;
        auto side_distance = [&](Point p) {
            const std::array<int,4> edge{{p.r-m.hint.min_row, m.hint.max_row-p.r,
                                          p.c-m.hint.min_col, m.hint.max_col-p.c}};
            return edge[m.id % 4];
        };
        for (int r = m.hint.min_row; r <= m.hint.max_row; ++r) {
            for (int c = m.hint.min_col; c <= m.hint.max_col; ++c) {
                int v = terrain.id({r, c});
                if (!terrain.walkable(v) || v == m.cell) continue;
                int distance = from_self->at(v);
                int recent = static_cast<int>(std::count(m.recent_cells.begin(), m.recent_cells.end(), v));
                // Hunters converge on nearby cells; searchers sweep, so distance matters less.
                double weight = 1.0 / (1.0 + (searching ? 0.01 : 0.03) * distance + (searching ? 4.0 : 2.0) * recent);
                if (m.duty == PackDuty::Perimeter)
                    nearest_side = std::min(nearest_side, side_distance({r,c}));
                if (lessons[CorridorHeading] && m.heading >= 0 && m.duty == PackDuty::Investigate) {
                    Point center = terrain.point(RadioPolicy{terrain, settings}.sector_center(m.hint)), dir = terrain.directions[m.heading];
                    if ((r-center.r)*dir.r + (c-center.c)*dir.c > 0) weight *= 3.0;
                }
                if (target_claimed(m, v)) weight *= 0.15;
                candidates.push_back(v); weights.push_back(weight);
            }
        }
        if (!candidates.empty()) {
            if (m.duty == PackDuty::Perimeter) {
                for (std::size_t i = 0; i < candidates.size(); ++i)
                    if (side_distance(terrain.point(candidates[i])) > nearest_side + 1) weights[i] = 0;
            }
            std::discrete_distribution<std::size_t> pick(weights.begin(), weights.end());
            return candidates[pick(rng)];
        }
        return m.cell;
    }
    int best = m.cell;
    double best_score = -std::numeric_limits<double>::infinity();
    for (int i = 0; i < 32 && !terrain.open_cells.empty(); ++i) {
        int v = terrain.open_cells[rng() % terrain.open_cells.size()];
        if (v == m.cell) continue;
        int distance = from_self->at(v);
        int recent = static_cast<int>(std::count(m.recent_cells.begin(), m.recent_cells.end(), v));
        double staleness = double(std::min<Millis>(region_age(v), 20000)) / 1000.0;
        int crowd = 0;
        for (const auto& other : monsters)
            if (other.id != m.id && (terrain.manhattan(other.cell, v) <= 6 || (terrain.walkable(other.target) && terrain.manhattan(other.target, v) <= 6))) ++crowd;
        double score = std::min(distance, 20) * 0.3 + staleness * 0.8 - recent * 8
                     - (target_claimed(m, v) ? 8 : 0) - crowd * 4.0;
        if (score > best_score) { best_score = score; best = v; }
    }
    return best;
}
