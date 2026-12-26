# MazeRunner V5.5.0 — compile, test, and reproduce

This guide builds the V5.5.0 modular C++17 release on Ubuntu Linux, Apple Silicon macOS or Windows CMD. The package root is the working directory for commands that start with `src/` or `scripts/`. [Production source](src/) · [AI design](02-AI-Design-Deepdive.md) · [Graphics and Figma](03-Graphics-Design.md)

The [Ubuntu build and CTest record](artifacts/results/cmake/validation.json) covers the desktop and headless targets. The [Linux validation record](artifacts/results/validation-summary.json) covers gameplay, sanitizers, EGL rendering and input callbacks. Native macOS and Windows builds require verification on their respective platforms.

**Ubuntu quick start.** In a clone, the developer runs `cd "$(git rev-parse --show-toplevel)"` from anywhere inside the checkout. In the ZIP, the starting directory is the extracted `MazeRunner-V5.5.0` folder. The command `ls CMakeLists.txt src/main.cpp scripts/import_art.py` should find all three files. The folder name is arbitrary. Both build methods start at the project root. Section 2 covers CMake and section 3 covers direct GCC builds.

## Offline game and theme assets

[Download the browser version](web/MazeRunner.html) or [build it from source](web/README.md). To change the six landscapes and tile sheets follow the [theme art instructions](art/Themes/README.md). The C++ build needs no external files to draw the selection. The web build must be repackaged after changes to the C++, setup or art.

## 1. Package contents and starting directory

The developer ZIP extracts to `MazeRunner-V5.5.0`. A repository checkout normally uses `MazeRunner`. This is the **package root**. It contains the four numbered guides alongside `CMakeLists.txt`, `src`, `tests`, `scripts` and `artifacts`.

| Path | Purpose |
|---|---|
| [01-SourceCode-Deepdive-and- Explanation.md](01-SourceCode-Deepdive-and-%20Explanation.md) | Intermediate/graduate C++ guide to ownership, scheduling, invariants and all 303 indexed functions and special members |
| [02-AI-Design-Deepdive.md](02-AI-Design-Deepdive.md) | Monster senses, pack learning, Director pacing, solver forecasts, graph proofs, runtime and measured balance |
| [03-Graphics-Design.md](03-Graphics-Design.md) | Procedural walls, sprites, projection, UI, bitmap type and a Figma-to-C++ asset handoff |
| [src/](src/) | Shared simulation, command line, UI model, rendering and desktop integration |
| [CMakeLists.txt](CMakeLists.txt) | C++17 graphical/headless targets; portable and EGL CTest registration |
| [tests/](tests/) | Independent regression sources, paired replay probe, rendering and application checks |
| `tests/support/` | Narrow test-only GL/GLFW declarations/adapters |
| [scripts/build_direct.py](scripts/build_direct.py) | Compile each module and link a selected Linux validation target independently of CMake |
| [scripts/run_validation.py](scripts/run_validation.py) | Linux build/test runner and screenshot conversion |
| [scripts/compare_replays.py](scripts/compare_replays.py) | Match deterministic fingerprints against the frozen baseline |
| [scripts/run_cmake_validation.py](scripts/run_cmake_validation.py) | Real CMake configure/build/CTest run with recorded logs |
| [scripts/run_calibration.py](scripts/run_calibration.py) | Calibration, presets and independent holdouts for maps at least 30 cells per side, with one row per game |
| [scripts/import_art.py](scripts/import_art.py) | Generate or verify the twelve embedded defaults with the compiled checker |
| [scripts/verify_art.py](scripts/verify_art.py) and [scripts/check_art.py](scripts/check_art.py) | Exercise import policy, offline Figma examples and rendering equivalence |
| [scripts/compare_gameplay.py](scripts/compare_gameplay.py) | Compare nine verbose simulations with V5.4.6 |
| [.github/workflows/art.yml](.github/workflows/art.yml) | Ubuntu builds with direct Figma support enabled and disabled |
| [scripts/package_devkit.py](scripts/package_devkit.py) | Verify and package a deterministic ZIP from the release manifest |
| [.github/workflows/validate.yml](.github/workflows/validate.yml) | Repeat Ubuntu graphical and headless CMake validation on relevant repo pushes |
| [scripts/audit_documentation.py](scripts/audit_documentation.py) | Regenerates the documentation coverage/audit records and package checksums |
| [scripts/verify_package.py](scripts/verify_package.py) | SHA-256 integrity and function-guide coverage verification |
| [manifest.json](manifest.json) and [SHA256SUMS](SHA256SUMS) | Package provenance and payload checksums |
| `artifacts/results/` | Raw logs, exact commands, environment, smoke results, CMake record, calibration results, and documentation audit |
| [art](art/README.md) and [design](design/) | Reference PNG, SVG and .fig examples, generator masters, palette and the V5.4.6 Figma starter pack |
| [validation](validation/) | Import checks, rendering comparisons, visibility results and the V5.4.6 CLI comparison |
| `artifacts/screenshots/*.png` | Nineteen fresh rendering captures |

Compiled executables, temporary PPM images, dependency packages, and private authoring files are deliberately absent from the repository. Reproduction creates its own `build/` directory and can regenerate PPM/PNG captures. The default artwork and glyphs are embedded. Optional local overrides are read once at launch. GLFW/GLEW and the platform's OpenGL implementation remain external runtime dependencies for the graphical binary.

The release contains **42 C++ implementation files and 31 headers** in `src/`. The manifest identifies this entire tree with SHA-256. The verifier hashes each relative POSIX path in sorted order, a zero byte, then the raw 32-byte digest of that file. The [checksum ledger](SHA256SUMS) also lists each file separately.

A byte-order mark or a conversion from LF to CRLF changes the checksum even when the C++ behavior stays identical. Reproducing the published hashes requires the original file bytes. Terminal width and soft wrapping have no effect on source line numbers.

### What each build needs

| Build | Required components | Opens a window? |
|---|---|---|
| Graphical game | C++17 compiler, threading support, GLFW, GLEW, desktop OpenGL 3.3 core or later. Default CMake builds also use libpng and Expat. | Yes |
| Headless simulation | C++17 compiler and standard-library/threading support | No |
| Portable gameplay/UI-state tests | Same C++17 toolchain; included test sources | No |
| Included offscreen render/application harness | Linux, EGL surfaceless Mesa support, desktop GL libraries | Offscreen only |

The headless target links the same simulation as the desktop and omits the presentation libraries. The graphical game starts in the in-game setup screen, so a player need not answer terminal prompts. Starting from a terminal is still useful because state logs remain enabled by default.

The release commands below include `-DNDEBUG`. Without it, the game also hashes the terrain on every `advance_to` call (once per frame) to catch edits made without `rebuild_graph()`. That debug guard is cheap on small maps but measurable on 501×501.

## 2. CMake build on all three platforms

The repository includes [CMakeLists.txt](CMakeLists.txt). The project requires **CMake 3.20 or newer** and a C++17 compiler. CMake generates the build system, `cmake --build` compiles its targets, and CTest runs the registered checks. These commands are an alternative to the direct compiler instructions below, not an additional required compilation pass.

The supplied configuration builds `mazerunner` (graphical game), `maze-headless` (simulator), and `maze-regressions` (the portable gameplay/UI suite). On Linux, when `libEGL` and `libGL` are found, it also builds `maze-render-tests` and `maze-app-tests`, the real-OpenGL offscreen suites. Executables go under the selected build directory's `bin/`. The graphical executable is named `mazerunnerV5.5.0` (from the full release label), with `.exe` appended on Windows. The other executable names match their target names. CMake uses project version 5.5.0 for `MAZERUNNER_RELEASE`. This label supplies `MAZERUNNER_VERSION` in the game, window title, logs and CLI help. The Windows game deliberately retains its console so state logs remain visible.

### Ubuntu: configure, build, test, run

This first build enables PNG and SVG support. Direct reading of a supported `.fig` is an optional feature with additional dependencies. The developer can use the second block for that feature.

From the extracted package root:

```bash
sudo apt update
sudo apt install cmake ninja-build build-essential libglfw3-dev libglew-dev libgl1-mesa-dev libegl-dev pkg-config libgl1-mesa-dri libpng-dev libexpat1-dev python3
cmake --version
cmake -S . -B build/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --parallel
ctest --test-dir build/cmake --output-on-failure
./build/cmake/bin/mazerunnerV5.5.0 --seed 42
```

### Ubuntu with offline Figma import

These commands build the full game from a clean project root. The two checks run without a window. The final command starts the game with the blue goblin. A new artwork source requires a fresh launch.

```bash
sudo apt update
sudo apt install -y build-essential cmake ninja-build python3 pkg-config \
  libglfw3-dev libglew-dev libgl1-mesa-dev libegl-dev libgl1-mesa-dri \
  libpng-dev libexpat1-dev libarchive-dev libzstd-dev zlib1g-dev
cmake -S . -B build/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DMAZERUNNER_ART=ON -DMAZERUNNER_FIGMA=ON -DBUILD_TESTING=ON
cmake --build build/cmake --parallel 2
cmake --build build/cmake --target check-art
ctest --test-dir build/cmake --output-on-failure
game=./build/cmake/bin/mazerunnerV5.5.0
"$game" --check-art design/masters --strict
"$game" --check-figma art/MazeRunner-Monsters.fig
"$game" --art art/Examples/Blue-Goblin.fig --strict --seed 42
```

The developer should check `"$game" --help` for the direct import line. For a same-seed comparison, the developer runs both `"$game" --builtin --seed 42` and `"$game" --art art/PNG --strict --seed 42`. For a single replacement the developer runs `"$game" --art art/PNG/goblin.png` without strict mode. The [integration guide](03-Graphics-Design.md#preview-and-approve-artwork) explains file discovery, validation, the two compatibility aliases and how to ship a new default. The optional reader targets ten named frames made from rectangles. It cannot open arbitrary Figma documents or cloud links.

For the default PNG and SVG build after using this directory, pass `-DMAZERUNNER_FIGMA=OFF` explicitly or configure an empty build directory. CMake remembers the earlier selection. For a built-in-only game use `-DMAZERUNNER_ART=OFF -DMAZERUNNER_FIGMA=OFF`. On macOS and Windows the CMake recipes below use the default PNG and SVG route. Their direct compiler recipes use only the compiled roster. The optional reader also requires libarchive, zstd and zlib development files on those platforms.


If CMake is older than 3.20, update it before configuring. The supplied file locates OpenGL and GLEW through imported targets. It first looks for GLFW's CMake package; if that is unavailable, it tries `pkg-config` metadata for GLFW 3.3 or later. Failure to find development dependencies is a configuration error, not a reason to use the test-only GL headers for the desktop build.

### Apple Silicon macOS: native arm64 build

The developer should install Apple's command-line tools and native Homebrew as described in the macOS section below, then run the following in Terminal from the package root:

```bash
brew install cmake ninja glfw glew pkgconf libpng expat
cmake -S . -B build/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_PREFIX_PATH="$(brew --prefix)"
cmake --build build/cmake --parallel
ctest --test-dir build/cmake --output-on-failure
./build/cmake/bin/mazerunnerV5.5.0 --seed 42
```

The prefix helps CMake locate the native Homebrew dependencies, and `arm64` avoids silently producing an Intel build. `OpenGL::GL` supplies the platform-specific framework linkage. The Linux `-lGL` flag is unnecessary. This still produces a command-line executable using installed libraries, not a bundled or signed `.app`.

### Windows CMD: UCRT64 with Ninja

The developer installs or updates MSYS2 and its GCC/GLFW/GLEW packages using the Windows section below. The next CMD command installs CMake and Ninja from that same UCRT64 environment:

```bat
set "MSYSTEM=UCRT64"
"C:\msys64\usr\bin\bash.exe" -lc "pacman -S --needed mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-libpng mingw-w64-ucrt-x86_64-expat"
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
cd /d "%USERPROFILE%\Downloads\MazeRunner"
cmake -S . -B build/cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64
cmake --build build/cmake --parallel
ctest --test-dir build/cmake --output-on-failure
build\cmake\bin\mazerunnerV5.5.0.exe --seed 42
```

These are CMD commands, including the explicit Bash invocation for package management. Selecting `Ninja` and the UCRT64 compiler avoids accidentally combining Visual Studio/MSVC with MinGW libraries. The developer should keep the UCRT64 `bin` directory on PATH while running so the matching GLFW, GLEW, and GCC runtime DLLs can be found. CMake does not automatically copy those DLLs into the output directory; the existing Windows DLL instructions still apply.

### Options and test scope

| CMake cache option | Default | Effect |
|---|---|---|
| `MAZERUNNER_BUILD_GRAPHICS` | `ON` | Build the GLFW/GLEW/OpenGL desktop game; disable to remove those dependency searches |
| `MAZERUNNER_BUILD_HEADLESS` | `ON` | Build the simulation executable with `MAZERUNNER_HEADLESS` |
| `BUILD_TESTING` | `ON` | Register the portable regression suite, CLI help, and nine preset/profile smoke cases when their targets/sources are present |
| `MAZERUNNER_EGL_TESTS` | `ON` | On Linux, also build and register the real-OpenGL render and application suites when `libEGL`/`libGL` are found; skipped with a status message otherwise |
| `MAZERUNNER_WARNINGS_AS_ERRORS` | `OFF` | Add `/WX` or `-Werror` for stricter compiler checking |
| `MAZERUNNER_ART` | Follows graphics on first configure | PNG and SVG import with libpng and Expat |
| `MAZERUNNER_FIGMA` | OFF | Adds archive, Kiwi and frame code. Also enables `MAZERUNNER_ART`. |
| `CMAKE_BUILD_TYPE` | `Release` for single-configuration generators | Choose optimization/debug settings; it does not change game difficulty |

For a dependency-free headless build on Linux or macOS with Ninja installed:

```bash
cmake -S . -B build/headless -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAZERUNNER_BUILD_GRAPHICS=OFF
cmake --build build/headless --parallel
ctest --test-dir build/headless --output-on-failure
./build/headless/bin/maze-headless --simulate 33 33 5 42 60000 --difficulty medium --quiet
```

On Windows CMD, retain the explicit UCRT64 compiler choice:

```bat
cmake -S . -B build/headless -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAZERUNNER_BUILD_GRAPHICS=OFF -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe
cmake --build build/headless --parallel
ctest --test-dir build/headless --output-on-failure
build\headless\bin\maze-headless.exe --simulate 33 33 5 42 60000 --difficulty medium --quiet
```

With Python, both executables and Linux EGL, the default build registers **26 CTest cases**. They include nine regression suites, nine smoke runs, CLI help, two GL suites, visibility and four artwork checks. Enabling direct Figma import adds two CLI cases and an EGL fixture for **29**. Without EGL the corresponding counts are 23 and 25. A headless-only build with no artwork and no EGL has 19. The developer can use `ctest --test-dir build/cmake -N` to inspect the active configuration.

The build requires a complete checkout or extracted kit. The old `MAZERUNNER_SOURCE` single-file override was retired with the versioned source filename. The developer can use a fresh build directory when migrating. The stable filenames remain the same on subsequent version bumps.

The [artwork workflow](.github/workflows/art.yml) builds with and without `--figma`. Ubuntu CI invokes `python3 scripts/run_cmake_validation.py --generator Ninja --jobs 2`. [Hosted validation](https://github.com/LeEz1219/MazeRunner/actions/runs/49684499861) · [CMake results](artifacts/results/cmake/validation.json)

## 3. Ubuntu Linux: direct compiler build

These instructions use Ubuntu's native packages and Bash. A current desktop installation with working graphics drivers is assumed. The Ubuntu package index lists the GLFW and GLEW development packages used here; GLFW's official build guide explains `pkg-config`-based linking. See the primary references at the end.

### Step 1 — install the compiler and graphics development packages

The developer installs the Ubuntu packages in Terminal.

```bash
sudo apt update
sudo apt install build-essential libglfw3-dev libglew-dev libgl1-mesa-dev pkg-config libpng-dev libexpat1-dev libarchive-dev libzstd-dev zlib1g-dev python3
```

`build-essential` provides the GNU C++ toolchain. The `-dev` packages supply headers and linker metadata; merely having a runtime library is insufficient to compile. If Ubuntu reports that a package from Universe is unavailable, the developer enables that repository and retry the installation:

```bash
sudo add-apt-repository universe
sudo apt update
sudo apt install libglfw3-dev libglew-dev
```

On a minimal image where `add-apt-repository` is missing, the developer installs `software-properties-common` first. A normal desktop installation commonly already has the repository enabled.

### Step 2 — enter the extracted package and verify dependencies

The working directory remains the package root from section 1. Paths containing spaces require quotes.

```bash
ls CMakeLists.txt src/main.cpp
mkdir -p build
g++ --version
pkg-config --modversion glfw3 glew
sha256sum --check SHA256SUMS
```

The developer should check that each listed file passes. `pkg-config` should print versions for both libraries. If it cannot find `glfw3` or `glew`, resolve that installation issue before compiling.

### Step 3 — compile the desktop game

For full local import support use this command. Both feature definitions and both source directories matter. The output path is `build/mazerunnerV5.5.0` for direct GCC. CMake uses `build/cmake/bin/mazerunnerV5.5.0`.

```bash
mkdir -p build
g++ -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -pthread \
  -DMAZERUNNER_ART -DMAZERUNNER_FIGMA -DGLEW_NO_GLU -DGLFW_INCLUDE_NONE -Isrc \
  src/main.cpp src/core/*.cpp src/maze/*.cpp src/simulation/*.cpp \
  src/ai/*.cpp src/solver/*.cpp src/cli/*.cpp src/ui/*.cpp \
  src/graphics/*.cpp src/app/*.cpp src/art/*.cpp src/fig/*.cpp \
  -o build/mazerunnerV5.5.0 \
  -lglfw -lGLEW -lGL -lpng -lexpat -larchive -lzstd -lz
./build/mazerunnerV5.5.0 --check-figma art/MazeRunner-Monsters.fig
./build/mazerunnerV5.5.0 --art art/Examples/Blue-Goblin.fig --strict
```

For a parallel build with the same feature set use `python3 scripts/build_direct.py desktop --figma --jobs 2`. The developer should omit `--figma` for PNG and SVG only.

#### Built-in-only alternatives

Both commands below build a game with embedded artwork only. Each overwrites the same output path.

```bash
g++ -Isrc src/main.cpp src/core/*.cpp src/maze/*.cpp src/simulation/*.cpp src/ai/*.cpp src/solver/*.cpp src/cli/*.cpp src/ui/*.cpp src/graphics/*.cpp src/app/*.cpp -o build/mazerunnerV5.5.0 -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic $(pkg-config --cflags glfw3 glew) $(pkg-config --libs glfw3 glew) -lGL -pthread
```

The shell expands the two `pkg-config` expressions into this installation's include/link flags. Source/object inputs precede libraries so the linker can resolve references correctly. `-pthread` supports the asynchronous generation worker, the frame limiter, and the standard threading runtime. `-O2 -DNDEBUG` is a release-style configuration; it is not a difficulty setting. No `-march=native` is used, avoiding an unnecessary CPU-specific instruction requirement.

If package metadata is unavailable but the normal Ubuntu development packages are installed, the equivalent explicit-library command is:

```bash
g++ -Isrc src/main.cpp src/core/*.cpp src/maze/*.cpp src/simulation/*.cpp src/ai/*.cpp src/solver/*.cpp src/cli/*.cpp src/ui/*.cpp src/graphics/*.cpp src/app/*.cpp -o build/mazerunnerV5.5.0 -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -lglfw -lGLEW -lGL -pthread
```

Either command builds the same embedded-only game. A successful build creates the executable without launching a window.

### Step 4 — launch and inspect

```bash
./build/mazerunnerV5.5.0
```

The player selects a difficulty, maze dimensions and monster count. Start opens the loading screen, then the maze. The monsters remain still until the first successful move or activation of auto-solve with G. The HUD displays "MOVE OR PRESS G TO START" during that interval. Holding a direction key repeats movement. Esc pauses or resumes, while Q or Quit exits. The following command fixes the initial seed for repeatable games.

```bash
./build/mazerunnerV5.5.0 --seed 42 --difficulty medium
```

`42` is simply an example seed, not a special balance parameter or a required value. The difficulty option preselects the card; the user can still change it in setup. To preserve detailed diagnostics while playing:

```bash
./build/mazerunnerV5.5.0 --seed 42 --verbose 2>&1 | tee desktop-session.log
```

`--quiet` suppresses normal state logs. The default logs show pursuit and player state, and `--verbose` adds individual monster steps. The following command reports shared-library resolution.

```bash
ldd build/mazerunnerV5.5.0
```

The developer investigates any `not found` entry before debugging gameplay. Launching over SSH without a usable display is different from building successfully; use headless mode for simulation-only work in that environment.

## 4. macOS on M-series Apple Silicon

This path builds a native **arm64** executable with Apple's Clang and Homebrew dependencies. It does not produce an Intel binary, a universal binary, or a self-contained `.app` bundle. The source already requests a forward-compatible OpenGL core context under `__APPLE__`.

GLFW documents Apple's core-profile context requirements and OpenGL limitations. OpenGL is deprecated on macOS, so treat the local graphical launch and driver check as part of verification rather than inferring it from a successful Linux test. The current source targets OpenGL 3.3/GLSL 3.30 and does not require a newer GL feature level.

### Step 1 — use a native Apple Silicon Terminal and install compiler tools

In Terminal:

```bash
uname -m
xcode-select --install
```

`uname -m` should report `arm64` for this workflow. If it reports `x86_64` on an M-series Mac, the terminal may be running under Rosetta; use a native terminal before installing a second, incompatible dependency set. Complete Apple's installer dialog if offered. If a suitable Xcode/toolchain is already installed, the command may report that tools are already available.

The following commands identify the active compiler and developer directory.

```bash
xcrun clang++ --version
xcode-select -p
```

Apple's Command Line Tools package is sufficient for this command-line build; full Xcode is not required solely to compile this file.

### Step 2 — install Homebrew and the graphics libraries

If Homebrew is absent, the developer uses the current installer from [brew.sh](https://brew.sh/) or its official `.pkg` option. The published shell installer is:

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

The developer can follow its displayed installation steps. The standard Apple Silicon prefix is `/opt/homebrew`. For the current terminal session:

```bash
eval "$(/opt/homebrew/bin/brew shellenv)"
brew install glfw glew pkgconf
brew --prefix
pkg-config --modversion glfw3 glew
```

The shell-profile instructions printed by Homebrew make the tools available in future terminals. `pkgconf` supplies `pkg-config`. The compiler target, GLFW and GLEW must share the same architecture. An arm64 build requires arm64 libraries.

### Step 3 — compile for arm64

```bash
ls CMakeLists.txt src/main.cpp
mkdir -p build
shasum -a 256 --check SHA256SUMS
clang++ -Isrc src/main.cpp src/core/*.cpp src/maze/*.cpp src/simulation/*.cpp src/ai/*.cpp src/solver/*.cpp src/cli/*.cpp src/ui/*.cpp src/graphics/*.cpp src/app/*.cpp -o build/mazerunnerV5.5.0 -std=c++17 -O2 -DNDEBUG -arch arm64 -Wall -Wextra -Wpedantic $(pkg-config --cflags glfw3 glew) $(pkg-config --libs glfw3 glew) -framework OpenGL -pthread
```

The OpenGL framework is the macOS counterpart of Linux's `-lGL`. The package metadata provides the library search paths and GLFW/GLEW linkage. A standard Homebrew installation also supports this explicit-path fallback.

```bash
clang++ -Isrc src/main.cpp src/core/*.cpp src/maze/*.cpp src/simulation/*.cpp src/ai/*.cpp src/solver/*.cpp src/cli/*.cpp src/ui/*.cpp src/graphics/*.cpp src/app/*.cpp -o build/mazerunnerV5.5.0 -std=c++17 -O2 -DNDEBUG -arch arm64 -I"$(brew --prefix)/include" -L"$(brew --prefix)/lib" -lglfw -lGLEW -framework Cocoa -framework OpenGL -framework IOKit -framework QuartzCore -pthread
```

This is an alternative to the metadata command. It is not necessary to edit system include paths or copy headers into the project.

### Step 4 — verify and run

```bash
file build/mazerunnerV5.5.0
otool -L build/mazerunnerV5.5.0
./build/mazerunnerV5.5.0 --seed 42 --difficulty medium
```

`file` should identify an arm64 Mach-O executable. `otool -L` shows the dynamic libraries/frameworks it expects. The developer can run the manual checklist later in this document, including Retina pointer alignment and focus-loss pause. The game uses Control+A for numeric-field replacement; Command+A is not mapped by this source. Clicking a field already prepares it for replacement on the next digit.

A locally built executable may depend on libraries under the builder's Homebrew prefix. Sending only that executable does not automatically supply those libraries to another Mac. App bundling, dependency relocation, signing, and notarization are separate distribution work, beyond this source-compilation guide. The simplest designer workflow here is to build on the target Mac with its own native dependencies.

## 5. Windows: compile and run from CMD

These instructions target **64-bit Intel/AMD Windows** using the MSYS2 **UCRT64 MinGW-w64** toolchain. The compiler produces a native Windows executable. This is not WSL, Cygwin, or an MSVC build. All commands presented below are entered in **Command Prompt (`cmd.exe`)**, not PowerShell. Package-management commands explicitly invoke MSYS2's Bash; the actual compiler/run commands remain ordinary CMD commands.

### Step 1 — install and update MSYS2

The Windows examples assume the [MSYS2 x86-64 installer](https://www.msys2.org/) and the default directory `C:\msys64`. A different installation path requires matching changes throughout the commands. The developer runs the following in CMD.

```bat
set "MSYSTEM=UCRT64"
"C:\msys64\usr\bin\bash.exe" -lc "pacman -Syu"
```

The developer should accept the package manager's prompts as appropriate. If a core update closes the MSYS2 process or requests a restart, the developer invokes the same update command again from a fresh CMD session, setting `MSYSTEM` again. Complete the full update before installing dependencies; MSYS2 is a rolling environment and does not support partial package upgrades.

The following command installs the matching UCRT64 compiler and both graphics libraries.

```bat
"C:\msys64\usr\bin\bash.exe" -lc "pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glew"
```

The developer can use the same `ucrt64` prefix for every dependency. Mixing `mingw64`, `ucrt64`, MSVC `.lib` files, or 32-bit objects can cause incompatible-runtime or link failures.

### Step 2 — select the compiler in CMD and enter the project

```bat
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
where g++
g++ --version
cd /d "%USERPROFILE%\Downloads\MazeRunner"
if not exist build mkdir build
python scripts\verify_package.py
```

The first `where g++` result should be `C:\msys64\ucrt64\bin\g++.exe`. The PATH change applies to only the current CMD session. Each new session requires the same change. `cd /d` changes drive as well as directory.

The following check locates the installed headers and import libraries.

```bat
dir C:\msys64\ucrt64\include\GLFW\glfw3.h
dir C:\msys64\ucrt64\include\GL\glew.h
dir C:\msys64\ucrt64\lib\libglfw3.dll.a
dir C:\msys64\ucrt64\lib\libglew32.dll.a
```

### Step 3 — compile the graphical `.exe`

The developer should create a compiler response file from the production sources. The response file uses forward slashes so GCC reads each path literally. In a CMD batch file double the percent signs in the loop variables. At an interactive CMD prompt use the commands as written.

```bat
(echo src/main.cpp& for %D in (core maze simulation ai solver cli ui graphics app) do @for %F in (src\%D\*.cpp) do @echo src/%D/%~nxF) > build\desktop.rsp
g++ -Isrc @build\desktop.rsp -o "build\mazerunnerV5.5.0.exe" -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -DNOMINMAX -DGLFW_DLL -I"C:\msys64\ucrt64\include" "C:\msys64\ucrt64\lib\libglfw3.dll.a" "C:\msys64\ucrt64\lib\libglew32.dll.a" -lopengl32 -pthread
```

The explicit `.dll.a` files are import libraries for the DLL versions; they avoid ambiguity with similarly named static archives. `GLFW_DLL` declares GLFW's DLL linkage. The developer should not add `GLEW_STATIC` to this DLL build. `NOMINMAX` prevents Windows header macros from colliding with C++ `std::min`/`std::max`. `opengl32` supplies the system GL linkage, while GLEW loads the additional context functions used by the game.

This command omits `-mwindows` because retaining a console preserves the terminal logs used to inspect the player, monsters, and director. A GUI-only build needs another logging destination before the console can be hidden.

The response file lists every desktop implementation once. Recreate it after adding, moving or removing source files.

### Step 4 — run with the correct DLL search path

From the same CMD session:

```bat
build\mazerunnerV5.5.0.exe --seed 42 --difficulty medium
```

The PATH set above makes `glfw3.dll`, `glew32.dll`, and the compiler runtime DLLs available. For a diagnostic log file:

```bat
build\mazerunnerV5.5.0.exe --seed 42 --verbose > desktop-session.log 2>&1
```

This redirects output to the file, so it will not also scroll in the CMD window. The developer can inspect it afterward with `type desktop-session.log` or a text editor.

For a self-contained test folder, the developer copies the dependency DLLs from the **same UCRT64 installation** beside the `.exe`. The following list covers common dependencies. The executable’s import table determines the exact set.

```bat
copy "C:\msys64\ucrt64\bin\glfw3.dll" "build\"
copy "C:\msys64\ucrt64\bin\glew32.dll" "build\"
copy "C:\msys64\ucrt64\bin\libstdc++-6.dll" "build\"
copy "C:\msys64\ucrt64\bin\libgcc_s_seh-1.dll" "build\"
copy "C:\msys64\ucrt64\bin\libwinpthread-1.dll" "build\"
```

The installed toolchain lists the executable’s imports.

```bat
objdump -p build\mazerunnerV5.5.0.exe | findstr /C:"DLL Name"
objdump -p C:\msys64\ucrt64\bin\glfw3.dll | findstr /C:"DLL Name"
objdump -p C:\msys64\ucrt64\bin\glew32.dll | findstr /C:"DLL Name"
```

The developer can inspect any additional non-system DLLs transitively as needed. Windows system DLLs such as `opengl32.dll` come from Windows/graphics drivers; do not substitute downloaded copies from unrelated sources. A successful link does not prove the installed graphics driver supports OpenGL 3.3. The developer should test startup on the actual target machine, particularly under remote desktop or virtual-machine graphics.

## 6. Build and use headless simulation

A headless executable runs the same maze, monster, director, and auto-player logic without a window. It needs no GLFW/GLEW headers or graphics linkage because the command links only the CLI and simulation and defines `MAZERUNNER_HEADLESS` for dispatch. The developer can use it for reproducible experiments, automated tests, or machines without a display. `--simulate` enables auto-solving at time zero, which also releases the monsters, so play starts immediately.

### Ubuntu/Linux

From the package root after creating `build`:

```bash
g++ -Isrc src/main.cpp src/core/*.cpp src/maze/*.cpp src/simulation/*.cpp src/ai/*.cpp src/solver/*.cpp src/cli/*.cpp -o build/maze-headless -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -DMAZERUNNER_HEADLESS -pthread
./build/maze-headless --simulate 33 33 5 42 60000 --difficulty medium --quiet
```

### Apple Silicon macOS

```bash
clang++ -Isrc src/main.cpp src/core/*.cpp src/maze/*.cpp src/simulation/*.cpp src/ai/*.cpp src/solver/*.cpp src/cli/*.cpp -o build/maze-headless -std=c++17 -O2 -DNDEBUG -arch arm64 -Wall -Wextra -Wpedantic -DMAZERUNNER_HEADLESS -pthread
./build/maze-headless --simulate 33 33 5 42 60000 --difficulty medium --quiet
```

### Windows CMD, with the UCRT64 PATH already selected

```bat
(echo src/main.cpp& for %D in (core maze simulation ai solver cli) do @for %F in (src\%D\*.cpp) do @echo src/%D/%~nxF) > build\headless.rsp
g++ -Isrc @build\headless.rsp -o build\maze-headless.exe -std=c++17 -O2 -DNDEBUG -Wall -Wextra -Wpedantic -DMAZERUNNER_HEADLESS -pthread
build\maze-headless.exe --simulate 33 33 5 42 60000 --difficulty medium --quiet
```

### Argument meanings and result interpretation

The positional form is:

```text
--simulate ROWS COLS MONSTERS SEED [LIMIT_MS] [--difficulty low|medium|high] [--verbose] [--quiet]
```

The first two values are **rows then columns**, whereas the setup summary displays **width × height**. In a square example they happen to match. `MONSTERS` is 0–10. `SEED` is an unsigned 32-bit integer from 0 to 4,294,967,295. The optional duration is a simulated-time ceiling in milliseconds, defaulting to 120,000 and bounded by the parser at 3,600,000. `--simulate` must be the first argument. The Maze constructor accepts dimensions from 5 to 501 and rounds even values up. Use at least 30 rows and 30 columns for testing and balance runs.

The final line identifies version, difficulty, seed, dimensions, monster count, outcome, simulation time, automatic steps, withdrawal episodes, physical withdrawal steps, junction scans and host compute time. `ESCAPED` means escape, `CAUGHT` means collision, and `RUNNING` means the simulation limit was reached before either terminal outcome. All three are valid runs and return process exit code zero. Input/build/runtime failures return a nonzero status, generally one from the program's top-level exception handler. A benchmark must parse the outcome rather than counting exit code zero as a win.

The default log includes “Local footstep area”, “Heard by”, “Director: REPORT”, “Lead investigators”, “BACKSTAGE” and “WITHDRAWING”, and precision transitions with the current radio area, retasked monsters and released interceptors. Direct High sightings and hunt/search state transitions also appear when they occur. The `--verbose` flag adds individual monster moves.

`simulation_ms` is game time; `compute_ms` measures host processing time for the simulation advance, excluding generation. It varies with load, compiler, and machine. Exclude `compute_ms` when comparing deterministic output. The seed controls pseudorandom choices, not difficulty or a guaranteed maze shape across different C++ library implementations. `std::mt19937` is specified, but higher-level distributions/shuffle can differ between standard libraries. The developer should expect repeatability within the same source/settings/toolchain; validate invariants instead of requiring byte-identical cross-platform trajectories.

## 7. Automated test reproduction on Linux

### Step 1 — verify the committed package

Before running anything that overwrites committed results:

```bash
python3 scripts/verify_package.py
```

This verifies the manifest's payload hashes, the source identity, the exact four-document set, a source-matching link, explanation and rationale per function, local links, and the nineteen screenshots. It is an integrity/documentation check, not an additional gameplay simulation. It prints a success report or exits nonzero with a concrete mismatch. A modified source or regenerated log will intentionally differ from the committed manifest; after an intended change, `python3 scripts/audit_documentation.py` regenerates the coverage/audit records, `manifest.json`, and `SHA256SUMS`.

A separate checkout preserves the published evidence. A rerun replaces matching files under `artifacts/results` and `artifacts/screenshots`. This changes the recorded checksums while leaving production source intact.

### Step 2 — install test prerequisites

For Ubuntu with GCC already installed:

```bash
sudo apt install python3 cmake ninja-build libegl1 libgl1 libegl-mesa0 libgl1-mesa-dri libpng-dev libexpat1-dev
```

The portable regression target needs only Python and a C++17 compiler. The direct runner also builds an import-enabled CLI and needs libpng and Expat development packages. The graphics harness additionally uses Linux EGL/GL shared objects and Mesa's surfaceless path. It declares its small EGL/GL interface through the included test adapters, so it does not need the native GLFW development package to run offscreen. This deliberately tests another boundary from a real desktop-window build.

### Step 3 — run the full packaged validation

```bash
python3 scripts/run_validation.py --all
```

The script locates the package root from its own path, creates output directories, invokes the compiler directly, and stops on a failed command/assertion. It records the precise compiler/test commands, return codes, and elapsed host durations in `artifacts/results/validation-summary.json`. It uses Python's standard library only. The recorded run finished all checks successfully.

For a machine without the Linux offscreen graphics path, run only the portable portion:

```bash
python3 scripts/run_validation.py --core
```

To run only rendering/application checks after changing graphics:

```bash
python3 scripts/run_validation.py --graphics
```

For the CMake/CTest record and the escape-rate benchmark:

```bash
python3 scripts/run_cmake_validation.py
python3 scripts/run_calibration.py
```

The calibration runner builds a fresh optimized headless binary. Its defaults run 1,200 games for calibration, 540 ten-monster preset games, 600 square holdouts, 3,600 preset holdouts and 600 Medium confirmations. Both dimensions must be at least 30 for this experiment. The game still accepts smaller custom entries. See [the measurement matrix](scripts/evidence.py) and [the individual results](artifacts/results/calibration-runs.csv).

An explicit compiler can be selected with `--compiler g++`. If the local compiler/runtime cannot support the sanitizer configuration, `--skip-sanitizers` records that check as skipped. A skipped sanitizer is not equivalent to the bundled successful sanitizer result. The runner and its environment-report wording are intended for Linux; use the manual portable commands in the next section on macOS/Windows.

The graphics harness requests a real offscreen desktop-OpenGL core context via Mesa's surfaceless EGL platform and uses actual driver calls for shaders, buffers, draws, and readback. It is not a mock that accepts all drawing commands. Conversely, its GL/GLFW support headers are **test-only** adapters. The developer must never add `-Itests/support/...` to the normal graphical game build: doing so would replace real dependency headers and skip the actual dependency integration.

### Check the importer separately

After the full CMake build, the checker exercises PNG and SVG failures, exact placement, scale, layer priority and stale generated code. The second command compares all 19 captures per art source on Linux using Mesa. It also tests unsupported .fig input. The final test is longer and uses 100 seeds per preset and resolution.

```bash
python3 scripts/verify_art.py --game build/cmake/bin/maze-headless
LIBGL_ALWAYS_SOFTWARE=1 python3 scripts/check_art.py build/cmake/bin/maze-headless \
  --renderer build/cmake/bin/maze-render-tests
LIBGL_ALWAYS_SOFTWARE=1 ./build/cmake/bin/maze-visibility 100
```

For an independent comparison pass the previous executable and the new one to `python3 scripts/compare_gameplay.py` in that order. It compares nine verbose simulations, ignoring the version label and host computation time.

### What the runner executes

| Stage | Coverage and output |
|---|---|
| Headless compilation/help | C++17, `-O2`, `-Wall -Wextra -Wpedantic -Werror -pthread`; real CLI help |
| Full portable regressions | Nine separately selectable suites, including sector privacy and frame partition checks |
| Director traces | First report on 63×63 and a complete Medium relief/recovery cycle on the default rectangle |
| Sanitized regressions | Same suite with `-O1 -g -fsanitize=address,undefined` |
| Preset/profile smoke matrix | Sizes 33/63/101 × Low/Medium/High; ten monsters, seed 42, 1,000 ms; each case run twice |
| Graphical syntax | Desktop entry, callbacks and GL renderer syntax using declaration-only test headers; no native GLFW/GLEW link claim |
| Real-GL renderer | Shader compile/link, wall/actor visibility and palette, aspect, zoom, minimized targets, all ten variants, 501×501 tile map, screenshots |
| Application integration | Production `GameApplication`/callbacks with injected window data and real GL; loading, settings transfer, focus/pause, replay, results, failures, cleanup |

The sanitizer run sets `ASAN_OPTIONS=detect_leaks=0` and `UBSAN_OPTIONS=halt_on_error=1`. Address and undefined-behavior checks passed; **leak detection was disabled**, so this is not a leak-audit result. The sanitizer pass covers the portable suite, not the EGL/driver process or a native window session.

### Test-source map

| Test file | What to inspect or extend |
|---|---|
| [regressions.cpp](tests/regressions.cpp) | Select a single suite or run all nine. Check approximate radio sectors up to 501×501. |
| [art_import.cpp](tests/art_import.cpp) | Check catalog immutability, fallback, geometry and palette behavior |
| [visibility.cpp](tests/visibility.cpp) | Count state changes in projected monster regions at two resolutions |
| [feedback_tests.cpp](tests/feedback_tests.cpp) | Start grace, hearing range, roam/hunt/search transitions, approximate hints, waits and invalid movement, full overlays, route diversity (with an independent A* oracle), core regressions, terminal logs |
| [director_tests.cpp](tests/director_tests.cpp) | Bounded waits, committed retreats, alternate-branch backtracking, hint privacy/expansion, relief recovery, no relief for an idle player, event partitioning |
| [difficulty_tests.cpp](tests/difficulty_tests.cpp) | Parsing/profile values, frozen-until-start monsters, exact movement/scent/report timings, all director profiles, exhaustive local diversity checks on 31×31 terrain, per-profile invariants |
| [v542_tests.cpp](tests/v542_tests.cpp) | Retained start grace, searching, interceptors, corridor sight, timing-aware blocking, generation fallback, terrain guard and searching-eye tests |
| [v543a_tests.cpp](tests/v543a_tests.cpp) | Radio delivery beyond hearing, quantized privacy and cooldowns, scent expiry and fallback, relief cycles, guard release/cap, weighted path detour and hearing through corridors |
| [visual_tests.cpp](tests/visual_tests.cpp) | Wall/sprite geometry, camera projection, silhouette uniqueness, inclusion of gameplay/profile regressions |
| [stalker_tests.cpp](tests/stalker_tests.cpp) | Checks paired retreat paths and forecast isolation, directional scan decisions, the pending-notice 447 ms bound, open and cut-open sector circuits, interrupted hunts, hidden-cell equivalence, failed local alcove inspections, pack jobs and replay timing. |
| [ui_tests.cpp](tests/ui_tests.cpp) | Release-label glyphs, 33/63/101 presets, dimensions/count validation, pointer and keyboard focus, DPI transform, transitions; top-level portable runner |
| [render_tests.cpp](tests/render_tests.cpp) | Real offscreen draw/readback, screenshot fixtures, actual shaders, sprite visibility, scan-marker direction and expiry, large-map texture |
| [app_tests.cpp](tests/app_tests.cpp) | Injected production callbacks, keyboard focus after a theme shortcut, async loading, pauses, Esc never quitting, hold-to-move timing and release, replay seeding, real-GL UI/world composition, error recovery |
| [egl_test_context.h](tests/egl_test_context.h) | Offscreen application-test context creation and destruction |

The regression runner links individual test translation units. Shared fixtures are declared in [Tests.hpp](tests/Tests.hpp). Run all suites with `build/regressions` or pass one name such as `radio`, `director`, `visual` or `stalker`. Desktop startup and the production entry point are separate compilation units so tests need no source inclusion macros.

### Reproduce the cross-version comparison

The developer runs the following in a full Linux checkout with Python 3.9+ and GCC. The command pins the reference commit and checks its SHA-256 before compiling.

```bash
python3 scripts/compare_replays.py --jobs 5 --output artifacts/results/replay-comparison.json
```

For a ZIP or shallow checkout supply `--reference path/to/mazerunnerV5.4.4.cpp` from [the reference revision](https://github.com/LeEz1219/MazeRunner/blob/913fce2024cc9df77da5c0508649aa8a723d3cbf/src/mazerunnerV5.4.4.cpp). The developer can use `--seeds 2` for a quick local experiment and omit `--output` to keep release evidence intact. The full comparison uses seeds 1–100 for every size (33, 63, 101), difficulty and monster count (0, 1, 5, 10), up to 60 simulated seconds. Six extra cases exercise even 32×62 inputs and 501×501 on each difficulty. The maximum-size cases run for five seconds.

The [probe](tests/replay_probe.cpp) records initial terrain and spawns, samples state every 40 simulated ms and hashes the full verbose event stream. Each case compares outcome, elapsed game time, successful moves, actor intentions and timing, overlays, Director pressure and learning, plus event fingerprints. The script exits nonzero on any mismatch and includes up to ten examples. These are sampled observations and hashes, not a proof over every possible input. The same compiler and standard library must build both sides. Timings include process startup and tracing, and concurrent durations overlap. The developer can use them to flag possible regressions for investigation.

### Reproduce a withdrawal and a junction scan

Set Medium, 33 × 33, five monsters and seed 12. Press G and watch the HUD. The native capture at 18.600 simulated seconds shows Backstage, a 25 × 25 radio area and two withdrawal steps. The command-line example below uses the six-monster default instead.

For an isolated check, `test_suspicion_scan` in the portable suite arranges a lead at a known junction, verifies one pause, then advances one monster period and checks a physical step. `test_scan_marker` in the EGL suite compares the left and right diamond on a rendered monster and checks its disappearance at expiry. The developer can run `ctest --test-dir build/cmake -R '^(regression-stalker|render-egl)$' --output-on-failure` on an EGL-enabled build. [Portable fixtures](tests/stalker_tests.cpp) · [Rendering fixture](tests/render_tests.cpp)

## 8. Manual portable tests on macOS and Windows

These commands compile the same core suite without the Linux-specific EGL harness. They are provided for local execution; there are no bundled macOS/Windows result logs claiming they passed.

### macOS with Apple Silicon

```bash
cmake -S . -B build/portable -DCMAKE_OSX_ARCHITECTURES=arm64 -DMAZERUNNER_BUILD_GRAPHICS=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/portable --parallel
ctest --test-dir build/portable --output-on-failure
```

For a sanitizer run configure a separate Debug directory with `-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"`, build and repeat CTest.

### Windows CMD with the UCRT64 tools selected

```bat
cmake -S . -B build/portable -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DMAZERUNNER_BUILD_GRAPHICS=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/portable --parallel
ctest --test-dir build/portable --output-on-failure
```

## 9. Recorded V5.5.0 results

| Evidence | Recorded result |
|---|---|
| [Direct runner](artifacts/results/validation-summary.json) | All 32 recorded commands passed, including two director scenarios. Logs contain exact arguments, return codes and timings. |
| [Portable regressions](artifacts/results/gameplay-and-ui.log) | All nine suites passed with 7,387,278 assertions. Counts are per suite. |
| [ASan/UBSan](artifacts/results/sanitizers.log) | Same portable suite passed with address and undefined-behavior instrumentation. Leak detection was disabled. |
| [Application](artifacts/results/app.log) | Real GL drawing, injected GLFW events, stale key cancellation, time partitioning, async generation and error recovery passed. “Injected generation failure” is the intentional recovery fixture. |
| [Rendering](artifacts/results/render.log) | OpenGL 3.3, NVIDIA. Real shader compilation, geometry, depth, aspect ratio, all ten appearances, zoom and maximum-size tile map passed. |
| [Linux CTest](artifacts/results/cmake/validation.json) | Release builds of the desktop and headless targets with warnings as errors. All 29 tests passed with the optional Figma reader. |
| [Offline browser](validation/browser.log) | Keyboard and emulated touch passed on all six themes, including changing a theme without changing run settings. |
| [Rendered comparisons](validation/render-match.log) | 19 captures per source. Recoloring the goblin changed Setup and the gallery. |
| [State visibility](validation/vision.log) | All 6,000 sampled placements changed pixels between searching and hunting. This measures pixel changes rather than player recognition. |
| [V5.4.6 comparison](validation/gameplay.log) | Nine verbose 30-second simulations agreed after excluding the label and host compute time. |
| [Seed-by-seed games](artifacts/results/calibration-runs.csv) | 6,540 rows with map, seed, profile, result, simulated time and move count. |
| [Paired replays](artifacts/results/replay-comparison.json) | 3,606 identical pairs, 7,212 executions on the same toolchain. |
| [Documentation coverage](artifacts/results/documentation-coverage.json) | All 303 indexed functions and special members linked to their definitions with purpose and rationale. |

### Reproduce the two director examples

From the root, the developer first runs the headless direct build or `python3 scripts/run_validation.py --core`. The runner places the CLI at `build/maze-headless`. With CMake use `build/cmake/bin/maze-headless` for the build directory in section 2.

```bash
./build/maze-headless --simulate 63 63 5 42 50 --difficulty medium
./build/maze-headless --simulate 33 33 6 15 60000 --difficulty medium
```

At 40 ms all five remote monsters receive the first radio sector and one takes the lead. The second run shows confinement, a physical withdrawal and a return to normal precision before escape.

| Time | 33 × 33 Medium, six monsters, seed 15 |
|---|---|
| 4.600 s | Relief starts and widens the radio area to 25 × 25. |
| 6.400 s | Backstage begins at menace 76. |
| 7.800 s | Backstage ends at menace zero. |
| 11.200 s | Precision returns to normal. |
| 40.240 s | The solver escapes in 618 moves. The pack recorded 91 withdrawal steps. |

[First report](artifacts/results/director-radio.log) · [Encounter trace](artifacts/results/director-relief.log)

### Exact preset smoke outcomes

Every entry uses ten monsters and seed 42. Two invocations produced identical state and step counts through 1,000 simulated milliseconds after excluding host compute time. These short runs check reproducibility. The longer benchmark below measures escape frequency.

| Map | Difficulty | Outcome at 1,000 ms | Successful moves | Repeat identical |
|---|---|---|---:|---|
| 33×33 | Low | RUNNING | 23 | Yes |
| 33×33 | Medium | RUNNING | 25 | Yes |
| 33×33 | High | RUNNING | 22 | Yes |
| 63×63 | Low | RUNNING | 25 | Yes |
| 63×63 | Medium | RUNNING | 25 | Yes |
| 63×63 | High | RUNNING | 25 | Yes |
| 101×101 | Low | RUNNING | 25 | Yes |
| 101×101 | Medium | RUNNING | 25 | Yes |
| 101×101 | High | RUNNING | 25 | Yes |

### Escape rate and seed protocol

On 31 × 31 with five monsters, 400 runs per profile yielded 96.5% Low escapes, 72.5% Medium and 42.25% High. The independent seeds 1201–1400 and the 120-second preset tests are separate groups. The Medium confirmation uses seeds 1501–1700 at 33 × 33 with six monsters, 63 × 63 with eight and 101 × 101 with ten. See [calibration.json](artifacts/results/calibration.json) for counts and intervals.

## 10. Screenshots and their reproduction

The repository contains **19 PNG captures** produced by `tests/render_tests.cpp` through actual GL draw/readback. The harness initially emits uncompressed P6 PPM files. The Python runner converts them losslessly to PNG using its standard-library encoder. No image-generation model or external art editor produced these evidence images.

| PNG under `artifacts/screenshots/` | What it shows and how it was prepared |
|---|---|
| [setup.png](artifacts/screenshots/setup.png) | Moonkeep on Medium, 33 × 33, six monsters, 1280×960 |
| [preset-33.png](artifacts/screenshots/preset-33.png) | Small selected; exact 33×33 values and one matching preset highlight |
| [preset-63.png](artifacts/screenshots/preset-63.png) | Standard selected; exact 63×63 values |
| [preset-101.png](artifacts/screenshots/preset-101.png) | Large selected; exact 101×101 values |
| [setup-small.png](artifacts/screenshots/setup-small.png) | Default form at **800×600 framebuffer**; “small” in this filename means window size, not the Small maze preset |
| [setup-wide.png](artifacts/screenshots/setup-wide.png) | Default form at 1600×600, checking uniform fit/letterboxing |
| [setup-portrait.png](artifacts/screenshots/setup-portrait.png) | Default form at 600×1000 offscreen, checking tall-aspect robustness |
| [setup-invalid.png](artifacts/screenshots/setup-invalid.png) | Width `999`, focused field, visible validation and disabled Start |
| [loading.png](artifacts/screenshots/loading.png) | Noninteractive maze-generation screen |
| [hud.png](artifacts/screenshots/hud.png) | Seed 12 at 18.600 s on Medium, 33 × 33 with five monsters during physical withdrawal. |
| [pause.png](artifacts/screenshots/pause.png) | Pause menu drawn over the same measured 18,600-ms Backstage state. |
| [result.png](artifacts/screenshots/result.png) | Genuine escape after regenerating the same Maze object with zero monsters. The tile map is rebuilt for that terrain. |
| [states.png](artifacts/screenshots/states.png) | Monster state fixture with amber search bars and red hunting chevrons. |
| [showcase.png](artifacts/screenshots/showcase.png) | Hand-arranged 31×33 geometry/actor fixture, three hunting appearances, 1200×900 |
| [wide.png](artifacts/screenshots/wide.png) | Same showcase at 1600×600 |
| [portrait.png](artifacts/screenshots/portrait.png) | Same showcase at 600×1000 |
| [zoom.png](artifacts/screenshots/zoom.png) | Same showcase after two positive zoom steps (1.25² = 1.5625×) |
| [monsters.png](artifacts/screenshots/monsters.png) | Arranged 31×31 gallery with all ten hunting appearances, knight, and exit, 1500×1000 |
| [game.png](artifacts/screenshots/game.png) | Naturally generated **33 rows × 33 columns**, Medium, six monsters, seed 42, at 1,000 ms, without UI overlay; the overlay is drawn from the solver’s current cell |

The largest 501×501 map is also drawn and checked for GL errors, but no giant-map screenshot is saved by that test. The game/result screenshots are from real simulation states; the showcase/gallery intentionally position entities for inspection. `app_tests.cpp` separately injects a Caught outcome to verify result-screen routing, so that test is not evidence of a naturally occurring capture trajectory.

To regenerate all captures on the supported Linux harness:

```bash
python3 scripts/run_validation.py --graphics
```

For the HUD fixture, launch with `--seed 12`, select Medium, 33 × 33 and five monsters. Press G. The recorded frame is at 18.600 simulated seconds.

Pixel-identical output can vary across GL drivers and rasterization environments. The tests check geometry, invariants, visibility, and color ranges rather than claiming universal screenshot hashes across platforms. The package hashes identify the supplied PNG bytes only.

![V5.5.0 result from a real zero-monster escape](artifacts/screenshots/result.png)
### Refresh evidence after a source change

Use `python3 scripts/verify_package.py --check-guide` for a read-only report. Add purpose and rationale rows for new definitions first. The refresh command only repairs unambiguous locations and refuses to write a partial index. A failed audit leaves approved checksums unchanged. Verify the new build, screenshots and balance results before publishing.


For a behavior-preserving change, the developer refreshes the source guide and registers new files in CMake and the [kit file list](scripts/devkit-files.txt). The developer can run these checks from a complete Linux checkout with the desktop build dependencies. The audit checks the current source digest against direct validation, replay and calibration records. It also checks the registered CTest suites and rejects mismatches against the pinned v5.4.4 reference.

```bash
python3 scripts/run_validation.py --all
python3 scripts/run_cmake_validation.py --generator Ninja --jobs 2 --figma
python3 scripts/run_calibration.py
python3 scripts/compare_replays.py --jobs 5 --output artifacts/results/replay-comparison.json
python3 scripts/verify_package.py --refresh-guide
python3 scripts/audit_documentation.py
python3 scripts/verify_package.py
python3 tests/test_release_tools.py
```

Future intentional behavior changes need their own reviewed comparison criteria. The developer should keep the historical reference and its checksums available so developers can inspect the first divergence.

### Rebuild the release ZIP

Reproducing the published bytes requires a pristine checkout or extracted release. The archive script verifies the manifest first, sorts its entries, fixes ZIP timestamps and uses standard-library DEFLATE. Reproducing the exact compressed bytes also requires compatible zlib output. After a change or evidence rerun, the developer audits the new tree before packaging. New runtime measurements have their own hashes. The audit reports unlisted local files and excludes them from the kit. The developer controls membership by editing [scripts/devkit-files.txt](scripts/devkit-files.txt) before running the audit.

```bash
python3 scripts/verify_package.py
python3 scripts/package_devkit.py
python3 scripts/package_devkit.py --check
```

The archive is written to `dist/MazeRunner-V5.5.0-Documentation-and-Validation.zip`. Its top-level folder is `MazeRunner-V5.5.0/`. Verification works from a fresh extraction with Python 3.9 or newer, without Git, network access or compiled binaries. The developer can compare the archive digest printed by the packager against the distributor's published SHA-256.
## 11. Native desktop acceptance checklist

After a native graphical build, the tester records the OS, architecture, compiler, GLFW and GLEW versions, graphics device, driver, source hash and seed selection. The following checks cover window behavior on each target platform.

1. **Startup.** A launch without arguments opens Setup without terminal prompts. The window and Setup show V5.5.0. The defaults are Moonkeep, Medium, 33 × 33 and six monsters. Normal logs appear in the terminal when play starts.
2. **Presets.** The tester selects Small (33 × 33), Standard (63 × 63) and Large (101 × 101) in turn. Only the matching size is highlighted. Changing one dimension to a different valid odd value clears the highlight.
3. **Validation.** A dimension of `30` normalizes to `31` after focus changes and play starts. Empty fields, width `999` and count `11` produce a visible error and disable Start. Zero and ten monsters are both valid.
4. **Controls.** The tester checks the mouse, Tab, Shift+Tab, Enter and numeric editing. A press inside a button followed by release outside cancels activation. Click targets stay aligned after resizing and at high DPI. Esc while editing returns focus to Start. A second Esc on Setup has no effect.
5. **Loading and graphics.** A large maze with ten monsters displays Loading before play. The tester checks the themed floors, raised walls, lights, knight, ring, exit and ten distinct monsters at close zoom. All monsters remain still for ten seconds without input while the HUD displays “MOVE OR PRESS G TO START”.
6. The player holds a direction key in a corridor. The knight steps immediately and continues until key release or a wall. Switching windows while holding the key must cancel movement after focus returns and play resumes. The HUD can show both SEARCH and HUNT counts. At close zoom, the tester checks gold, orange and red eyes, the amber search bar and the red hunting chevron.
7. **Automatic play.** The tester enables auto-solve with G and the HUD button. The route connects the current player location to the exit, updates as play progresses and turns amber when crossing a monster. Across suitable seeds, the logs show “Heard by”, “INTERCEPTING”, “SEARCHING”, bounded waiting, evasion, recovery and boldness. High can also produce “SPOTTED the player”.
8. **Pause and focus.** Both Esc and Pause freeze time and positions. The modal blocks movement. After several seconds the player can resume. Switching applications and returning requires explicit resume.
9. **Display.** The tester checks wheel and +/- zoom, Home to fit, wide and tall windows, aspect ratio, HUD separation and pointer alignment. Minimizing and restoring should cause no crash or GL error. A 501 × 501 maze should remain responsive without saturating a CPU core when vsync is disabled.
10. With zero monsters the tester can verify the escape screen, elapsed time and step count. Play Again reuses a fixed `--seed`. Other replays select fresh seeds. Change Setup returns the player to configuration.
11. **Shutdown.** The tester verifies an orderly exit through the UI, Q and the native window close control, and records any startup, shader, DLL or driver errors with the platform details.

12. **Themes.** From the opening screen, press Right and then Enter. Confirm the game starts in Neon Eclipse. Cycle through all six menus, including both wrap directions. Check identical settings after each switch. Compare the gate, floor, wall, route and light at fit and close zoom. Open the standalone browser download offline and repeat with keyboard and touch.

## 12. Troubleshooting by symptom

“Direct .fig import is disabled” indicates that the selected executable lacks the optional reader. The developer checks the binary path and rebuilds with `MAZERUNNER_FIGMA=ON`. An unknown `--art` option indicates a build without the export reader. The `--help` output lists available options. If a drawing appears unchanged, the developer can inspect `--check-art` output for fallback, unsupported layers or duplicate filenames. Missing PNG or Expat libraries require the corresponding development packages and a new CMake configuration. The project root contains both `CMakeLists.txt` and `src`.

| Symptom | Likely cause and concrete check |
|---|---|
| Source file not found | The developer should confirm the working directory is the extracted package root and the file is under `src/`; check for an accidental `.cpp.txt` extension |
| `GL/glew.h` or `GLFW/glfw3.h` missing | The developer should install the development packages for the same compiler/architecture; do not use the test adapters for the real game |
| `std::clamp`, `string_view`, or other C++17 names missing | The developer should confirm `-std=c++17` is present and the compiler is sufficiently recent |
| Undefined GLFW/GLEW/GL symbols | The developer should check library spellings, source-before-library order, and matching static/DLL selection; use the platform-specific command rather than copying Linux flags to Windows/macOS |
| Windows executable cannot find a DLL | The developer should restore UCRT64 `bin` at the front of PATH or copy the matching non-system runtime DLLs next to the executable |
| Windows format/architecture mismatch | The developer should check x86-64 compiler, DLLs, and import libraries all come from UCRT64; do not mix 32-bit or MSVC artifacts |
| macOS incompatible architecture | The developer should check `uname -m`, `file` on the executable/libraries, and `brew --prefix`; avoid mixing Rosetta Intel and arm64 dependency trees |
| macOS library not loaded | The developer can inspect `otool -L`; ensure the linked Homebrew libraries exist on that machine rather than assuming a copied executable includes them |
| GLFW initialization/window creation failure | The developer should check the native desktop session and graphics driver; a display-less shell needs headless simulation or the separate EGL test harness |
| GLEW or OpenGL 3.3 capability failure | The developer can inspect the exact error and actual context/driver support; the source only tolerates its narrow documented no-GLX-on-Wayland loader case |
| EGL test initialization failure | The developer should check Linux Mesa surfaceless EGL availability and `libEGL.so.1`/`libGL.so.1`; native graphical GLFW can work even when this particular harness cannot |
| A test's expected outcome differs on another toolchain | The developer should preserve source/configuration, compare semantic invariants, and account for standard-library random-distribution differences; do not compare `compute_ms` |
| Large-map sprites look tiny | The player can zoom in because the 1× view fits the entire map, and a 101×101 grid gives each actor fewer screen pixels than a small map |
| `RUNNING` despite exit code zero | The simulation reached its duration ceiling. The outcome field determines whether the player escaped |
| Monsters do not move at the start | Intended since V5.4.2: they wait for the first move or auto-solve toggle; the HUD shows the start prompt |
| Esc does not quit | The player exits with Q outside text fields or the QUIT button |
| `Maze terrain changed without rebuild_graph()` | A debug build (no `NDEBUG`) detected code editing `grid` without calling `rebuild_graph()`. Terrain edits require a rebuild |
| Release build feels slower than expected on huge maps | The developer should confirm `-DNDEBUG` (or CMake `Release`) is used; without it the debug terrain hash runs every frame |
| No logs | The developer should remove `--quiet`; a GUI-only Windows subsystem build or output redirection also changes where logs are visible |
| Checksum verification fails after testing | The runner regenerates logs and screenshots. The developer can compare against a fresh checkout, or run `scripts/audit_documentation.py` to re-record an intended change |

## 13. Official dependency references

The commands in this guide target the modular source tree. The dependency references below were checked on **2026-11-17**. For reproducibility, the developer records the installed versions alongside each build.

| Reference | What it supports |
|---|---|
| [GLFW application build guide](https://www.glfw.org/docs/latest/build_guide.html) | Loader-header order, Unix metadata linking, macOS framework linkage, Windows `GLFW_DLL` |
| [GLFW compatibility notes](https://www.glfw.org/docs/latest/compat.html) | macOS core/forward-compatible contexts and platform OpenGL constraints |
| [Ubuntu GLFW development package](https://packages.ubuntu.com/noble/libglfw3-dev) | Ubuntu package identity for GLFW headers/development linkage |
| [Ubuntu GLEW development package](https://packages.ubuntu.com/noble/libglew-dev) | Ubuntu package identity for GLEW development files |
| [Apple Command Line Tools installation](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools) | `xcode-select --install` and the command-line toolchain alternative to full Xcode |
| [Homebrew installer](https://brew.sh/) and [installation documentation](https://docs.brew.sh/Installation) | Official installation options and Apple Silicon `/opt/homebrew` prefix |
| [Homebrew GLFW](https://formulae.brew.sh/formula/glfw), [GLEW](https://formulae.brew.sh/formula/glew), [pkgconf](https://formulae.brew.sh/formula/pkgconf) | Formula names and metadata-tool availability |
| [MSYS2 getting started](https://www.msys2.org/) | Native Windows toolchain installation entry point |
| [MSYS2 updates](https://www.msys2.org/docs/updating/) | Full upgrades and rerunning updates after core-process restart |
| [MSYS2 environments](https://www.msys2.org/docs/environments/) | UCRT64 prefix/toolchain/runtime distinction |
| [UCRT64 GLFW package](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-glfw) | Matching package, DLL and import-library files |
| [UCRT64 GLEW package](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-glew) | Matching package, DLL and import-library files |
| [CMake command-line manual](https://cmake.org/cmake/help/latest/manual/cmake.1.html) and [CTest manual](https://cmake.org/cmake/help/latest/manual/ctest.1.html) | Configure/build commands and test execution |
| [CMake FindGLEW](https://cmake.org/cmake/help/latest/module/FindGLEW.html) and [FindOpenGL](https://cmake.org/cmake/help/latest/module/FindOpenGL.html) | Imported graphics dependency targets |
| [Homebrew CMake](https://formulae.brew.sh/formula/cmake) and [Ninja](https://formulae.brew.sh/formula/ninja) | Native macOS build-tool packages |
| [MSYS2 UCRT64 CMake](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-cmake) and [Ninja](https://packages.msys2.org/packages/mingw-w64-ucrt-x86_64-ninja) | Matching Windows build-tool packages |
