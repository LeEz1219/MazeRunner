#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/Perception.hpp"
#include "ai/PackCoordinator.hpp"
#include "ai/RadioPolicy.hpp"

/// Earliest deadline for a scent, a search sweep, or an interceptor assignment.
Millis Maze::next_monster_state_change() const {
    Millis event = NEVER;
    for (const auto& m : monsters) {
        if (m.state == MonsterState::Hunting) event = std::min(event, m.scent_until);
        else if (m.state == MonsterState::Searching) event = std::min(event, m.search_until);
        if (m.role == MonsterRole::Cutter) event = std::min(event, m.role_until);
    }
    return event;
}

/// A monster that stops hearing the player sweeps the last clue area for the
/// profile's search time before roaming again. Standing still is not immunity.
void Maze::expire_monster_states() {
    bool jobs_changed = false;
    if (idle_deadline != NEVER && now >= idle_deadline) {
        idle_deadline = NEVER;
        log_event("Player stopped moving for " + std::to_string(settings.scent_ms) + " ms | Scent fading.");
    }
    for (auto& m : monsters) {
        if (m.role == MonsterRole::Cutter && now >= m.role_until) {
            jobs_changed = true;
            m.role = MonsterRole::Chaser;
            m.role_until = NEVER;
            m.target = -1;
        }
        if (m.state == MonsterState::Hunting && now >= m.scent_until) {
            jobs_changed = true;
            const Millis last_contact = m.scent_until - settings.scent_ms;
            if (m.heard_this_hunt && m.heading_streak >= 2) note_evidence(CorridorHeading, m.hint.revision);
            m.lost_clue_revision = m.heard_this_hunt ? m.hint.revision : 0;
            m.inspected_alcove = false;
            clear_heard_route(m);
            m.scent_until = NEVER; m.sighted = false;
            m.role = MonsterRole::Chaser; m.role_until = NEVER;
            m.target = -1; m.blocked_turns = 0; m.planned_revision = 0; m.next_replan = now;
            // A hunter also received the broadcast. Once its scent expires it
            // can use a newer, still-live report; this never restarts a hunt.
            const bool use_radio = director.last_report.revision && director.last_report_at > last_contact &&
                                   now - director.last_report_at < settings.search_ms;
            if (use_radio) { m.lost_clue_revision = 0; m.hint = director.last_report; m.clue_at = director.last_report_at; }
            if (settings.search_ms > 0 && (m.hint.revision || m.last_seen_at >= last_contact)) {
                m.state = MonsterState::Searching;
                m.search_until = (use_radio ? director.last_report_at : now) + settings.search_ms;
                log_event(monster_name(m) + ": Lost the scent, switching HUNTING -> SEARCHING " +
                          (use_radio ? "the last radio sector." : "the last clue area."));
            } else {
                m.state = MonsterState::Patrolling; m.hint = {};
                log_event(monster_name(m) + ": Player idle, switching HUNTING -> ROAMING.");
            }
        } else if (m.state == MonsterState::Searching && now >= m.search_until) {
            jobs_changed = true;
            if (m.inspected_alcove) note_evidence(AlcoveSweep, m.lost_clue_revision);
            m.lost_clue_revision = 0;
            if (m.duty != PackDuty::Withdraw) {
                set_duty(m, PackDuty::Roam, now);
                if (director.lessons[DoubleBack] && terrain.walkable(m.last_junction)) {
                    m.return_junction = m.last_junction; m.departure_steps = 3;
                    log_event(monster_name(m) + ": Double-back check at " + cell_label(m.return_junction));
                }
            }
            m.last_seen = -1; m.last_seen_at = -NEVER;
            m.inspected.clear();
            m.recent_looks = {};
            m.state = MonsterState::Patrolling; m.search_until = NEVER;
            m.hint = {}; m.target = -1; m.blocked_turns = 0; m.planned_revision = 0; m.next_replan = now;
            log_event(monster_name(m) + ": Search found nothing, switching SEARCHING -> ROAMING.");
        }
    }
    if (jobs_changed) coordinate_pack(monsters, terrain, director.backstage, now);
}
