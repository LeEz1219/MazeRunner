#pragma once

#include "core/Types.hpp"
#include <iosfwd>
#include <stdexcept>
#include <string>

// Difficulty changes opposition and terrain, not the player's planning ability.
// All profiles share the same planner, director rules, and collision handling.
// hearing_cells is a budget in walkable corridor steps, widened on larger maps.
// search_ms is how long a monster sweeps the last clue area after losing the scent.
// cutters is how many hunters may be sent to a chokepoint between the clue and the exit.
// sight_cells lets a monster see the player down a straight open corridor (0 = never).
struct DifficultySettings {
    const char* name;
    int minimum_solutions, loop_density_percent;
    int monster_move_ms, hint_area_size, hint_interval_ms, scent_ms;
    int confinement_ms, relief_ms, padding_step, max_padding;
    int hearing_cells, hearing_per_100, search_ms, cutters, sight_cells;
    int report_area_size, report_interval_ms;  // Strategic radio, independent of local hearing.
};

/// Keep all balancing values together; scent memory is independent of move speed.
/// Escape-rate calibration uses 21x21/31x31 maps, five monsters, and a 60 s limit;
/// those aggregate targets are not guarantees for other sizes or monster counts.
constexpr DifficultySettings difficulty_settings(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Low:    return {"Low",    4, 225, 210, 9, 200, 420, 2500, 8000, 4, 16, 18, 10, 1500, 0, 0, 19, 3000};
        case Difficulty::Medium: return {"Medium", 2, 135, 148, 5,   0, 560, 4000, 6000, 4, 16, 18, 14, 2500, 1, 0, 17, 1800};
        case Difficulty::High:   return {"High",   2, 100, 126, 8,   0, 840, 6000, 4000, 2,  8, 28, 18, 3500, 2, 6, 11, 1000};
    }
    throw std::invalid_argument("Unknown difficulty.");
}

Difficulty parse_difficulty(std::string text);
Difficulty prompt_difficulty(std::istream& input, std::ostream& output);
const char* outcome_name(Outcome outcome);
