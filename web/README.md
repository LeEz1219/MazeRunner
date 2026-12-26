# Maze Runner for browsers

[Download MazeRunner.html](https://github.com/LeEz1219/MazeRunner/raw/refs/heads/main/web/MazeRunner.html)

Save the file and open it in a browser with JavaScript, WebAssembly and WebGL 2 enabled. The game runs offline from that single file. If GitHub or a mail preview shows source code, open the saved file directly in the browser.

## Start a run

Press Enter on the opening screen to play **Moonkeep** on Medium with a **33 × 33** maze and **six monsters**. For a quiet practice run, set Monsters to zero. Move right from the entrance on the left. The first successful step or enabling auto-solve starts the clock and releases the monsters. Reach the green gate near the bottom right without touching a monster.

Version 5.5.0 includes **Moonkeep**, **Neon Eclipse**, **Sakura Moon**, **Frostwatch**, **Ember Crown** and **Sunken Keep**. Choose a theme below the menu. On smaller screens, tap the theme name to open the list or use the adjacent arrows. Each theme has its own setup artwork, maze, lighting and controls. Switching themes preserves the difficulty, maze size, monster count and seed. The browser remembers the theme when local storage is available. If storage is blocked, you can still switch themes until you close or reload the page.

Choose **33 × 33**, **63 × 63** or **101 × 101**, or select **Custom** for a rectangle. Each side accepts 5 to 501 cells. Even numbers round up. Set the count from 0 to 10 monsters. Small custom mazes can have fewer available spawn cells. Very large mazes can take longer to generate and solve.

| Action | Keyboard and mouse | On-screen control |
| --- | --- | --- |
| Move one cell or hold to repeat | WASD or arrow keys | Direction pad on touch and narrow screens |
| Toggle automatic movement | G | Auto-solve |
| Pause or resume | Esc | Pause or Resume |
| Zoom around the knight | Wheel or + and − | + and − on compact screens |
| Fit the whole maze | Home | Fit on compact screens |
| Start another run with the same settings | Enter on the results screen | Play again |
| Return to setup | Select a button with Tab and Enter | New game while paused or Change setup after a run |

Hold a second direction before a corner. Your knight keeps moving along the open corridor and turns when the new direction becomes available. Release a key to return control to a direction you still hold. Losing focus pauses the run and clears held input. Resume explicitly when you return.

An amber bar marks a search and a chevron marks a hunt. Breaking line of sight and pausing in a safe spot can help you lose a pursuer. Nearby monsters may still find you. The solver can wait or backtrack. A route highlighted in amber may lead through a monster.

Select **How to play** or press F1 on the setup screen to choose a seed or toggle fullscreen where supported. **Q** outside an edit field or **Quit** stops play. Close the tab or choose **Return to menu**.

The optional seed accepts an integer from 0 to 4294967295. Leave it blank for a fresh seed on every run. A fixed seed stays active for Play again until cleared. Matching dimensions, difficulty, count, seed and browser build reproduce the same layout and spawns across themes. A native build with a different C++ standard library can shuffle differently.

## Implementation

[bridge.cpp](bridge.cpp) connects the browser to the C++17 maze generator, simulation, Director, individual monster decisions and solver compiled to WebAssembly. [game.js](game.js) tracks physical keys and pointers and forwards foreground time in increments of at most 250 ms per animation frame. Resuming discards the time spent away.

The browser shares the native [Renderer](../src/graphics/Renderer.cpp), [geometry](../src/graphics/Geometry.cpp) and [themes](../src/graphics/Themes.cpp). The build adapts shader version and precision declarations for WebGL 2. In a desktop browser, [UiRenderer](../src/ui/UiRenderer.cpp) paints the HUD, pause and results, with [board.js](board.js) placing accessible controls over native widget rectangles. Touch and narrow screens use compact controls around the same playfield.

The [setup screen](setup.js) uses HTML controls and the menu artwork in [tilesets.json](../art/Themes/tilesets.json). The order of the themes matches the C++ theme index. The CLI, terminal logging and runtime art imports remain desktop features. Follow the [art pipeline](../art/README.md) to regenerate the embedded sprites after changing the monsters, then rebuild the HTML.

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

The [core tests](test-core.cjs) check all presets and difficulties, verify that a fixed seed produces identical terrain, spawns and early solver decisions under all six themes, and exercise held input. The [browser tests](test-browser.cjs) run the local file in offline Chromium with keyboard and emulated touch input. They check setup, theme switching, storage fallback, rendered maze pixels, held movement, zoom, pause, auto-solve, replay, capture and escape. Screenshots go to `build/web/screens/`. Set `CHROME_BIN` to use a Chromium executable other than `/usr/bin/google-chrome`.

After validation, the maintainer copies the rebuilt file to `web/MazeRunner.html` and commits it with the source changes. [The browser workflow](../.github/workflows/browser.yml) independently exercises the committed download and a fresh build. The bundled font comes from the native UI glyphs. The optional `python3 web/lettering.py` command regenerates it with FontTools after a glyph change.
