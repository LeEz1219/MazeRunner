#pragma once

#include "core/Difficulty.hpp"

int run_graphical(std::uint32_t seed, bool quiet = false, bool verbose = false,
                  Difficulty difficulty = Difficulty::Medium, bool fixed_seed = false);
