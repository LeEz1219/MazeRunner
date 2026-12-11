#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/RadioPolicy.hpp"
#include <unordered_set>

/// Credit each source clue once, even if several listeners finish a search at different times.
void Maze::note_evidence(Lesson lesson, std::uint64_t revision) {
    if (revision && !director.lessons[lesson]) director.evidence[lesson].insert(revision);
}

/// Unlock at most one lesson per LESSON_SPACING_MS: the best-evidenced pending one.
void Maze::unlock_lessons() {
    if (now < director.next_lesson_at) return;
    int best = -1;
    for (int k = 0; k < LESSON_COUNT; ++k)
        if (!director.lessons[k] && director.evidence[k].size() >= LESSON_EVIDENCE &&
            (best < 0 || director.evidence[k].size() > director.evidence[best].size())) best = k;
    if (best < 0) return;
    director.lessons[best] = true;
    director.next_lesson_at = now + LESSON_SPACING_MS;
    static constexpr const char* names[LESSON_COUNT] = {
        "checking dead ends", "heading you off", "waiting at junctions", "doubling back"};
    log_event(std::string("Pack learned: ") + names[best] + " after " +
              std::to_string(director.evidence[best].size()) + " observations.");
}

/// Drop the acoustic sequence when its hunt ends or its spatial precision changes.
void Maze::clear_heard_route(Monster& m) {
    m.heard_this_hunt = false;
    m.heard_sector = m.heading = -1;
    m.heading_streak = 0;
    m.heard_sectors.clear();
}

/// Test whether the ordered sector observations admit a closed walk on the real terrain.
/// Each boundary can be crossed only forward, preventing a tree corridor from faking a loop.
bool Maze::sector_circuit(const Monster& m, const LocationHint& hint) const {
    const int first = RadioPolicy{terrain, settings}.sector_center(hint);
    std::vector<int> order{m.heard_sector};
    for (auto it = m.heard_sectors.rbegin(); it != m.heard_sectors.rend(); ++it) {
        if (std::find(order.begin(), order.end(), it->first) != order.end()) return false;
        order.push_back(it->first);
        if (it->first == first) {
            if (order.size() < 3 || now - it->second < LOOP_RETURN_MS) return false;
            break;
        }
    }
    if (order.back() != first) return false;
    std::reverse(order.begin(), order.end());
    auto sector_of = [&](int v) {
        return RadioPolicy{terrain, settings}.sector_center(RadioPolicy{terrain, settings}.make_location_hint(v, settings.hint_area_size, 1, director.hint_padding));
    };
    // Start at a physical crossing from the last sector back into the first.
    for (int row = hint.min_row; row <= hint.max_row; ++row) {
        for (int col = hint.min_col; col <= hint.max_col; ++col) {
            const int start = terrain.id({row,col});
            if (!terrain.walkable(start) || sector_of(start) != first) continue;
            const auto& arms = terrain.adjacency[start];
            if (std::none_of(arms.begin(), arms.end(), [&](int v) {
                    return v >= 0 && sector_of(v) == order.back();
                })) continue;
            std::unordered_set<int> visited{start};
            std::vector<std::pair<int, std::size_t>> queue{{start,0}};
            for (std::size_t i = 0; i < queue.size(); ++i) {
                const auto [cell, stage] = queue[i];
                for (int v : terrain.adjacency[cell]) {
                    if (v < 0) continue;
                    if (stage + 1 == order.size() && v == start) return true;
                    if (visited.count(v)) continue;
                    const int sector = sector_of(v);
                    std::size_t next = stage;
                    if (sector != order[stage]) {
                        if (++next == order.size() || sector != order[next]) continue;
                    }
                    visited.insert(v);
                    queue.emplace_back(v, next);
                }
            }
        }
    }
    return false;
}

/// Count departures and returns between distinct audible sectors, once per transition.
void Maze::observe_footstep(Monster& m, const LocationHint& hint) {
    bool continuous = m.heard_this_hunt;
    m.heard_this_hunt = true;
    const int sector = RadioPolicy{terrain, settings}.sector_center(hint);
    if (sector == m.heard_sector) return;
    if (continuous && m.heard_sector >= 0) {
        Point a = terrain.point(m.heard_sector), b = terrain.point(sector);
        int dir = a.r == b.r ? (b.c < a.c ? 2 : 3) : a.c == b.c ? (b.r < a.r ? 0 : 1) : -1;
        // A U-turn after a sustained heading, not jitter across a sector edge.
        if (dir >= 0 && m.heading_streak >= 2 && dir == (m.heading ^ 1)) note_evidence(DoubleBack, hint.revision);
        m.heading_streak = dir >= 0 && m.heading == dir ? std::min(2, m.heading_streak + 1) : 1;
        m.heading = dir;
    }
    if (continuous && !director.lessons[JunctionAmbush] && sector_circuit(m, hint))
        note_evidence(JunctionAmbush, hint.revision);
    if (m.heard_sector >= 0) {
        if (m.heard_sectors.size() == 6) m.heard_sectors.erase(m.heard_sectors.begin());
        m.heard_sectors.push_back({m.heard_sector, now});
    }
    m.heard_sector = sector;
}
