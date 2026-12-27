# High contrast (Ratchet & Clank 1, 2 and 3, NTSC-U)

**English** | [Français](README.fr.md) | [Español](README.es.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

The high contrast mode of Rayman Legends Retold, for [OpenRAC](https://github.com/OpenRAC/OpenRAC): enemies, Ratchet
and objects in solid colours over grey scenery. One mod for the three games; it only changes the picture.

![The three games](contraste/apercu-trois-jeux.png)

## Install
In the OpenRAC launcher, **Mods** tab: paste this repository's address (*Add a mod*, then *Find*), or add the `.zip` of a
[release](https://github.com/liolu/haut-contraste/releases).

The grey and "walls and edges" packs hold data from the game, so they are neither in this repository nor in the
releases: everyone makes them from their own disc (see *Build*). Without them, the mod works with the light or dark fog,
and the viewer shows everything but the edge strips.

## Use
1. In the launcher, turn the mod on and set **High contrast** to *With the grey scenery pack*.
2. In the game's packs, turn on **one** of these two pairs, the "walls and edges" pack after the grey one:
   - *grey scenery (dark)* + *walls and edges (dark)*: light walls, dark floors;
   - *grey scenery (light)* + *walls and edges (light)*: dark walls, light floors.

Without a pack, choose *light fog* or *dark fog*; it is not as good. With high contrast off, enemies, Ratchet and
objects can still get a glowing outline.

In game: pause menu > Options > High contrast. OpenRAC has only two places there for all mods: in Ratchet 2 with the
*Accessibilité* mod, the entry is in the main menu, under Options. In Ratchet 3, OpenRAC does not show mods' pages yet:
use the launcher.

## Colours
One for each kind of thing: enemies, Ratchet, bolts, special bolt (gold, platinum or titanium), crates, nanotech, ammo,
explosive crates, allies (Ratchet 3: the rangers and Quark's ship, in cyan); and with the "walls and edges" pack: walls,
floors, plants, edges.

Choose them in the launcher, in game (Ratchet 1 and 2), or in the 3D viewer (the **Open** button on the mod's page),
which shows the levels, models and textures of the game you picked. The viewer's colours apply to the three games; a
setting made in the launcher or the menu comes first. Objects change at once, the scenery at the next level load.

![The viewer](contraste/apercu-visualiseur.png)

## Languages
English, French, Spanish, German and Italian: the mod's **Language** setting, or the list at the top of the viewer. On
*Automatic*, the mod follows the viewer, then Windows. The launcher shows the new language once the game has been started
with the mod on.

## Limits
- NTSC-U discs only. Up Your Arsenal's multiplayer does not get the mod's colours.
- Water, effects, friendly characters and moving objects (platforms, doors) keep their colours.
- Ratchet 1 and 3: enemies are known by a list of classes (`src/jeux.inc`). An enemy stays uncoloured, or a friend is
  red? Add or remove its number.
- Edges are not marked on moving platforms, and are poorly marked on spherical levels.

## Build
- Windows: `powershell -ExecutionPolicy Bypass -File build.ps1` fetches the SDK pinned in `sdk.lock`, builds, and installs
  in the three games.
- Elsewhere: the commands at the top of `CMakeLists.txt`.
- Packs (in `contraste/`, from the levels the launcher extracted): `python make_pack.py rac1|rac2|rac3 sombre|clair`
  (dark or light), then `python make_bords.py rac1|rac2|rac3 sombre|clair rose murs`; the result is in `contraste/dist/`.
- Viewer data: `python make_ui.py [game]`, after a change to `jeux.inc` or the edges (`ui/<game>/bords`, not in the
  repository). Ratchet 1's enemy names come from an OpenRAC checkout next to this one (`../../OpenRAC`).
- Texts: all in `langues/textes.py`; `python langues/make_langues.py` (run by `build.ps1`) makes the rest and stops if a
  translation is missing.
- Tests: `HC_TEST=1` logs the enemy classes and the fog; `HC_COULEURS=file` replaces the viewer's colours;
  `HC_NIVEAUX=folder` gives the original levels when the packs are stacked elsewhere.

How it works: `murs.py` names the materials `acc_<kind>@<gain>`; on load, the mod writes the colour times the gain in
their `baseColorFactor` (in `mods/ntsc`, never in the original pack), and adds a grey sky (`sky.glb`, which a pack may
not hold). The level's fog is made grey every frame.

## Release
Raise `version` in `openrac-mod.json`, run `langues/make_langues.py`, commit, then push a tag `v<version>`: the workflow
builds the mod for every system and publishes the `.zip` files the launcher installs. Rules:
[docs/port/MODS.md](https://github.com/OpenRAC/OpenRAC/blob/master/docs/port/MODS.md), section 10.

## Licence
[GPL-3.0-or-later](LICENSE). This repository holds no game files.
