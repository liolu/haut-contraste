"""Les bords du terrain en couleur : la ou l'on peut tomber.

Lit la collision d'un niveau (tous les sols ou l'on marche, constructions comprises) et trouve les
bords : une arete de sol sans sol voisin, sans mur devant ni plafond au-dessus, avec une chute d'au
moins DROP m (ou un sol dangereux) au-dela. Le long de chaque bord : une bande posee sur le sol et un
petit rebord vertical, dans un maillage a part de terrain.glb (sans numero de fragment : le port le
dessine toujours). Les plateformes mobiles sont des mobys : elles n'en ont pas.
"""
import colorsys
import json
from collections import defaultdict
from pathlib import Path

import numpy as np

import glb

WALK = 0.64      # normale z d'un sol ou l'on marche (~50 degres)
DROP = 1.5       # m : la chute qui compte
STEP = 1.0       # m : la marche que Ratchet monte
PIECE = 1.0      # m : une arete est jugee par morceaux
WIDTH = 0.30     # m : la bande
LIP = 0.20       # m : le rebord
LIFT = 0.06      # m : au-dessus du sol
MIN_AREA = 6.0   # m2 : les sols plus petits (branches, rebords de decor) sont laisses
CELL = 2.0
JUMP = 4.0       # m : un saut
JUMP_UP = 2.0
JUMP_DOWN = 3.0
HOPS = 1
EDGE = 0.90      # normale z du triangle au bord : pas le flanc bombe des rochers
FLAT = 0.93      # normale z moyenne d'un sol atteint d'un saut (les rochers sont plus bombes)
MIN_RUN = 3.0    # m : un bout de bord isole plus court est laisse


def surface_colour(surface: int):
    """Comme editor/collision.py."""
    return colorsys.hsv_to_rgb((surface * 0.381966) % 1, 0.8, 0.95)


def load(level: Path):
    doc, b = glb.load(level / "collision.glb")
    vs, cs = [], []
    for mesh in doc.get("meshes", []):
        for p in mesh["primitives"]:
            v = glb.view(doc, b, p["attributes"]["POSITION"]).astype(np.float64)
            c = glb.view(doc, b, p["attributes"]["COLOR_0"]).astype(np.float64)
            if "indices" in p:
                i = glb.view(doc, b, p["indices"])[:, 0].astype(np.int64)
                v, c = v[i], c[i]
            vs.append(v.reshape(-1, 3, 3))
            cs.append(c[::3])
    if not vs:
        return np.zeros((0, 3, 3)), np.zeros((0, 4))
    return np.concatenate(vs), np.concatenate(cs)


class Grid:
    def __init__(self, tris):
        self.t = tris
        self.cells = defaultdict(list)
        lo = np.floor(tris[:, :, :2].min(1) / CELL).astype(int)
        hi = np.floor(tris[:, :, :2].max(1) / CELL).astype(int)
        for i, ((x0, y0), (x1, y1)) in enumerate(zip(lo.tolist(), hi.tolist())):
            for x in range(x0, x1 + 1):
                for y in range(y0, y1 + 1):
                    self.cells[x, y].append(i)
        self.cells = {k: np.array(v) for k, v in self.cells.items()}

    def heights(self, x, y):
        """Les z des triangles sous/sur (x, y), et leurs numeros."""
        ids = self.cells.get((int(np.floor(x / CELL)), int(np.floor(y / CELL))))
        if ids is None:
            return np.zeros(0), np.zeros(0, int)
        t = self.t[ids]
        a, e1, e2 = t[:, 0], t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]
        det = e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0]
        ok = np.abs(det) > 1e-9
        d = np.where(ok, det, 1.0)
        px, py = x - a[:, 0], y - a[:, 1]
        u = (px * e2[:, 1] - py * e2[:, 0]) / d
        v = (e1[:, 0] * py - e1[:, 1] * px) / d
        ok &= (u >= -1e-4) & (v >= -1e-4) & (u + v <= 1.0001)
        return (a[:, 2] + u * e1[:, 2] + v * e2[:, 2])[ok], ids[ok]

    def blocked(self, p, q):
        """Un triangle coupe-t-il le segment p-q ?"""
        found = set()
        for k in np.linspace(0, 1, 4):
            m = p + (q - p) * k
            found.add((int(np.floor(m[0] / CELL)), int(np.floor(m[1] / CELL))))
        ids = [self.cells[c] for c in found if c in self.cells]
        if not ids:
            return False
        t = self.t[np.unique(np.concatenate(ids))]
        d = q - p
        e1, e2 = t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]
        h = np.cross(d, e2)
        a = (e1 * h).sum(1)
        ok = np.abs(a) > 1e-9
        f = 1.0 / np.where(ok, a, 1.0)
        s = p - t[:, 0]
        u = f * (s * h).sum(1)
        qv = np.cross(s, e1)
        v = f * (qv @ d)
        w = f * (e2 * qv).sum(1)
        return bool((ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (w >= 0) & (w <= 1)).any())


def reachable(level: Path, grid, tops, area, level_area) -> set:
    """Les sols de la zone de jeu : ceux ou un objet du niveau est pose (caisse, ennemi, boulon...),
    puis ceux qu'on atteint d'eux d'un saut (JUMP m a plat, JUMP_UP m de haut). Pas les toits, les
    falaises ni les cimes."""
    found = set()
    for m in json.loads((level / "placements.json").read_text(encoding="utf-8")).get("mobys", []):
        x, y, h = m["matrix"][12:15]
        z, ids = grid.heights(x, y)
        ok = (z < h + 0.5) & (z > h - 2.0)
        found.update(tops[ids[ok]].tolist())
    flat = np.bincount(tops, level_area, len(tops)) / np.maximum(area, 1e-9) > FLAT
    # De proche en proche, sur une grille d'un point par CELL m.
    cells = defaultdict(set)
    for t, tri in enumerate(grid.t):
        c = tri.mean(0)
        cells[int(c[0] // JUMP), int(c[1] // JUMP)].add((int(tops[t]), round(float(c[2]))))
    for _ in range(HOPS):
        new = set()
        for (x, y), here in cells.items():
            zs = [z for t, z in here if t in found]
            if not zs:
                continue
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    for t, z in cells.get((x + dx, y + dy), ()):
                        if t not in found and flat[t] and any(-JUMP_DOWN <= z - w <= JUMP_UP for w in zs):
                            new.add(t)
        if not new:
            break
        found |= new
    return found


def find(level: Path, hazards=()):
    """Les morceaux de bord : (p0, p1, vers le vide, normale du sol, danger)."""
    tris, cols = load(level)
    if not len(tris):
        return []
    n = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0])
    l = np.linalg.norm(n, axis=1)
    keep = l > 1e-6
    tris, cols, n, l = tris[keep], cols[keep], n[keep], l[keep]
    n /= l[:, None]
    hazard = np.zeros(len(tris), bool)
    for s in hazards:
        hazard |= np.abs(srgb(cols[:, :3]) - np.array(surface_colour(s))).max(1) < 0.02
    walk = (n[:, 2] > WALK) & ~hazard

    wt, wn = tris[walk], n[walk]
    ids = np.unique(np.round(wt.reshape(-1, 3) * 64).astype(np.int64), axis=0, return_inverse=True)[1].reshape(-1, 3)
    edges = defaultdict(list)
    for t, (a, b, c) in enumerate(ids.tolist()):
        for i, j, k in ((a, b, 0), (b, c, 1), (c, a, 2)):
            edges[(i, j) if i < j else (j, i)].append((t, k))
    # Les sols d'un seul tenant, pour laisser les tout petits.
    root = list(range(len(wt)))

    def top(x):
        while root[x] != x:
            root[x] = root[root[x]]
            x = root[x]
        return x

    for users in edges.values():
        for t, _ in users[1:]:
            root[top(t)] = top(users[0][0])
    area = np.zeros(len(wt))
    for t, s in enumerate((l[walk] / 2).tolist()):
        area[top(t)] += s

    tops = np.array([top(t) for t in range(len(wt))])
    played = reachable(level, Grid(wt), tops, area, wn[:, 2] * l[walk] / 2)
    floors, solid = Grid(tris[n[:, 2] > WALK]), Grid(tris)
    floor_hazard = hazard[n[:, 2] > WALK]
    out = []
    for users in edges.values():
        if len(users) != 1:
            continue
        t, k = users[0]
        if area[tops[t]] < MIN_AREA or tops[t] not in played or wn[t][2] < EDGE:
            continue
        p, q, r = wt[t][k], wt[t][(k + 1) % 3], wt[t][(k + 2) % 3]
        d = q - p
        flat = np.hypot(d[0], d[1])
        if flat < 0.05:
            continue
        o = np.array([d[1], -d[0], 0.0]) / flat
        if o @ (r - p) > 0:
            o = -o
        count = max(1, int(np.ceil(flat / PIECE)))
        for i in range(count):
            a, b = p + d * (i / count), p + d * ((i + 1) / count)
            m = (a + b) / 2
            danger = False
            for dist in (0.15, 0.6, 1.0):
                x = m + o * dist
                z, which = floors.heights(x[0], x[1])
                near = (z < m[2] + STEP) & (z > m[2] - DROP)
                if (near & ~floor_hazard[which]).any():
                    break
                danger |= bool(near.any())
            else:
                inside = m - o * 0.12
                up = np.array([0, 0, 1.0])
                if solid.blocked(inside + up * 0.35, m + o * 0.9 + up * 0.35):
                    continue
                if solid.blocked(inside + up * 0.9, m + o * 0.9 + up * 0.9):
                    continue
                z, _ = solid.heights(inside[0], inside[1])
                if ((z > m[2] + 0.35) & (z < m[2] + 1.5)).any():
                    continue
                out.append((a, b, o, wn[t], danger))
    return long_runs(out)


def long_runs(pieces):
    """Sans les bouts isoles : morceaux relies par leurs extremites (a 0,5 m pres)."""
    root = list(range(len(pieces)))

    def top(x):
        while root[x] != x:
            root[x] = root[root[x]]
            x = root[x]
        return x

    ends = defaultdict(list)
    for i, p in enumerate(pieces):
        for e in p[:2]:
            k = tuple(np.round(e / 0.5).astype(int).tolist())
            for x in (-1, 0, 1):
                for y in (-1, 0, 1):
                    for z in (-1, 0, 1):
                        for j in ends.get((k[0] + x, k[1] + y, k[2] + z), ()):
                            root[top(i)] = top(j)
            ends[k].append(i)
    size = defaultdict(float)
    for i, p in enumerate(pieces):
        size[top(i)] += float(np.linalg.norm(p[1] - p[0]))
    return [p for i, p in enumerate(pieces) if size[top(i)] >= MIN_RUN]


def srgb(c):
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * np.power(np.maximum(c, 1e-9), 1 / 2.4) - 0.055)


def add_to_terrain(doc: dict, b: bytearray, pieces, colour, add_accessor) -> int:
    """Ajoute les bandes a un terrain.glb ouvert ; rend le nombre de morceaux."""
    if not pieces:
        return 0
    pos, nor, idx = [], [], []

    def quad(v, normal):
        s = len(pos)
        pos.extend(v)
        nor.extend([normal] * 4)
        idx.extend((s, s + 1, s + 2, s, s + 2, s + 3))

    for a, e, o, n, _ in pieces:
        up = n * LIFT
        back = -o * WIDTH
        back = back + np.array([0, 0, -(n[0] * back[0] + n[1] * back[1]) / n[2]])
        out = o * 0.03
        quad([a + up + out, e + up + out, e + up + back, a + up + back], n)
        down = np.array([0, 0, -LIP])
        quad([a + up + out, e + up + out, e + up + out + down, a + up + out + down], o)
    count = len(pos)
    doc["materials"].append({"name": "acc_bord@1.00", "doubleSided": True,
                             "pbrMetallicRoughness": {"baseColorFactor": [*map(float, colour), 1], "metallicFactor": 0,
                                                      "roughnessFactor": 1}})
    colours = np.ones((count, 4), np.float32)
    pos = np.array(pos, np.float32)
    attributes = {"POSITION": add_accessor(doc, b, pos, "VEC3"),
                  "NORMAL": add_accessor(doc, b, np.array(nor, np.float32), "VEC3"),
                  "TEXCOORD_0": add_accessor(doc, b, np.zeros((count, 2), np.float32), "VEC2"),
                  "COLOR_0": add_accessor(doc, b, colours, "VEC4")}
    acc = doc["accessors"][attributes["POSITION"]]
    acc["min"], acc["max"] = pos.min(0).tolist(), pos.max(0).tolist()
    b.extend(b"\0" * (-len(b) % 4))
    raw = np.array(idx, np.uint32).tobytes()
    doc["bufferViews"].append({"buffer": 0, "byteOffset": len(b), "byteLength": len(raw)})
    b.extend(raw)
    doc["buffers"][0]["byteLength"] = len(b)
    doc["accessors"].append({"bufferView": len(doc["bufferViews"]) - 1, "componentType": 5125,
                             "count": len(idx), "type": "SCALAR"})
    doc["meshes"].append({"name": "Bords", "primitives": [{"attributes": attributes,
                                                         "indices": len(doc["accessors"]) - 1,
                                                         "material": len(doc["materials"]) - 1, "mode": 4}]})
    doc["nodes"].append({"name": "Bords", "mesh": len(doc["meshes"]) - 1})
    doc["scenes"][doc.get("scene", 0)]["nodes"].append(len(doc["nodes"]) - 1)
    return len(pieces)
