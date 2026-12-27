"""Le pack des bords du terrain en couleur : `python make_bords.py rac1|rac2|rac3 sombre|clair|normal [rose|blanc|cyan|jaune|noir] [murs]`.

Contient terrain.glb de chaque niveau, avec les bandes de bords.py, et avec "murs" (murs.py, sombre ou
clair) les murs du terrain et des constructions eclaircis, pris du pack gris deja fait (packs/<jeu>-<mode>/) ; a mettre APRES le pack du
decor gris du meme mode (sombre ou clair), ou seul (normal : le terrain garde ses couleurs)."""
import json
import os
import sys
import zipfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import bords
import glb
import murs
from jeux import EDITOR, HAZARDS, JEUX, NOMS, levels, pack_dir
from make_pack import BORDS, HERE, MODES, add_accessor, grey_terrain


def do_level(args):
    jeu, level, out, mode, colour, walls = args
    files, note = [], ""
    murs.use_mode(mode)
    greys = pack_dir(HERE, jeu, mode)
    grey_tex = greys / level.name / "textures"
    pieces = bords.find(level, HAZARDS.get(jeu, ()))
    # Le decor deja en gris (make_pack.py), sinon refait ici.
    src = level / "terrain.glb"
    dst = out / level.name / "terrain.glb"
    if mode != "normal":
        if not grey_terrain(src, dst, MODES[mode]["lumiere"]):
            return level.name, files, "pas de terrain"
        src = dst
    doc, b = glb.load(src)
    if doc.get("meshes") and (pieces or walls):
        dst.parent.mkdir(parents=True, exist_ok=True)
        if walls:
            b, n = murs.lighten(doc, b, add_accessor, grey_tex)
            note = f", {n} triangles de mur"
        bords.add_to_terrain(doc, b, pieces, BORDS[colour], add_accessor)
        glb.save(dst, doc, b)
        files.append(f"{level.name}/terrain.glb")
    if walls:
        ups = murs.up_axes(json.loads((level / "placements.json").read_text(encoding="utf-8")))
        for cls, u in ups.items():
            rel = f"{level.name}/ties/tie_{cls}.glb"
            grey = greys / rel
            if not grey.is_file():
                continue
            doc, b = glb.load(grey)
            b, n = murs.lighten(doc, b, add_accessor, grey_tex, u)
            if n or doc.get("meshes"):
                (out / rel).parent.mkdir(parents=True, exist_ok=True)
                glb.save(out / rel, doc, b)
                files.append(rel)
        for grey in sorted((greys / level.name / "shrubs").glob("*.glb")):
            doc, b = glb.load(grey)
            if murs.tag_all(doc, "vegetation", grey_tex):
                rel = f"{level.name}/shrubs/{grey.name}"
                (out / rel).parent.mkdir(parents=True, exist_ok=True)
                glb.save(out / rel, doc, b)
                files.append(rel)
    return level.name, files, f"{len(pieces)} morceaux de bord{note}, {len(files)} fichiers"


def main() -> int:
    given = sys.argv[1:4]
    jeu, mode, colour = given + ["", "sombre", "rose"][len(given):]
    walls = "murs" in sys.argv[4:]
    if (jeu not in JEUX or mode not in (*MODES, "normal") or colour not in BORDS
            or (walls and not pack_dir(HERE, jeu, mode).is_dir())):
        print(__doc__)
        return 1
    name = f"{'murs-' * walls}bords-{mode}-{colour}"
    out = HERE / "packs" / f"{jeu}-{name}"
    source = levels(jeu)
    todo = [p for p in sorted(source.glob("level_*"))
              if all((p / f).is_file() for f in ("collision.glb", "terrain.glb", "placements.json"))]
    files = {}
    with ProcessPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        for level, rels, note in pool.map(do_level, [(jeu, p, out, mode, colour, walls) for p in todo]):
            print(level, note)
            for rel in rels:
                files[rel] = (out / rel).read_bytes()
    sys.path.append(str(EDITOR))
    import overrides
    manifest = {"format": 1, "game": jeu, "version": "ntsc", "id": f"haut-contraste-{jeu}-{name}",
                "name": (f"Haut contraste : murs et bords {mode} ({colour})" if walls else
                         f"Haut contraste : bords {mode} ({colour})"), "author": "modding rac",
                "description": NOMS[jeu] + " : les bords ou l'on peut tomber, soulignes d'une bande de couleur. "
                               + ("Le terrain garde ses couleurs." if mode == "normal" else
                                  (f"Les murs {'assombris' if mode == 'clair' else 'eclaircis'} pour se detacher du sol ; murs, sols, vegetation et bords prennent "
                                     "la couleur choisie dans le mod Haut contraste. " * walls)
                                  + f"A activer apres le pack du decor en gris {mode}.") + " Apparence seulement.",
                "levels_format": overrides.LEVELS_FORMAT, "originals": overrides.originals(files, source)}
    path = HERE / "dist" / f"{manifest['id']}.zip"
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=3) as z:
        z.writestr("openrac-mod.json", json.dumps(manifest, indent=1))
        for rel, data in files.items():
            z.writestr(rel, data)
    print(path, path.stat().st_size >> 20, "Mo")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
