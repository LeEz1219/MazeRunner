#include "core/Difficulty.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>

/// Accept menu numbers or case-insensitive names, trimming surrounding whitespace.
Difficulty parse_difficulty(std::string text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) throw std::invalid_argument("Difficulty cannot be empty.");
    text = text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (text == "1" || text == "low") return Difficulty::Low;
    if (text == "2" || text == "medium") return Difficulty::Medium;
    if (text == "3" || text == "high") return Difficulty::High;
    throw std::invalid_argument("Choose 1/Low, 2/Medium, or 3/High.");
}

/// Prompt before maze generation. Enter selects Medium; invalid choices retry.
Difficulty prompt_difficulty(std::istream& input, std::ostream& output) {
    output << "Difficulty: 1 = Low | 2 = Medium | 3 = High\n";
    for (;;) {
        output << "Select difficulty [Enter = Medium]: " << std::flush;
        std::string line;
        if (!std::getline(input, line)) throw std::runtime_error("Difficulty input closed.");
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) return Difficulty::Medium;
        try { return parse_difficulty(line); }
        catch (const std::invalid_argument& e) { output << e.what() << '\n'; }
    }
}

/// Describe the current result consistently for graphical and headless sessions.
const char* outcome_name(Outcome outcome) {
    switch (outcome) {
        case Outcome::Won: return "ESCAPED";
        case Outcome::Caught: return "CAUGHT";
        default: return "RUNNING";
    }
}
