"""Les donnees de la page du mod, par jeu : `python make_ui.py [rac1 rac2 rac3]`.

- ui/<jeu>/bords/<niveau>.bin : les bandes des bords (triangles, float32), prises du pack deja fait
  (packs/<jeu>-murs-bords-sombre-rose ; sans lui, elles sont gardees) ;
- ui/<jeu>/donnees.json : les noms des niveaux, les classes de chaque sorte d'objet et des ennemis
  (src/jeux.inc) et leurs noms. Pour Going Commando, ou le mod trouve les ennemis en jeu, la liste
  et les noms deja la sont gardes."""
import json
import re
import sys
from pathlib import Path

import numpy as np

import glb
from jeux import JEUX, NIVEAUX

HERE = Path(__file__).resolve().parent
UI = HERE.parent / "ui"
INC = (HERE.parent / "src/jeux.inc").read_text(encoding="utf-8")
CLASSES1 = HERE.parents[2] / "OpenRAC/games/rac1/decomp/tools/extract/moby_classes.tsv"
OBJETS = {13: "Boulon", 14: "Boulon", 15: "Boulon", 16: "Boulon", 17: "Boulon", 18: "Boulon", 19: "Boulon",
          500: "Caisse", 501: "Caisse de nanotech", 502: "Caisse en métal", 503: "Caisse multiplicatrice",
          504: "Caisse Inferno", 505: "Caisse explosive", 511: "Caisse de munitions", 512: "Caisse de nanotech",
          806: "Nanotech"}
SPECIAL = {"rac1": "Boulon d'or", "rac3": "Boulon de titane"}


def numbers(name: str) -> str:
    return re.search(name + r"\[\] = \{(.*?)\n?\};", INC, re.S)[1]


def main() -> None:
    for jeu in sys.argv[1:] or JEUX:
        n, out = jeu[-1], UI / jeu / "donnees.json"
        (UI / jeu / "bords").mkdir(parents=True, exist_ok=True)
        for level in sorted((HERE / "packs" / f"{jeu}-murs-bords-sombre-rose").glob("level_*")):
            if int(level.name[6:]) not in NIVEAUX[jeu] or not (level / "terrain.glb").is_file():
                continue
            doc, b = glb.load(level / "terrain.glb")
            tris = [np.array(glb.view(doc, b, p["attributes"]["POSITION"]))[glb.view(doc, b, p["indices"])[:, 0]]
                    for m in doc.get("meshes", []) for p in m["primitives"]
                    if doc["materials"][p["material"]]["name"].startswith("acc_bord@")]
            data = np.concatenate(tris).astype(np.float32) if tris else np.zeros((0, 3), np.float32)
            (UI / jeu / "bords" / f"{int(level.name[6:])}.bin").write_bytes(data.tobytes())
        classes = {}
        for c, k in re.findall(r"\{(\w+), K_(\w+)\}", numbers(f"kObjects{n}")):
            classes.setdefault(k.lower(), []).append(int(c, 0))
        old = json.loads(out.read_text(encoding="utf-8")) if out.is_file() else {}
        if jeu == "rac2":
            classes["ennemis"] = old.get("ennemis") or old["classes"]["ennemis"]
            noms = old["noms"]
        else:
            classes["ennemis"] = [int(c) for c in re.findall(r"\d+", numbers(f"kEnemies{n}"))]
            noms = {}
            if jeu == "rac1":
                rows = (l.split("\t") for l in CLASSES1.read_text(encoding="utf-8").splitlines() if l[:1].isdigit())
                known = {c for l in classes.values() for c in l}
                noms = {int(r[0]): r[1].replace("_", " ").capitalize() for r in rows if int(r[0]) in known}
            if jeu == "rac3":
                noms |= {6886: "Ranger (jambes)", 6593: "Ranger (buste)", 5542: "Ranger", 7239: "Vaisseau de Quark",
                         7578: "Vaisseau de Quark", 8022: "Vaisseau de Quark"}
            noms |= {**OBJETS, 1134: SPECIAL[jeu], 0: "Ratchet"}
        out.write_text(json.dumps({"niveaux": NIVEAUX[jeu], "classes": classes, "noms": noms}, ensure_ascii=False),
                       encoding="utf-8")
        print(jeu, {k: len(v) for k, v in classes.items()}, len(noms), "noms")


if __name__ == "__main__":
    main()
