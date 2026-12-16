# MazeRunner v5.4.6 graphics design

**Designers** can go straight to the [complete Figma brief](#figma-brief-for-a-complete-redraw). It covers all the screens and characters, with a starter pack, worked examples and a handoff checklist. The visual principles below explain which details players rely on.

**Developers** can start at [the rendering reference](#1-existing-graphics-implementation). Sections 1–7 cover implementation and tests. Section 8 separates the features that shipped from future work.

## Original design philosophy

A player looking at a crowded maze needs to answer three questions quickly: Where is the knight? Which squares can it enter? What is the nearest monster doing? The original graphics guide connects each of those decisions to a drawing choice. Start your redesign by looking at the [game at fit zoom](artifacts/screenshots/game.png) and the [character gallery](artifacts/screenshots/monsters.png).

**Give the maze depth while keeping its directions easy to read.** The black corridors show where the knight can walk. Raised gray walls, a brighter top edge and darker exposed sides make the solid cells legible. The fixed 25-degree tilt lets you see wall height while up, down, left and right still correspond to the maze grid. If you add stone detail, zoom out to a whole maze. A crack in a wall should still read as a mark on stone. If it looks like an opening, reduce its contrast.

**“Use silhouette to distinguish creatures before relying on color.”** That principle from the original guide matters most when a character is only a few pixels across. A bat’s wings, a spider’s spread legs and a mushroom’s cap should identify them even if all three are drawn in the same ink. Leave gaps between limbs and keep the feet aligned when the character turns. The small knight and blue ring help the player find their own piece among ten distinct monsters. [Original redesign guidance](https://github.com/LeEz1219/MazeRunner/blob/70e9affae3c6ee5bdf2fc45803ad62b15ef85560/02-AI-Graphics-and-Redesign.md#9-redesign-path-a-keep-the-single-file-art-pipeline)

**Give color a consistent job.** The green exit marks the destination. A monster’s gold, orange and red eyes tell the player whether it is roaming, searching or hunting. An amber bar above a monster means search. A red chevron means pursuit. The small amber diamond beside a searching monster points down the corridor it checked. An amber line across the floor describes risk on the player’s route. In a new drawing, keep those two cues distinguishable by shape and placement. Check the same scene both at fit zoom and close up. [HUD example](artifacts/screenshots/hud.png)

**Let the player trust what they see and click.** The knight’s bob and a creature’s hover give the pieces life while their positions still read as single grid cells. Keep each actor’s footprint and the player marker readable beside walls. Apply the same principle to menus: the visible button should occupy the area that responds to a click, and a keyboard player should be able to see which button has focus. The original guide includes single-file pixel art, texture sheets and 3D characters as different redesign paths. The exercise below uses the art pipeline that ships with v5.4.6.

## Figma brief for a complete redraw

**Your job is to design what the player sees.** Redraw the menus, in-game controls, player, exit and ten creatures. Show how stone, paths and markers look together. The developer will make the buttons work, build the maze, move the characters and put your art into the game. You can finish the entire assignment in Figma.

[Download the Figma starter pack](design/MazeRunner-v5.4.6-Figma-starter.zip) · [See the current setup](artifacts/screenshots/setup.png) · [See a chase](artifacts/screenshots/hud.png) · [Meet the cast](artifacts/screenshots/monsters.png)

### Your first export in V5.4.6

**For one change, send one PNG and the editable Figma frame link.** Unzip the starter pack, open **OPEN-FIRST.html** and drag `editable/goblin.svg` into a blank Figma Design page. Change the tunic to blue using **#3066DE**. Select the outside frame, export **PNG at 1×** and call it `goblin.png`. It must still measure **20 × 20** with a transparent background. Send that file on its own. The developer can preview it against the eleven unchanged drawings without rebuilding the game.

**Choose the handoff that matches the work.** The game reads local artwork when it starts. It has no connection to your online Figma canvas. Your developer needs an export even if you shared the link.

| What you changed | What to send | What the developer can show you |
|---|---|---|
| One character or a few | One transparent PNG per changed character, in **Characters** | A preview with the remaining characters filled in by the game |
| All ten monsters | The ten named PNGs together. Include knight and exit for a complete cast. | A whole-set check and a gallery in spawn order |
| An editable vector drawing | Send the SVG in a separate **Editable** folder. Keep the material groups described below. | A second way to preview the same drawing if its shapes are supported |
| All ten monster frames in one local Figma file | Optional **.fig** copy in its own folder. Include PNGs as a fallback. | On a specially enabled build, a preview of the ten masters together |
| A menu, font, wall, marker or animation idea | Editable frames and review images with notes | A reference for the developer to implement. These screens do not replace the game interface automatically. |

For the whole assignment, follow the longer checklist below. For a single character, go straight to [the drawing exercise](#c-draw-the-knight-exit-and-ten-creatures).

**Start with a small review.** Show one redesigned Setup screen, a knight and a goblin side by side, and a corner of the maze with both characters in it. Ask the reviewer to point to the player, identify the selected difficulty and find the button to start. If any answer takes a second look, fix that before drawing the other nine creatures. Once the style is agreed, use the full checklist below.

### What to send at the end

Send **one editable Figma link and one ZIP**. This is a suggested handoff for a full redraw. For this game, keep each character drawing at 20 × 20 pixels. The folder names and review boards below are a way to keep the work easy to check.

| Inside your ZIP | What goes there | Size of each exported PNG |
|---|---|---|
| **Characters** | 12 separate drawings with transparent backgrounds. Use the exact names in the cast list below. | 20 × 20 pixels |
| **Screens** | 10 complete screen previews, from `01-setup.png` to `10-caught.png`. Use the names in the screen list. | 1000 × 760 pixels |
| **Review** | Four boards named `controls.png`, `cast.png`, `world.png` and `sizes.png`. Their contents are described below. | Choose a frame size that fits the content. Export at 1× with readable labels. |

That makes **26 PNGs** for the standard handoff. Only the 12 character files belong in the folder the developer opens in the game. Screen previews show how the developer should assemble the interface. The four boards explain variations and behavior. Keep the editable originals in Figma. You can leave programming, spreadsheets, file conversion and testing the game to the developer.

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
| `06-search` | Show **5 SEARCH** in amber and a short horizontal bar above each searching monster. Show one creature looking down a passage with a small amber diamond on that side. Keep the eyes and the diamond separate. |
| `07-hunt` | Match the [busy example](artifacts/screenshots/hud.png). Fit **BACKSTAGE M57**, **RADIO 2**, **21X25**, **MEDIUM**, **12.4 S**, **114 STEPS** and **3 HUNT**. Draw a small red upward chevron above each hunter. On the controls board also show a mixed group with **2 SEARCH** beside **3 HUNT**. Show a risky amber route. |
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
| In-game controls and status | Show auto-solve on and off, Pause, the start prompt, NORMAL / RELIEF / BACKSTAGE, and the quiet, searching, hunting and mixed states. Try **M100**, **RADIO 123** and **10 SEARCH** for fit. Keep the written labels visible alongside color. |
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

**Place the feet and floating characters consistently.** Count from row 0 at the top to row 19 at the bottom. Count blank rows under the lowest colored square, including a tail or a trailing robe. For a goblin, place a 1-pixel foot square at Y 18. Keep Y 19 empty.

| Last painted row | Blank rows below | Drawings |
|---:|---:|---|
| 15 | 4 | bat |
| 16 | 3 | spider |
| 18 | 1 | goblin, demon, skeleton, slime, stone-golem, evil-eye, mushroom, exit |
| 19 | 0 | wraith, knight |

**Try one goblin first.** The same process works for the other eleven pieces.

1. Make a frame named **goblin**, width **20**, height **20**. Remove its background fill, turn on Clip content and zoom in until you see individual pixels. Set a 1-pixel square grid. The empty space around the ears and feet is part of the drawing.
2. Place `reference/goblin.png` at X 0, Y 0 and size 20 × 20. Lock it. Drag in `editable/goblin.svg` and align it to the reference. If the import trimmed empty space, line up the ears and feet with the PNG before you start. Hide the reference.
3. For a first test, recolor the brown tunic blue. Select the **material-T** shapes, set the fill to **#3066DE** and rename the group **material-B**. Use rectangles with whole-number positions and dimensions. Draw solid squares at full opacity or leave them empty. Avoid strokes, blur, shadows, gradients and half-transparent edge pixels. Keep the body centered so it stays put when flipped.
4. Keep the goblin's four gold eye squares together on an **Eyes** layer. Use the same layer name on every monster, even if the number of eye squares differs. Use **#FFD43B** only where the game should change the color. Use **#FFD46E** for permanent yellow trim.
5. Duplicate the goblin for the **cast** board. Leave the first copy gold for roaming. Recolor only Eyes to **#FF851A** for searching and **#FF1F14** for hunting. Place them in that order. The starter's `art/Cast.png` shows the three states. Only the roaming version belongs in Characters.
6. Hide guides and references. Select the **outer frame** and export PNG at **1×**. Check its file information for **20 × 20**. A 40 × 40 file was exported at 2×. A smaller file usually means you exported the visible shapes. A white square around the drawing means a background is still visible.

![Monster drawings with roaming, searching and hunting colors](art/Cast.png)

**Color sheet.** Use the starter swatches below for the twelve masters, plus the gold eye color above. Pick from the editable art or paste the hex values into Figma. A screenshot can shift colors. If you want a new palette, put it on a separate proposal board for approval before repainting the cast.

| Family | Current drawing colors |
|---|---|
| Ink, steel, shine, bone | `#0B0D11` · `#4A596E` · `#DBEBF7` · `#F0DEAB` |
| Yellow, ochre, brown, blue | `#FFD46E` · `#D19430` · `#733B1F` · `#3066DE` |
| Red, dark red, green, dark green | `#F53036` · `#8C0F1F` · `#66C745` · `#2B6321` |
| Purple, dark purple, cyan, dark cyan | `#B54AC4` · `#5C1C6E` · `#52BAD6` · `#245782` |

On the **cast** board, put the knight and exit at the top. Below, make ten rows, one per monster, with columns for roaming, searching and hunting. Show all twelve originals at **actual size** as well as a larger view at **8×**. Try them on a light background and a near-black one. Flip a copy sideways to check for a jump. Use the same artwork for the little monster slots on Setup.

### When you send an SVG or a local Figma copy

**SVG is optional.** Keep the layer names in `editable`. The letters after `material-` stand for colors and capitalization matters. If you turn brown into blue, change both the paint and the group name. Leave **Eyes** together. Include layer IDs when exporting SVG. A paint and a name that disagree can show the old color in the game. Use a PNG if you have flattened, masked or styled the shapes. Keep only one exported format per character in the folder being tested.

**A local .fig copy is optional and has tighter limits.** The starter contains [a ten-monster example](art/MazeRunner-Monsters.fig) and [a version with a blue goblin](art/Examples/Blue-Goblin.fig). Both work in the game's optional reader. Opening and resaving these generated samples in Figma Desktop has yet to be verified. The SVGs in **editable** are the starting point if the local copy will not open.

1. Duplicate your design into a small handoff file. Use one ordinary frame per monster, named exactly like the filenames above without `.png`. For example, `stone-golem` is correct. A page, component, group or section by itself cannot replace the frame.
2. Keep one copy of each of the ten frame names across the entire file. Rename review frames to names such as `review-goblin`. This route reads ten monsters together. Send the knight and exit separately as exports.
3. Inside each transparent 20 × 20 frame, use plain groups and solid, square-corner rectangles. Each colored square must belong to only one rectangle. Cut a gap in the face for the eyes instead of laying yellow on top of green. Keep positions and sizes on whole pixels. Use sRGB at 100% opacity. Leave out rotations, flips, masks, strokes, effects, components, text and image fills.
4. Use **File → Save local copy** if available. Send the resulting `.fig` file under 32 MiB beside the PNG folder. A pasted link, renamed ZIP or screenshot cannot serve as the local file. If the export option is unavailable, send the PNGs and editable link.

### D. Show the maze, textures and markers

![The game showing the different monster state cues](artifacts/screenshots/states.png)

On **world**, show the status symbols on separate layers above the drawings. Leave **roaming** unmarked, add a short **amber bar** for **searching**, then a **red upward chevron** for **hunting**. Show the bar and chevron beside SEARCH and HUNT in the bottom strip. Keep the directional scan diamond to one side. The game adds these marks and all eye changes. Never include them in a master PNG. Use [the gameplay capture](artifacts/screenshots/hud.png) to judge spacing.

On **world**, draw a short L-shaped wall beside a black passage. Show a top view and a view tilted like the [game screenshot](artifacts/screenshots/game.png). Mark the top face, bright rim and darker sides with swatches. Label the north edge. Show the same corner with simplified shading at a small size. A player must be able to tell a wall crack from a route they can walk through.

Add a small scene with the knight, a monster and the exit. Show the blue ring under the knight, a normal route, an amber risky route and the small amber diamond on the side a monster is checking. A useful comparison shows that diamond above, below, left and right of the same creature. Keep the ring, path and diamond on independent layers so they can move separately from the drawings.

**If the assignment says “textures” or “models.”** In this version, character surface detail lives inside each 20 × 20 picture and walls use colored faces. The character files and world board cover that work. For a proposed painted wall, add a **32 × 32** top tile, a side tile and a **3 × 3** repeat preview so seams are visible. For a proposed 3D character, show front, side and back views at the same height on a common foot line, plus a three-quarter color view and material swatches. Label these **Concept only**. A modeler can use the drawings to build the 3D object later. Neither extra is part of the 26-file handoff.

### E. Check sizes and deliver

On **sizes**, compare Setup and the busiest in-game display in **800 × 600**, **1600 × 900** and **600 × 1000** frames. Scale the whole interface proportionally and center it. The portrait frame is a stress test. On a 1600 × 900 frame the interface is about 1184 pixels wide with 208 pixels on each side. The maze can fill the extra width. Show the controls over a crowded maze at fit zoom and close up. Use the starter's small, wide, portrait and zoom captures for comparison.

### If a preview looks wrong

| What you see | What to check in Figma |
|---|---|
| White rectangle or fuzzy edge | Remove the frame fill and any background image. Snap edges to whole pixels and export the frame at 1×. |
| Character hops sideways when it turns | Flip a review copy horizontally. Balance the colored area on either side of the center and keep the blank border. |
| A belt turns red or the eyes stay still | Use **#FFD43B** only for eyes and **#FFD46E** for fixed gold. Export the roaming master. |
| Two monsters look identical when zoomed out | Fill copies with one ink color. Change at least 32 squares of the outline or gaps between the two silhouettes. |
| The developer sees an old color | Check the SVG group name or send just the PNG. Ask for a new launch with the updated file. |
| A local copy is rejected | Check for duplicate frame names, overlapping shapes, fractions and a missing monster. Send the transparent PNG set for review. |

Before sending, hide the guides, open the exported images and check the following.

- [ ] All ten screen previews have the same outer size. No placeholder text or measurement arrows remain.
- [ ] The selected difficulty and the keyboard focus are easy to tell apart. An invalid width visibly blocks starting.
- [ ] HUD text leaves room for the buttons. The player, doorway and risky route are recognizable at small size.
- [ ] Characters contains exactly twelve transparent 20 × 20 PNGs. Only the eyes change inside each sprite. All status symbols are separate overlays.
- [ ] The four boards explain the controls, cast, world and size checks. New ideas are labeled separately.
- [ ] The Figma link opens for the intended team and gives the developer access to inspect and export the approved frames. Keep the source editable and mark the current revision clearly.

**Example handoff message**

> MazeRunner redraw 01 is ready for review. The approved frames are linked on the Start page. The ZIP contains 12 characters, 10 screens and four review boards. I moved Pause 12 pixels left and marked the new click area on Controls. The painted stone sample is an optional concept. Please check the monster eyes and button focus in the game.

**Your design handoff ends here.** The remaining sections are for the developer who will translate the artwork into the game. Section 8 tracks what shipped and what remains optional.

## 1. Existing graphics implementation

### Actual 3D walls and a fixed orthographic camera

Wall cells generate real three-dimensional triangles with height **0.38 grid units**. Exposed vertical faces and top caps use different gray brightness factors. Detailed maps add 0.035-cell inset bevels with a 0.045-cell shoulder drop. Faces between adjacent solid wall cells are omitted. Base stone color varies deterministically by cell-index hashing, so this cosmetic variation cannot alter maze generation or AI randomness. `build_wall_mesh` first counts the exposed faces so its vertex reservation matches the mesh exactly. V5.4.1 reserved by cell count, which over-allocated by about a third at 501×501.

The view is a fixed **25-degree orthographic tilt**. It exposes height while preserving familiar row/column directional controls. This is not a freely rotating perspective camera. The projection fits the complete map at 1×, preserves scale under aspect changes, and follows/clamps around the knight while zoomed. Zoom ranges from 1× to 64×. The world clears to black; there is no separate textured floor covering every corridor.

For grids above 15,000 total cells, the renderer omits small cap bevels while retaining top faces and exposed vertical walls. All three square presets are below that threshold; the maximum 501×501 case is not. This is a mesh-detail policy based on total area, not camera distance. There are no normal maps, shadow maps, physical lights, or physically based materials. The apparent illumination is authored RGB brightness on each face.

### Pixel actors are billboards, not 3D character models

The knight, exit, and ten monsters use **20×20** material grids. [MonsterArt](src/graphics/MonsterArt.hpp) exposes [compiled defaults](src/graphics/EmbeddedSprites.hpp) or validated replacements. [Sprites.hpp](src/graphics/Sprites.hpp) keeps spawn order and hover flags stable. Every opaque pixel becomes one quad, or six triangle vertices. Dots emit no geometry. A camera-facing plane keeps the pixel image legible in the tilted world. This construction supports depth occlusion against walls without loading a texture or using alpha blending.

One pixel is 0.044 cells wide, giving a sprite a nominal 0.88-cell width. Sprites are horizontally mirrored after left/right movement. The knight has a brief step bob and a blue octagonal ground ring. Wraith, Bat, and Evil eye receive a small sinusoidal hover. **Eye pixels show monster state: gold while roaming, red while hunting, orange while searching.** These animations are visual offsets based on simulation time; they do not interpolate actor collision positions or introduce animated sprite frames.

After the world pass the renderer projects a searching or hunting actor to screen space and draws an amber bar or red chevron with a dark edge. Its width is 5, 7 or 11 physical pixels according to projected cell size. Patrolling has no overhead mark. A searching investigator briefly draws an amber diamond 0.45 cells toward the inspected corridor arm. East and west scans also turn the sprite. The diamond disappears at the scan deadline. Its direction shows where the investigator looked. The amber route overlay separately indicates a potentially obstructed player route.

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

The HUD shows difficulty, elapsed time and steps, plus the Director phase, menace (`M0`–`M100`), cumulative radio count and radio footprint in rows × columns. During withdrawal, `BACKSTAGE` takes the place of the normal or relief label. A widened footprint can remain visible during backstage. Nonzero SEARCH and HUNT counts can appear together. The bottom strip pairs the words with their two shapes. Before the first input it shows “MOVE OR PRESS G TO START”. Keep the phase and radio labels legible at the smallest supported viewport.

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

The embedded bitmap font stores seven five-bit rows per glyph. Most labels uppercase their input. The version passes a case-preserving option and supplies lowercase `a`, `b` and `c` glyphs, for historical suffixes. The current version string is `V5.4.6`. An unsupported character renders as a question mark. Advance is six pixels times scale and text positions are manually chosen. Test new labels at narrow and high-DPI sizes and keep them clear of the HUD controls.

## 3. Technical reference for the full art pipeline

The developer converts the approved Figma frames and PNGs into the values used by the game. These tables, masks and source edits are engineering tasks. The artist supplies the editable file and the exports listed in the brief.

| Asset | Full integration materials (developer prepares numeric formats) | Developer integration point |
|---|---|---|
| Knight, exit and ten monsters | Transparent PNGs or supported SVGs. Optional offline .fig for all ten monsters. | Check the set with `--check-art`, preview locally with `--art` and regenerate the embedded defaults after approval. |
| Stone cap, bevels and sides | Annotated tile drawing, neutral-color swatches and numeric material recipe in JSON or CSV | Apply the numbers in `build_wall_mesh` and `WALL_HEIGHT`. The mesh bakes colors into vertices. |
| Setup, HUD and dialogs | Editable logical-size frames, button/field state variants and a table of bounds, colors, text scale and alignment | Translate bounds to `UiState::widgets`, text/panels to `UiRenderer`, then replay input and render tests. |
| Bitmap font | 5×7 masters and seven row masks per character in a text or JSON table | Update `ui_glyph`; preserve the metrics used by the text measurement and drawing functions. |
| Proposed painted textures, animation sheets or models | Dimensions, pivots, sampling and target states | The importer creates material cells. Texture atlases, font files and 3D models still require new rendering features. |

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

In Figma select each master frame, add a **PNG / 1×** export setting and export with its frame name. Verify that the file is really 20×20 RGBA, transparent outside the figure, at the intended sRGB values. Exporting only the visible layer group can trim the transparent border and change the pivot. Keep state variants and enlarged inspection images in a separate preview directory. The strict checker can print the indexed rows from approved exports. A flattened PDF of the board is suitable for comments only. [Figma static export](https://help.figma.com/hc/en-us/articles/360040028114-Export-static-designs-from-Figma) · [Export settings and color profiles](https://help.figma.com/hc/en-us/articles/13402894554519-Export-formats-and-settings-for-static-designs)

### Preview and approve artwork

Build the [Ubuntu desktop target](04-Build-Test-and-Reproduce.md#2-cmake-build-on-all-three-platforms) first. Run the following from the directory containing `CMakeLists.txt`. Use the executable under `build/cmake/bin` for this CMake recipe. The direct compiler recipe places it under `build`.

```bash
game=./build/cmake/bin/mazerunnerV5.4.6
"$game" --check-art art/PNG/goblin.png
"$game" --art art/PNG/goblin.png --seed 42
"$game" --check-art design/masters --strict
"$game" --art art/PNG --strict --seed 42
"$game" --builtin --seed 42
```

With `-DMAZERUNNER_FIGMA=ON` also try these local snapshots. The second command should visibly change the goblin in Setup. `--figma` aliases `--art` and `--check-figma` invokes a strict check.

```bash
"$game" --check-figma art/MazeRunner-Monsters.fig
"$game" --art art/Examples/Blue-Goblin.fig --strict --seed 42
```

An explicit path wins over `MAZERUNNER_ART` and automatic discovery of `assets/sprites` in the working directory and near the executable. `--builtin` bypasses discovery. Direct a .fig import to the file itself. Folder scans accept PNG and SVG. Reopen the game after editing. The compiled game never contacts Figma.

| Decision | Preview | Strict review |
|---|---|---|
| Set membership | One or more files. Missing or invalid slots retain defaults. A duplicate tries SVG before PNG. | All ten monsters, knight and exit optional. Unknown art names, duplicates and errors reject the set. The header generator requires all twelve. |
| Pixel policy | PNG or SVG up to 1 MiB each. Uniform integer PNG blocks up to 8× can be reduced. A close RGB color can snap within two levels per channel. | Export 1× at exact palette values. Corrections such as scaling, color rounding, state eyes or conflicting layer IDs fail. |
| Recognition | Check body, transparent space and monster eyes. Placement and silhouette warnings are visible. | Check bottom rows in the designer table. Mean occupied column must be within 0.5 of 9.5, or 1.0 for the knight. Every monster pair must differ in at least 32 occupied versus empty cells. |
| Result | Gameplay can use good slots even after a rejection. The checker returns failure for reported errors even if fallback succeeds. | Review failures publish no replacement catalog. A clean checker run prints accepted grids and exits successfully. |

SVG supports aligned rectangles, orthogonal polygons and straight M/L/H/V/Z contours, simple transforms, inherited fills, material IDs and rectangular user-space clips. Export PNG for complex paths, CSS, filters or unsupported effects. The optional offline reader accepts a ZIP with a `canvas.fig` Kiwi snapshot. It reconstructs named rectangle frames in memory. Private format changes can require an importer update. [Reader and schema notice](art/NOTICE.txt)

### Promote approved exports to the compiled default

Keep one approved drawing per slot in [design/masters](design/masters/). If a PNG replaces an SVG there, remove the superseded file. Preserve the reference fixtures under `art` for comparison. The generator uses the compiled strict checker, writes [EmbeddedSprites.hpp](src/graphics/EmbeddedSprites.hpp) atomically and keeps the release binary self-contained.

```bash
cmake --build build/cmake --target generate-art
cmake --build build/cmake --parallel 2
cmake --build build/cmake --target check-art
ctest --test-dir build/cmake --output-on-failure
```

Review the changed grids and compare screenshots using the same seed. A runtime override leaves the executable and approved masters untouched.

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

If a font change is approved, the developer converts each glyph to five columns by seven rows. Keep the sixth advance column empty. Encode each glyph as seven integers 0–31, top first, with the leftmost pixel as bit 4. For example the current capital A is `[14,17,17,31,17,17,17]`; its crossbar 31 fills all five columns. Include A–Z, digits, the punctuation handled by `ui_glyph`, space, the question-mark fallback and the supported lowercase suffix letters. Supply a proof reading `BACKSTAGE M100`, `V5.4.6` and `21X25`, at actual text scale. A TTF can accompany a concept board, but replacing the runtime font needs these masks or a separate font rasterization feature.

Before sign-off, run the build and offscreen render/app suites. Compare the monster roster, zoom, setup-wide, setup-small and HUD captures. Look for a mismatched eye role, trimmed pivot, white seam, invisible scan direction, clipped glyph, or control whose click area disagrees with its visible frame. For a purely visual edit, repeat a fixed headless run and compare its simulation outcome and counters. [Build, reproduction and screenshot catalogue](04-Build-Test-and-Reproduce.md)

## 4. Redesign path A: keep the embedded art pipeline

Keep the registry order, palette and frame dimensions. Change the approved masters, regenerate the header and run the checks in section 3. The generated rows still pass `valid_sprite` at compile time. Never edit generated rows by hand.

Use silhouette to distinguish creatures before relying on color: wings, horns, eye shape, body mass, leg count, and cap outline remain meaningful at small scale. Keep intentional transparency around limbs. Reserve `E` for visible state-sensitive eye details and inspect the roaming, hunting, and searching versions. Avoid changing a shared palette entry casually: modifying `W`, for example, changes every sprite using that symbol, including UI illustrations. For new colors, update both `sprite_color` and the whitelist, then consider whether tests expecting palette ranges need a deliberate update.

Edit theme colors in `UiRenderer` and stone brightness in `build_wall_mesh`. Maintain contrast between black corridors, gray raised walls, the player's blue ring, exit art, and route overlay. At 101×101 fitted into one window, individual sprite pixels become very small; judge navigation readability at whole-map scale as well as at zoom. The existing ring is a useful player locator. A future exit beacon or an icon outline could improve readability, but neither is currently implemented.

For UI rearrangement, change rectangles in `UiState::widgets` and matching descriptive panel/text positions in `UiRenderer::setup`, `hud`, and `draw`. Background labels and panels are not generated automatically from the widget list, so moving only a button rectangle can create overlaps even though clicks remain correctly aligned to that button. Keep focus outlines and disabled/pressed states distinct. Test the minimum 800×600 window, wide and tall windows, and a high-DPI transform. A portrait offscreen screenshot is a robustness check, not a promise the native minimum-size limits permit that exact window.

| Desired edit | Primary source location | Related constraints |
|---|---|---|
| Knight or exit drawing | [Knight](design/masters/knight.svg), [exit](design/masters/exit.svg) | Both are required for embedded generation |
| Ten monster drawings | [Approved masters](design/masters/) and [generator](scripts/import_art.py) | Keep registry references and stable IDs |
| Registry names/hover flags | [Appearance registry](src/graphics/Sprites.hpp#L13) | Hover is cosmetic; registry size must cover max count |
| Sprite validation | [Sprite validation](src/graphics/Sprites.hpp#L34) | Add new palette symbols here as well as color mapping |
| Wall style | [Wall mesh](src/graphics/Geometry.cpp#L24) | Static upload, exposed faces, large-map policy |
| Sprite and eye colors | [Palette](src/graphics/Geometry.cpp#L68) | Global effect across all art using a symbol |
| World sprite size/anchor | [Sprite placement](src/graphics/Geometry.cpp#L93) | Camera-facing construction and wall occlusion |
| Camera fit/tilt/zoom | [Projection](src/graphics/Geometry.cpp#L125) | Projection and sprite orientation must agree |
| Route colors/thickness | [Route overlay](src/graphics/Geometry.cpp#L156) | Preserve monster-free/amber semantics |
| Widget rectangles and labels | [Widgets](src/ui/UiState.cpp#L26) | Shared hit testing and keyboard order |
| Font shapes | [Bitmap glyphs](src/ui/Font.cpp#L4) | Seven rows, five bits; text metrics elsewhere |
| Menu palette and layout | [UI geometry](src/ui/UiRenderer.cpp#L14) | Labels, panels, and widgets need coordinated spacing |
| HUD text and counters | [HUD](src/ui/UiRenderer.cpp#L102) | Keep start prompt and counters clear of the HUD buttons |
| Junction scan diamond | [World drawing](src/graphics/Renderer.cpp#L112) | Keep its direction legible and let the scan deadline control visibility. |
| Difficulty balance | [Difficulty profiles](src/core/Difficulty.hpp#L26) | Re-run the calibration script after any change |

## 5. Redesign path B: external texture sprites and richer animation

V5.4.6 reads individual drawings into material grids. An atlas of textured animation frames would require a separate loader and sampling support. A concrete initial asset contract could preserve 20×20 logical frames, transparent RGBA backgrounds, a documented foot pivot, and named clips for idle, walk, hunting, and searching. A separate manifest would map the ten stable appearance IDs to sheet regions and frame timings. Larger source art is also possible, but the logical world footprint must be chosen explicitly rather than inferred from image dimensions.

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

## 8. Figma collaboration roadmap

### 8.1 Shipped in V5.4.6 · approved sources and generation

Twelve [masters](design/masters/), a [palette reference](design/palette.json) and [generator](scripts/import_art.py) make changes reviewable. CI runs `check-art` and checks for an obsolete header. The [designer pack](design/MazeRunner-v5.4.6-Figma-starter.zip) includes the ten layout guides, editable defaults, captured views and two local Figma examples.

### 8.2 Shipped · layer names and paint

The [SVG parser](src/art/Svg.cpp) reads material IDs and inherited paint. A mismatch gives precedence to the named layer in preview and fails strict checks. The PNG route relies on pixel values. The optional .fig route reads frame geometry and solid paint.

### 8.3 Shipped · rendered review

[Artwork CI](.github/workflows/art.yml) builds both configurations. With the direct reader enabled, [the comparison](scripts/check_art.py) renders the built-ins, approved SVGs, reference .fig, PNG and SVG sets, alternate drawings and edited goblin. A useful future addition would be a downloadable before-and-after contact sheet for each design review.

### 8.4 Shipped · state shapes

The [visibility test](tests/visibility.cpp) compares Searching with Hunting in a region around each projected monster. Across 100 seeds per size and resolution, [all 6,000 placements](validation/vision.log) produced changed pixels at 1280 × 960 and 1920 × 1080 on the three standard presets. This measures pixel differences. A designer should still check whether a player can identify the meaning of each mark at a glance.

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

A future assistant could read approved frame names and compare exported geometry with the specification. Keep the strict checker and human review before promoting any generated drawings. The current local workflow needs no Figma API token or remote access.
