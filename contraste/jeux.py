"""Ce qui change d'un jeu a l'autre pour les packs et la page du mod."""
from pathlib import Path

HOME = Path.home()
EDITOR = HOME / "AppData/Local/OpenRAC Launcher/openrac/editor"
JEUX = ("rac1", "rac2", "rac3")
NOMS = {"rac1": "Ratchet & Clank", "rac2": "Going Commando", "rac3": "Up Your Arsenal"}
HAZARDS = {"rac2": (3,)}  # surfaces dangereuses : le marais d'Oozla

NIVEAUX = {
    "rac1": dict(enumerate((
        "Veldin", "Novalis", "Aridia", "Kerwan", "Eudora", "Rilgar", "Station Blarg", "Umbris", "Batalia", "Gaspar",
        "Orxon", "Pokitaru", "Hoven", "Base Gemlik", "Oltanis", "Quartu", "Kalebo III", "Flotte de Drek",
        "Veldin (le retour)"))),
    "rac2": {
        0: "Aranos", 1: "Oozla", 2: "Nébuleuse Maktar", 3: "Endako", 4: "Barlow", 5: "Système Feltzin", 6: "Notak",
        7: "Siberius", 8: "Tabora", 9: "Dobbo", 10: "Nuage Hrugis", 11: "Joba", 12: "Todano", 13: "Boldan",
        14: "Prison d'Aranos", 15: "Gorn", 16: "Snivelak", 17: "Smolg", 18: "Damosel", 19: "Grelbin", 20: "Yeedil",
        22: "Orbite de Dobbo", 23: "Orbite de Damosel", 24: "Ship Shack", 25: "Nébuleuse Wupash", 26: "Jamming Array",
        30: "Musée Insomniac"},
    "rac3": {
        1: "Veldin", 2: "Florana", 3: "Starship Phoenix", 4: "Marcadia", 5: "Daxx", 6: "Starship Phoenix (attaqué)",
        7: "Annihilation Nation", 8: "Aquatos", 9: "Tyhrranosis", 10: "Port stellaire de Zeldrin", 11: "Lunes d'Obani",
        12: "Rilgar", 13: "Studios Holostar (Ratchet)", 14: "Koros", 16: "Kerwan", 17: "Site du crash", 18: "Aridia",
        19: "Ceinture d'astéroïdes de Thran", 20: "Combat final", 21: "Obani Draco", 22: "Mylon",
        23: "Studios Holostar (Clank)", 24: "Musée Insomniac", 26: "Kerwan (missions)", 27: "Base d'Aquatos",
        28: "Égouts d'Aquatos", 29: "Tyhrranosis (missions)", 30: "Vid-comic (sans nom)", 31: "Vid-comic 1",
        32: "Vid-comic 4", 33: "Vid-comic 2", 34: "Vid-comic 3", 35: "Vid-comic 5",
        36: "Vid-comic 1 (édition spéciale)"},
}


def levels(jeu: str) -> Path:
    return HOME / "OpenRAC/active" / jeu / "data/port/ntsc"


def pack_dir(here: Path, jeu: str, mode: str) -> Path:
    return here / "packs" / f"{jeu}-{mode}"
