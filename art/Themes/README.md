# The six maze themes

Desktop and browser runs share the maze renderer. Choose a theme on the setup screen. It affects the art, lighting, route colour, HUD and menus. Monsters, collision rules and maze generation stay the same. The board captures below use the same 31 × 31 Medium game with five monsters and seed 42.

| Theme | Menu artwork | Game | Materials |
| --- | --- | --- | --- |
| **Moonkeep** | ![Moonkeep landscape](moonkeep/menu.png) | ![Moonkeep maze](moonkeep/board.png) | Violet stone, Slate floor, Wall torch, Wild ivy, Castle gate. [Tile sheet](moonkeep/tiles.png) |
| **Neon Eclipse** | ![Neon Eclipse landscape](neon-eclipse/menu.png) | ![Neon Eclipse maze](neon-eclipse/board.png) | Neon alloy, Light grid, Power core, Circuitry, Warp gate. [Tile sheet](neon-eclipse/tiles.png) |
| **Sakura Moon** | ![Sakura Moon landscape](sakura-moon/menu.png) | ![Sakura Moon maze](sakura-moon/board.png) | Clay tiles, Cedar path, Lantern, Blossoms, Torii gate. [Tile sheet](sakura-moon/tiles.png) |
| **Frostwatch** | ![Frostwatch landscape](frostwatch/menu.png) | ![Frostwatch maze](frostwatch/board.png) | Glacial ice, Frozen lake, Ice lamp, Crystals, Frost gate. [Tile sheet](frostwatch/tiles.png) |
| **Ember Crown** | ![Ember Crown landscape](ember-crown/menu.png) | ![Ember Crown maze](ember-crown/board.png) | Basalt, Cinder path, Brazier, Obsidian, Forge gate. [Tile sheet](ember-crown/tiles.png) |
| **Sunken Keep** | ![Sunken Keep landscape](sunken-keep/menu.png) | ![Sunken Keep maze](sunken-keep/board.png) | Sea stone, Tidal floor, Moon pearl, Coral, Reef gate. [Tile sheet](sunken-keep/tiles.png) |

## Changing the art

[The atlas manifest](tilesets.json) lists the six sheets in the order used by the native and browser selectors. Each folder includes the menu landscape and logo, a transparent tile sheet and an example from the offline browser test. The renderer reads only the landscape and tile artwork.

The logical cell is 24 × 24. Each 24 × 40 frame starts ten pixels above its cell. Rows 0–7 are walls and rows 8–15 are floors. Add 1 for north, 2 for east, 4 for south and 8 for west when the neighbour has different solidity. This sum selects a column. For example, a wall with open floor on its south and west edges uses column 12. In row 16, columns 0 and 1 hold lights, 2 through 5 hold ornaments, and 6 holds the gate.

Keep each PNG at its current dimensions. Tile sheets support up to 256 RGBA colours. For a palette change, check the [native palette](../../src/graphics/Themes.cpp), [browser styles](../../web/style.css) and [manifest](tilesets.json) together. Regenerate the embedded theme data after any artwork change. The generator requires Python and Pillow. The normal C++ build uses the committed header and needs neither.

```bash
python3 scripts/embed_themes.py
python3 scripts/embed_themes.py --check
cmake --build build/cmake --parallel
ctest --test-dir build/cmake -R 'regression-(visual|ui)|(render|app)-egl' --output-on-failure
bash web/build.sh
node web/test-browser.cjs build/web/MazeRunner.html
```

The native build indexes gradients to 256 colours for each landscape. The browser menu uses the original PNGs. Both builds use the same lossless tile colours. See [browser dependencies](../../web/README.md) for the offline test and [character art](../README.md) for independent sprite overrides.
