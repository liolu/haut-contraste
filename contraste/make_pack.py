"""Pack de donnees "haut contraste" (rac1, rac2, rac3 NTSC) : le decor en gris.

Le mod Haut contraste repeint les elements du jeu (ennemis, objets, Ratchet) en couleurs pleines ;
ce pack fait l'autre moitie du mode haut contraste de Rayman Legends Retold : le decor sans
couleur. Dans chaque niveau extrait il remplace :
- les textures du decor (terrain_*, tie_*, shrub_* : sol, constructions, vegetation ; sky_* : le
  ciel) par des copies en gris, eclaircies (clair) ou assombries (sombre) ;
- la lumiere du terrain (COLOR_0 de terrain.glb, qui multiplie sa texture) par son gris ;
- la lumiere des constructions et des plantes (ties/tie_N.glb, shrubs/shrub_N.glb) : chaque sommet
  y prend sa lumiere dans une case (_LIGHT_SLOT) des couleurs de sa copie placee (placements.json,
  "colours", 0x80BBGGRR, 0x80 = 1.0), que le port met dans une image ; un pack des jeux 2 et 3 ne
  peut pas remplacer placements.json, alors le modele recoit a la place une couleur de sommet (COLOR_0) :
  le gris moyen de cette case sur toutes les copies du niveau, et perd sa case.
L'ombre et la lumiere restent a peu pres (une moyenne par modele), la teinte part. Les mobys (personnages, ennemis, objets,
Ratchet) gardent tout. (sky.png et les images *_light.png ne sont pas des fichiers qu'un pack peut
remplacer : le port les refait de ces couleurs.)

    python make_pack.py rac1 clair     # -> packs/rac1-clair/ et dist/haut-contraste-rac1-gris-clair.zip
    python make_pack.py rac3 sombre

Lancer sans -I : numpy et Pillow sont dans le site de l'utilisateur.
"""
import json
import os
import shutil
import sys
import zipfile
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
import glb  # noqa: E402
from jeux import EDITOR, JEUX, NOMS, levels, pack_dir  # noqa: E402

HERE = Path(__file__).resolve().parent

# Les textures du decor (par leur nom dans textures/), et les images du niveau lui-meme.
DECOR = ("terrain_", "tie_", "shrub_", "sky_")

# Gris de sortie = bas + etendue * luminance (0 a 1).
MODES = {
    "clair": {"bas": 0.42, "etendue": 0.50, "lumiere": (0.45, 0.75)},
    "sombre": {"bas": 0.03, "etendue": 0.30, "lumiere": (0.0, 1.0)},
}


# Les couleurs des bords (bords.py), au choix : `make_bords.py sombre rose`.
BORDS = {"rose": (1.0, 0.15, 0.85), "blanc": (1.0, 1.0, 1.0), "cyan": (0.1, 0.95, 1.0), "jaune": (1.0, 0.9, 0.1),
         "noir": (0.0, 0.0, 0.0)}


def lum(r, g, b):
    return 0.299 * r + 0.587 * g + 0.114 * b


def grey_packed(c: int) -> int:
    """Une couleur 0xAABBGGRR en gris, alpha gardee."""
    r, g, b, a = c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF, (c >> 24) & 0xFF
    y = min(255, int(round(lum(r, g, b))))
    return (a << 24) | (y << 16) | (y << 8) | y


def slot_greys(placements: dict, layer: str) -> dict:
    """Par classe : le gris moyen (0x80 = 1.0) de chaque case de lumiere, sur toutes ses copies."""
    sums = {}
    for inst in placements.get(layer, []):
        cols = inst.get("colours")
        if not isinstance(cols, list) or not cols:
            continue
        ys = np.array([lum(c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF) for c in map(int, cols)], np.float64)
        acc = sums.setdefault(int(inst["class"]), [np.zeros(0), 0])
        if acc[0].size < ys.size:
            acc[0] = np.pad(acc[0], (0, ys.size - acc[0].size))
        acc[0][: ys.size] += ys
        acc[1] += 1
    return {cls: tot / n / 128.0 for cls, (tot, n) in sums.items()}


def add_accessor(doc: dict, b: bytearray, data: np.ndarray, kind: str) -> int:
    b.extend(b"\0" * (-len(b) % 4))
    start = len(b)
    raw = np.ascontiguousarray(data, dtype=np.float32).tobytes()
    b.extend(raw)
    doc["bufferViews"].append({"buffer": 0, "byteOffset": start, "byteLength": len(raw)})
    doc["accessors"].append({"bufferView": len(doc["bufferViews"]) - 1, "componentType": 5126,
                             "count": int(data.shape[0]), "type": kind})
    doc["buffers"][0]["byteLength"] = len(b)
    return len(doc["accessors"]) - 1


def grey_lit_model(src: Path, dst: Path, greys: np.ndarray, lift: tuple) -> bool:
    """La case de lumiere de chaque sommet remplacee par une couleur de sommet grise."""
    doc, b = glb.load(src)
    done = False
    for mesh in doc.get("meshes", []):
        for prim in mesh["primitives"]:
            slot_acc = prim["attributes"].get("_LIGHT_SLOT")
            if slot_acc is None:
                continue
            slots = glb.view(doc, b, slot_acc)[:, 0].astype(np.int64)
            slots = np.clip(slots, 0, max(0, greys.size - 1))
            y = greys[slots] if greys.size else np.full(slots.size, 0.5)
            y = np.clip(lift[0] + lift[1] * y, 0.0, 1.0)
            colour = np.ones((slots.size, 4), np.float32)
            colour[:, 0] = colour[:, 1] = colour[:, 2] = y
            del prim["attributes"]["_LIGHT_SLOT"]
            prim["attributes"]["COLOR_0"] = add_accessor(doc, b, colour, "VEC4")
            done = True
    if done:
        dst.parent.mkdir(parents=True, exist_ok=True)
        glb.save(dst, doc, b)
    return done


def grey_terrain(src: Path, dst: Path, lift: tuple) -> bool:
    doc, b = glb.load(src)
    done = False
    for mesh in doc.get("meshes", []):
        for prim in mesh["primitives"]:
            acc = prim["attributes"].get("COLOR_0")
            if acc is None:
                continue
            v = glb.view(doc, b, acc)
            if v.dtype != np.float32:
                return False  # une autre forme : laissee
            y = v[:, 0] * 0.299 + v[:, 1] * 0.587 + v[:, 2] * 0.114
            y = np.clip(lift[0] + lift[1] * y, 0.0, 1.0)
            v[:, 0] = v[:, 1] = v[:, 2] = y
            done = True
    if done:
        dst.parent.mkdir(parents=True, exist_ok=True)
        glb.save(dst, doc, b)
    return done


def grey(src: Path, dst: Path, bas: float, etendue: float) -> None:
    im = Image.open(src)
    rgba = np.asarray(im.convert("RGBA"), dtype=np.float32) / 255.0
    lum = rgba[..., 0] * 0.299 + rgba[..., 1] * 0.587 + rgba[..., 2] * 0.114
    g = np.clip(bas + etendue * lum, 0.0, 1.0)
    out = np.empty_like(rgba)
    out[..., 0] = out[..., 1] = out[..., 2] = g
    out[..., 3] = rgba[..., 3]
    dst.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray((out * 255.0 + 0.5).astype(np.uint8), "RGBA").save(dst)


def do_level(args):
    level, out, m = args
    files = {}
    tex = level / "textures"
    todo = []
    if tex.is_dir():
        todo = [p for p in sorted(tex.glob("*.png")) if p.name.startswith(DECOR)]
    for src in todo:
        rel = src.relative_to(level.parent).as_posix()
        grey(src, out / rel, m["bas"], m["etendue"])
        files[rel] = b""
    lit = 0
    if (level / "placements.json").is_file():
        placements = json.loads((level / "placements.json").read_text(encoding="utf-8"))
        for layer, folder, prefix in (("ties", "ties", "tie_"), ("shrubs", "shrubs", "shrub_")):
            greys = slot_greys(placements, layer)
            for cls, g in greys.items():
                src = level / folder / f"{prefix}{cls}.glb"
                if not src.is_file():
                    continue
                rel = f"{level.name}/{folder}/{prefix}{cls}.glb"
                if grey_lit_model(src, out / rel, g, m["lumiere"]):
                    files[rel] = (out / rel).read_bytes()
                    lit += 1
    terrain = level / "terrain.glb"
    if terrain.is_file():
        rel = f"{level.name}/terrain.glb"
        if grey_terrain(terrain, out / rel, m["lumiere"]):
            files[rel] = (out / rel).read_bytes()
    return level.name, files, f"{len(todo)} textures, {lit} modeles eclaires"


def main() -> int:
    jeu, mode = (sys.argv[1:3] + ["", ""])[:2]
    if jeu not in JEUX or mode not in MODES:
        print("python make_pack.py rac1|rac2|rac3 clair|sombre")
        return 1
    source = levels(jeu)
    m = MODES[mode]
    pack_id = f"haut-contraste-{jeu}-gris-{mode}"
    out = pack_dir(HERE, jeu, mode)
    if out.exists():
        shutil.rmtree(out)

    from concurrent.futures import ProcessPoolExecutor
    files = {}
    with ProcessPoolExecutor(min(6, os.cpu_count() or 1)) as pool:
        for name, part, note in pool.map(do_level, [(lv, out, m) for lv in sorted(source.glob("level_*"))]):
            files.update(part)
            print(name, note)
    print(f"{len(files)} images")

    sys.path.append(str(EDITOR))
    import overrides  # noqa: E402
    manifest = {
        "format": 1,
        "game": jeu,
        "version": "ntsc",
        "id": pack_id,
        "name": f"Haut contraste : decor gris {mode}",
        "author": "modding rac",
        "description": NOMS[jeu] + " : le decor (sol, constructions, vegetation, ciel) en gris "
                       + ("clair" if mode == "clair" else "sombre")
                       + ", les personnages et objets en couleur. A utiliser avec le mod "
                         "Haut contraste, qui repeint ennemis, objets et Ratchet en couleurs pleines. Apparence seulement.",
        "levels_format": overrides.LEVELS_FORMAT,
        "originals": overrides.originals(files, source),
    }
    (out / "openrac-mod.json").write_text(json.dumps(manifest, indent=1), encoding="utf-8")

    dist = HERE / "dist"
    dist.mkdir(exist_ok=True)
    zip_path = dist / f"{pack_id}.zip"
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED) as z:
        for path in sorted(out.rglob("*")):
            if path.is_file():
                z.write(path, path.relative_to(out).as_posix())
    print(zip_path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
