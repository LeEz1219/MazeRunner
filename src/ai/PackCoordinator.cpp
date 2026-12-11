#include "ai/PackCoordinator.hpp"

/// Change jobs once. A first-hand sighting and an assigned cutter keep their target.
void set_duty(Monster& m, PackDuty duty, Millis now) {
    if (m.duty == duty) return;
    if (m.duty == PackDuty::Withdraw) {
        m.retreat_route.clear();
        m.withdrawal_goal = -1;
    }
    m.duty = duty;
    if (duty == PackDuty::Withdraw) m.lost_clue_revision = 0;
    m.return_junction = -1;
    if (!m.sighted && m.role != MonsterRole::Cutter) {
        m.target = -1; m.next_replan = now; m.blocked_turns = 0;
    }
}

/// Rank informed monsters by their own clue; retain the current lead on equal evidence.
void coordinate_pack(std::vector<Monster>& monsters, const MazeGraph& terrain, bool backstage, Millis now) {
    Monster* lead = nullptr;
    int best = INF_DISTANCE;
    for (auto& m : monsters) {
        if (backstage || (!m.hint.revision && m.last_seen < 0) || m.state == MonsterState::Patrolling ||
            m.role == MonsterRole::Cutter || m.duty == PackDuty::Withdraw || m.sighted) continue;
        int score = (m.state == MonsterState::Hunting ? 0 : 10000) +
                    (m.duty == PackDuty::Investigate ? 0 : 2000) +
                    terrain.manhattan(m.cell, m.hint.revision ? terrain.id(m.hint.center()) : m.last_seen);
        if (score < best) { best = score; lead = &m; }
    }
    for (auto& m : monsters) {
        if (m.duty == PackDuty::Withdraw || m.sighted) continue;
        if (m.state == MonsterState::Patrolling || (!m.hint.revision && m.last_seen < 0)) set_duty(m, PackDuty::Roam, now);
        else set_duty(m, &m == lead ? PackDuty::Investigate : PackDuty::Perimeter, now);
    }
}
