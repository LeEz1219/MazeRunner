#include "ai/Perception.hpp"
#include <algorithm>

/// A monster sees the player down a straight open corridor within sight_cells.
/// A charge keeps tracking at close range; a first sighting needs SIGHT_MIN_CELLS.
bool Perception::sees_player(const Monster& m) const {
    return line_of_sight(m.cell, player, m.sighted ? 1 : SIGHT_MIN_CELLS);
}

bool Perception::line_of_sight(int from, int to, int min_cells) const {
    if (settings.sight_cells <= 0 || !terrain.walkable(from) || !terrain.walkable(to)) return false;
    Point a = terrain.point(from), b = terrain.point(to);
    if (a.r != b.r && a.c != b.c) return false;
    int distance = std::abs(a.r - b.r) + std::abs(a.c - b.c);
    // A first sighting works at a distance; at close quarters monsters rely on
    // hearing, otherwise every adjacent monster would become an instant capture.
    if (distance < std::max(1, min_cells) || distance > settings.sight_cells) return false;
    int dr = (b.r > a.r) - (b.r < a.r), dc = (b.c > a.c) - (b.c < a.c);
    for (int k = 1; k < distance; ++k) if (!terrain.walkable(terrain.id({a.r + dr * k, a.c + dc * k}))) return false;
    return true;
}

Perception::Sight Perception::sight_check(Monster& m, Millis at) const {
    if (!sees_player(m)) { m.glimpses = 0; return Sight::None; }
    if (!m.sighted && ++m.glimpses < SIGHT_NOTICE_TICKS) {
        Point a = terrain.point(m.cell), b = terrain.point(player);
        m.gaze = a.r == b.r ? (b.c < a.c ? 2 : 3) : (b.r < a.r ? 0 : 1);
        m.scan_until = at + move_period(m, settings);
        return Sight::Noticing;
    }
    m.glimpses = 0;
    return Sight::Charge;
}

/// Milliseconds until this monster's next move, from its current intent.
int move_period(const Monster& m, const DifficultySettings& settings) {
    const int percent = m.sighted ? CHARGE_PACE_PERCENT
                      : m.state == MonsterState::Hunting ? 100
                      : m.state == MonsterState::Searching ? SEARCH_PACE_PERCENT : PATROL_PACE_PERCENT;
    return std::max(1, settings.monster_move_ms * percent / 100);
}
bool recently_inspected(const Monster& m, int v, Millis at) {
    for (const auto& step : m.inspected)
        if (step.cell == v && at - step.at < INSPECTION_MEMORY_MS) return true;
    return false;
}
