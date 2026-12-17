# MazeRunner V5.4.6

**[Download MazeRunner.html](https://github.com/LeEz1219/MazeRunner/raw/refs/heads/main/web/MazeRunner.html)** · Players can save the single file and open it offline in a modern browser with WebAssembly support. Keyboard and touch controls work without an installation or a server. The [browser build guide](https://github.com/LeEz1219/MazeRunner/blob/main/web/README.md) covers the source and tests.

MazeRunner is a C++17 maze game with an in-game setup screen, pixel-art characters, raised gray walls on a black background, and a headless simulator for repeatable AI experiments. The player can move manually or enable the automatic solver while roaming monsters and an adaptive director respond to movement.

![MazeRunner setup screen](../artifacts/screenshots/setup.png)

The setup screen offers Low, Medium, and High difficulty, a configurable monster count, and three maze presets: **Small 33 × 33**, **Standard 63 × 63**, and **Large 101 × 101**. The game includes ten monster sprite variants, full-route visualization, and an automatic solver that can wait, take alternate routes, and backtrack. Player and monster state logs remain available in the terminal.

![MazeRunner game view](../artifacts/screenshots/game.png)

## What's new in V5.4.6

V5.4.6 adds ten redesigned monsters, transparent PNG and SVG overrides, and an optional reader for local Figma copies containing ten named, rectangle-based frames. A searching monster has an amber bar, a hunter has a red chevron, and the HUD can show both counts. The [state gallery](../artifacts/screenshots/states.png) shows the marks at game scale.

The [source deep dive](../01-SourceCode-Deepdive-and-%20Explanation.md#how-the-single-source-file-became-a-set-of-modules) maps the original 3,929-line file to the libraries introduced in V5.4.5. The game, headless simulator and tests link the same [C++17 simulation](../src/simulation/Maze.hpp). The [monster target selector](../src/ai/MonsterAI.hpp) can use clues and pack evidence without seeing the player's coordinates. The [Director](../src/ai/DirectorRadio.cpp) still sends intermittent approximate sectors. Difficulty, movement rules, seeds and encounter pacing carry forward from v5.4.4.

Designers can follow the [complete Figma brief](../03-Graphics-Design.md#figma-brief-for-a-complete-redraw) and [download the starter pack](../design/MazeRunner-v5.4.6-Figma-starter.zip). It includes ten screen layouts, twelve editable drawings, nineteen game captures, two local .fig examples and an offline guide.

A [paired replay comparison](../artifacts/results/replay-comparison.json) matched v5.4.4 in 3,612 cases. The suite compares sampled positions, route choices, Director state, verbose events, terrain and final outcomes.

## Build and play

The Ubuntu build starts at the repository root. The developer installs the compiler and graphics libraries before configuring CMake.

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build libglfw3-dev libglew-dev libgl1-mesa-dev libegl-dev pkg-config libgl1-mesa-dri libpng-dev libexpat1-dev python3
cmake -S . -B build/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --parallel
ctest --test-dir build/cmake --output-on-failure
./build/cmake/bin/mazerunnerV5.4.6
```

The optional direct reader requires a second configuration step in the same directory. The default desktop configuration already accepts PNG and SVG via `--art`. The `--builtin` flag bypasses local overrides.

```bash
sudo apt install libarchive-dev libzstd-dev zlib1g-dev
cmake -S . -B build/cmake -DMAZERUNNER_FIGMA=ON
cmake --build build/cmake --parallel 2
./build/cmake/bin/mazerunnerV5.4.6 --check-figma art/MazeRunner-Monsters.fig
./build/cmake/bin/mazerunnerV5.4.6 --art art/Examples/Blue-Goblin.fig --strict
```

[Designer instructions](../art/README.md) · [Figma wiki](https://github.com/LeEz1219/MazeRunner/wiki/Redesigning-the-game) · [Source architecture wiki](https://github.com/LeEz1219/MazeRunner/wiki/Source-architecture)

The build requires CMake 3.20 or newer. The [build and reproduction guide](../04-Build-Test-and-Reproduce.md) includes direct compiler commands, Apple Silicon macOS instructions, Windows CMD instructions, dependency troubleshooting, and the full validation procedure.

| Control | Action |
|---|---|
| Mouse, Tab, Enter | Configures and starts a game |
| WASD or arrow keys | Moves the knight continuously while held |
| G | Toggles automatic solving |
| Esc | Pauses or resumes play |
| Mouse wheel, +, − | Changes zoom |
| Home | Fits the maze to the viewport |
| Q | Exits the game |

To build the simulator without graphical libraries:

```bash
cmake -S . -B build/headless -DCMAKE_BUILD_TYPE=Release -DMAZERUNNER_BUILD_GRAPHICS=OFF
cmake --build build/headless --parallel
ctest --test-dir build/headless --output-on-failure
./build/headless/bin/maze-headless --simulate 33 33 5 42 60000 --difficulty medium --quiet
```

Here `42` is the random seed, which makes the run reproducible with the same build and inputs; `60000` is the simulated time limit in milliseconds.

## Development kit

[Download the complete V5.4.6 developer kit](https://github.com/LeEz1219/MazeRunner/raw/refs/heads/main/dist/MazeRunner-V5.4.6-Documentation-and-Validation.zip). The archive includes the four guides, production source, CMake project, tests, raw results, 19 screenshots, reproduction scripts and integrity checks.

| File or directory | Contents |
|---|---|
| [src/](../src/) | 41 C++ implementation files and 29 headers, organized by subsystem |
| [CMakeLists.txt](../CMakeLists.txt) | Graphical, headless, portable regression, and EGL render/app test targets |
| [01-SourceCode-Deepdive-and- Explanation.md](../01-SourceCode-Deepdive-and-%20Explanation.md) | Intermediate/graduate C++ guide to ownership, scheduling, invariants and all 288 indexed functions and special members |
| [02-AI-Design-Deepdive.md](../02-AI-Design-Deepdive.md) | Monster senses, pack learning, Director pacing, solver forecasts, graph proofs, runtime and measured balance |
| [03-Graphics-Design.md](../03-Graphics-Design.md) | Procedural walls, sprites, projection, UI, bitmap type and a Figma-to-C++ asset handoff |
| [04-Build-Test-and-Reproduce.md](../04-Build-Test-and-Reproduce.md) | Platform-specific compilation, testing, screenshot reproduction and release verification |
| [art/](../art/) and [design/](../design/) | Artwork examples, editable masters, palette and the Figma starter kit |
| [tests/](../tests/) | Gameplay, radio privacy, cross-version replays, UI, rendering and application tests |
| [scripts/](../scripts/) | Direct builds, CMake, calibration, paired replays, documentation and package verification |
| [artifacts/results/](../artifacts/results/) | Recorded commands, environment, test logs, CMake record, and calibration results |
| [artifacts/screenshots/](../artifacts/screenshots/) | Nineteen PNG captures |
| [manifest.json](../manifest.json), [SHA256SUMS](../SHA256SUMS) | Package metadata and payload checksums |

The four numbered guides, source, tests and evidence are included in the package manifest. The checkout preserves file bytes across platforms, so the checksums hold on any checkout.

The developer verifies the package with Python 3.9 or newer before editing files or regenerating results.

```bash
python3 scripts/verify_package.py
```

The Linux validation runner rebuilds and reruns the supplied checks:

```bash
python3 scripts/run_validation.py --all
```

This command regenerates files under `artifacts/`, so a separate working copy preserves the published reference results. `scripts/run_cmake_validation.py` records a real CMake/CTest run, and `scripts/run_calibration.py` re-measures auto-solver escape rates. For a full replay comparison see [the test procedure](../04-Build-Test-and-Reproduce.md#reproduce-the-cross-version-comparison). After an intended change, `scripts/audit_documentation.py` re-records documentation coverage, `manifest.json`, and `SHA256SUMS`. See the reproduction guide for the Linux EGL/Mesa requirements and options for running only the portable checks.

## Recorded validation

The Linux validation covers the headless CLI, deterministic gameplay and UI regressions, ASan/UBSan and offscreen OpenGL. Ubuntu built both the desktop and headless targets with warnings as errors. All 26 PNG/SVG CTest cases and all 29 tests with offline Figma support passed. [Ubuntu CMake run](https://github.com/LeEz1219/MazeRunner/actions/runs/49684499861) · [Direct validation](../artifacts/results/validation-summary.json)

Across 2,400 five-monster calibration games, escape counts were Low 748/800 (93.50%), Medium 532/800 (66.50%), High 262/800 (32.75%). The 4,740-game dataset also includes the ten-monster presets, rectangular setup default and independent holdout seeds. [All outcomes](../artifacts/results/calibration-runs.csv) · [Cohort results](../artifacts/results/calibration.json)
