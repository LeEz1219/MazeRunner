#pragma once

#include "core/Types.hpp"
#include <array>
#include <deque>
#include <utility>
#include <vector>

// Fixed map regions conceal the exact position: the rectangle is not centered on
// the player. Hunting decisions receive only these bounds and a movement revision.
struct LocationHint {
    int min_row = -1, max_row = -1, min_col = -1, max_col = -1;
    std::uint64_t revision = 0;
    Point center() const {
        return {(min_row + max_row) / 2, (min_col + max_col) / 2};
    }
    /// Test whether a grid coordinate lies inside this approximate location area.
    bool contains(Point p) const {
        return revision != 0 && p.r >= min_row && p.r <= max_row &&
               p.c >= min_col && p.c <= max_col;
    }
};

// A radio report starts an area search. Local hearing and High corridor sight
// start a hunt. Each monster's scent clock is independent of the radio.
struct Monster {
    int id = 0;
    int cell = -1;
    MonsterState state = MonsterState::Patrolling;
    MonsterRole role = MonsterRole::Chaser;
    LocationHint hint;
    Millis next_move = 0;
    Millis next_replan = 0;
    Millis scent_until = NEVER, search_until = NEVER, role_until = NEVER;
    Millis last_moved_at = 0;
    std::uint64_t planned_revision = 0;
    int target = -1;
    int blocked_turns = 0;
    bool sighted = false;
    int glimpses = 0;  // Consecutive moves with the player in view before a charge.
    std::deque<int> recent_cells;
    PackDuty duty = PackDuty::Roam;
    int withdrawal_goal = -1, last_junction = -1, return_junction = -1;
    std::vector<int> retreat_route;  // Next step at the back; shared with forecasts by value.
    int pressure_ticks = 0;  // Consecutive director ticks of close, nonvisual hunting.
    int departure_steps = 0, scanned_junction = -1, gaze = -1;
    Millis scan_until = 0, clue_at = 0, last_seen_at = -NEVER;
    int last_seen = -1;
    struct Inspection { int cell; Millis at; };
    std::vector<Inspection> inspected;
    struct Look { int junction = -1, arm = -1; Millis at = -NEVER; };
    std::array<Look, 4> recent_looks{};  // Turning toward an arm does not clear its cells.
    // Only delivered footstep sectors and this monster's own contact losses feed habits.
    // A failed local search can credit only the audible clue it actually inspected.
    std::uint64_t lost_clue_revision = 0;
    bool inspected_alcove = false;
    int heard_sector = -1, heading = -1, heading_streak = 0;
    bool heard_this_hunt = false, close_last_tick = false;
    std::vector<std::pair<int, Millis>> heard_sectors;  // Recent audible sectors and when each was left.
};
