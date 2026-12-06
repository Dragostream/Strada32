# Strada 32

Source of **Strada 32**, an original Satisfactory mod that adds a modular 32 m industrial road: two 15 m truck lanes, snapping raised-sidewalk prefabs and flexible spline roads with street lamps or pylons that reach down to the ground.

- Game: Satisfactory 1.2.5.2 (CL 523335) or later
- Requires: Satisfactory Mod Loader (SML) 3.12.1 or later
- Install: through Satisfactory Mod Manager / [ficsit.app](https://ficsit.app/mod/Strada32)

## Layout

| Path | Content |
|---|---|
| `Strada32.uplugin` | Plugin manifest |
| `Source/Strada32` | C++ module: fixed modules, flexible road placement, lamps, pylons, recipe unlocks |
| `Art` | FBX meshes, icons, textures, `Roads.json` and `Varianti.json` |
| `Tools/export_roads.py` | Blender 5.2 script that generates the meshes, icons and metadata |
| `Tools/import_into_unreal.py` | Unreal editor script that builds materials, meshes, Blueprints, recipes and the milestone |

Build instructions and full documentation (Italian) are in [LEGGIMI.md](LEGGIMI.md).

The code, build scripts and texts were written with the help of AI coding assistants, under the author's direction and testing in game.
