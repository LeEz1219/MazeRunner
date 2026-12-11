#include "cli/Simulation.hpp"
#include "core/Difficulty.hpp"
#include <iostream>
#include <random>
#include <stdexcept>

#ifndef MAZERUNNER_HEADLESS
#include "app/Desktop.hpp"
#endif

/// Dispatch normal play or deterministic simulation; report failures as exit code 1.
int main(int argc, char** argv) {
    try {
        if (argc >= 2 && std::string(argv[1]) == "--simulate") return run_simulation(argc, argv);
        if (argc == 2 && std::string(argv[1]) == "--help") {
            std::cout << MAZERUNNER_TITLE "\n  [--seed N] [--difficulty low|medium|high] [--verbose] [--quiet]\n"
                      << "  --simulate ROWS COLS MONSTERS SEED [LIMIT_MS] [--difficulty low|medium|high] [--verbose] [--quiet]\n"
                      << "Interactive play opens graphical setup; --difficulty preselects a card. No terminal input is required.\n"
                      << "Simulation defaults to Medium. Low offers more routes and earlier relief; High increases pursuit pressure.\n"
                      << "State logs are enabled by default; --verbose also logs every monster step.\n"
                      << "Stalker AI: one lead investigates. During Backstage a second hunter can withdraw if close pressure persists.\n"
                      << "RELIEF widens searches, spaces out reports, and releases interceptors while the solver is confined.\n"
                      << "Mouse/Tab/Enter: setup. WASD/arrows (hold to keep walking): move. G: auto-solve. Esc: pause. Q: quit. Wheel/+/-: zoom. Home: fit.\n";
            return 0;
        }
#ifndef MAZERUNNER_HEADLESS
        std::uint32_t seed = std::random_device{}();
        bool quiet = false, verbose = false, fixed_seed = false;
        Difficulty difficulty = Difficulty::Medium;
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--seed" && i + 1 < argc) {
                seed = static_cast<std::uint32_t>(parse_number(argv[++i], std::numeric_limits<std::uint32_t>::max()));
                fixed_seed = true;
            }
            else if (arg == "--difficulty") {
                if (i + 1 >= argc) throw std::runtime_error("--difficulty requires low, medium, or high.");
                difficulty = parse_difficulty(argv[++i]);
            }
            else if (arg == "--quiet") quiet = true;
            else if (arg == "--verbose") verbose = true;
            else throw std::runtime_error("Usage: mazerunnerV" MAZERUNNER_VERSION " [--seed N] [--difficulty low|medium|high] [--verbose] [--quiet]");
        }
        return run_graphical(seed, quiet, verbose, difficulty, fixed_seed);
#else
        throw std::runtime_error("Headless build: use --simulate ROWS COLS MONSTERS SEED [LIMIT_MS]");
#endif
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
