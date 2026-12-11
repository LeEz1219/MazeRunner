#pragma once

#include "ai/Monster.hpp"
#include <unordered_set>

// Only the director sees player motion samples. Monsters receive LocationHint.
struct DirectorState {
    struct Sample { Millis at; int cell; };
    std::deque<Sample> samples;
    Millis next_update = NEVER, relief_until = NEVER, recovered_since = NEVER;
    Millis last_report_at = -NEVER;
    LocationHint last_report;  // Shared radio memory, including for hunters using fresher local evidence.
    std::uint64_t reports = 0;
    int hint_padding = 0, relief_anchor = -1, relief_exit_distance = INF_DISTANCE;
    int menace = 0;
    bool backstage = false;
    int withdrawal_orders = 0;  // One primary and, if pressure persists, one support hunter.
    Millis quiet_until = 0;
    int withdrawal_episodes = 0, withdrawal_steps = 0, junction_scans = 0;
    // Clue IDs deduplicate asynchronous searches even when they finish out of order.
    std::array<std::unordered_set<std::uint64_t>, LESSON_COUNT> evidence;
    std::array<bool, LESSON_COUNT> lessons{};
    Millis next_lesson_at = NEVER;

    // Hysteresis is applied by the scheduler after this fixed-tick update.
    void integrate_pressure(int peak, int nearby, int separation);
};
