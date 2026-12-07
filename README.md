# Street 32

Source of **Street 32** (called **Strada 32** until December 2026), an original Satisfactory mod that adds a modular 32 m industrial road: two 15 m truck lanes, snapping prefabs with raised curbs and 12 flexible spline roads (three asphalts, with lamps and/or pillars that reach down to the ground).

- Game: Satisfactory 1.2.5.2 (CL 523335) or later
- Requires: Satisfactory Mod Loader (SML) 3.12.1 or later
- Install: through Satisfactory Mod Manager / [ficsit.app](https://ficsit.app/mod/Strada32)
- Mod reference, plugin, module and asset names stay `Strada32`, so saves and installs are not affected by the new name.

![Flexible road with lamps and pillars](images/strada32-pillars.jpg)

## Pieces

The road is four foundations wide: two 15 m lanes and 1 m shoulders with **18 cm raised curbs**.

The **Street 32** milestone is set for HUB tier 2 (100 Concrete). Once it is unlocked, open the Build Gun and pick **Street 32** in the left column.

**Curbed Roads**: ten prefabs that snap to each other's ends. To join a piece, aim at an end and use the mouse wheel to choose the connection.

| Pieces | Size |
|---|---|
| Two straights | 16 m and 32 m |
| Four curves | 45° and 90° both ways, 48 m centre radius |
| Two ramps | 32 m long with a 4 m rise, level at both ends |
| Two junctions | T junction and crossroads |

**Flexible Roads**: twelve spline roads, three asphalts (**Fine**, **Coarse**, **Light**), each one plain, with **lamps**, with **pillars**, or with **lamps and pillars**. Placement takes four clicks, like conveyor poles: click the start on the ground, a foundation or a road end; raise it by moving your aim up (0–300 m above the clicked point, in 1 m steps) and click; click the end; raise it the same way and click to build. If the aimed ground is too far below the start, the preview shows the end level with the start (at most 300 m above the aimed point) so that the click is accepted, and you choose the real height in the next step. To raise a road high, stand back from the point you clicked. On road ends the height is already given and that step is skipped. The mouse wheel rotates the start before the end is chosen and the exit afterwards; the cancel key steps back. Each placement needs at least 8 m horizontally and allows up to 1 km (1000 m) between the ends, a 24 m minimum centre radius and a 40 % maximum grade at the steepest point (ends are level, so a straight road averages at most about 27 %, e.g. about 258 m of height between ends 1 km apart). The build mode picks the deck thickness: **1, 2 or 4 m**. Infinite Zoop may stay installed, but flexible placement uses its own preview and snapping.

- **Lamps**: the game's own street lights (since 0.5.0), on the curbs with the arm over the lane, alternating sides: one every 50 m or less on each side (32 m in 0.5.0). They light up only at night, following the game's day cycle.
- **Pillars**: every 40 m or less. The columns **reach down to the ground** (up to 600 m) and stand on a plinth. The ground is measured by the preview when the road is placed and saved with it, so the server and every player see the same columns. Where the road already rests on the ground or crosses a slope no column is placed; vegetation is ignored; if there is no ground within 600 m the column stays at a fixed 12 m. On steep roads the pillar cap tilts with the deck.

Asset names stay those of earlier versions (for example `FlessibileLampioni` is *Fine Road + Lamps*), so pieces already placed in saves are kept.

## Street 16, the one-lane version

[Street 16](https://ficsit.app/mod/Street16) (source: [Dragostream/Street16](https://github.com/Dragostream/Street16)) is a separate mod with a **single lane**: one 14 m lane between 18 cm curbs, **16 m wide** (two foundations), with its own curbed prefabs and 12 flexible roads. It adds **adapters** that join it to Street 32 ends without steps, centred or along the left or right lane. Street 32 does not need Street 16 and its pieces do not snap to Street 16 ends, so lay the Street 32 road first and the adapter after it.

## Building

1. Set up the [SML v3.12.1 Starter Project](https://github.com/satisfactorymodding/SatisfactoryModLoader/tree/v3.12.1) with [Unreal Engine CSS 5.6.1 and Wwise](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/dependencies.html). The reference build uses editor revision `5.6.1-css-87` or later.
2. Extract the `Strada32` folder into the Starter Project's `Mods` folder, so that `Mods/Strada32/Strada32.uplugin` exists. Build the `FactoryEditor` target in `Win64 Development`.
3. Run `Tools/import_into_unreal.py` with Python in the CSS editor opened on the Starter Project (**Tools → Execute Python Script**). The script creates materials, meshes, Blueprints, recipes and the milestone, and deletes the assets of removed pieces.
4. Package with [Alpakit](https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/project_setup.html) for the Windows and WindowsServer targets, then try the pieces in a test save.

If you change width or geometry, regenerate FBX files and metadata together by running `Tools/export_roads.py` in Blender 5.2. The curbed prefabs reuse the shapes of the original pieces (`PARTS` in `export_roads.py`): the script still exports those pieces and writes `Roads.json` for them, but `import_into_unreal.py` reads only `Varianti.json`. The Unreal script reuses assets it finds already imported: to apply new geometry, reimport the meshes before running the script again.

The flexible road icons are drawn by `Tools/make_icons.py` (Python 3 with Pillow); the Unreal script always reimports them.

## Layout

| Path | Content |
|---|---|
| `Strada32.uplugin` | Plugin manifest |
| `Source/Strada32` | C++ module: fixed modules, flexible road placement, lamps, pillars, recipe unlocks |
| `Art` | FBX meshes, icons, textures, `Roads.json` and `Varianti.json` |
| `Tools/export_roads.py` | Blender 5.2 script that generates the meshes, prefab icons and metadata |
| `Tools/make_icons.py` | Python + Pillow script that draws the flexible road icons |
| `Tools/import_into_unreal.py` | Unreal editor script that builds materials, meshes, Blueprints, recipes and the milestone |
| `images` | Renders for the mod page, made in Blender with the mod's own meshes and textures |

The code, build scripts and texts were written with the help of AI coding assistants, under the author's direction and testing in game.
