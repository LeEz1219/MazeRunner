// One process per case. The comparison driver supplies the frozen legacy header
// or links this file against the same simulation library as the current game.
#include "simulation/Maze.hpp"
#include <iostream>
#include <sstream>
#include <string>

// Hash logical values only, never object padding, addresses or wall time.
struct Digest {
    std::uint64_t value = 14695981039346656037ULL;

    template<class... T> void add(T... fields) {
        ((value = (value ^ static_cast<std::uint64_t>(fields)) * 1099511628211ULL), ...);
    }
};

int main(int argc, char** argv) {
    if (argc != 7) return 2;
    std::ostringstream events;
    Maze game(std::stoi(argv[1]), std::stoi(argv[2]), std::stoul(argv[4]),
              &events, parse_difficulty(argv[5]));
    const Millis limit = std::stoll(argv[6]);
    game.verbose_logs = true;
    game.generate(std::stoi(argv[3]));
    Digest terrain, actors, decisions, director, log;
#ifdef REPLAY_V544
    for (char c : game.grid) terrain.add(c);
#else
    for (char c : game.terrain.grid) terrain.add(c);
#endif
    auto sample = [&] {
        actors.add(game.now, game.player, game.outcome, game.automatic_steps);
        for (const auto& m : game.monsters) {
            actors.add(m.id, m.cell, m.next_move, m.state, m.target, m.role, m.duty,
                       m.scent_until, m.search_until, m.last_seen, m.sighted, m.glimpses,
                       m.hint.min_row, m.hint.max_row, m.hint.min_col, m.hint.max_col,
                       m.hint.revision, m.withdrawal_goal, m.gaze, m.scan_until);
        }
        director.add(game.menace(), game.withdrawing(), game.director_reports(),
                     game.director_hint_width(), game.withdrawal_episodes(),
                     game.withdrawal_steps(), game.junction_scans());
        for (int i = 0; i < LESSON_COUNT; ++i)
            director.add(game.pack_learned(Lesson(i)), game.lesson_evidence(Lesson(i)));
        decisions.add(game.player, game.auto_recovery_target(), game.overlay_avoids_monsters,
                      game.solution_overlay.size());
        for (Point p : game.solution_overlay) decisions.add(p.r, p.c);
    };
    sample();
    game.set_auto_solve(true);
    for (Millis t = 0; t < limit && game.outcome == Outcome::Playing; t += AUTO_SOLVE_SPEED_MS) {
        game.advance_to(std::min(t + AUTO_SOLVE_SPEED_MS, limit));
        sample();
    }
    for (unsigned char c : events.str()) log.add(c);
    std::cout << outcome_name(game.outcome) << ' ' << game.elapsed_ms << ' '
              << game.automatic_steps << ' ' << std::hex << terrain.value << ' '
              << actors.value << ' ' << decisions.value << ' ' << director.value << ' '
              << log.value << '\n';
}
