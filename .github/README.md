# MazeRunner V5.5.0

**[Download MazeRunner.html](https://github.com/LeEz1219/MazeRunner/raw/refs/heads/main/web/MazeRunner.html)** · Players can save the single file and open it offline in a modern browser with WebAssembly support. Keyboard and touch controls work without an installation or a server. The [browser build guide](https://github.com/LeEz1219/MazeRunner/blob/main/web/README.md) covers the source and tests.

Lead the knight to the glowing green gate. Monsters follow footsteps, search corridors and share clues. Move with the arrow keys or WASD, or press **G** to let the solver take over.

![Moonkeep setup](../artifacts/screenshots/setup.png)

## Six new arcade themes

Start with **Moonkeep** or choose **Neon Eclipse**, **Sakura Moon**, **Frostwatch**, **Ember Crown** or **Sunken Keep**. [Compare the six menus and mazes](../art/Themes/README.md). Each has matching walls, paths, lights, decorations, a gate and a HUD. Switching themes keeps your run settings.

On desktop, use the arrows next to **Theme** or press Left and Right outside a number field. When Start has focus, you can press Right to preview the next theme and Enter to play it. In the browser, choose a name in the theme bar or use the phone selector. The browser remembers your choice when storage is available.

The default is **Medium, 33 × 33, six monsters**. Choose a 33 × 33, 63 × 63 or 101 × 101 preset, or enter custom dimensions. Select zero monsters for a quiet run or up to ten for pursuit. The clock starts on your first successful step or when you enable the solver.

![Moonkeep game and route](../artifacts/screenshots/game.png)

## What changed in V5.5.0

- Held keys resume in the correct order after a blocked turn or a released alias. Pausing and toggling the solver cancel old input. A winning manual move reaches the result screen immediately.
- The Director uses the last solver decision even when clients draw at different frame rates. The desktop discards stall time beyond 250 ms. Movement and route searches reuse precomputed neighbours and planning costs.
- The [monster warnings](../artifacts/screenshots/states.png) keep their screen-space markers at fit zoom. An amber bar means search, a chevron means hunt and a diamond marks the initial sighting.
- The browser protects numeric edits from the quit shortcut. The packaging tools reject failed or stale validation evidence.

[Source architecture](../01-SourceCode-Deepdive-and-%20Explanation.md) · [AI and balance](../02-AI-Design-Deepdive.md) · [Graphics guide](../03-Graphics-Design.md) · [Archived V5.4.6 character starter](../design/MazeRunner-v5.4.6-Figma-starter.zip)

## Build and play

The Ubuntu build starts at the repository root. The developer installs the compiler and graphics libraries before configuring CMake.

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build libglfw3-dev libglew-dev libgl1-mesa-dev libegl-dev pkg-config libgl1-mesa-dri libpng-dev libexpat1-dev python3
cmake -S . -B build/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --parallel
ctest --test-dir build/cmake --output-on-failure
./build/cmake/bin/mazerunnerV5.5.0
```

The optional direct reader requires a second configuration step in the same directory. The default desktop configuration already accepts PNG and SVG via `--art`. The `--builtin` flag bypasses local overrides.

```bash
sudo apt install libarchive-dev libzstd-dev zlib1g-dev
cmake -S . -B build/cmake -DMAZERUNNER_FIGMA=ON
cmake --build build/cmake --parallel 2
./build/cmake/bin/mazerunnerV5.5.0 --check-figma art/MazeRunner-Monsters.fig
./build/cmake/bin/mazerunnerV5.5.0 --art art/Examples/Blue-Goblin.fig --strict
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
| Q | Quits on desktop or opens the browser quit dialog outside text fields |

To build the simulator without graphical libraries:

```bash
cmake -S . -B build/headless -DCMAKE_BUILD_TYPE=Release -DMAZERUNNER_BUILD_GRAPHICS=OFF
cmake --build build/headless --parallel
ctest --test-dir build/headless --output-on-failure
./build/headless/bin/maze-headless --simulate 33 33 5 42 60000 --difficulty medium --quiet
```

Here `42` is the random seed, which makes the run reproducible with the same build and inputs; `60000` is the simulated time limit in milliseconds.

## Development kit

[Download the complete V5.5.0 developer kit](https://github.com/LeEz1219/MazeRunner/raw/refs/heads/main/dist/MazeRunner-V5.5.0-Documentation-and-Validation.zip). The archive includes the four guides, production source, CMake project, tests, raw results, 19 screenshots, reproduction scripts and integrity checks.

| File or directory | Contents |
|---|---|
| [src/](../src/) | 42 C++ implementation files and 31 headers, organized by subsystem |
| [CMakeLists.txt](../CMakeLists.txt) | Graphical, headless, portable regression, and EGL render/app test targets |
| [01-SourceCode-Deepdive-and- Explanation.md](../01-SourceCode-Deepdive-and-%20Explanation.md) | Intermediate/graduate C++ guide to ownership, scheduling, invariants and all 303 indexed functions and special members |
| [02-AI-Design-Deepdive.md](../02-AI-Design-Deepdive.md) | Monster senses, pack learning, Director pacing, solver forecasts, graph proofs, runtime and measured balance |
| [03-Graphics-Design.md](../03-Graphics-Design.md) | Themed tile sheets, sprites, projection, UI, bitmap type and a Figma-to-C++ asset handoff |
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

The [Linux run](../artifacts/results/cmake/validation.json) passed all 29 CTest cases with the Figma reader enabled. The [direct run](../artifacts/results/validation-summary.json) covers the CLI, offscreen rendering, input and sanitizers with leak checking disabled. [Offline browser tests](../validation/browser.log) exercise all six themes with keyboard and emulated touch. The [paired replay suite](../artifacts/results/replay-comparison.json) matched v5.4.4 on all eight recorded fields across 3,606 cases.

The [6,540 measured auto-solver games](../artifacts/results/calibration-runs.csv) cover mazes at least 30 cells in each dimension. On 31 × 31 with five monsters and a 60-second limit, the solver escaped in 386/400 Low runs, 290/400 Medium runs and 169/400 High runs. The [balance guide](../02-AI-Design-Deepdive.md) separates these results from the larger presets and fresh-seed tests. Human play may differ.
