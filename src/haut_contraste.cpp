// SPDX-License-Identifier: GPL-3.0-or-later
//
// Haut contraste : le decor en gris, les elements du jeu en couleurs pleines, pour Ratchet & Clank,
// Going Commando et Up Your Arsenal (NTSC-U). D'abord une partie du mod Accessibilite.
//
//   - Ennemis, Ratchet et objets repeints (haut contraste) ou entoures d'un contour lumineux.
//   - Le decor gris vient des packs de contraste/ ("Avec le pack gris") ou, sans eux, d'un
//     brouillard uni.
//   - Une couleur au choix par sorte de chose et par partie du decor (pack "murs et bords"), au
//     lanceur, en jeu (menu pause > Options > Haut contraste) ou dans la page du mod (ui/), qui
//     garde ses couleurs dans mod-tools/haut-contraste/couleurs.json, communes aux trois jeux.
//
// Les objets et les ennemis sont reconnus par leur classe (jeux.inc). Dans Going Commando, les
// ennemis le sont par la sorte de leur classe, sur les mobys vivants : ceux apparus en route aussi.

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#undef near
#undef far
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "openrac/mod.hpp"

namespace {

using openrac::gaddr;

// ---- Les jeux ----

// Going Commando NTSC-U v1.01 : la table des mobys, 0x100 octets chacun : +0x20 l'etat (0x80 et
// plus : mort ou libre), +0x24 la classe, dont l'en-tete a +0x46 la sorte (5 : ennemi).
constexpr gaddr kMobyPool = 0x001B1B5Cu;
constexpr gaddr kMobyBytes = 0x100u;
constexpr gaddr kMobyState = 0x20u;
constexpr gaddr kMobyClass = 0x24u;
constexpr gaddr kClassKind = 0x46u;
constexpr int kKindEnemy = 5;

// Les lumieres du niveau (light_bank du port) : 16 jeux directionnels de 0x40 octets, puis 8
// lumieres ponctuelles de 0x20 (couleur rgba, position et portee), que le terrain des jeux 2 et 3
// ajoute a sa couleur. Celles d'Up Your Arsenal : la copie de Veldin (niveau 1).
constexpr gaddr kLightBank2 = 0x001C2740u;
constexpr gaddr kLightBank3 = 0x001F17C0u;
constexpr gaddr kPointLights = 16u * 0x40u;

// Le brouillard du jeu (UpdateFog, dans le contexte de vue ; port/game/rac*/profile.cpp) : debut et
// fin en 1/1024, opacites 255 (rien) a 0, couleur en trois mots. Plus loin de 0x10 et 0x20 au jeu 3.
constexpr gaddr kView1[19] = {  // une copie par niveau
    0x0016CA40u, 0x0016CEC0u, 0x0016D040u, 0x0016CB40u, 0x0016CBC0u, 0x0016CE40u,
    0x0016D1C0u, 0x0016CAC0u, 0x0016D240u, 0x0016CBC0u, 0x0016CEC0u, 0x0016D440u,
    0x0016CEC0u, 0x0016CD40u, 0x0016D140u, 0x0016D040u, 0x0016CE40u, 0x0016D340u,
    0x0016D440u};
constexpr gaddr kView2 = 0x001B9040u;
constexpr gaddr kView3 = 0x001E7600u;  // la copie de Veldin
constexpr gaddr kFogNear = 0x218u, kFogFar = 0x21Cu, kFogNearF = 0x228u, kFogFarF = 0x22Cu, kFogColour = 0x230u;

// Essais : la table des classes chargees d'Up Your Arsenal (copie de Veldin).
constexpr gaddr kClassData3 = 0x001FD200u;
constexpr gaddr kClassNumbers3 = 0x001FDA70u;

// ---- Les options ----

struct Choice {
    const char* value;  // dans le manifeste
    const char* name;   // au menu
};

struct Option {
    const char* key;
    const char* label;  // au menu (47 caracteres au plus)
    std::vector<Choice> choices;
};

enum Opt {
    O_CONTRASTE,
    O_ENNEMIS,
    O_RATCHET,
    O_OBJETS,
    O_C_BOULONS,  // les couleurs : dans l'ordre de kKinds
    O_C_PLATINE,
    O_C_CAISSES,
    O_C_NANOTECH,
    O_C_MUNITIONS,
    O_C_EXPLOSIFS,
    O_C_ALLIES,
    O_C_MURS,
    O_C_SOLS,
    O_C_VEGETATION,
    O_C_BORDS,
    O_LANGUE,
    O_COUNT
};

const std::vector<Choice> kNonOui = {{"non", "Non"}, {"oui", "Oui"}};

// Les couleurs. "auto" : celle choisie dans le visualiseur du lanceur, sinon l'habituelle.
const std::vector<Choice> kColour = {
    {"auto", "Automatique"}, {"rouge", "Rouge"}, {"orange", "Orange"}, {"jaune", "Jaune"},
    {"vert", "Vert"},        {"cyan", "Cyan"},   {"bleu", "Bleu"},     {"violet", "Violet"},
    {"rose", "Rose"},        {"blanc", "Blanc"}, {"gris", "Gris"},     {"noir", "Noir"}};
struct Named {
    const char* value;
    std::uint32_t rgb;
};
constexpr Named kPalette[] = {{"rouge", 0xFF2020}, {"orange", 0xFF8000}, {"jaune", 0xFFD000}, {"vert", 0x20FF40},
                              {"cyan", 0x20E0FF},  {"bleu", 0x3080FF},   {"violet", 0xC040FF}, {"rose", 0xFF40D0},
                              {"blanc", 0xFFFFFF}, {"gris", 0x909090},   {"noir", 0x101010}};

const Option kOptions[O_COUNT] = {
    {"contraste", "Haut contraste",
     {{"non", "Non"}, {"pack", "Avec le pack gris"}, {"clair", "Brouillard clair"}, {"sombre", "Brouillard sombre"}}},
    {"ennemis", "Ennemis surlignes",
     {{"non", "Non"}, {"rouge", "Rouge"}, {"orange", "Orange"}, {"violet", "Violet"}, {"blanc", "Blanc"},
      {"jaune", "Jaune"}, {"vert", "Vert"}, {"cyan", "Cyan"}, {"bleu", "Bleu"}, {"rose", "Rose"},
      {"visualiseur", "Du visualiseur"}}},
    {"ratchet", "Ratchet surligne",
     {{"non", "Non"}, {"bleu", "Bleu"}, {"rose", "Rose"}, {"vert", "Vert"}, {"rouge", "Rouge"},
      {"orange", "Orange"}, {"jaune", "Jaune"}, {"cyan", "Cyan"}, {"violet", "Violet"}, {"blanc", "Blanc"},
      {"visualiseur", "Du visualiseur"}}},
    {"objets", "Objets surlignes", kNonOui},
    {"couleur_boulons", "Boulons", kColour},
    {"couleur_platine", "Boulon special", kColour},
    {"couleur_caisses", "Caisses", kColour},
    {"couleur_nanotech", "Nanotech", kColour},
    {"couleur_munitions", "Munitions", kColour},
    {"couleur_explosifs", "Caisses explosives", kColour},
    {"couleur_allies", "Allies", kColour},
    {"couleur_murs", "Murs (pack murs et bords)", kColour},
    {"couleur_sols", "Sols (pack murs et bords)", kColour},
    {"couleur_vegetation", "Plantes, decor (pack murs et bords)", kColour},
    {"couleur_bords", "Bords (pack murs et bords)", kColour},
    {"langue", "Langue",
     {{"auto", "Automatique"}, {"fr", "Francais"}, {"en", "English"}, {"es", "Espanol"}, {"de", "Deutsch"}, {"it", "Italiano"}}},
};

constexpr int kHeroClass = 0;

// Les sortes de choses, chacune sa couleur.
enum Kind { K_BOULONS, K_PLATINE, K_CAISSES, K_NANOTECH, K_MUNITIONS, K_EXPLOSIFS, K_ALLIES,
            K_MURS, K_SOLS, K_VEGETATION, K_BORDS, K_ENNEMIS, K_RATCHET, K_COUNT };
constexpr int kObjectKinds = K_ALLIES + 1;
struct KindInfo {
    const char* key;      // dans couleurs.json
    std::uint32_t rgb;    // sans choix
    const char* material; // decor : le debut du nom des materiaux du pack (contraste/murs.py)
};
constexpr KindInfo kKinds[K_COUNT] = {
    {"boulons", 0xFFD000, nullptr},   {"platine", 0xFFFFFF, nullptr},   {"caisses", 0xFFD000, nullptr},
    {"nanotech", 0x20FF40, nullptr},  {"munitions", 0x3080FF, nullptr}, {"explosifs", 0xFF6000, nullptr},
    {"allies", 0x20E0FF, nullptr},
    {"murs", 0, "acc_mur@"},          {"sols", 0, "acc_sol@"},          {"vegetation", 0, "acc_vegetation@"},
    {"bords", 0xFF26D9, "acc_bord@"}, {"ennemis", 0xFF2020, nullptr},   {"ratchet", 0x3080FF, nullptr}};
constexpr std::int64_t kNoColour = -1;

struct Highlight {
    int oclass;
    int kind;
};
#include "jeux.inc"
#include "langues.inc"

struct Game {
    const char* id;
    const Highlight* objects;
    std::size_t object_count;
    const int* enemies;  // nullptr : trouves sur les mobys vivants (scan_enemies)
    std::size_t enemy_count;
};
constexpr Game kGames[] = {
    {"rac1", kObjects1, std::size(kObjects1), kEnemies1, std::size(kEnemies1)},
    {"rac2", kObjects2, std::size(kObjects2), nullptr, 0},
    {"rac3", kObjects3, std::size(kObjects3), kEnemies3, std::size(kEnemies3)},
};

// ---- L'etat ----

struct State {
    openrac::Mod* mod = nullptr;
    const Game* game = nullptr;
    int val[O_COUNT] = {};
    openrac::UiPage pages[2];
    bool has_pages = false;
    bool test = false;  // HC_TEST=1 : les classes ennemies au journal

    int level = -1;
    std::uint32_t loads = 0;
    int frame = 0;

    // Ce qui est peint, et comment (materiau, couleur).
    std::vector<gaddr> painted;  // par slot : l'adresse peinte, 0 sinon
    std::int64_t painted_look = -1;
    std::int64_t enemy_class_look = 0;
    std::int64_t object_look[kObjectKinds] = {};  // 0 : rien
    std::int64_t viewer[K_COUNT];                 // les couleurs du visualiseur, kNoColour sans choix
    std::string viewer_file;
    int langue = 0;  // dans kLangues
    std::filesystem::file_time_type viewer_time{};
    std::string decor_wanted;  // les facteurs ecrits dans les modeles du pack
    std::future<std::string> decor_job;
    std::int64_t ratchet_look = 0;
    int air = -1;  // le brouillard applique
    openrac_air grey_air{};  // le brouillard du jeu, en gris (avec le pack)
};

State* g = nullptr;

template <class T>
T get(gaddr a) { return g->mod->memory().read<T>(a); }
template <class T>
void put(gaddr a, T v) { g->mod->memory().write<T>(a, v); }

bool valid(gaddr a) { return a != 0 && a < 0x02000000u; }

int opt(Opt o) { return g->val[o]; }

std::int64_t named_colour(const char* value) {
    for (const Named& n : kPalette) {
        if (std::strcmp(n.value, value) == 0) return n.rgb;
    }
    return kNoColour;
}

// La couleur d'une sorte : celle du lanceur ou du menu, sinon celle du visualiseur, sinon l'habituelle.
std::int64_t kind_colour(int kind) {
    const int o = kind == K_ENNEMIS ? O_ENNEMIS : kind == K_RATCHET ? O_RATCHET : O_C_BOULONS + kind;
    const std::int64_t c = named_colour(kOptions[o].choices[static_cast<std::size_t>(opt(static_cast<Opt>(o)))].value);
    if (c != kNoColour) return c;
    if (g->viewer[kind] != kNoColour) return g->viewer[kind];
    return kKinds[kind].material != nullptr && kKinds[kind].rgb == 0 ? kNoColour : kKinds[kind].rgb;
}

// Les couleurs du visualiseur, relues quand la page les change : {"boulons": "#ffd000", ...}.
void read_viewer(bool first) {
    if (first) {
        for (std::int64_t& c : g->viewer) c = kNoColour;
        const std::filesystem::path dir = std::filesystem::u8path(g->mod->data_dir());
        if (dir.empty()) return;
        // data_dir : <donnees>/mod-data/haut-contraste ; la page : <donnees>/mod-tools/haut-contraste.
        g->viewer_file = (dir.parent_path().parent_path() / "mod-tools" / "haut-contraste" / "couleurs.json").u8string();
        if (const char* t = std::getenv("HC_COULEURS")) g->viewer_file = t;
    }
    if (g->viewer_file.empty()) return;
    const std::filesystem::path file = std::filesystem::u8path(g->viewer_file);
    std::error_code ec;
    std::filesystem::file_time_type time = std::filesystem::last_write_time(file, ec);
    if (ec) time = {};
    if (!first && time == g->viewer_time) return;
    g->viewer_time = time;
    std::ifstream f(file);
    std::stringstream all;
    all << f.rdbuf();
    const std::string text = all.str();
    int count = 0;
    for (int k = 0; k < K_COUNT; ++k) {
        g->viewer[k] = kNoColour;
        std::size_t at = text.find('"' + std::string(kKinds[k].key) + '"');
        if (at == std::string::npos) continue;
        at = text.find('#', at + std::strlen(kKinds[k].key) + 2);
        if (at == std::string::npos || at + 7 > text.size()) continue;
        const std::string hex = text.substr(at + 1, 6);
        if (hex.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) continue;
        g->viewer[k] = std::strtol(hex.c_str(), nullptr, 16);
        ++count;
    }
    g->mod->info(std::to_string(count) + " couleurs du visualiseur");
}

void read_settings() {
    for (int i = 0; i < O_COUNT; ++i) {
        const std::string v = g->mod->setting<std::string>(kOptions[i].key);
        int found = 0;
        for (std::size_t c = 0; c < kOptions[i].choices.size(); ++c) {
            if (v == kOptions[i].choices[c].value) found = static_cast<int>(c);
        }
        g->val[i] = found;
    }
}

void set_option(int o, int value) {
    const auto& ch = kOptions[o].choices;
    if (value < 0 || value >= static_cast<int>(ch.size())) return;
    g->val[o] = value;
    g->mod->set_setting(kOptions[o].key, std::string(ch[static_cast<std::size_t>(value)].value));
    g->mod->info(std::string(kOptions[o].key) + " = " + ch[static_cast<std::size_t>(value)].value);
}

// ---- La langue ----

// Un texte du menu, dans la langue choisie.
const char* tr(const char* text) {
    for (const Texte& t : kTextes) {
        if (std::strcmp(t.cle, text) == 0) return t.texte[g->langue];
    }
    return text;
}

int find_language(const std::string& code) {
    for (std::size_t i = 0; i < std::size(kLangues); ++i) {
        if (code == kLangues[i]) return static_cast<int>(i);
    }
    return -1;
}

std::string read_file(const std::filesystem::path& path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream all;
    all << f.rdbuf();
    return all.str();
}

bool write_file(const std::filesystem::path& path, const std::string& text) {
    std::filesystem::path part = path;
    part += ".part";
    std::error_code ec;
    {
        std::ofstream f(part, std::ios::binary);
        f << text;
        f.close();
        if (!f) {
            std::filesystem::remove(part, ec);
            return false;
        }
    }
    std::filesystem::rename(part, path, ec);
    if (!ec) return true;
    std::filesystem::remove(part, ec);
    return false;
}

// Le premier "cle": "..." du fichier d'un pack (ecrit avant la longue liste des fichiers d'origine).
bool replace_text(std::string& json, const char* key, const char* value) {
    const std::string start = '"' + std::string(key) + "\": \"";
    std::size_t from = json.find(start);
    if (from == std::string::npos || from > 4096) return false;
    from += start.size();
    std::size_t to = from;
    while (to < json.size() && json[to] != '"') to += json[to] == '\\' ? 2 : 1;
    if (to >= json.size() || json.compare(from, to - from, value) == 0) return false;
    json.replace(from, to - from, value);
    return true;
}

// Le reglage, sinon la langue du visualiseur, sinon celle de Windows, sinon l'anglais.
int wanted_language() {
    if (opt(O_LANGUE) > 0) return find_language(kOptions[O_LANGUE].choices[static_cast<std::size_t>(opt(O_LANGUE))].value);
    if (!g->viewer_file.empty()) {
        const std::string text = read_file(std::filesystem::u8path(g->viewer_file).parent_path() / "langue.json");
        for (std::size_t i = 0; i < std::size(kLangues); ++i) {
            if (text.find('"' + std::string(kLangues[i]) + '"') != std::string::npos) return static_cast<int>(i);
        }
    }
    std::string system;
#ifdef _WIN32
    wchar_t name[LOCALE_NAME_MAX_LENGTH] = {};
    // La langue d'affichage, pas le format des dates.
    if (LCIDToLocaleName(GetUserDefaultUILanguage(), name, LOCALE_NAME_MAX_LENGTH, 0) > 2) system = {static_cast<char>(name[0]), static_cast<char>(name[1])};
#else
    if (const char* lang = std::getenv("LANG")) system = std::string(lang).substr(0, 2);
#endif
    const int found = find_language(system);
    return found >= 0 ? found : find_language("en");
}

// Le lanceur lit les textes du mod et des packs dans leurs openrac-mod.json : mis dans la langue.
void write_language() {
    const std::string folder = g->mod->plugins_folder();
    if (folder.empty()) return;
    const std::filesystem::path plugins = std::filesystem::u8path(folder), own = plugins / "haut-contraste";
    const std::string now = read_file(own / "openrac-mod.json");
    std::string text = read_file(own / "ui" / "fiches" / (std::string(kLangues[g->langue]) + ".json"));
    int written = 0;
    // La fiche traduite garde les bibliotheques de la fiche installee : sans elles, le mod ne demarrerait plus.
    const std::size_t plugin = now.find("\"plugin\""), end = now.find('}', plugin), open = text.find('{');
    if (plugin != std::string::npos && end != std::string::npos && open != std::string::npos) {
        text.insert(open + 1, "\n  " + now.substr(plugin, end + 1 - plugin) + ",");
        if (text != now) written += write_file(own / "openrac-mod.json", text);
    }
    for (const PackTexte& p : kPacks) {
        const std::filesystem::path file = plugins.parent_path() / "overrides" / "packs" / p.id / "openrac-mod.json";
        std::string json = read_file(file);
        if (json.empty()) continue;
        const bool name = replace_text(json, "name", p.nom[g->langue]);
        const bool about = replace_text(json, "description", p.description[g->langue]);
        if (name || about) written += write_file(file, json);
    }
    if (written > 0) g->mod->info("langue " + std::string(kLangues[g->langue]) + " : " + std::to_string(written) + " fiches traduites pour le lanceur");
}

void update_language() {
    g->langue = std::max(0, wanted_language());
    write_language();
}

// ---- Le surlignage et le haut contraste ----

// Un "aspect" : le materiau dans les bits 24 et plus, la couleur dessous ; 0 : rien.
std::int64_t look(std::uint32_t material, std::uint32_t rgb) {
    return (static_cast<std::int64_t>(material) << 24) | rgb;
}
std::uint32_t look_material(std::int64_t l) { return static_cast<std::uint32_t>(l >> 24); }
std::uint32_t look_rgb(std::int64_t l) { return static_cast<std::uint32_t>(l & 0xFFFFFF); }

bool contrast() { return opt(O_CONTRASTE) != 0; }

// Haut contraste : les elements du jeu repeints en couleurs pleines ; sinon un contour lumineux.
std::int64_t kind_look(int kind, bool on, std::uint32_t glow) {
    if (!on && !contrast()) return 0;
    return look(contrast() ? OPENRAC_MOBY_MATERIAL_PAINT_AT(15) : glow, static_cast<std::uint32_t>(kind_colour(kind)));
}
std::int64_t enemy_look() { return kind_look(K_ENNEMIS, opt(O_ENNEMIS) != 0, OPENRAC_MOBY_MATERIAL_ENERGY_AT(8)); }
std::int64_t ratchet_look() { return kind_look(K_RATCHET, opt(O_RATCHET) != 0, OPENRAC_MOBY_MATERIAL_ENERGY_AT(4)); }
// Une couleur choisie au lanceur suffit a surligner cette sorte d'objet.
std::int64_t object_look(int kind) {
    return kind_look(kind, opt(O_OBJETS) != 0 || opt(static_cast<Opt>(O_C_BOULONS + kind)) != 0,
                     OPENRAC_MOBY_MATERIAL_ENERGY_AT(6));
}

// ---- La couleur du decor ----
//
// Le pack "murs et bords" nomme ses materiaux acc_<sorte>@<gain> et leur donne un baseColorFactor
// de largeur fixe : la couleur choisie y est ecrite sur place, dans les fichiers du pack que le jeu
// lit. Un fichier encore lie a la copie d'origine du pack (lien dur du lanceur) est refait a part.

std::string factor_text(std::int64_t rgb, double gain) {
    char out[64];
    if (rgb == kNoColour) return "1.00000,1.00000,1.00000,1.00000";
    std::snprintf(out, sizeof out, "%.5f,%.5f,%.5f,1.00000", std::min(9.9, ((rgb >> 16) & 255) / 255.0 * gain),
                  std::min(9.9, ((rgb >> 8) & 255) / 255.0 * gain), std::min(9.9, (rgb & 255) / 255.0 * gain));
    return out;
}

// 1 : reecrit ; 0 : deja bon ; -1 : impossible (le jeu le lit : a refaire).
int tint_file(const std::filesystem::path& path, const std::array<std::int64_t, 4>& colours) {
    std::string json;
    {
        std::ifstream f(path, std::ios::binary);
        unsigned char head[20];
        if (!f.read(reinterpret_cast<char*>(head), sizeof head) || std::memcmp(head, "glTF", 4) != 0) return 0;
        const std::uint32_t n = head[12] | head[13] << 8 | head[14] << 16 | static_cast<std::uint32_t>(head[15]) << 24;
        if (n > (64u << 20)) return 0;
        json.resize(n);
        if (!f.read(json.data(), n)) return 0;
    }
    bool changed = false;
    for (std::size_t at = json.find("\"acc_"); at != std::string::npos; at = json.find("\"acc_", at + 1)) {
        for (int k = 0; k < 4; ++k) {
            const char* tag = kKinds[K_MURS + k].material;
            const std::size_t len = std::strlen(tag);
            if (json.compare(at + 1, len, tag) != 0) continue;
            const double gain = std::strtod(json.c_str() + at + 1 + len, nullptr);
            // Le facteur est dans le meme materiau, avant le nom ou apres : cherche entre ses bornes.
            static const std::string key = "\"baseColorFactor\":[";
            const std::size_t f = json.find(key, at);
            const std::size_t next = json.find("\"name\":", at);
            if (f == std::string::npos || (next != std::string::npos && next < f)) break;
            const std::size_t from = f + key.size();
            const std::string text = factor_text(colours[static_cast<std::size_t>(k)], gain);
            if (json.find(']', from) != from + text.size()) break;
            if (json.compare(from, text.size(), text) != 0) {
                json.replace(from, text.size(), text);
                changed = true;
            }
            break;
        }
    }
    if (!changed) return 0;
    std::error_code ec;
    std::filesystem::path target = path;
    const bool linked = std::filesystem::hard_link_count(path, ec) != 1 || ec;
    if (linked) {
        target += ".acc";
        std::filesystem::copy_file(path, target, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) return -1;
    }
    bool ok = false;
    {
        std::fstream f(target, std::ios::binary | std::ios::in | std::ios::out);
        ok = f && f.seekp(20) && f.write(json.data(), static_cast<std::streamsize>(json.size())) && f.flush();
    }
    if (linked) {
        if (ok) std::filesystem::rename(target, path, ec);
        if (!ok || ec) {
            std::filesystem::remove(target, ec);
            return -1;
        }
    }
    return ok ? 1 : -1;
}

// Le n-ieme objet du tableau `key` du JSON d'un modele, sans ses accolades exterieures.
std::string json_item(const std::string& json, const char* key, long n) {
    std::size_t at = json.find('"' + std::string(key) + "\":[");
    if (at == std::string::npos) return {};
    int depth = 0;
    std::size_t from = 0;
    for (at = json.find('[', at) + 1; at < json.size(); ++at) {
        if (json[at] == '{' && depth++ == 0) from = at + 1;
        if (json[at] == '}' && --depth == 0 && n-- == 0) return json.substr(from, at - from);
        if (json[at] == ']' && depth == 0) break;
    }
    return {};
}
long json_int(const std::string& item, const char* key, long none) {
    const std::string k = '"' + std::string(key) + "\":";
    const std::size_t at = item.find(k);
    return at == std::string::npos ? none : std::strtol(item.c_str() + at + k.size(), nullptr, 10);
}

// La teinte du ciel est dans les couleurs de sommet de sky.glb, qu'un pack ne peut pas contenir :
// une copie grise est posee a cote des fichiers du pack. Le lanceur refait ce dossier a chaque
// changement de pack.
bool grey_sky(const std::filesystem::path& from, const std::filesystem::path& to, bool light) {
    std::ifstream f(from, std::ios::binary);
    std::string d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (d.size() < 28 || d.compare(0, 4, "glTF") != 0) return false;
    std::uint32_t n;
    std::memcpy(&n, d.data() + 12, 4);
    if (n > d.size() - 28) return false;
    const std::string json = d.substr(20, n);
    std::vector<long> seen;
    for (std::size_t at = json.find("\"COLOR_0\":"); at != std::string::npos; at = json.find("\"COLOR_0\":", at + 1)) {
        const long accessor = std::strtol(json.c_str() + at + 10, nullptr, 10);
        if (std::find(seen.begin(), seen.end(), accessor) != seen.end()) continue;
        seen.push_back(accessor);
        const std::string a = json_item(json, "accessors", accessor);
        const std::string v = json_item(json, "bufferViews", json_int(a, "bufferView", -1));
        if (v.empty() || json_int(a, "componentType", 0) != 5126 || a.find("\"VEC4\"") == std::string::npos) return false;
        const std::size_t start = 28u + n + static_cast<std::size_t>(json_int(v, "byteOffset", 0) + json_int(a, "byteOffset", 0));
        const std::size_t stride = static_cast<std::size_t>(json_int(v, "byteStride", 16));
        const std::size_t count = static_cast<std::size_t>(json_int(a, "count", 0));
        if (count != 0 && start + (count - 1) * stride + 16 > d.size()) return false;
        for (std::size_t i = 0; i < count; ++i) {
            float c[3];
            std::memcpy(c, d.data() + start + i * stride, sizeof c);
            const float y = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
            // Les couches de nuages (blanches) gardent leur force : leur texture est deja grise.
            const float out = y > 0.98f ? y : light ? 0.45f + 0.5f * y : 0.5f * y;
            c[0] = c[1] = c[2] = out;
            std::memcpy(d.data() + start + i * stride, c, sizeof c);
        }
    }
    std::filesystem::path part = to;
    part += ".acc";
    {
        std::ofstream o(part, std::ios::binary);
        if (!o.write(d.data(), static_cast<std::streamsize>(d.size()))) return false;
    }
    std::error_code ec;
    std::filesystem::rename(part, to, ec);
    return !ec;
}

int grey_skies(const std::filesystem::path& root) {
    std::ifstream f(root / "stack.json");
    std::stringstream layers;
    layers << f.rdbuf();
    const std::string text = layers.str();
    const std::size_t pack = text.rfind("-gris-");
    if (pack == std::string::npos) return 0;  // pas de pack gris
    const bool light = text.compare(pack + 6, 5, "clair") == 0;
    // <donnees>/mods/<version> ; les niveaux extraits : <donnees>/port/<version>.
    std::filesystem::path levels = root.parent_path().parent_path() / "port" / root.filename();
    if (const char* t = std::getenv("HC_NIVEAUX")) levels = std::filesystem::u8path(t);
    int done = 0;
    std::error_code ec;
    for (const auto& level : std::filesystem::directory_iterator(root, ec)) {
        const std::filesystem::path to = level.path() / "sky.glb", from = levels / level.path().filename() / "sky.glb";
        std::error_code none;
        if (!level.is_directory(none) || std::filesystem::exists(to, none) || !std::filesystem::exists(from, none)) continue;
        done += grey_sky(from, to, light);
    }
    return done;
}

std::string tint_pack(const std::filesystem::path& root, const std::array<std::int64_t, 4>& colours) {
    const auto start = std::chrono::steady_clock::now();
    std::vector<std::filesystem::path> files;
    std::error_code ec;
    for (const auto& level : std::filesystem::directory_iterator(root, ec)) {
        files.push_back(level.path() / "terrain.glb");
        for (const char* sub : {"ties", "shrubs"}) {
            std::error_code none;
            for (const auto& e : std::filesystem::directory_iterator(level.path() / sub, none)) {
                if (e.path().extension() == ".glb") files.push_back(e.path());
            }
        }
    }
    // Beaucoup de petits fichiers a refaire : a plusieurs, le demarrage attend moins.
    std::atomic<std::size_t> next{0};
    std::atomic<int> done{0}, failed{0};
    std::vector<std::future<void>> workers;
    for (int w = 0; w < 6; ++w) {
        workers.push_back(std::async(std::launch::async, [&] {
            for (std::size_t i = next++; i < files.size(); i = next++) {
                try {
                    const int r = tint_file(files[i], colours);
                    done += r == 1;
                    failed += r == -1;
                } catch (const std::exception&) {
                    ++failed;
                }
            }
        }));
    }
    for (auto& w : workers) w.get();
    const int skies = grey_skies(root);
    return std::to_string(skies) + " ciels gris, " + std::to_string(done.load()) + " modeles du decor recolores en " +
           std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count()) + " ms" +
           (failed.load() != 0 ? ", " + std::to_string(failed.load()) + " rates" : std::string());
}

// Au chargement du mod : tout de suite, avant le premier niveau. En jeu : dans un fil a part ; le
// decor deja affiche garde ses couleurs jusqu'au prochain chargement de niveau.
void update_decor(bool now) {
    if (g->decor_job.valid()) {
        if (g->decor_job.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        const std::string said = g->decor_job.get();
        g->mod->info(said);
        if (said.find("rates") != std::string::npos) g->decor_wanted.clear();  // on recommence
        return;
    }
    std::array<std::int64_t, 4> colours{};
    std::string wanted;
    for (int k = 0; k < 4; ++k) {
        colours[static_cast<std::size_t>(k)] = kind_colour(K_MURS + k);
        wanted += std::to_string(colours[static_cast<std::size_t>(k)]) + " ";
    }
    if (wanted == g->decor_wanted) return;
    const openrac_api& api = g->mod->api();
    char folder[1024] = {};
    if (api.size < offsetof(openrac_api, pack_folder) + sizeof api.pack_folder || api.pack_folder == nullptr ||
        api.pack_folder(folder, sizeof folder) <= 0) {
        return;
    }
    g->decor_wanted = wanted;
    const std::filesystem::path root = std::filesystem::u8path(folder);
    if (now) {
        const std::string said = tint_pack(root, colours);
        g->mod->info(said);
        if (said.find("rates") != std::string::npos) g->decor_wanted.clear();  // on recommence en jeu
    } else g->decor_job = std::async(std::launch::async, [root, colours] { return tint_pack(root, colours); });
}

void clear_enemies() {
    for (std::size_t s = 0; s < g->painted.size(); ++s) {
        if (g->painted[s] != 0) g->mod->moby_material(g->painted[s], OPENRAC_MOBY_MATERIAL_NONE, 0xFFFFFF);
        g->painted[s] = 0;
    }
}

void paint_class(int oclass, std::int64_t l, std::uint32_t rgb) {
    if (l == 0)
        g->mod->moby_material_class(oclass, OPENRAC_MODEL_WORLD, OPENRAC_MOBY_MATERIAL_NONE, 0xFFFFFF);
    else
        g->mod->moby_material_class(oclass, OPENRAC_MODEL_WORLD, look_material(l), rgb);
}

// Les objets (par classe), Ratchet, et le decor delave du haut contraste.
void apply_classes() {
    for (int k = 0; k < kObjectKinds; ++k) {
        const std::int64_t o = object_look(k);
        if (o == g->object_look[k]) continue;
        for (std::size_t i = 0; i < g->game->object_count; ++i) {
            const Highlight& h = g->game->objects[i];
            if (h.kind == k) paint_class(h.oclass, o, look_rgb(o));
        }
        g->object_look[k] = o;
    }
    const std::int64_t r = ratchet_look();
    if (r != g->ratchet_look) {
        paint_class(kHeroClass, r, look_rgb(r));
        g->ratchet_look = r;
    }
    const std::int64_t e = enemy_look();
    if (g->game->enemies != nullptr && e != g->enemy_class_look) {
        for (std::size_t i = 0; i < g->game->enemy_count; ++i) paint_class(g->game->enemies[i], e, look_rgb(e));
        g->enemy_class_look = e;
    }
    // Le brouillard uni : seulement sans le pack (le pack grise le decor lui-meme).
    // Avec le pack : celui du jeu, en gris (grey_fog).
    const int c = opt(O_CONTRASTE) >= 2 ? opt(O_CONTRASTE) - 1 : opt(O_CONTRASTE) == 1 ? 3 : 0;
    if (c != g->air) {
        bool ok;
        if (c == 0 || c == 3) {
            g->grey_air = {};
            ok = g->mod->scene_air(nullptr);
        } else {
            // Un brouillard uni des le premier pas : le decor tire vers le gris (ou le noir).
            openrac_air air{};
            air.size = sizeof air;
            air.flags = OPENRAC_AIR_FOG | OPENRAC_AIR_BACKGROUND;
            const float grey = c == 1 ? 0.72f : 0.05f;
            for (float& f : air.fog_colour) f = grey;
            for (float& f : air.background) f = grey;
            air.fog_near = 0.0f;
            air.fog_far = 1.0f;
            air.fog_thickness = c == 1 ? 0.6f : 0.65f;
            air.weight = 1.0f;
            ok = g->mod->scene_air(&air);
        }
        if (ok) g->air = c;
    }
}

// Les materiaux que le niveau a oublies (chargement, mort).
void forget_looks() {
    g->painted.assign(g->painted.size(), 0);
    g->painted_look = -1;
    for (std::int64_t& o : g->object_look) o = 0;
    g->ratchet_look = g->enemy_class_look = 0;
    g->air = -1;
}

// Essais : chaque classe ennemie, une fois.
void say_class(const char* what, int oclass) {
    static std::vector<int> known;
    if (std::find(known.begin(), known.end(), oclass) != known.end()) return;
    known.push_back(oclass);
    g->mod->info("essai : classe " + std::string(what) + " " + std::to_string(oclass));
}

// Going Commando : les ennemis vivants du niveau, peints un par un.
void scan_enemies() {
    const gaddr base = get<std::uint32_t>(g->mod->relocate(kMobyPool));
    if (!valid(base)) return;
    const std::int64_t l = enemy_look();
    if (l != g->painted_look) {
        clear_enemies();
        g->painted_look = l;
    }
    std::vector<char> seen(g->painted.size(), 0);
    for (const openrac_moby2& m : g->mod->moby_list2()) {
        if (m.slot < 0) continue;
        const gaddr addr = base + static_cast<gaddr>(m.slot) * kMobyBytes;
        if (!valid(addr + kMobyBytes)) continue;
        const bool alive = !(m.flags & (OPENRAC_MOBY_DEAD | OPENRAC_MOBY_HIDDEN)) &&
                           get<std::uint8_t>(addr + kMobyState) < 0x80;
        if (!alive) continue;
        const gaddr cls = get<std::uint32_t>(addr + kMobyClass);
        if (!valid(cls) || get<std::int16_t>(cls + kClassKind) != kKindEnemy) continue;
        if (g->test) say_class("ennemie", m.oclass);
        if (l == 0) continue;
        const std::size_t s = static_cast<std::size_t>(m.slot);
        if (s >= g->painted.size()) {
            g->painted.resize(s + 1, 0);
            seen.resize(s + 1, 0);
        }
        seen[s] = 1;
        if (g->painted[s] != addr && g->mod->moby_material(addr, look_material(l), look_rgb(l))) g->painted[s] = addr;
    }
    // Les ennemis morts : plus de couleur.
    for (std::size_t s = 0; s < g->painted.size(); ++s) {
        if (g->painted[s] != 0 && (s >= seen.size() || !seen[s])) {
            g->mod->moby_material(g->painted[s], OPENRAC_MOBY_MATERIAL_NONE, 0xFFFFFF);
            g->painted[s] = 0;
        }
    }
}

// Essais : les classes ennemies chargees (jeu 3), les creatures vivantes (jeu 1).
void test_classes() {
    if (std::strcmp(g->game->id, "rac3") == 0) {
        const gaddr data = g->mod->relocate_level(1, kClassData3);
        const gaddr numbers = data + (kClassNumbers3 - kClassData3);
        for (gaddr s = 0; s < (kClassNumbers3 - kClassData3) / 4u; ++s) {
            const gaddr c = get<std::uint32_t>(data + 4u * s);
            if (valid(c) && get<std::int16_t>(c + kClassKind) == kKindEnemy) {
                say_class("ennemie", get<std::int16_t>(numbers + 2u * s));
            }
        }
    } else if (std::strcmp(g->game->id, "rac1") == 0) {
        for (const openrac_moby2& m : g->mod->moby_list2()) {
            if (m.flags & OPENRAC_MOBY_CREATURE) say_class("creature", m.oclass);
        }
    }
}

// ---- Chaque image ----

// Avec le pack gris : le brouillard du niveau garde ses distances mais perd sa teinte.
void grey_fog() {
    if (g->air != 3) return;
    const bool three = std::strcmp(g->game->id, "rac3") == 0;
    gaddr v = 0;
    if (three) v = g->mod->relocate_level(1, kView3);
    else if (std::strcmp(g->game->id, "rac2") == 0) v = g->mod->relocate(kView2);
    else if (g->level < static_cast<int>(std::size(kView1))) v = kView1[g->level];
    if (!valid(v)) return;
    const gaddr colour = v + kFogColour + (three ? 0x20u : 0u);
    if (three) v += 0x10u;
    const float near = get<float>(v + kFogNear) / 1024.0f, far = get<float>(v + kFogFar) / 1024.0f;
    const float near_f = get<float>(v + kFogNearF), far_f = get<float>(v + kFogFarF);
    const bool ok = far > near && far < 1.0e6f && near_f <= 255.0f && far_f >= 0.0f && near_f > far_f;
    if (g->test && !ok && g->frame % 60 == 0)
        g->mod->info("essai : brouillard refuse " + std::to_string(near) + " " + std::to_string(far) + " " +
                     std::to_string(near_f) + " " + std::to_string(far_f));
    openrac_air air{};
    if (ok) {
        const float y = 0.299f * static_cast<float>(get<std::uint32_t>(colour) & 0xFF) +
                        0.587f * static_cast<float>(get<std::uint32_t>(colour + 4) & 0xFF) +
                        0.114f * static_cast<float>(get<std::uint32_t>(colour + 8) & 0xFF);
        air.size = sizeof air;
        air.flags = OPENRAC_AIR_FOG;
        for (float& f : air.fog_colour) f = y / 255.0f;
        // scene_air part de rien au debut : le debut recule jusque-la, sur la meme pente.
        air.fog_near = near - (255.0f - near_f) * (far - near) / (near_f - far_f);
        air.fog_far = far;
        air.fog_thickness = 1.0f - far_f / 255.0f;
        air.weight = 1.0f;
    }
    if (std::memcmp(&air, &g->grey_air, sizeof air) == 0) return;
    if (g->test) g->mod->info("essai : brouillard " + std::to_string(near) + " " + std::to_string(far) + " " +
                              std::to_string(near_f) + " " + std::to_string(far_f) + " gris " + std::to_string(air.fog_colour[0]));
    if (g->mod->scene_air(ok ? &air : nullptr)) g->grey_air = air;
}

void grey_point_lights() {
    gaddr base;
    if (std::strcmp(g->game->id, "rac2") == 0) base = g->mod->relocate(kLightBank2);
    else if (std::strcmp(g->game->id, "rac3") == 0) base = g->mod->relocate_level(1, kLightBank3);
    else return;  // le terrain du premier jeu n'en prend pas
    if (!valid(base)) return;
    base += kPointLights;
    for (gaddr i = 0; i < 8; ++i) {
        const gaddr c = base + i * 0x20u;
        const float r = get<float>(c), gr = get<float>(c + 4), b = get<float>(c + 8);
        if (r == gr && gr == b) continue;
        const float y = 0.299f * r + 0.587f * gr + 0.114f * b;
        put<float>(c, y);
        put<float>(c + 4, y);
        put<float>(c + 8, y);
    }
}

void on_frame() {
    const openrac_play_status ps = g->mod->play_status();
    if (ps.level < 0) return;
    if (ps.level != g->level || ps.loads != g->loads) {
        g->level = ps.level;
        g->loads = ps.loads;
        forget_looks();  // le niveau, ou sa reprise apres une mort, a oublie les materiaux
    }
    if (ps.phase != OPENRAC_PLAY_PLAYING && ps.phase != OPENRAC_PLAY_MENU && ps.phase != OPENRAC_PLAY_SCENE) return;
    ++g->frame;

    // Avec le pack gris : les lumieres ponctuelles du niveau en gris (sinon elles teintent le sol).
    if (opt(O_CONTRASTE) == 1) {
        grey_point_lights();
        grey_fog();
    }
    if (g->frame % 60 == 0) {
        read_viewer(false);
        update_decor(false);
        if (g->test) test_classes();
    }
    if (g->frame % 10 != 0) return;
    apply_classes();
    if (g->game->enemies == nullptr && (enemy_look() != 0 || g->painted_look > 0 || g->test)) scan_enemies();
}

// ---- Le menu pause : Options > Haut contraste ----

enum Page { P_VISUEL, P_COULEURS, P_COUNT };

const std::vector<Opt> kPageOpts[P_COUNT] = {
    {O_CONTRASTE, O_ENNEMIS, O_RATCHET, O_OBJETS},
    {O_C_BOULONS, O_C_PLATINE, O_C_CAISSES, O_C_NANOTECH, O_C_MUNITIONS, O_C_EXPLOSIFS, O_C_MURS, O_C_SOLS,
     O_C_VEGETATION, O_C_BORDS},
};
const char* const kPageTitle[P_COUNT] = {"Haut contraste", "Haut contraste : couleurs"};

void fill_page(int page) {
    if (!g->has_pages) return;
    openrac::UiContent c;
    c.title = tr(kPageTitle[page]);
    for (Opt o : kPageOpts[page]) {
        std::vector<std::string> names;
        for (const Choice& ch : kOptions[o].choices) names.emplace_back(tr(ch.name));
        c.items.push_back(openrac::UiItem::choice_of(tr(kOptions[o].label), names, static_cast<std::uint32_t>(opt(o))));
    }
    c.items.push_back(openrac::UiItem::button(page == P_VISUEL ? tr("Couleurs, une par une...") : tr("Retour")));
    try {
        g->pages[page].set(c);
    } catch (const openrac::Error&) {
    }
}

void on_page_event(int page, const openrac::UiEvent& e) {
    if (e.is(OPENRAC_UI_SHOW)) {
        fill_page(page);
        return;
    }
    const int n = static_cast<int>(kPageOpts[page].size());
    const int row = e.item();
    if (e.is(OPENRAC_UI_CHANGE)) {
        if (row >= 0 && row < n) set_option(kPageOpts[page][static_cast<std::size_t>(row)], e.value());
        g->frame = 9;  // revu a la prochaine image
        fill_page(page);
    } else if (e.is(OPENRAC_UI_CHOOSE) && row == n) {
        g->pages[page == P_VISUEL ? P_COULEURS : P_VISUEL].open();
    }
}

// ---- Chargement ----

void load(openrac::Mod& mod) {
    g = new State();
    g->mod = &mod;
    for (const Game& game : kGames) {
        if (mod.game() == game.id) g->game = &game;
    }
    if (g->game == nullptr || mod.version() != "ntsc") {
        throw openrac::Error("Haut contraste : Ratchet & Clank 1, 2 ou 3, NTSC-U");
    }
    g->test = std::getenv("HC_TEST") != nullptr;
    read_settings();
    read_viewer(true);
    update_language();
    update_decor(true);
    mod.on_frame([] { on_frame(); });
    if (mod.has_settings_set()) {
        mod.on_settings([] {
            read_settings();
            update_language();
            g->frame = 9;
            for (int p = 0; p < P_COUNT; ++p) fill_page(p);
        });
    }
    if (mod.has_pause_items()) {
        try {
            g->pages[P_VISUEL] = mod.ui_page([](const openrac::UiPage&, const openrac::UiEvent& e) { on_page_event(P_VISUEL, e); });
            g->pages[P_COULEURS] = mod.ui_page([](const openrac::UiPage&, const openrac::UiEvent& e) { on_page_event(P_COULEURS, e); });
            try {
                mod.ui_pause_item(tr("Haut contraste"), g->pages[P_VISUEL]);
            } catch (const openrac::Error&) {
                // Le menu pause n'a que deux places pour tous les mods : sinon, le menu principal.
                mod.ui_main_item(OPENRAC_UI_OPTIONS, tr("Haut contraste"), g->pages[P_VISUEL]);
                mod.info("menu pause plein : reglages au menu principal");
            }
            g->has_pages = true;
            // Le port ne montre pas encore les pages des mods dans Up Your Arsenal.
            if (g->game->id == std::string_view("rac3")) mod.info("reglages au lanceur : pas de menu en jeu");
        } catch (const openrac::Error& e) {
            mod.warn(std::string("pas de page aux menus : ") + e.what());
        }
    }
    mod.info(std::string("pret, ") + g->game->id);
}

}  // namespace

OPENRAC_MOD_CPP("haut-contraste", "1.2.0", load)
