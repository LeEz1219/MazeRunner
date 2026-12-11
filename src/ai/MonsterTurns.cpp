#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/Perception.hpp"
#include "ai/MonsterMovement.hpp"
#include "ai/PackCoordinator.hpp"

/// Process only due monsters. Snapshot occupancy and rotating priority reserve
/// destinations, prevent stacking/swaps, and avoid a fixed winner at bottlenecks.
void Maze::update_monsters() {
    if (outcome != Outcome::Playing || monsters.empty() || !timer_started) return;
    bool any_due = false;
    for (const auto& m : monsters) if (m.next_move <= now) any_due = true;
    if (!any_due) return;
    std::vector<int> reserved;
    reserved.reserve(monsters.size() * 2);
    for (const auto& m : monsters) reserved.push_back(m.cell);
    const std::size_t n = monsters.size();
    for (std::size_t k = 0; k < n; ++k) {
        Monster& m = monsters[(priority_rotation + k) % n];
        if (m.next_move > now) continue;
        // Every monster, hunters included, can see. A fresh sighting first costs a
        // move spent stopping and turning to look; a charge keeps tracking.
        const Perception::Sight sight = Perception{terrain, settings, player}.sight_check(m, now);
        if (sight == Perception::Sight::Noticing) {
            m.next_move = now + move_period(m, settings);
            log_event(monster_name(m) + ": NOTICED movement from " + cell_label(m.cell) + "; turning to look.");
            continue;
        }
        if (sight == Perception::Sight::Charge) {
            m.lost_clue_revision = 0;
            if (!m.sighted)
                log_event(monster_name(m) + ": SPOTTED the player down a corridor; charging.");
            if (m.state != MonsterState::Hunting) { m.state = MonsterState::Hunting; m.search_until = NEVER; }
            m.sighted = true; m.role = MonsterRole::Chaser; m.role_until = NEVER;
            set_duty(m, PackDuty::Roam, now);
            m.return_junction = -1;
            m.last_seen = player; m.last_seen_at = now;
            m.scan_until = 0;
            m.scent_until = std::max(m.scent_until == NEVER ? Millis(0) : m.scent_until, now + settings.scent_ms);
            m.target = player; m.planned_revision = m.hint.revision; m.next_replan = now + MONSTER_REPLAN_MS;
        }
        m.next_move = now + move_period(m, settings);
        if (scan_junction(m, now, true)) { ++director.junction_scans; continue; }
        // Movement hints survive across frames until this particular monster acts.
        const bool needs_target = m.target < 0 || m.planned_revision != m.hint.revision ||
                                  now >= m.next_replan || m.blocked_turns >= 2 || m.cell == m.target;
        if (m.duty != PackDuty::Withdraw && needs_target) {
            int previous_target = m.target;
            m.target = MonsterAI{terrain, settings, monsters, director.lessons, search, rng, now}.choose_target(m);
            m.planned_revision = m.hint.revision;
            m.next_replan = now + MONSTER_REPLAN_MS;
            if (m.target != previous_target)
                log_event(monster_name(m) + " | " +
                          (m.sighted ? "CHASING last seen " :
                           m.role == MonsterRole::Cutter ? "INTERCEPT point " :
                           m.state == MonsterState::Hunting ? "HUNTING area target " :
                           m.state == MonsterState::Searching ? "SEARCHING area target " : "ROAMING waypoint ") +
                          cell_label(m.target) + " | From " + cell_label(m.cell));
        }
        int next = MonsterMovement{terrain, settings, retreat_parent}.choose_monster_step(m, monsters, reserved);
        if (next != m.cell) {
            if (verbose_logs)
                log_event(monster_name(m) + ": " + cell_label(m.cell) + " -> " + cell_label(next));
            remember(m.recent_cells, m.cell, 12);
            m.cell = next; reserved.push_back(next); m.blocked_turns = 0;
            if (m.duty == PackDuty::Withdraw) ++director.withdrawal_steps;
            m.scanned_junction = -1;
            if (terrain.degrees[next] >= 3) m.last_junction = next;
            if (m.state == MonsterState::Searching) inspect_cell(m, next, now);
            if (m.return_junction >= 0) {
                if (m.departure_steps > 0 && --m.departure_steps == 0) { m.target = -1; m.next_replan = now; }
                else if (!m.departure_steps && next == m.return_junction) m.return_junction = -1;
            }
            m.last_moved_at = now;
            mark_region(next);
            overlay_dirty = true;
            if (m.sighted && m.cell == m.target) {
                // Rounding the corner where the player was last seen: if they are in
                // view from here the charge carries on; otherwise the hunt resumes.
                if (Perception{terrain, settings, player}.sees_player(m)) {
                    m.target = player; m.last_seen = player; m.last_seen_at = now;
                    m.scent_until = std::max(m.scent_until == NEVER ? Millis(0) : m.scent_until, now + settings.scent_ms);
                } else m.sighted = false;
            }
        } else if (m.cell != m.target) {
            ++m.blocked_turns;
            if (m.blocked_turns == 1 || verbose_logs)
                log_event(monster_name(m) + ": Movement blocked at " + cell_label(m.cell));
        }
        check_outcome();
        if (outcome != Outcome::Playing) break;
    }
    priority_rotation = (priority_rotation + 1) % n;
    // advance_to() refreshes the overlay once per frame; doing it per monster
    // event rebuilt whole-grid guidance several times per player action.
}
