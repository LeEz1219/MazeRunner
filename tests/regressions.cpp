#include "Tests.hpp"
#include "ai/RadioPolicy.hpp"
#include <string_view>

void run_radio() {
    // Sector privacy also applies to map-wide guidance on the largest boards.
    for (int size : {31, 33, 63, 101, 501}) {
        const MazeGraph map(size, size);
        for (auto difficulty : {Difficulty::Low, Difficulty::Medium, Difficulty::High}) {
            const auto profile = difficulty_settings(difficulty);
            const RadioPolicy policy{map, profile};
            for (int padding : {0, profile.padding_step, profile.max_padding}) {
                const int width = policy.radio_sector_size();
                for (int row = 0; row < size; ++row) {
                    const auto a = policy.make_location_hint(map.id({row, 0}), width, 1, padding);
                    const auto b = policy.make_location_hint(map.id({row, 1}), width, 1, padding);
                    require(a.contains({row, 0}) && a.contains({row, 1}), "radio contains both locations");
                    require(a.min_row == b.min_row && a.max_row == b.max_row &&
                            a.min_col == b.min_col && a.max_col == b.max_col,
                            "the same sector conceals different exact positions");
                    require(a.max_row > a.min_row && a.max_col > a.min_col, "no single-cell reports");
                }
            }
        }
    }
}

int main(int argc, char** argv) {
    const struct Suite { std::string_view name; void (*run)(); } suites[] = {
        {"feedback", run_feedback},
        {"director", run_director},
        {"difficulty", run_difficulty},
        {"visual", run_visual},
        {"v542", run_v542},
        {"v543a", run_v543a},
        {"stalker", run_stalker},
        {"ui", run_ui},
        {"radio", run_radio},
    };
    if (argc > 2) return 2;
    bool found = false;
    for (const auto& suite : suites) {
        if (argc == 2 && suite.name != argv[1]) continue;
        found = true;
        const int start = checks;
        try {
            suite.run();
            std::cout << "PASS " << suite.name << " (" << checks - start << " checks)\n";
        } catch (const std::exception& error) {
            std::cerr << suite.name << " " << error.what() << '\n';
            return 1;
        }
    }
    if (!found) std::cerr << "Unknown suite\n";
    return found ? 0 : 2;
}
