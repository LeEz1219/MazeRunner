#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/RadioPolicy.hpp"
#include "ai/Perception.hpp"
#include "ai/MonsterMovement.hpp"
#include "ai/PackCoordinator.hpp"

/// Measure proximity to known clues. A close pass contributes only on separation.
void Maze::pace_encounter() {
    int peak = 0, nearby = 0, separation = 0;
    bool visible_contact = false;
    bool retreat_active = false;
    const bool choosing_support = director.backstage && director.withdrawal_orders == 1;
    Monster* candidate = nullptr;
    int best = -1;
    for (auto& m : monsters) {
        if (m.duty == PackDuty::Withdraw) retreat_active = true;
        bool visual = m.sighted && Perception{terrain, settings, player}.sees_player(m);
        int pressure = 0;
        if (visual) { pressure = 16; visible_contact = true; }
        else if (m.state == MonsterState::Hunting && m.hint.revision && m.duty != PackDuty::Withdraw) {
            int anchor = RadioPolicy{terrain, settings}.clue_anchor(m.hint);
            int d = anchor < 0 ? 13 : terrain.local_field(anchor, 12)->at(m.cell);
            pressure = d <= 2 ? 12 : d <= 6 ? 8 : d <= 10 ? 3 : 0;
        }
        bool close = pressure >= 12;
        if (m.close_last_tick && !close) separation = 7;
        m.close_last_tick = close;
        peak = std::max(peak, pressure);
        nearby += pressure >= 8;
        m.pressure_ticks = !visual && pressure >= 8 ? std::min(2, m.pressure_ticks + 1) : 0;
        if (visual || m.duty == PackDuty::Withdraw || m.state == MonsterState::Patrolling) continue;
        if (choosing_support && m.pressure_ticks < 2) continue;
        // Keep the lead as the first choice. On later ticks only a second
        // hunter that has sustained pressure can qualify for a supporting retreat.
        int priority = pressure + (m.duty == PackDuty::Investigate ? 24 : 0);
        if (priority > best) { best = priority; candidate = &m; }
    }
    director.integrate_pressure(peak, nearby, separation);
    if (!director.backstage && director.menace >= MENACE_HIGH) {
        director.backstage = true;
        director.withdrawal_orders = 0;
        ++director.withdrawal_episodes;
        director.quiet_until = now + WITHDRAW_HOLD_MS;
        log_event("Director: BACKSTAGE starts | Menace " + std::to_string(director.menace));
        // Release blockers while the lead disengages; live sight keeps priority.
        for (auto& m : monsters) if (m.role == MonsterRole::Cutter) {
            m.role = MonsterRole::Chaser; m.role_until = NEVER; m.target = -1;
        }
    }
    if (!director.backstage) return;
    const bool quiet = now >= director.quiet_until && director.menace <= MENACE_LOW;
    if (candidate && (director.withdrawal_orders == 0 || (choosing_support && retreat_active && !quiet))) {
        auto& m = *candidate;
        m.sighted = false;
        set_duty(m, PackDuty::Withdraw, now);
        MonsterMovement{terrain, settings, retreat_parent}.plan_retreat(m, MonsterMovement{terrain, settings, retreat_parent}.retreat_anchor(m), monsters, {}, director.withdrawal_orders == 0);
        ++director.withdrawal_orders;
        log_event(monster_name(m) + ": WITHDRAWING to " + cell_label(m.target));
        coordinate_pack(monsters, terrain, director.backstage, now);
    }
    if (!quiet || (director.withdrawal_orders == 0 && visible_contact)) return;
    director.backstage = false;
    for (auto& m : monsters) if (m.duty == PackDuty::Withdraw) set_duty(m, PackDuty::Roam, now);
    coordinate_pack(monsters, terrain, director.backstage, now);
    log_event("Director: BACKSTAGE ends | Menace " + std::to_string(director.menace));
}

/// Sample confinement on a fixed simulation clock, independent of frame rate.
/// The profile's confinement window starts relief; persistent confinement widens
/// it again. A minimum hold and sustained escape prevent precision oscillation.
/// Choosing to stand still is not confinement: it already sheds scent, so idle
/// time is excluded from the window instead of being rewarded with wider clues.
/// The solver is trying to escape even when a tactical wait has open terrain.
void Maze::update_director() {
    if (director.next_update > now) return;
    director.next_update = now + DIRECTOR_TICK_MS;
    pace_encounter();
    unlock_lessons();
    if (idle_deadline == NEVER && !auto_solve) {
        director.samples.clear();
        director.samples.push_back({now, player});
        director.recovered_since = NEVER;
        return;
    }
    director.samples.push_back({now, player});
    while (director.samples.size() > 1 && director.samples[1].at <= now - settings.confinement_ms)
        director.samples.pop_front();
    if (monsters.empty() || director.samples.empty()) return;
    const int padding_limit = settings.max_padding;
    Point low = terrain.point(player), high = low;
    std::vector<int> unique;
    for (const auto& sample : director.samples) {
        Point p = terrain.point(sample.cell);
        low.r = std::min(low.r, p.r); low.c = std::min(low.c, p.c);
        high.r = std::max(high.r, p.r); high.c = std::max(high.c, p.c);
        if (std::find(unique.begin(), unique.end(), sample.cell) == unique.end()) unique.push_back(sample.cell);
    }
    bool full_window = now - director.samples.front().at >= settings.confinement_ms;
    bool local_loop = unique.size() <= 12 && high.r - low.r <= 8 && high.c - low.c <= 8;
    // Longer repeated detours can span several corridors. Lack of novel cells
    // or exit progress catches those loops even when the bounding box is larger.
    bool repeated_detours = auto_solve && now - navigation_progress_at >= settings.confinement_ms;
    bool confined = full_window && (local_loop || repeated_detours);
    if (!director.hint_padding) {
        if (!confined || padding_limit == 0) return;
        director.relief_anchor = player;
        director.relief_exit_distance = (*terrain.exit_distances)[player];
        director.relief_until = now + settings.relief_ms;
        director.recovered_since = NEVER;
        set_director_precision(std::min(settings.padding_step, padding_limit),
                               "RELIEF started; player confined, widening monster search areas");
        return;
    }
    bool escaped_area = (*terrain.exit_distances)[player] <= director.relief_exit_distance - 6 ||
                        terrain.manhattan(player, director.relief_anchor) >= 6;
    // Use the most recent solver observation. A frame may have refreshed the display
    // between the last automatic action and this director tick.
    const bool exit_route_open = !auto_solve || route_open_at_action;
    if (!confined && escaped_area && exit_route_open) {
        if (director.recovered_since == NEVER) director.recovered_since = now;
    } else director.recovered_since = NEVER;
    if (now >= director.relief_until && director.recovered_since != NEVER &&
        now - director.recovered_since >= DIRECTOR_RECOVERY_MS) {
        set_director_precision(0, "NORMAL precision restored after sustained escape from confinement");
        director.relief_until = director.recovered_since = NEVER;
    } else if (now >= director.relief_until && confined) {
        director.relief_until = now + settings.relief_ms;
        if (director.hint_padding < padding_limit)
            set_director_precision(std::min(director.hint_padding + settings.padding_step, padding_limit),
                                   "RELIEF increased; confinement persists");
        // At maximum uncertainty, retain the broad clue without repeatedly
        // discarding targets that are already taking monsters away.
    }
}

void DirectorState::integrate_pressure(int peak, int nearby, int separation) {
    const int gain = peak + (nearby > 1 ? 2 : 0) + separation + (hint_padding && peak ? 2 : 0);
    menace = std::clamp(menace + gain - (backstage ? 19 : 5), 0, 100);
}
