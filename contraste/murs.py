"""Les murs detaches du sol : chaque triangle a pic d'un modele de decor deja mis en gris (COLOR_0) est
eclairci, les sols et plafonds restent. La couleur est par sommet : les triangles sont separes d'abord,
sinon un sommet commun au mur et au sol melangerait les deux."""
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image

import glb

STEEP = 0.64            # |normale z| en dessous : un mur (le contraire d'un sol de bords.py)
TARGET = 0.44           # la clarte moyenne d'un mur, quelle que soit sa texture (sols sombres : ~0,1)
GAIN = (1.0, 5.0)       # combien une texture peut etre eclaircie
SHADE = (0.65, 0.35)    # la part de la lumiere du niveau gardee, pour le relief

# Une couleur choisie multiplie un gris : il est eclairci d'abord, a cette clarte moyenne.
TINTED = {"mur": 0.75, "sol": 0.45, "vegetation": 0.60}
TINT_GAIN = (1.0, 9.0)
LIGHT = 0.6             # la lumiere moyenne (COLOR_0) d'un sol ou d'une plante


def tagged(doc: dict, prim: dict, kind: str, textures: Path) -> int:
    """Le materiau du morceau, copie sous un nom que le mod reconnait : acc_<sorte>@<gain>. Le mod
    ecrit la couleur choisie dans son baseColorFactor (glb.save lui donne une largeur fixe)."""
    old = prim.get("material")
    made = doc.setdefault("_faits", {})
    if (old, kind) not in made:
        m = dict(doc["materials"][old]) if old is not None else {"doubleSided": True}
        pbr = dict(m.get("pbrMetallicRoughness", {"metallicFactor": 0, "roughnessFactor": 1}))
        mean = max(texture_level(doc, prim, textures), 1e-3)
        lit = mean * float(np.clip(TARGET / mean, *GAIN)) if kind == "mur" else mean * LIGHT
        gain = float(np.clip(TINTED[kind] / lit, *TINT_GAIN))
        pbr["baseColorFactor"] = [1, 1, 1, 1]
        m["name"] = f"acc_{kind}@{gain:.2f}"
        m["pbrMetallicRoughness"] = pbr
        doc["materials"].append(m)
        made[(old, kind)] = len(doc["materials"]) - 1
    return made[(old, kind)]


def tag_all(doc: dict, kind: str, textures: Path) -> int:
    n = 0
    for mesh in doc.get("meshes", []):
        for p in mesh["primitives"]:
            if "COLOR_0" in p["attributes"]:
                p["material"] = tagged(doc, p, kind, textures)
                n += 1
    doc.pop("_faits", None)
    return n


def use_mode(mode: str) -> None:
    """Le gris clair : les murs plus sombres que les sols (deja presque blancs), au lieu de plus clairs."""
    global TARGET, GAIN, TINTED, TINT_GAIN, LIGHT
    if mode == "clair":
        TARGET, GAIN = 0.30, (0.2, 1.0)
        TINTED = {"mur": 0.50, "sol": 0.80, "vegetation": 0.65}
        TINT_GAIN = (0.5, 9.0)
        LIGHT = 0.85


def texture_level(doc: dict, prim: dict, textures: Path) -> float:
    """La clarte moyenne de la texture (grise) d'un morceau."""
    try:
        tex = doc["materials"][prim["material"]]["pbrMetallicRoughness"]["baseColorTexture"]["index"]
        name = Path(doc["images"][doc["textures"][tex]["source"]]["uri"]).name
    except (KeyError, IndexError):
        return TARGET
    return mean_level(textures / name)


@lru_cache(maxsize=4096)
def mean_level(path: Path) -> float:
    if not path.is_file():
        return TARGET
    a = np.asarray(Image.open(path).convert("RGBA"), np.float32) / 255.0
    w = a[..., 3]
    return float((a[..., 0] * w).sum() / max(w.sum(), 1e-6))


def compact(doc: dict, b: bytearray) -> bytearray:
    """Le binaire sans les accesseurs que plus rien n'utilise."""
    used = []
    for mesh in doc.get("meshes", []):
        for p in mesh["primitives"]:
            used += list(p["attributes"].values()) + ([p["indices"]] if "indices" in p else [])
    used = sorted(set(used))
    out, accs, views = bytearray(), [], []
    for i in used:
        a = dict(doc["accessors"][i])
        raw = np.ascontiguousarray(glb.view(doc, b, i)).tobytes()
        out.extend(b"\0" * (-len(out) % 4))
        views.append({"buffer": 0, "byteOffset": len(out), "byteLength": len(raw)})
        out.extend(raw)
        a["bufferView"] = len(views) - 1
        a.pop("byteOffset", None)
        accs.append(a)
    new = {old: k for k, old in enumerate(used)}
    for mesh in doc.get("meshes", []):
        for p in mesh["primitives"]:
            p["attributes"] = {k: new[v] for k, v in p["attributes"].items()}
            if "indices" in p:
                p["indices"] = new[p["indices"]]
    doc["accessors"], doc["bufferViews"] = accs, views
    doc["buffers"][0]["byteLength"] = len(out)
    return out


def up_axes(placements: dict) -> dict:
    """Par classe de construction : la 3e ligne (z du monde) de la rotation de chaque copie."""
    out = {}
    for inst in placements.get("ties", []):
        m = np.array(inst["matrix"], float).reshape(4, 4)[:3, :3]
        m /= np.maximum(np.linalg.norm(m, axis=1, keepdims=True), 1e-9)
        out.setdefault(int(inst["class"]), []).append(m[:, 2])
    return {k: np.array(v) for k, v in out.items()}


def lighten(doc: dict, b: bytearray, add_accessor, textures: Path, ups=None) -> tuple:
    """Rend (binaire, nombre de triangles de mur). `ups` : les axes z du monde, vus du modele."""
    ups = np.array([[0.0, 0.0, 1.0]]) if ups is None else ups
    walls = 0
    for mesh in doc.get("meshes", []):
        parts = []
        for p in mesh["primitives"]:
            parts.append(p)
            at = p["attributes"]
            if "COLOR_0" not in at or p.get("mode", 4) != 4:
                continue
            data = {k: np.array(glb.view(doc, b, v)) for k, v in at.items()}
            i = (glb.view(doc, b, p["indices"])[:, 0].astype(np.int64) if "indices" in p
                 else np.arange(len(data["POSITION"])))
            t = data["POSITION"][i].reshape(-1, 3, 3).astype(float)
            n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
            n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
            wall = np.abs(n @ ups.T).mean(1) < STEEP
            if not wall.any():
                p["material"] = tagged(doc, p, "sol", textures)
                continue
            walls += int(wall.sum())
            gain = float(np.clip(TARGET / max(texture_level(doc, p, textures), 1e-3), *GAIN))
            # Chaque sommet en deux au plus : sa copie de sol, sa copie de mur.
            key = i * 2 + np.repeat(wall, 3)
            keys, index = np.unique(key, return_inverse=True)
            src, is_wall = keys // 2, (keys % 2).astype(bool)
            for k, v in data.items():
                v = v[src]
                if k == "COLOR_0":
                    v[is_wall, :3] = gain * (SHADE[0] + SHADE[1] * v[is_wall, :3])
                old = doc["accessors"][at[k]]
                at[k] = add_accessor(doc, b, v, old["type"])
                if k == "POSITION":
                    doc["accessors"][at[k]].update(min=v.min(0).tolist(), max=v.max(0).tolist())
            old, index = dict(p), index.ravel().reshape(-1, 3)
            kinds = [("mur", index[wall])] + ([("sol", index[~wall])] if not wall.all() else [])
            for k, (kind, tris) in enumerate(kinds):
                q = p if k == 0 else {**old, "attributes": dict(at)}
                if k:
                    parts.append(q)
                q["material"] = tagged(doc, old, kind, textures)
                raw = tris.ravel().astype(np.uint32).tobytes()
                b.extend(b"\0" * (-len(b) % 4))
                doc["bufferViews"].append({"buffer": 0, "byteOffset": len(b), "byteLength": len(raw)})
                b.extend(raw)
                doc["accessors"].append({"bufferView": len(doc["bufferViews"]) - 1, "componentType": 5125,
                                         "count": tris.size, "type": "SCALAR"})
                q["indices"] = len(doc["accessors"]) - 1
        mesh["primitives"] = parts
    doc.pop("_faits", None)
    return compact(doc, b), walls
