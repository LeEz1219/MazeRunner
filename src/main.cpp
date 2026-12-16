#if defined(MAZERUNNER_FIGMA) && !defined(MAZERUNNER_ART)
#define MAZERUNNER_ART
#endif
#include "cli/Simulation.hpp"
#include "core/Difficulty.hpp"
#include <iostream>
#include <random>
#ifdef MAZERUNNER_ART
#include "art/ArtLoader.hpp"
#endif
#include <stdexcept>

#ifndef MAZERUNNER_HEADLESS
#include "app/Desktop.hpp"
#endif

/// Dispatch normal play or deterministic simulation; report failures as exit code 1.
int main(int argc, char** argv) {
    try {
        if (argc >= 2 && std::string(argv[1]) == "--simulate") return run_simulation(argc, argv);
#ifdef MAZERUNNER_ART
        if (argc>=2 && (std::string(argv[1])=="--check-art" || std::string(argv[1])=="--check-figma")) {
            bool legacy=std::string(argv[1])=="--check-figma";
            if ((argc!=3 && argc!=4) || (argc==4 && std::string(argv[3])!="--strict") ||
                !*argv[2] || std::string(argv[2])=="--strict")
                throw std::runtime_error("Use --check-art DIR|FILE [--strict]");
            auto report=ArtLoader::read(argv[2],legacy || argc==4);
            report.print(report.ok()?std::cout:std::cerr,!legacy);
            if (legacy && report.ok()) std::cout<<"OK: all 10 monster frames loaded.\n";
            return report.ok()?0:1;
        }
#endif
        if (argc == 2 && std::string(argv[1]) == "--help") {
            std::cout << MAZERUNNER_TITLE "\n  [--seed N] [--difficulty low|medium|high] [--verbose] [--quiet]\n"
                      << "  --simulate ROWS COLS MONSTERS SEED [LIMIT_MS] [--difficulty low|medium|high] [--verbose] [--quiet]\n"
                      << "Interactive play opens graphical setup; --difficulty preselects a card. No terminal input is required.\n"
                      << "Simulation defaults to Medium. Low offers more routes and earlier relief; High increases pursuit pressure.\n"
                      << "State logs are enabled by default; --verbose also logs every monster step.\n"
                      << "Stalker AI: one lead investigates. During Backstage a second hunter can withdraw if close pressure persists.\n"
                      << "RELIEF widens searches, spaces out reports, and releases interceptors while the solver is confined.\n"
                      << "Mouse/Tab/Enter: setup. WASD/arrows (hold to keep walking): move. G: auto-solve. Esc: pause. Q: quit. Wheel/+/-: zoom. Home: fit.\n";
#ifdef MAZERUNNER_ART
            std::cout<<"  --check-art DIR|FILE [--strict]  Check PNG/SVG replacements. Strict requires all ten monsters.\n"
                     <<"  --check-figma SOURCE  Compatibility alias for the strict check.\n";
#ifdef MAZERUNNER_FIGMA
            std::cout<<"  Direct import of supported .fig master documents enabled.\n";
#endif
#ifndef MAZERUNNER_HEADLESS
            std::cout<<"  --art DIR|FILE [--strict]  Override built-in artwork. --figma is an alias.\n"
                     <<"  Defaults to MAZERUNNER_ART, then assets/sprites. Use --builtin to skip discovery.\n";
#endif
#endif
            return 0;
        }
#ifndef MAZERUNNER_HEADLESS
        std::uint32_t seed = std::random_device{}();
        bool quiet = false, verbose = false, fixed_seed = false;
        Difficulty difficulty = Difficulty::Medium;
        MonsterArt art;
#ifdef MAZERUNNER_ART
        std::string art_path;
        bool strict=false,builtin=false;
#endif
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
#ifdef MAZERUNNER_ART
            else if (arg=="--strict") strict=true;
            else if (arg=="--builtin") builtin=true;
            else if (arg=="--art" || arg=="--figma") {
                if (++i >= argc || !*argv[i] || std::string(argv[i]).rfind("--",0)==0 || !art_path.empty())
                    throw std::runtime_error("Use --art once with a local file or directory.");
                art_path = argv[i];
            }
#endif
            else if (arg == "--quiet") quiet = true;
            else if (arg == "--verbose") verbose = true;
            else throw std::runtime_error("Invalid argument: " + arg + ". Run with --help.");
        }
#ifdef MAZERUNNER_ART
        if (builtin && (strict || !art_path.empty())) throw std::runtime_error("Use --builtin alone for artwork.");
        if (!builtin && art_path.empty()) art_path=ArtLoader::discover(argv[0]).string();
        if (strict && art_path.empty()) throw std::runtime_error("No art source for --strict.");
        if (!art_path.empty()) {
            auto report=ArtLoader::read(art_path,strict);
            if (!quiet || !report.ok()) report.print(std::cerr);
            if (strict && !report.ok()) return 1;
            art=report.art;
        }
#endif
        return run_graphical(seed, quiet, verbose, difficulty, fixed_seed, art);
#else
        throw std::runtime_error("Headless build: use --simulate ROWS COLS MONSTERS SEED [LIMIT_MS]");
#endif
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
