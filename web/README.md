# Maze Runner for browsers

[Download MazeRunner.html](https://github.com/LeEz1219/MazeRunner/raw/refs/heads/main/web/MazeRunner.html)

The player saves the HTML file, opens it in a current browser with JavaScript, WebAssembly and WebGL 2 enabled, and selects **Enter the Maze** or presses Enter. The file opens directly on the same setup menu as the Ubuntu game. Only this file is needed. A mail attachment preview or a GitHub source preview may display text instead of running the game. In that case the player downloads the file first and opens it in a browser.

The first successful move starts the clock and releases the monsters. The knight enters at the left edge and escapes through the green gate near the bottom right. The maze has raised gray walls and black corridors. A blue ring identifies the knight. An amber bar marks a searching monster and a red chevron marks a hunting monster. Moving around a corner can break line of sight. Standing still lets scent decay, although nearby monsters can still find the knight.

| Action | Keyboard and mouse | On-screen control |
| --- | --- | --- |
| Move one cell or hold to repeat | WASD or arrow keys | Direction pad on touch and narrow screens |
| Toggle automatic movement | G | Auto-solve |
| Pause or resume | Esc | Pause or Resume |
| Zoom around the knight | Wheel or + and − | + and − on touch screens |
| Fit the whole maze | Home | Fit on touch screens |
| Start another run with the same settings | Enter on the results screen | Play Again |

The initial maze has 31 columns and 21 rows on all devices, with five monsters on Medium. Small, Standard and Large select 33 × 33, 63 × 63 and 101 × 101. Custom dimensions run from 5 to 501 cells per side and even numbers round up. Large maps benefit from zoom. The browser may take longer to generate or solve the largest custom mazes. Zero monsters allows practice. A very small maze may have fewer free spawn cells than the selected count.

**How to Play** in the setup summary opens the browser controls for fullscreen and a custom seed. The F1 key opens the same panel. **Quit** leaves the game inactive until the player closes the tab or selects **Return to Menu**.

The optional seed accepts an integer from 0 to 4294967295. A blank field draws a fresh seed for each new game. An explicit seed stays in effect for Play Again until the player clears the field. Matching dimensions, difficulty, count, seed and browser build reproduce the same layout and spawns. Different C++ standard libraries can shuffle differently, so a desktop run may differ.

## Implementation

The browser build compiles the existing C++17 generator, simulation, Director, individual monster decisions and solver to WebAssembly. The input adapter in [bridge.cpp](bridge.cpp) calls the same Maze methods as the desktop application. Elapsed foreground milliseconds advance the simulation. Switching tabs or losing focus pauses play, and resuming discards time spent away. The solver can wait or backtrack. Its colored route changes as the knight moves. Amber indicates that every current route is occupied.

The browser draws the maze with the original [Renderer](../src/graphics/Renderer.cpp) and [geometry](../src/graphics/Geometry.cpp). The same C++ code sets wall shading, the black background, camera projection, route colors, sprites and monster cues. The desktop browser layout also uses [UiRenderer](../src/ui/UiRenderer.cpp) for the HUD, pause and results. [board.js](board.js) places accessible controls over the native widget rectangles. Touch and narrow screens keep the same playfield renderer with controls outside the maze.

The [setup screen](setup.js) uses the native pixel font, control positions and sprite artwork from the desktop sources. Narrow screens stack the same controls vertically. The build adapts the GLSL version and precision declarations for WebGL 2. The desktop shader bodies and game sources stay unchanged. The CLI, terminal logging and runtime art imports remain desktop features. To change the monsters, the developer regenerates the desktop sprite header through the [art pipeline](../art/README.md) and rebuilds the HTML.

## Building and testing

On Ubuntu 24.04, the developer runs the following commands from the repository root. The build uses the distribution's Emscripten package, Node.js and Python 3. The player's computer needs none of these build tools.

```bash
sudo apt-get update
sudo apt-get install -y emscripten nodejs python3
bash web/build.sh
```

The script builds the module and runs [the core tests](test-core.cjs) before [package.py](package.py) embeds it with all images, styles, sprites, lettering and scripts in `build/web/MazeRunner.html`. The game makes no network requests. A developer with Google Chrome installed can run the offline browser tests from the repository root with npm installed.

```bash
npm install --no-save --ignore-scripts --no-audit --no-fund playwright-core@1.56.1
node web/test-browser.cjs build/web/MazeRunner.html
```

The tests run the file directly in Chromium with networking disabled, using keyboard and emulated touch input. They compare the 1280 × 960 [setup screen](../artifacts/screenshots/setup.png), fixed [HUD and wall regions](../artifacts/screenshots/hud.png) and the [pause](../artifacts/screenshots/pause.png) and [results](../artifacts/screenshots/result.png) panels against Ubuntu screenshots. Separate checks verify neutral stone and black corridors on desktop and touch screens without assuming a particular maze layout. The default executable is `/usr/bin/google-chrome`. The environment variable `CHROME_BIN` selects a different Chromium executable.

After validation, the maintainer copies the rebuilt file to `web/MazeRunner.html` and commits it with the source changes. [The browser workflow](../.github/workflows/browser.yml) independently exercises the committed download and a fresh build. The bundled font comes from the native UI glyphs. The optional `python3 web/lettering.py` command regenerates it with FontTools after a glyph change.
