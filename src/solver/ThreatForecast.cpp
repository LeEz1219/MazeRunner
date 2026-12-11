#include "simulation/Maze.hpp"
#include <algorithm>
#include "ai/MonsterMovement.hpp"
#include "ai/Perception.hpp"
#include "ai/PackCoordinator.hpp"

/// Roll out cached intentions at actual deadlines using the same reservation
/// rules. Also retain conservative reachability fields for uncertain behavior.
/// Distances are bounded around each monster; far cells get a lower bound.
Forecast Maze::forecast_monsters(int horizon) {
    Forecast forecast;
    forecast.horizon = std::clamp(horizon, 1, AUTO_HORIZON_MAX);
    forecast.positions.resize(static_cast<std::size_t>(forecast.horizon) + 1);
    forecast.fastest_step_ms = settings.sight_cells > 0
        ? std::max(1, settings.monster_move_ms * CHARGE_PACE_PERCENT / 100) : settings.monster_move_ms;
    std::vector<Monster> predicted = monsters;
    for (const auto& m : monsters) {
        forecast.distances.push_back(terrain.local_field(m.cell));
        forecast.first_move_delay.push_back(std::max<Millis>(0, m.next_move - now));
        forecast.positions[0].push_back(m.cell);
    }
    std::size_t rotation = priority_rotation;
    std::vector<int> reserved;
    for (int depth = 1; depth <= forecast.horizon; ++depth) {
        Millis boundary = now + depth * AUTO_SOLVE_SPEED_MS;
        while (!predicted.empty()) {
            Millis event = NEVER;
            for (const auto& m : predicted) event = std::min(event, m.next_move);
            if (event > boundary) break;
            reserved.clear();
            for (const auto& m : predicted) reserved.push_back(m.cell);
            for (std::size_t k = 0; k < predicted.size(); ++k) {
                auto& m = predicted[(rotation + k) % predicted.size()];
                if (m.next_move != event) continue;
                // Apply the same corridor-sight rule as the game, including the
                // notice beat: a monster that keeps seeing the player charges it.
                const Perception::Sight sight = Perception{terrain, settings, player}.sight_check(m, event);
                if (sight == Perception::Sight::Noticing) { m.next_move += move_period(m, settings); continue; }
                const bool visual = sight == Perception::Sight::Charge;
                if (visual) {
                    m.target = player; m.state = MonsterState::Hunting; m.sighted = true;
                    set_duty(m, PackDuty::Roam, now);
                }
                m.next_move += move_period(m, settings);  // Live play commits this deadline before crossing a corner.
                if (!visual && scan_junction(m, event, false)) continue;
                int next = MonsterMovement{terrain, settings, retreat_parent}.choose_monster_step(m, predicted, reserved);
                if (next != m.cell) {
                    remember(m.recent_cells, m.cell, 12);
                    m.cell = next; reserved.push_back(next); m.blocked_turns = 0;
                    m.scanned_junction = -1;
                    if (m.state == MonsterState::Searching) inspect_cell(m, next, event);
                    if (m.sighted && m.cell == m.target) { if (Perception{terrain, settings, player}.sees_player(m)) m.target = player; else m.sighted = false; }
                } else if (m.cell != m.target) ++m.blocked_turns;
            }
            rotation = (rotation + 1) % predicted.size();
        }
        for (const auto& m : predicted) forecast.positions[depth].push_back(m.cell);
    }
    return forecast;
}
