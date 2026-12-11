#include "cli/Simulation.hpp"
#include "simulation/Maze.hpp"
#include <chrono>
#include <iomanip>
#include <stdexcept>

/// Parse a nonnegative integer completely, rejecting signs and trailing characters.
std::uint64_t parse_number(const std::string& text, std::uint64_t maximum) {
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos)
        throw std::runtime_error("Expected an unsigned integer: " + text);
    std::size_t consumed = 0;
    unsigned long long value = 0;
    try { value = std::stoull(text, &consumed); }
    catch (const std::out_of_range&) { throw std::runtime_error("Number out of range: " + text); }
    if (consumed != text.size() || value > maximum) throw std::runtime_error("Number out of range: " + text);
    return value;
}

/// Run the exact game simulation without graphics for reproducible AI experiments.
int run_simulation(int argc, char** argv) {
    if (argc < 6)
        throw std::runtime_error("Usage: --simulate ROWS COLS MONSTERS SEED [LIMIT_MS] [--difficulty low|medium|high] [--quiet] [--verbose]");
    int rows = static_cast<int>(parse_number(argv[2], MAX_MAZE_DIMENSION));
    int cols = static_cast<int>(parse_number(argv[3], MAX_MAZE_DIMENSION));
    int count = static_cast<int>(parse_number(argv[4], MAX_MONSTERS));
    auto seed = static_cast<std::uint32_t>(parse_number(argv[5], std::numeric_limits<std::uint32_t>::max()));
    Millis limit = 120000;
    Difficulty difficulty = Difficulty::Medium;
    bool quiet = false, verbose = false, limit_set = false;
    for (int i = 6; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--quiet") quiet = true;
        else if (arg == "--verbose") verbose = true;
        else if (arg == "--difficulty") {
            if (i + 1 >= argc) throw std::runtime_error("--difficulty requires low, medium, or high.");
            difficulty = parse_difficulty(argv[++i]);
        } else if (!limit_set && arg.find_first_not_of("0123456789") == std::string::npos) {
            limit = static_cast<Millis>(parse_number(arg, 3600000)); limit_set = true;
        }
        else throw std::runtime_error("Unrecognized simulation argument: " + arg);
    }
    Maze maze(rows, cols, seed, quiet ? nullptr : &std::cout, difficulty);
    maze.verbose_logs = verbose;
    maze.generate(count);
    if (!quiet) std::cout << maze.configuration_summary() << '\n';
    maze.set_auto_solve(true);
    auto start = std::chrono::steady_clock::now();
    maze.advance_to(limit);
    double compute_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::cout << MAZERUNNER_TITLE " | difficulty=" << maze.settings.name << " | seed=" << seed << " | " << maze.terrain.rows << 'x' << maze.terrain.cols
              << " | monsters=" << maze.monsters.size() << " | " << outcome_name(maze.outcome)
              << " | simulation_ms=" << maze.elapsed_ms << " | auto_steps=" << maze.automatic_steps
              << " | withdrawals=" << maze.withdrawal_episodes() << " | withdrawal_steps=" << maze.withdrawal_steps()
              << " | junction_scans=" << maze.junction_scans()
              << " | compute_ms=" << std::fixed << std::setprecision(2) << compute_ms << '\n';
    // A caught player is a valid experiment result, not a process failure.
    return 0;
}
