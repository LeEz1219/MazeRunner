#include "ai/MonsterMovement.hpp"
#include "ai/RadioPolicy.hpp"
#include <algorithm>

/// Choose the threat location from the withdrawing monster's own evidence.
int MonsterMovement::retreat_anchor(const Monster& m) const {
    if (terrain.walkable(m.last_seen) && (!m.hint.revision || m.last_seen_at >= m.clue_at)) return m.last_seen;
    return RadioPolicy{terrain, settings}.clue_anchor(m.hint);
}

/// Only follow paths on which every step increases corridor separation from the
/// evidence. Keep the actual path so two withdrawals can take different passages.
void MonsterMovement::plan_retreat(Monster& m, int anchor, const std::vector<Monster>& pack,
                  const std::vector<int>& reserved, bool primary_leg) {
    m.retreat_route.clear();
    m.target = m.withdrawal_goal = m.cell;
    if (!terrain.walkable(anchor)) return;
    auto from_clue = terrain.distance_field(anchor);
    const int start = (*from_clue)[m.cell];
    if (start == INF_DISTANCE) return;

    std::vector<int> unavailable = reserved;
    for (const auto& other : pack) if (other.id != m.id) {
        unavailable.push_back(other.cell);
        if (other.duty == PackDuty::Withdraw)
            unavailable.insert(unavailable.end(), other.retreat_route.begin(), other.retreat_route.end());
    }
    if (retreat_parent.size() != terrain.grid.size()) retreat_parent.assign(terrain.grid.size(), -1);
    std::vector<int> reached{m.cell};
    retreat_parent[m.cell] = m.cell;
    int best = m.cell;
    std::pair<int, int> best_rank{0, 0};
    for (std::size_t i = 0; i < reached.size(); ++i) {
        const int u = reached[i], depth = (*from_clue)[u] - start;
        if (depth == WITHDRAW_DISTANCE) continue;
        for (int v : terrain.adjacency[u]) {
            if (v < 0 || v == terrain.exit_cell || retreat_parent[v] >= 0 ||
                (*from_clue)[v] != (*from_clue)[u] + 1 || is_reserved(unavailable, v)) continue;
            retreat_parent[v] = u;
            reached.push_back(v);
            // Maximize separation first. On the lead's opening leg prefer open
            // corridors. On following legs, break ties away from the escape route.
            const int length = depth + 1;
            const int detour = length + (*terrain.exit_distances)[v] - (*terrain.exit_distances)[m.cell];
            const int lane = (primary_leg ? 0 : detour) - (terrain.dead_end_depth[v] ? 2 : 0);
            const std::pair<int, int> rank{length, lane};
            if (rank > best_rank) { best = v; best_rank = rank; }
        }
    }
    for (int v = best; v != m.cell; v = retreat_parent[v]) m.retreat_route.push_back(v);
    for (int v : reached) retreat_parent[v] = -1;
    m.target = m.withdrawal_goal = best;  // With no safe outward edge, hold here.
}

bool MonsterMovement::is_reserved(const std::vector<int>& reserved, int cell) {
    return std::find(reserved.begin(), reserved.end(), cell) != reserved.end();
}

/// Follow a shared reverse-distance field while respecting reserved cells.
/// If blocked, allow a temporary side/back step to make room at bottlenecks.
int MonsterMovement::choose_monster_step(Monster& m, const std::vector<Monster>& pack, const std::vector<int>& reserved) {
    if (m.duty == PackDuty::Withdraw) {
        const int anchor = retreat_anchor(m);
        // A newly heard clue or a blocked first step can invalidate a committed
        // path. Roll on at arrival only if there is a fresh legal outward step.
        bool replan = m.retreat_route.empty();
        if (!replan) {
            const int next = m.retreat_route.back();
            replan = is_reserved(reserved, next);
            if (!replan && terrain.walkable(anchor)) {
                auto distances = terrain.distance_field(anchor);
                replan = (*distances)[next] <= (*distances)[m.cell];
            }
        }
        if (replan) plan_retreat(m, anchor, pack, reserved);
        m.target = m.withdrawal_goal;
        if (m.retreat_route.empty()) return m.cell;
        const int next = m.retreat_route.back();
        m.retreat_route.pop_back();
        return next;
    }
    if (!terrain.walkable(m.target) || m.cell == m.target) return m.cell;
    auto distance = terrain.distance_field(m.target);
    int best = m.cell;
    double best_score = (*distance)[m.cell];
    if (m.blocked_turns >= 1) best_score += 3.0;
    for (int v : terrain.adjacency[m.cell]) {
        if (v < 0 || is_reserved(reserved, v) || (*distance)[v] == INF_DISTANCE) continue;
        double score = (*distance)[v] + 0.15 * std::count(m.recent_cells.begin(), m.recent_cells.end(), v);
        if (score < best_score) { best_score = score; best = v; }
    }
    return best;
}
