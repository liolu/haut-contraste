"""De textes.py : src/langues.inc (menu en jeu et packs), ui/langues/<langue>.json (la page), et
ui/fiches/<langue>.json, le manifeste traduit que le mod met a la place du sien (en y gardant sa bibliotheque).
S'arrete s'il manque un texte."""
import json
import re
from pathlib import Path

from textes import AVEC, LANGUES, MENU, PACKS, PAGE, TEXTES

HERE = Path(__file__).resolve().parent
MOD = HERE.parent
N = len(LANGUES)


def c_text(s: str) -> str:
    """Un texte C en ASCII : l'UTF-8 en octal, pour tout compilateur."""
    return '"' + "".join(chr(b) if 32 <= b < 127 and b not in (34, 92) else f"\\{b:03o}" for b in s.encode()) + '"'


def table(rows, french: bool) -> dict:
    out = {}
    for r in rows:
        texts = (r[1] or r[0], *r[2:]) if french else r
        assert len(texts) == N and all(texts), r
        assert r[0] not in out, f"en double : {r[0]}"
        out[r[0]] = texts
    return out


def main() -> None:
    texts, menu, page = table(TEXTES, True), table(MENU, True), table(PAGE, False)
    manifest = json.loads((MOD / "openrac-mod.json").read_text(encoding="utf-8"))
    code = (MOD / "src/haut_contraste.cpp").read_text(encoding="utf-8")

    # Le menu : chaque libelle de kOptions et chaque tr("...") du code.
    known = {**texts, **menu}
    options = code[code.index("const Option kOptions["):code.index("constexpr int kHeroClass")]
    used = set(re.findall(r'tr\("([^"]+)"\)', code)) | set(re.findall(r'\{"[a-z_]+", "([^"]+)"', options))
    used |= set(re.findall(r'"([^"]+)"', code[code.index("kPageTitle[P_COUNT]"):].split(";")[0]))
    used |= {b for _, b in re.findall(r'\{"(\w+)",\s+"([^"]+)"\}', code[code.index("kColour = {"):].split("};")[0])}
    used -= {"Francais", "English", "Espanol", "Deutsch", "Italiano"}
    missing = sorted(used - set(known))
    assert not missing, f"menu sans traduction : {missing}"
    for k in used:
        for t in known[k]:
            assert len(t.encode()) <= 47, f"trop long au menu : {t}"
    lines = ["// Fait par langues/make_langues.py : ne pas modifier.",
             "constexpr const char* kLangues[] = {" + ", ".join(c_text(x) for x in LANGUES) + "};",
             f"struct Texte {{\n    const char* cle;\n    const char* texte[{N}];\n}};", "constexpr Texte kTextes[] = {"]
    lines += ["    {" + c_text(k) + ", {" + ", ".join(c_text(t) for t in known[k]) + "}}," for k in sorted(used)]
    lines += ["};", f"struct PackTexte {{\n    const char* id;\n    const char* nom[{N}];\n    const char* description[{N}];\n}};",
              "constexpr PackTexte kPacks[] = {"]
    for ident, (part, about), mode in PACKS:
        sep = [" : " if lang == "fr" else ": " for lang in LANGUES]
        names = [f"{texts['Haut contraste'][i]}{sep[i]}{part[i]} ({mode[i]})" for i in range(N)]
        lines.append("    {" + c_text(ident) + ",\n     {" + ", ".join(map(c_text, names)) + "},\n     {"
                     + ", ".join(c_text(f"{about[i]} {AVEC[i]}") for i in range(N)) + "}},")
    (MOD / "src/langues.inc").write_text("\n".join([*lines, "};", ""]), encoding="utf-8", newline="\n")

    # Le manifeste, en francais (avec ou sans accents) dans openrac-mod.json.
    french = {row[0]: key for key, row in texts.items()}

    def translate(m: dict, i: int) -> dict:
        def t(s: str) -> str:
            key = s if s in texts else french.get(s)
            assert key, f"manifeste sans traduction : {s}"
            return texts[key][i]
        m = json.loads(json.dumps(m))
        m["name"], m["description"] = t(m["name"]), texts["DESCRIPTION"][i]
        for s in m["settings"]:
            for key in ("name", "description", "section"):
                if s.get(key):
                    s[key] = t(s[key])
            for c in s.get("choices", []):
                if s["key"] != "langue" or c["value"] == "auto":
                    c["name"] = t(c["name"])
        return m
    (MOD / "ui/fiches").mkdir(exist_ok=True)
    for i, lang in enumerate(LANGUES):
        text = json.dumps(translate(manifest, i), ensure_ascii=False, indent=2) + "\n"
        (MOD / f"ui/fiches/{lang}.json").write_text(text, encoding="utf-8", newline="\n")
        if lang == "fr":
            (MOD / "openrac-mod.json").write_text(text, encoding="utf-8", newline="\n")

    # La page : les t("...") de page.js, les noms, les textes de index.html, les niveaux et objets.
    js, html = ((MOD / "ui" / f).read_text(encoding="utf-8") for f in ("page.js", "index.html"))
    every = {**known, **page}
    need = set(re.findall(r'\bt\("([^"]+)"', js)) | set(re.findall(r'\bname: "([^"]+)"', js)) | set(re.findall(r'\["([A-Z]\w+)", "#', js))
    body = html[html.index("<title>"):]
    need |= {x.strip() for x in re.findall(r">([^<>]+)<", body)} | set(re.findall(r'aria-label="([^"]+)"', html))
    keep = {"", "Ratchet", "Langue"} | {x for x in ("Français", "English", "Español", "Deutsch", "Italiano")}
    lost = sorted(need - set(every) - keep)
    assert not lost, f"page sans traduction : {lost}"
    (MOD / "ui/langues").mkdir(exist_ok=True)
    for i, lang in enumerate(LANGUES):
        words = {k: every[k][i] for k in sorted((need & set(every)) | set(page)) if every[k][i] != k}
        (MOD / f"ui/langues/{lang}.json").write_text(json.dumps(words, ensure_ascii=False, indent=1) + "\n", encoding="utf-8", newline="\n")
    print(len(used), "textes au menu,", len(need), "a la page,", len(texts), "au lanceur, en", ", ".join(LANGUES))


if __name__ == "__main__":
    main()
