#pragma once

#include <cstdint>
#include <string>

std::uint64_t parse_number(const std::string& text, std::uint64_t maximum);
int run_simulation(int argc, char** argv);
