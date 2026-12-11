# MazeRunner v5.4.5 graphics design

**Designers** can go straight to the [complete Figma brief](#figma-brief-for-a-complete-redraw). It covers all the screens and characters, with a starter pack, worked examples and a handoff checklist. The visual principles below explain which details players rely on.

**Developers** can start at [the rendering reference](#1-existing-graphics-implementation). Sections 1–7 cover implementation and tests. Section 8 preserves the proposed Figma collaboration roadmap.

## Original design philosophy

A player looking at a crowded maze needs to answer three questions quickly: Where is the knight? Which squares can it enter? What is the nearest monster doing? The original graphics guide connects each of those decisions to a drawing choice. Start your redesign by looking at the [game at fit zoom](artifacts/screenshots/game.png) and the [character gallery](artifacts/screenshots/monsters.png).

**Give the maze depth while keeping its directions easy to read.** The black corridors show where the knight can walk. Raised gray walls, a brighter top edge and darker exposed sides make the solid cells legible. The fixed 25-degree tilt lets you see wall height while up, down, left and right still correspond to the maze grid. If you add stone detail, zoom out to a whole maze. A crack in a wall should still read as a mark on stone. If it looks like an opening, reduce its contrast.

**“Use silhouette to distinguish creatures before relying on color.”** That principle from the original guide matters most when a character is only a few pixels across. A bat’s wings, a spider’s spread legs and a mushroom’s cap should identify them even if all three are drawn in the same ink. Leave gaps between limbs and keep the feet aligned when the character turns. The small knight and blue ring help the player find their own piece among ten distinct monsters. [Original redesign guidance](https://github.com/LeEz1219/MazeRunner/blob/70e9affae3c6ee5bdf2fc45803ad62b15ef85560/02-AI-Graphics-and-Redesign.md#9-redesign-path-a-keep-the-single-file-art-pipeline)

**Give color a consistent job.** The green exit marks the destination. A monster’s gold, orange and red eyes tell the player whether it is roaming, searching or hunting. The small amber diamond beside a searching monster points down the corridor it checked. An amber line across the floor describes risk on the player’s route. In a new drawing, keep those two cues distinguishable by shape and placement. Check the same scene both at fit zoom and close up. [HUD example](artifacts/screenshots/hud.png)

**Let the player trust what they see and click.** The knight’s bob and a creature’s hover give the pieces life while their positions still read as single grid cells. Keep each actor’s footprint and the player marker readable beside walls. Apply the same principle to menus: the visible button should occupy the area that responds to a click, and a keyboard player should be able to see which button has focus. The original guide includes single-file pixel art, texture sheets and 3D characters as different redesign paths. The exercise below uses the art pipeline that ships with v5.4.5.

## Figma brief for a complete redraw

**Your job is to design what the player sees.** Redraw the menus, in-game controls, player, exit and ten creatures. Show how stone, paths and markers look together. The developer will make the buttons work, build the maze, move the characters and put your art into the game. You can finish the entire assignment in Figma.

[Download the Figma starter pack](design/MazeRunner-v5.4.5-Figma-starter.zip) · [See the current setup](artifacts/screenshots/setup.png) · [See a chase](artifacts/screenshots/hud.png) · [Meet the cast](artifacts/screenshots/monsters.png)

**Start with a small review.** Show one redesigned Setup screen, a knight and a goblin side by side, and a corner of the maze with both characters in it. Ask the reviewer to point to the player, identify the selected difficulty and find the button to start. If any answer takes a second look, fix that before drawing the other nine creatures. Once the style is agreed, use the full checklist below.

### What to send at the end

Send **one editable Figma link and one ZIP**. This is a suggested handoff for a full redraw. For this game, keep each character drawing at 20 × 20 pixels. The folder names and review boards below are a way to keep the work easy to check.

| Inside your ZIP | What goes there | Size of each exported PNG |
|---|---|---|
| **Characters** | 12 separate drawings with transparent backgrounds. Use the exact names in the cast list below. | 20 × 20 pixels |
| **Screens** | 10 complete screen previews, from `01-setup.png` to `10-caught.png`. Use the names in the screen list. | 1000 × 760 pixels |
| **Review** | Four boards named `controls.png`, `cast.png`, `world.png` and `sizes.png`. Their contents are described below. | Choose a frame size that fits the content. Export at 1× with readable labels. |

That makes **26 PNGs** for the standard handoff. Only the 12 character files go through the game's artwork conversion. Screen previews show how the developer should assemble the interface. The four boards explain variations and behavior. Keep the editable originals in Figma. You can leave programming, spreadsheets, file conversion and testing the game to the developer.

### Set up your Figma file

1. Unzip the starter pack. Open **OPEN-FIRST.html** in a browser to see the reference sheets. Keep the folders together. The pack contains SVGs you can drag into Figma and PNGs of the running game.
2. Create a Figma Design file. Use six named sections on one page, or separate pages if you prefer. Label them **Start**, **Components**, **Screens**, **Characters**, **World** and **Review**. In Start, record the date, what is approved and anything still undecided.
3. Set the file's color profile to **sRGB**. Put reference images on locked layers. Keep your redesigned layers above them. Name layers by what they do, such as **Start button**, **Difficulty selected** or **Eyes**.
4. On Screens, make a **1000 × 760** frame. Drag `layouts/01-setup.svg` into it at X 0, Y 0, width 1000, height 760. Lock this guide, then build your own components over it. The guide's lettering is made of shapes. Copy the words from `Screen-copy.txt` into editable text layers. Hide the guide to check that your design stands on its own.
5. Use the ten layouts as size and spacing references. The area labeled **MAZE PREVIEW** is a placeholder. Fill it with a crop of the playfield from `captures/hud.png` or your new maze example. Remove the placeholder label. Keep the game's controls out of the crop so they don't appear twice.

### A. Draw ten screen previews

These are ten moments in one game. Reuse the same components and duplicate frames for changes of state. The **HUD** is the strip that shows the player's time, steps and danger level during play.

| Frame and export name | What the player must be able to see |
|---|---|
| `01-setup` | Title and version, three difficulty cards with two short descriptions each, Small / Standard / Large presets, Width, Height and Monsters fields with minus and plus buttons, ten monster slots, run summary, knight, instructions, **Enter the Maze** and **Quit**. Show Medium, width 31, height 21 and five monsters. None of the square presets is selected. |
| `02-error` | Duplicate Setup. Type **999** in Width. Show **WIDTH MUST BE BETWEEN 5 AND 501.**, **CHECK SETTINGS** in the summary and a visibly unavailable start button. Keep the field easy to find and fix. |
| `03-loading` | Center the knight above **CARVING YOUR MAZE...** and **PREPARING PATHS AND MONSTERS**. This is a short wait with no choices or percentage. |
| `04-ready` | Show the maze, knight, exit, **MOVE OR PRESS G TO START**, **AUTO-SOLVE: OFF**, **PAUSE** and the bottom keyboard hints. The clock has yet to start. |
| `05-playing` | Show elapsed time, difficulty, steps, **NORMAL**, the M number, RADIO count and search area. Turn auto-solve on and draw the normal route. Leave the alert space empty for a quiet moment. |
| `06-search` | Show **5 SEARCHING** in orange. Show one creature looking down a passage with a small amber diamond on that side. Keep the eyes and the diamond separate. |
| `07-hunt` | Match the [busy example](artifacts/screenshots/hud.png). Fit **BACKSTAGE M57**, **RADIO 2**, **21X25**, **MEDIUM**, **12.4 S**, **114 STEPS** and **3 HUNTING**. Hunting takes priority over searching in the alert space. Show a risky amber route. |
| `08-paused` | Keep the maze and status visible behind an opaque panel. Show **PAUSED**, **TAKE A BREATHER.**, **RESUME**, **NEW GAME** and **QUIT**. Resume has keyboard focus. Hide the two live play buttons. |
| `09-escaped` | **YOU ESCAPED!**, time in seconds, steps, **PLAY AGAIN**, **CHANGE SETUP**, **QUIT**. Give Play Again the strongest emphasis and keyboard focus. |
| `10-caught` | Reuse the result layout. Change the heading to **CAUGHT!** and show a different time and step count. Make the outcome clear even in grayscale. |

![Current Setup screen with difficulty cards, numeric fields, monster slots and summary](artifacts/screenshots/setup.png)

### B. Build reusable controls and show how they change

On **Components**, make each control once and reuse copies linked to that original. On **Review**, arrange the examples below in labeled rows on the **controls** board. You only need one example of a shared style for each state.

| Row | What to draw side by side |
|---|---|
| Main and secondary buttons | Use **ENTER THE MAZE** and **QUIT**. Show resting, pointer over, keyboard focus and pressed. Add an unavailable version of Enter the Maze. Keep the same outer size in every state. |
| Difficulty cards and presets | Show selected, unselected, hover and focus. Include **Medium selected while High has keyboard focus**. A persistent underline can show the choice while an outline shows where the next key press will go. |
| Number fields and steppers | Show normal, selected text ready to replace, typing, empty and invalid. Draw the separate minus and plus buttons. Test 5, 31, 501 and 999. An even width of 20 becomes 21 in the summary. |
| Monster slots and messages | Show 0, 5 and 10 occupied slots. Leave room for **HEIGHT MUST BE BETWEEN 5 AND 501.**, **MONSTERS MUST BE BETWEEN 0 AND 10.** and **COULD NOT CREATE MAZE. TRY A SMALLER SIZE.** in the same message area, one at a time. |
| In-game controls and status | Show auto-solve on and off, Pause, the start prompt, NORMAL / RELIEF / BACKSTAGE, and the quiet / searching / hunting alternatives. Try **M100**, **RADIO 123** and **10 SEARCHING** for fit. Keep the written labels visible alongside color. |
| Color and type | Label swatches for surface, panel, text, muted text, focus, selection, success, warning and error. Show heading, button, field, helper and HUD text with font name, weight, size, line spacing, letter spacing and color. Include a long label at its intended size. |

**Worked example.** In the Setup frame, draw a 500 × 56 rectangle at X 50, Y 658. Center **ENTER THE MAZE** inside. Turn it into a component, duplicate it for the other states and keep the entire rectangle clickable. On the board, outline the click area in a contrasting color and add a note such as “Enter starts loading when all three numbers are valid.” Keep the outline and note off the finished screen. If you move the button, show its new position, including the click area.

Use these current positions as a starting point. X is the distance from the left of the outer frame and Y is the distance from the top. All measurements are in Figma pixels.

| Element | X, Y | Width × height |
|---|---|---|
| Low, Medium, High | 50, 158 · 272, 158 · 494, 158 | 206 × 116 each |
| Run summary | 730, 158 | 220 × 556 |
| Enter the Maze / Quit | 50, 658 · 568, 658 | 500 × 56 · 132 × 56 |
| Top status strip | 18, 16 | 964 × 62 |
| Auto-solve / Pause | 560, 22 · 836, 22 | 260 × 48 · 130 × 48 |
| Maze area at the design size | 0, 94 | 1000 × 608 |
| Bottom hints | 18, 711 | 964 × 35 |
| Pause / result panels | 284, 224 | 440 × 332 · 440 × 396 |

Keep important text and controls outside the maze during play. Pause and result panels intentionally cover part of it. The current lettering uses a tiny block alphabet. A new font can communicate your visual direction. Mark it as a proposed change and include the font family and a link to its source. You can leave individual letter drawings out unless a new pixel alphabet is part of the assignment.

### C. Draw the knight, exit and ten creatures

The characters in this version are small flat drawings that face the player. Each **master** is the one drawing the game uses. Put the shading, shine, cloth, fur or stone markings directly into that drawing. One facing per character is enough. The game handles turning and hovering, and draws the blue player ring.

![The knight, exit and ten monsters together in the game](artifacts/screenshots/monsters.png)

| Exact filename | What should still read at a tiny size |
|---|---|
| `knight.png` | A clear helmet and plume, with a distinct shield side. Leave the blue ring out of the file. |
| `exit.png` | A green doorway with an open center. Keep the opening easy to see beside a gray wall. |
| `goblin.png` | Wide pointed ears and a compact body. |
| `demon.png` | Two high horns and broad shoulders. Separate the horn tips from the head. |
| `wraith.png` | A hood and tapering, floating hem. Leave air between the hanging edges. |
| `skeleton.png` | A pale skull, thin limbs and visible gaps between bones. |
| `slime.png` | A low, broad mound with a simple highlight. |
| `bat.png` | Outstretched wings with clear gaps under the tips. |
| `spider.png` | Thin separated legs around a central body. Keep it distinct from the bat. |
| `stone-golem.png` | A squared head, heavy fists and a wide stance. |
| `evil-eye.png` | One dominant floating eye. Keep the central pupil readable. |
| `mushroom.png` | A broad cap and narrow stem. Separate the cap from the face. |

**Try one goblin first.** The same process works for the other eleven pieces.

1. Make a frame named **goblin**, width **20**, height **20**. Remove its background fill, turn on Clip content and zoom in until you see individual pixels. Set a 1-pixel square grid. The empty space around the ears and feet is part of the drawing.
2. Place `reference/goblin.png` at X 0, Y 0 and size 20 × 20. Lock it. Drag in `editable/goblin.svg` and align it to the reference. If the import trimmed empty space, line up the ears and feet with the PNG before you start. Hide the reference.
3. Lengthen one ear by a single green square. Use rectangles with whole-number positions and dimensions. Draw solid squares at full opacity or leave them empty. Avoid strokes, blur, shadows, gradients and half-transparent edge pixels. Keep the body centered so it stays put when flipped.
4. Keep the goblin's four gold eye squares together on an **Eyes** layer. Use the same layer name on every monster, even if the number of eye squares differs. Use **#FFD43B** only where the game should change the color. Use **#FFD46E** for permanent yellow trim.
5. Duplicate the goblin for the **cast** board. Leave the first copy gold for roaming. Recolor only Eyes to **#FF851A** for searching and **#FF1F14** for hunting. Place them in that order. The starter's `examples/goblin-states.png` shows the result. Only the roaming version belongs in Characters.
6. Hide guides and references. Select the **outer frame** and export PNG at **1×**. Check its file information for **20 × 20**. A 40 × 40 file was exported at 2×. A smaller file usually means you exported the visible shapes. A white square around the drawing means a background is still visible.

![One goblin with gold roaming eyes, orange searching eyes and red hunting eyes](design/goblin-states.png)

**Color sheet.** Use the starter swatches below for the twelve masters, plus the gold eye color above. Pick from the editable art or paste the hex values into Figma. A screenshot can shift colors. If you want a new palette, put it on a separate proposal board for approval before repainting the cast.

| Family | Current drawing colors |
|---|---|
| Ink, steel, shine, bone | `#0B0D11` · `#4A596E` · `#DBEBF7` · `#F0DEAB` |
| Yellow, ochre, brown, blue | `#FFD46E` · `#D19430` · `#733B1F` · `#3066DE` |
| Red, dark red, green, dark green | `#F53036` · `#8C0F1F` · `#66C745` · `#2B6321` |
| Purple, dark purple, cyan, dark cyan | `#B54AC4` · `#5C1C6E` · `#52BAD6` · `#245782` |

On the **cast** board, put the knight and exit at the top. Below, make ten rows, one per monster, with columns for roaming, searching and hunting. Show all twelve originals at **actual size** as well as a larger view at **8×**. Try them on a light background and a near-black one. Flip a copy sideways to check for a jump. Use the same artwork for the little monster slots on Setup.

### D. Show the maze, textures and markers

On **world**, draw a short L-shaped wall beside a black passage. Show a top view and a view tilted like the [game screenshot](artifacts/screenshots/game.png). Mark the top face, bright rim and darker sides with swatches. Label the north edge. Show the same corner with simplified shading at a small size. A player must be able to tell a wall crack from a route they can walk through.

Add a small scene with the knight, a monster and the exit. Show the blue ring under the knight, a normal route, an amber risky route and the small amber diamond on the side a monster is checking. A useful comparison shows that diamond above, below, left and right of the same creature. Keep the ring, path and diamond on independent layers so they can move separately from the drawings.

**If the assignment says “textures” or “models.”** In this version, character surface detail lives inside each 20 × 20 picture and walls use colored faces. The character files and world board cover that work. For a proposed painted wall, add a **32 × 32** top tile, a side tile and a **3 × 3** repeat preview so seams are visible. For a proposed 3D character, show front, side and back views at the same height on a common foot line, plus a three-quarter color view and material swatches. Label these **Concept only**. A modeler can use the drawings to build the 3D object later. Neither extra is part of the 26-file handoff.

### E. Check sizes and deliver

On **sizes**, compare Setup and the busiest in-game display in **800 × 600**, **1600 × 900** and **600 × 1000** frames. Scale the whole interface proportionally and center it. The portrait frame is a stress test. On a 1600 × 900 frame the interface is about 1184 pixels wide with 208 pixels on each side. The maze can fill the extra width. Show the controls over a crowded maze at fit zoom and close up. Use the starter's small, wide, portrait and zoom captures for comparison.

Before sending, hide the guides, open the exported images and check the following.

- [ ] All ten screen previews have the same outer size. No placeholder text or measurement arrows remain.
- [ ] The selected difficulty and the keyboard focus are easy to tell apart. An invalid width visibly blocks starting.
- [ ] HUD text leaves room for the buttons. The player, doorway and risky route are recognizable at small size.
- [ ] Characters contains exactly twelve transparent 20 × 20 PNGs. Only monster eyes change between the three preview columns.
- [ ] The four boards explain the controls, cast, world and size checks. New ideas are labeled separately.
- [ ] The Figma link opens for the intended team and gives the developer access to inspect and export the approved frames. Keep the source editable and mark the current revision clearly.

**Example handoff message**

> MazeRunner redraw 01 is ready for review. The approved frames are linked on the Start page. The ZIP contains 12 characters, 10 screens and four review boards. I moved Pause 12 pixels left and marked the new click area on Controls. The painted stone sample is an optional concept. Please check the monster eyes and button focus in the game.

**Your design handoff ends here.** The remaining sections are for the developer who will translate the artwork into the game. Section 8 describes future improvements to that process.

## 1. Existing graphics implementation

### Actual 3D walls and a fixed orthographic camera

Wall cells generate real three-dimensional triangles with height **0.38 grid units**. Exposed vertical faces and top caps use different gray brightness factors. Detailed maps add 0.035-cell inset bevels with a 0.045-cell shoulder drop. Faces between adjacent solid wall cells are omitted. Base stone color varies deterministically by cell-index hashing, so this cosmetic variation cannot alter maze generation or AI randomness. `build_wall_mesh` first counts the exposed faces so its vertex reservation matches the mesh exactly. V5.4.1 reserved by cell count, which over-allocated by about a third at 501×501.

The view is a fixed **25-degree orthographic tilt**. It exposes height while preserving familiar row/column directional controls. This is not a freely rotating perspective camera. The projection fits the complete map at 1×, preserves scale under aspect changes, and follows/clamps around the knight while zoomed. Zoom ranges from 1× to 64×. The world clears to black; there is no separate textured floor covering every corridor.

For grids above 15,000 total cells, the renderer omits small cap bevels while retaining top faces and exposed vertical walls. All three square presets are below that threshold; the maximum 501×501 case is not. This is a mesh-detail policy based on total area, not camera distance. There are no normal maps, shadow maps, physical lights, or physically based materials. The apparent illumination is authored RGB brightness on each face.

### Pixel actors are billboards, not 3D character models

The knight, exit, and ten monsters are each **20×20** arrays of palette characters embedded in [Sprites.hpp](src/graphics/Sprites.hpp). Every opaque pixel becomes one quad, or six triangle vertices. Dots emit no geometry. A camera-facing plane keeps the pixel image legible in the tilted world. This construction supports depth occlusion against walls without loading a texture or using alpha blending.

One pixel is 0.044 cells wide, giving a sprite a nominal 0.88-cell width. Sprites are horizontally mirrored after left/right movement. The knight has a brief step bob and a blue octagonal ground ring. Wraith, Bat, and Evil eye receive a small sinusoidal hover. **Eye pixels show monster state: gold while roaming, red while hunting, orange while searching.** These animations are visual offsets based on simulation time; they do not interpolate actor collision positions or introduce animated sprite frames.

A searching investigator briefly draws an amber diamond 0.45 cells toward the inspected corridor arm. East and west scans also turn the sprite. The diamond disappears at the scan deadline. Its direction shows where the investigator looked. The amber route overlay separately indicates a potentially obstructed player route.

| Spawn ID | Appearance | Sprite constant | Cosmetic hover |
|---:|---|---|---|
| 0 | Goblin | `GOBLIN_SPRITE` | No |
| 1 | Demon | `DEMON_SPRITE` | No |
| 2 | Wraith | `WRAITH_SPRITE` | Yes |
| 3 | Skeleton | `SKELETON_SPRITE` | No |
| 4 | Slime | `SLIME_SPRITE` | No |
| 5 | Bat | `BAT_SPRITE` | Yes |
| 6 | Spider | `SPIDER_SPRITE` | No |
| 7 | Stone golem | `GOLEM_SPRITE` | No |
| 8 | Evil eye | `EVIL_EYE_SPRITE` | Yes |
| 9 | Mushroom | `MUSHROOM_SPRITE` | No |

![Arranged rendering fixture displaying all ten monsters, knight, and exit](artifacts/screenshots/monsters.png)

The arranged gallery places every appearance where it can be inspected; it is not a naturally generated gameplay encounter. The render test also removes each monster in turn and checks that its absence changes visible pixels, helping detect hidden or missing variants.

### Palette and batching

The exact shared palette is below. Values are normalized RGB, not hexadecimal byte values. `E` is state-dependent; `.` is transparent. The same symbols are used in world art and setup illustrations.

| Symbol | RGB / behavior | Intended visual role |
|---|---|---|
| `.` | No geometry | Transparent background |
| `K` | 0.045, 0.050, 0.065 | Outline / near black |
| `S` | 0.290, 0.350, 0.430 | Dark steel |
| `L` | 0.860, 0.920, 0.970 | Steel highlights |
| `W` | 0.940, 0.870, 0.670 | Bone / cream |
| `Y` | 1.000, 0.830, 0.430 | Light yellow |
| `A` | 0.820, 0.580, 0.190 | Gold / ochre |
| `B` | 0.190, 0.400, 0.870 | Blue |
| `R` | 0.960, 0.190, 0.210 | Red |
| `r` | 0.550, 0.060, 0.120 | Dark red |
| `T` | 0.450, 0.230, 0.120 | Brown |
| `G` | 0.400, 0.780, 0.270 | Green |
| `g` | 0.170, 0.390, 0.130 | Dark green |
| `P` | 0.710, 0.290, 0.770 | Purple |
| `p` | 0.360, 0.110, 0.430 | Dark purple |
| `C` | 0.320, 0.730, 0.840 | Cyan |
| `D` | 0.140, 0.340, 0.510 | Dark cyan |
| `E` | Roaming: 1.000, 0.830, 0.230; hunting: 1.000, 0.120, 0.080; searching: 1.000, 0.520, 0.100 | Monster eyes |

`Vertex` holds six floats: three position components and three color components. A static VAO/VBO contains maze walls. A second batch is regenerated for the route, exit, monsters, and knight. The UI has its own streaming batch. A normal gameplay frame therefore uses two world triangle draws plus one UI draw; setup needs only its UI batch. Buffer capacity can grow when a long full-map overlay requires more vertices than the initial reservation.

The shared GLSL 3.30 shader multiplies a vertex by `viewProjection` and forwards RGB. The fragment shader writes opaque alpha. Depth testing is enabled for the world and disabled for UI. Blending, multisampling, and dithering are disabled for crisp opaque rendering. The route's “glow” consists of a broad dark strip and narrow bright strip at slightly different heights, not bloom or a lighting effect.

## 2. UI structure and redesign boundaries

The UI is custom immediate geometry over a **1000×760 logical canvas**. `UiTransform` uniformly fits and centers that canvas in the framebuffer. Cursor conversion first accounts for window-to-framebuffer DPI scaling, then reverses the same letterbox transform. This is why widget rectangles must remain shared between drawing and hit testing.

`UiState::widgets` defines control IDs, rectangles, labels, selected flags, and enabled flags. Pointer presses store the hit control; release activates only the same enabled control. Tab/Shift+Tab traverse enabled widgets. Numeric fields hold strings while being edited, validate independently, and support replacement, deletion, and bounded stepping. Invalid input disables Start. Pressing Enter in a numeric field first focuses Start; confirming again starts the game. Control+A marks a numeric value for replacement; the current code does not map macOS Command+A.

**Esc never quits.** It pauses and resumes play, and on the result screen it returns to setup. On the setup screen it leaves a numeric field (focusing Start) and otherwise does nothing; during loading it is ignored. Quitting is explicit, through Q or the QUIT button. V5.4.1 quit immediately on Esc from setup, even while a field was being edited.

The HUD shows difficulty, elapsed time and steps, plus the Director phase, menace (`M0`–`M100`), cumulative radio count and radio footprint in rows × columns. During withdrawal, `BACKSTAGE` takes the place of the normal or relief label. A widened footprint can remain visible during backstage. Hunting counts appear in red, or searching counts in orange when no monster is hunting. Before the first input it shows “MOVE OR PRESS G TO START”. Keep the phase and radio labels legible at the smallest supported viewport.

```mermaid
stateDiagram-v2
    [*] --> Setup
    Setup --> Loading: Valid Start
    Loading --> Playing: Ready and focused
    Loading --> Paused: Ready without focus
    Loading --> Setup: Generation failure
    Playing --> Paused: Pause or focus loss
    Paused --> Playing: Resume
    Playing --> Result: Escape or capture
    Paused --> Setup: Change setup
    Result --> Setup: Change setup
    Result --> Loading: Play again
```

Generation runs on a worker that owns its captured configuration and creates only the CPU-side Maze. The loading screen is presented before that work starts. Once the future is ready, the main thread constructs the OpenGL renderer and installs both objects. Every GL object must be created and destroyed while its context remains current. A future designer change that loads GPU assets on the generation worker would violate the present threading model unless a deliberate shared-context strategy were added.

The embedded bitmap font stores seven five-bit rows per glyph. Most labels uppercase their input. The version passes a case-preserving option and supplies lowercase `a`, `b` and `c` glyphs, for historical suffixes. The current version string is `V5.4.5`. An unsupported character renders as a question mark. Advance is six pixels times scale and text positions are manually chosen. Test new labels at narrow and high-DPI sizes and keep them clear of the HUD controls.

## 3. Technical reference for the full art pipeline

The developer converts the approved Figma frames and PNGs into the values used by the game. These tables, masks and source edits are engineering tasks. The artist supplies the editable file and the exports listed in the brief.

| Asset | Full integration materials (developer prepares numeric formats) | Developer integration point |
|---|---|---|
| Knight, exit and ten monsters | Editable Figma components, 20×20 transparent master PNGs at 1×, matching 20-line indexed text grids | Replace the corresponding static `PixelSprite` initializer. Keep registry IDs, compile the existing static assertions and check the render fixture. |
| Stone cap, bevels and sides | Annotated tile drawing, neutral-color swatches and numeric material recipe in JSON or CSV | Apply the numbers in `build_wall_mesh` and `WALL_HEIGHT`. The mesh bakes colors into vertices. |
| Setup, HUD and dialogs | Editable logical-size frames, button/field state variants and a table of bounds, colors, text scale and alignment | Translate bounds to `UiState::widgets`, text/panels to `UiRenderer`, then replay input and render tests. |
| Bitmap font | 5×7 masters and seven row masks per character in a text or JSON table | Update `ui_glyph`; preserve the metrics used by the text measurement and drawing functions. |
| Proposed painted textures, animation sheets or models | Separate design exploration with dimensions, pivots, sampling and target states | Requires an engine feature. Current shaders take positions and colors; neither PNG, SVG, TTF nor a model file is loaded by the shipped program. |

### Build the character masters

Use the **Characters** section of the shared Figma file and the exported 20 × 20 PNGs. Check whole-pixel alignment and transparent margins against the reference images. The review board contains enlarged copies and color variations. Use the original roaming masters for conversion.

Name the masters `knight`, `exit`, `goblin`, `demon`, `wraith`, `skeleton`, `slime`, `bat`, `spider`, `stone-golem`, `evil-eye` and `mushroom`. Use top-to-bottom rows and left-to-right columns, indices 0–19. Compare to the current master before shifting the baseline. In world units the box is 0.88 cells wide, centered on the cell’s horizontal midpoint, with the foot line at row-coordinate +0.82. Bottom-row pixels have zero local height. An off-center new pose will jump horizontally when mirrored. The renderer applies mirroring, bobbing and hover, so deliver one canonical facing per asset for the current build. Distinguish a bat from a wraith and a golem from a slime first by their outer contour at 1×.

Use named sRGB color styles corresponding to the palette below. Values are an interchange convention, computed by rounding 255 times each normalized source channel to the nearest integer, ties up. They describe the *input* PNG. Rendered screenshots include projection, state cues and compositing, so sampling a screenshot is a poor way to recover a master. Keep a separate layer called **E / state-sensitive eyes**. Use the roaming eye swatch in the master. On the preview page switch just those pixels to orange for Searching and red for Hunting. Reserve regular `Y` for permanent yellow details. Any empty pixel must have alpha zero; every drawn pixel must have alpha 255.

| Material | sRGB | Material | sRGB |
|---|---|---|---|
| `K` | `#0B0D11` | `S` | `#4A596E` |
| `L` | `#DBEBF7` | `W` | `#F0DEAB` |
| `Y` | `#FFD46E` | `A` | `#D19430` |
| `B` | `#3066DE` | `R` | `#F53036` |
| `r` | `#8C0F1F` | `T` | `#733B1F` |
| `G` | `#66C745` | `g` | `#2B6321` |
| `P` | `#B54AC4` | `p` | `#5C1C6E` |
| `C` | `#52BAD6` | `D` | `#245782` |
| `E` | `#FFD43B` | `E / Searching` | `#FF851A` |
| `E / Hunting` | `#FF1F14` | `.` | `transparent` |

In Figma select each master frame, add a **PNG / 1×** export setting and export with its frame name. Verify that the file is really 20×20 RGBA, transparent outside the figure, at the intended sRGB values. Exporting only the visible layer group can trim the transparent border and change the pivot. Keep state variants and enlarged inspection images in a separate preview directory. The integrator generates the indexed rows below from the canonical PNGs. A flattened PDF of the board is suitable for comments only. [Figma static export](https://help.figma.com/hc/en-us/articles/360040028114-Export-static-designs-from-Figma) · [Export settings and color profiles](https://help.figma.com/hc/en-us/articles/13402894554519-Export-formats-and-settings-for-static-designs)

### Convert a master into a source-ready sprite

An indexed master is plain UTF-8 text with exactly 20 lines of 20 ASCII symbols, with no commas, indentation or row numbers. A dot is transparent. As a check, consecutive empty rows still contain 20 dots each. The following optional handoff helper converts the canonical PNG to a C++ initializer body. It uses Python 3 and Pillow on the designer’s or integrator’s machine. It reports the offending coordinate on partial alpha or an off-palette pixel, and it preserves `E` as a semantic material. The game build itself has no Pillow dependency.

```python
import sys
from PIL import Image

# The keys match the source sprite alphabet. E is the roaming eye color.
swatches = {"K": "0B0D11", "S": "4A596E", "L": "DBEBF7", "W": "F0DEAB",
            "Y": "FFD46E", "A": "D19430", "B": "3066DE", "R": "F53036",
            "r": "8C0F1F", "T": "733B1F", "G": "66C745", "g": "2B6321",
            "P": "B54AC4", "p": "5C1C6E", "C": "52BAD6", "D": "245782",
            "E": "FFD43B"}
decode = {bytes.fromhex(value): key for key, value in swatches.items()}

with Image.open(sys.argv[1]) as image:
    if image.format != "PNG" or image.size != (20, 20):
        raise ValueError("Expected a 20 by 20 PNG master")
    pixels = image.convert("RGBA")
    rows = []
    for y in range(20):
        row = []
        for x in range(20):
            red, green, blue, alpha = pixels.getpixel((x, y))
            rgb = bytes((red, green, blue))
            if alpha == 0:
                row.append(".")
            elif alpha == 255 and rgb in decode:
                row.append(decode[rgb])
            else:
                raise ValueError(f"Unexpected RGBA at ({x}, {y}): {(red, green, blue, alpha)}")
        rows.append("".join(row))
for row in rows:
    print(f'    "{row}",')
```

For example, save the snippet as `sprite_rows.py` and run `python3 sprite_rows.py goblin.png`. Paste the twenty quoted rows between the existing initializer braces for `GOBLIN_SPRITE`. Build, then compare the roaming, searching, hunting and mirrored poses against the monster roster image. An eye that stays yellow in Hunting was probably mapped to `Y`; a creature that shifts sideways on turning usually lost padding. Compile-time row validation catches wrong dimensions and unknown symbols. The state-rendering fixture catches mistakes that still use legal symbols. [Roster fixture](artifacts/screenshots/monsters.png) · [Render tests](tests/render_tests.cpp)

### Specify stone and floor materials

Draw one annotated orthographic cap, four exposed sides and a three-tile corner viewed with the game camera. Include a second frame showing the simplified large-map version at fit zoom. Use a repeatable base-gray range. In the shipping recipe the unsigned hash of the cell index contributes a four-bit value $h$ and base gray is $0.36+0.004h$. The top cap uses 1.18 times that gray. Small-map bevels use directional multipliers. Hidden shared sides emit no quads. A recommendation to change the north bevel should therefore identify the correct face and numeric value; a single baked lighting bitmap cannot describe that edit.

```json
{
  "height_cells": 0.38, "bevel_inset_cells": 0.035, "shoulder_drop_cells": 0.045,
  "detailed_max_board_cells": 15000,
  "gray_base": 0.36, "grain_step": 0.004, "cap_multiplier": 1.18,
  "bevel": {"north": 1.42, "east": 0.85, "south": 0.78, "west": 1.25},
  "side": {"north": 0.85, "east": 0.52, "south": 0.57, "west": 0.76}
}
```

This example records the current material. The developer can record proposed changes in `stone-style.json` using the annotated faces on the World board. The developer applies them in C++. For a future texture-loader proposal, a useful proof asset is a seamless 32×32 opaque sRGB PNG for the top, with separate side family, a 3×3 repeat preview and orientation labels. Those dimensions are a proposed design contract. Paint the tile edges to match, specify nearest-neighbor sampling, and decide with the renderer developer whether face tint multiplies the painted color. UVs, texture storage and sampler state are prerequisites for displaying it.

### Translate the interface and font into game data

For integration, derive the control table from the approved 1000 × 760 frames and the Controls board. Record the widget ID, parent screen, logical bounds, text scale, alignment and focus order. Compare drawn and clickable bounds in each state. Test the pre-move prompt, both outcomes, invalid input, the longest radio footprint, counters and version label.

Test the composition in an 800×600 minimum-size frame, a wide frame and a portrait frame. For a framebuffer of size $W,H$, UI scale is $s=\min(W/1000,H/760)$ and the content offset is $((W-1000s)/2,(H-760s)/2)$. Use centered, uniform scale in these preview instances. At 1600×900, $s=900/760$ and the side margins are about 208 pixels each. Include a 2× framebuffer preview of one button with the same logical hit target, plus a zoomed-out HUD over a 101×101 map. A HUD label that passes on a blank canvas may disappear over bright wall tops. [Setup](artifacts/screenshots/setup.png) · [Portrait](artifacts/screenshots/setup-portrait.png) · [High-zoom view](artifacts/screenshots/zoom.png)

If a font change is approved, the developer converts each glyph to five columns by seven rows. Keep the sixth advance column empty. Encode each glyph as seven integers 0–31, top first, with the leftmost pixel as bit 4. For example the current capital A is `[14,17,17,31,17,17,17]`; its crossbar 31 fills all five columns. Include A–Z, digits, the punctuation handled by `ui_glyph`, space, the question-mark fallback and the supported lowercase suffix letters. Supply a proof reading `BACKSTAGE M100`, `V5.4.5` and `21X25`, at actual text scale. A TTF can accompany a concept board, but replacing the runtime font needs these masks or a separate font rasterization feature.

Before sign-off, run the build and offscreen render/app suites. Compare the monster roster, zoom, setup-wide, setup-small and HUD captures. Look for a mismatched eye role, trimmed pivot, white seam, invisible scan direction, clipped glyph, or control whose click area disagrees with its visible frame. For a purely visual edit, repeat a fixed headless run and compare its simulation outcome and counters. [Build, reproduction and screenshot catalogue](04-Build-Test-and-Reproduce.md)

## 4. Redesign path A: keep the embedded art pipeline

This implementation path preserves the current artwork format. Keep all simulation code and the appearance registry order intact. Redraw each sprite on an exact 20×20 canvas using the existing palette, preserving a common foot position and the knight's approximate cell footprint. Replace the twenty corresponding string rows. Each row must contain exactly twenty symbols, and every symbol must be in `valid_sprite`'s whitelist. Compile-time assertions catch malformed dimensions and unknown symbols before the game runs.

Use silhouette to distinguish creatures before relying on color: wings, horns, eye shape, body mass, leg count, and cap outline remain meaningful at small scale. Keep intentional transparency around limbs. Reserve `E` for visible state-sensitive eye details and inspect the roaming, hunting, and searching versions. Avoid changing a shared palette entry casually: modifying `W`, for example, changes every sprite using that symbol, including UI illustrations. For new colors, update both `sprite_color` and the whitelist, then consider whether tests expecting palette ranges need a deliberate update.

Edit theme colors in `UiRenderer` and stone brightness in `build_wall_mesh`. Maintain contrast between black corridors, gray raised walls, the player's blue ring, exit art, and route overlay. At 101×101 fitted into one window, individual sprite pixels become very small; judge navigation readability at whole-map scale as well as at zoom. The existing ring is a useful player locator. A future exit beacon or an icon outline could improve readability, but neither is currently implemented.

For UI rearrangement, change rectangles in `UiState::widgets` and matching descriptive panel/text positions in `UiRenderer::setup`, `hud`, and `draw`. Background labels and panels are not generated automatically from the widget list, so moving only a button rectangle can create overlaps even though clicks remain correctly aligned to that button. Keep focus outlines and disabled/pressed states distinct. Test the minimum 800×600 window, wide and tall windows, and a high-DPI transform. A portrait offscreen screenshot is a robustness check, not a promise the native minimum-size limits permit that exact window.

| Desired edit | Primary source location | Related constraints |
|---|---|---|
| Knight or exit drawing | [Knight sprite](src/graphics/Sprites.hpp#L6), [Exit sprite](src/graphics/Sprites.hpp#L138) | 20 rows × 20 symbols; shared palette |
| Ten monster drawings | [Monster sprites](src/graphics/Sprites.hpp#L18) onward | Keep registry references and stable IDs |
| Registry names/hover flags | [Appearance registry](src/graphics/Sprites.hpp#L157) | Hover is cosmetic; registry size must cover max count |
| Sprite validation | [Sprite validation](src/graphics/Sprites.hpp#L178) | Add new palette symbols here as well as color mapping |
| Wall style | [Wall mesh](src/graphics/Geometry.cpp#L24) | Static upload, exposed faces, large-map policy |
| Sprite and eye colors | [Palette](src/graphics/Geometry.cpp#L68) | Global effect across all art using a symbol |
| World sprite size/anchor | [Sprite placement](src/graphics/Geometry.cpp#L93) | Camera-facing construction and wall occlusion |
| Camera fit/tilt/zoom | [Projection](src/graphics/Geometry.cpp#L125) | Projection and sprite orientation must agree |
| Route colors/thickness | [Route overlay](src/graphics/Geometry.cpp#L156) | Preserve monster-free/amber semantics |
| Widget rectangles and labels | [Widgets](src/ui/UiState.cpp#L26) | Shared hit testing and keyboard order |
| Font shapes | [Bitmap glyphs](src/ui/Font.cpp#L4) | Seven rows, five bits; text metrics elsewhere |
| Menu palette and layout | [UI geometry](src/ui/UiRenderer.cpp#L14) | Labels, panels, and widgets need coordinated spacing |
| HUD text and counters | [HUD](src/ui/UiRenderer.cpp#L102) | Keep start prompt and counters clear of the HUD buttons |
| Junction scan diamond | [World drawing](src/graphics/Renderer.cpp#L56) | Keep its direction legible and let the scan deadline control visibility. |
| Difficulty balance | [Difficulty profiles](src/core/Difficulty.hpp#L26) | Re-run the calibration script after any change |

## 5. Redesign path B: external texture sprites and richer animation

An external sprite sheet would let a designer iterate in an image editor without rewriting C++ strings. This is a **proposed extension**, not a loader already present in V5.4.5. A concrete initial asset contract could preserve 20×20 logical frames, transparent RGBA backgrounds, a documented foot pivot, and named clips for idle, walk, hunting, and searching. A separate manifest would map the ten stable appearance IDs to sheet regions and frame timings. Larger source art is also possible, but the logical world footprint must be chosen explicitly rather than inferred from image dimensions.

Engineering work would include image decoding, texture lifetime ownership, UV coordinates in the vertex format, a texture sampler in the shader, atlas rectangles, and an asset-location policy. Nearest-neighbor sampling would preserve crisp pixel edges. Atlas gutters and careful UV boundaries would avoid neighboring-frame bleed. Transparent texels could be discarded for hard-edged pixel art while retaining depth writes; translucent effects would require an intentional blend/depth-order policy. Color-space handling should be consistent across images and vertex colors rather than relying on incidental driver defaults.

Animation should live in render state and be keyed to simulation events or timestamps. Keep collision and AI on the existing grid unless the gameplay redesign explicitly changes them. Render interpolation can make movement smoother, but it should not determine whether capture occurs. Aesthetic random variations should use deterministic hashes or a separate visual PRNG, preserving the simulation RNG stream and its seeded tests. Asset failures should produce useful diagnostics and a visible fallback, and asset paths should work when launching from a different current directory.

A designer handoff should specify canvas/frame size, foot pivot, intended world size, transparent margin, palette/color-space policy, direction conventions, animation durations, and the three monster-state cues (roaming, hunting, searching). Deliver an overview sheet plus isolated frames and preview both at actual small in-game scale. Those deliverables are recommendations for a future art pass; the current package supplies the existing embedded-art screenshots and source, not a new texture pipeline.

## 6. Redesign path C: true 3D characters or a broader renderer change

Replacing billboard actors with real models is a larger change. It requires mesh/asset import, normals, material definitions, model transforms, animation data, and lighting if the models should appear shaded. A rigged knight also needs bone transforms or another explicit animation scheme. Merely extruding current pixel quads does not create articulated character animation.

Preserve the tile-centered simulation as the authoritative gameplay representation while adding a render transform for each entity. Define a shared world scale, actor origin, feet-on-floor convention, and maximum silhouette footprint. Retain a readable player marker and distinct monster silhouettes under the fixed camera. If the camera becomes rotatable or perspective, update billboard handling, projection bounds, zoom behavior, and the relationship between input directions and screen directions together.

The current portable renderer targets OpenGL 3.3 core and uses GLSL 3.30. Any new shader or asset technique must fit the chosen supported platform baseline or introduce an explicitly documented alternative renderer. macOS's existing OpenGL route should be treated as a compatibility target when evaluating new effects. A backend migration would be a separate engineering project; there is no existing abstraction here that automatically converts GL draw calls to another graphics API.

## 7. Validation workflow for visual changes

Begin with a reproducible seed and unchanged dimensions, count, difficulty, compiler, and standard library. Compare headless simulation outputs before and after edits, excluding measured host compute time. An art-only edit should not change the simulation state or consume additional simulation randomness. Run the portable regression suite for sprite validity, geometry/camera invariants, all profiles, pack coordination, clue privacy, learned search choices, the release-label glyphs, and UI state. The EGL suite compares the horizontal positions of the scan diamond for left and right gazes and checks that the pixels disappear at expiry. Then run the real-GL render and injected-application suites on Linux (both run under CTest when EGL is available) and inspect the generated PNGs. A gameplay or balance change should also re-run `scripts/run_calibration.py`.

Use the gallery to check that all ten appearances are distinct and visible, then inspect a naturally generated crowded map. Review whole-map and zoomed views, amber and cycling routes, player overlap/occlusion, the green exit, the start prompt and hunting/searching counters, invalid setup fields, keyboard focus, pause, and results. Rerun native-window checks on each intended release platform: offscreen rendering cannot establish native DPI behavior, compositor behavior, actual keyboard mappings, or macOS/Windows driver compatibility.

For new assets or shader effects, extend tests around the changed contract rather than weakening old assertions until everything passes. A deliberate palette redesign may require updating pixel-color expectations, but depth ordering, missing actors, map aspect, input hit areas, source gameplay behavior, and GPU cleanup should remain verifiable. Store the chosen screenshots with seed/configuration and capture method so they remain useful references rather than undocumented pictures.

## 8. Figma collaboration roadmap (proposed)

**Developer planning only.** These are ideas for automating future handoffs. The designer can complete the current brief without any of these tools. **None of it is implemented in v5.4.5.** It keeps the current contract (20×20 indexed sprites compiled from a shared header, with no artwork loaded at runtime) and removes the manual steps that are easiest to get wrong.

### Where the current handoff loses time

- Sprite rows are converted by the helper in section 3 and pasted by hand into [the sprite header](src/graphics/Sprites.hpp).
- Setup hit rectangles live in [`UiState::widgets`](src/ui/UiState.cpp#L26), while the matching labels and panels are separate literals in [`UiRenderer::setup`](src/ui/UiRenderer.cpp#L66). A Figma layout can only be copied into one of them at a time.
- Palette values exist in three places: [`sprite_color`](src/graphics/Geometry.cpp#L68), section 1 of this guide and the Figma colour styles. Nothing detects drift between them.
- The [CI workflow](.github/workflows/validate.yml) uploads only CMake logs and does not run when `design/` changes, so a designer never sees the game's own rendering of their work.

### 8.1 Keep art sources in the repository and generate the code

Commit each master as `design/sprites/<name>.txt`, using the 20-line indexed format from section 3, together with `design/palette.json`, `design/glyphs.json` and the `stone-style.json` recipe. A `scripts/import_art.py` script, extending the PNG helper in section 3, would rewrite only marked regions of the source, for example between `// BEGIN GENERATED ART: sprites` and `// END GENERATED ART`. Generate the sprite data in `src/graphics/Sprites.hpp` and leave game rules untouched. Run the script with `--check` in CI so that a pull request fails when the source and `design/` disagree.

The importer should check that each master is 20×20, that alpha is 0 or 255, that every pixel is a palette symbol, that the foot line and horizontal centre match the existing masters, that every monster contains `E`, and that each silhouette differs from the others by a minimum number of pixels.

### 8.2 Identify pixels by layer name, not exact colour

The starter SVGs group pixels as `material-G`, `material-K`, `eyes` and so on, and Figma keeps those group names as layer names on import. Treat the layer name as the symbol and the fill as a visual aid, and have the importer warn when the two disagree. This removes the `E` (`#FFD43B`) versus `Y` (`#FFD46E`) confusion described in section 3 and makes the conversion independent of colour-profile conversion. Set each Figma file's colour profile to sRGB.

Store the palette as Figma colour styles or variables named after the symbols, such as `palette/K` and `palette/E-roaming`, and export them to `design/palette.json` with a variables-export plugin. Figma's Variables REST API is limited to Enterprise plans.

### 8.3 Show designers the game's own rendering

Upload the PNGs written by the EGL render suite (roster, HUD, fit zoom and setup) as workflow artifacts, and add `design/**` to the workflow's trigger paths. For each art change, attach a before-and-after contact sheet at 1×, at 8×, and at fit zoom on a 101×101 map, where a sprite covers only a few screen pixels. Designers keep these on a **Game captures** page beside the masters.

### 8.4 Give monster state a cue that does not depend on hue

The roaming, searching and hunting eyes ([eye palette](src/graphics/Geometry.cpp#L86)) differ only in hue. A simulation of colour-vision deficiency (Machado, Oliveira and Fernandes 2009, full severity), measured as CIEDE2000 colour differences, gives:

| Eye colours | Normal vision | Deuteranopia | Protanopia | Tritanopia |
|---|---:|---:|---:|---:|
| Roaming vs searching | 27.1 | 11.1 | 17.0 | 20.2 |
| Searching vs hunting | 21.3 | 9.3 | 20.0 | 14.6 |
| Roaming vs hunting | 48.3 | 20.3 | 36.3 | 30.7 |

The eyes can occupy just a few pixels, so for players with deuteranopia, searching and hunting become hard to tell apart at fit zoom. Following "silhouette before colour", give each state its own eye shape (for example a narrow slit while hunting) or add a small head marker. Preview every state in Figma with a colour-vision simulation, and have the importer enforce a minimum simulated difference between the state colours.

### 8.5 Put the interface layout in one table

Before Figma can drive the menus, move the setup and HUD coordinates into a single layout table read by both `UiState::widgets` and `UiRenderer`. A 1000×760 Figma frame with layers named `widget/Start`, `label/Difficulty` and so on can then generate that table, and the existing pointer, keyboard and render tests protect the result. Keep the minimum-size, wide and portrait frames from section 3 as variants.

### 8.6 Optional: pull approved frames automatically

A manually triggered GitHub Action, with a Figma access token stored as a repository secret, could:

- read the **Handoff** page through the Figma REST API, taking each grid from node geometry rather than from a rasterized export;
- run the importer;
- record the Figma version ID in the generated region;
- open a pull request with the rendered screenshots attached.

Designers would not need git, and developers review an ordinary pull request.

### 8.7 Animation and models

- **Animation without a texture loader.** Allow several 20×20 frames per appearance and choose one at render time from simulation time. This stays deterministic and adds no dependency. In Figma, use component variants such as `goblin/walk/0` to `goblin/walk/3`.
- **Art larger than 20×20** needs path B (section 5). The same importer can validate an atlas and its manifest.
- **3D models.** Figma is not a 3D tool. For path C (section 6), model in Blender and export glTF with an agreed scale, a feet-centred origin and a fixed up axis. Keep Figma for concept sheets, turnarounds and the interface.

### 8.8 Optional: AI-assisted handoff

A team using Claude Code can connect Figma's MCP server so the agent reads frames, variables and screenshots directly. It needs a paid Figma seat, and its code output targets web frameworks, so in this project it would only supply geometry and colours to the importer.

### Suggested order

Start with 8.1 and 8.2 together, then 8.3, 8.4 and 8.5. Adopt 8.6 to 8.8 as the volume of art grows.
