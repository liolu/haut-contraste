# Haut contraste (Ratchet & Clank 1, 2 et 3, NTSC-U)

[English](README.md) | **Français** | [Español](README.es.md) | [Deutsch](README.de.md) | [Italiano](README.it.md)

Le mode haut contraste de Rayman Legends Retold, pour [OpenRAC](https://github.com/OpenRAC/OpenRAC) : les ennemis,
Ratchet et les objets en couleurs pleines sur un décor gris. Un seul mod pour les trois jeux ; il ne change que l'image.

![Les trois jeux](contraste/apercu-trois-jeux.png)

## Installer
Dans le lanceur OpenRAC, onglet **Mods** : coller l'adresse de ce dépôt (*Add a mod*, puis *Find*), ou ajouter le `.zip`
d'une [version](https://github.com/liolu/haut-contraste/releases).

Les packs gris et « murs et bords » contiennent des données du jeu : ils ne sont ni dans le dépôt ni dans les versions.
Chacun les fait à partir de son disque (voir *Construire*). Sans eux, le mod marche avec le brouillard clair ou sombre,
et le visualiseur montre tout sauf les bandes des bords.

## Utiliser
1. Dans le lanceur, activer le mod et régler **Haut contraste** sur *Avec le pack décor gris*.
2. Dans les packs du jeu, activer **un seul** de ces deux couples, le pack « murs et bords » après le gris :
   - *décor gris (sombre)* + *murs et bords (sombre)* : murs clairs, sols foncés ;
   - *décor gris (clair)* + *murs et bords (clair)* : murs foncés, sols clairs.

Sans pack, choisir *brouillard clair* ou *brouillard sombre* ; c'est moins bien. Sans haut contraste, les ennemis,
Ratchet et les objets peuvent quand même être entourés d'un contour lumineux.

En jeu : menu pause > Options > Haut contraste. OpenRAC n'y a que deux places pour tous les mods : dans Ratchet 2 avec le
mod *Accessibilité*, l'entrée est au menu principal, sous Options. Dans Ratchet 3, OpenRAC ne montre pas encore les pages
des mods : passer par le lanceur.

## Couleurs
Une par sorte de chose : ennemis, Ratchet, boulons, boulon spécial (or, platine ou titane), caisses, nanotech, munitions,
caisses explosives, alliés (Ratchet 3 : les rangers et le vaisseau de Quark, en cyan) ; et avec le pack « murs et
bords » : murs, sols, plantes, bords.

Elles se choisissent dans le lanceur, en jeu (Ratchet 1 et 2), ou dans le visualiseur 3D (bouton **Open** de la page du
mod), qui montre les niveaux, modèles et textures du jeu choisi. Les couleurs du visualiseur valent pour les trois jeux ;
un réglage du lanceur ou du menu passe avant. Les objets changent tout de suite, le décor au prochain chargement de
niveau.

![Le visualiseur](contraste/apercu-visualiseur.png)

## Langues
Français, anglais, espagnol, allemand et italien : réglage **Langue / Language** du mod, ou liste en haut du visualiseur.
Sur *Automatique*, le mod suit le visualiseur, puis Windows. Le lanceur montre la nouvelle langue après un démarrage du
jeu avec le mod activé.

## Limites
- Disques NTSC-U seulement. Le multijoueur d'Up Your Arsenal n'a pas les couleurs du mod.
- L'eau, les effets, les personnages amis et les objets mobiles (plateformes, portes) gardent leurs couleurs.
- Ratchet 1 et 3 : les ennemis sont reconnus par une liste de classes (`src/jeux.inc`). Un ennemi reste sans couleur, ou
  un ami est rouge ? Ajouter ou retirer son numéro.
- Les bords ne sont pas marqués sur les plateformes mobiles, et le sont mal dans les niveaux sphériques.

## Construire
- Windows : `powershell -ExecutionPolicy Bypass -File build.ps1` prend le SDK de `sdk.lock`, compile et installe dans les
  trois jeux.
- Ailleurs : les commandes en haut de `CMakeLists.txt`.
- Packs (dans `contraste/`, à partir des niveaux extraits par le lanceur) :
  `python make_pack.py rac1|rac2|rac3 sombre|clair`, puis `python make_bords.py rac1|rac2|rac3 sombre|clair rose murs` ;
  résultat dans `contraste/dist/`.
- Données du visualiseur : `python make_ui.py [jeu]`, après un changement de `jeux.inc` ou des bords (`ui/<jeu>/bords`,
  hors du dépôt). Les noms d'ennemis de Ratchet 1 viennent d'un dépôt OpenRAC voisin (`../../OpenRAC`).
- Textes : tous dans `langues/textes.py` ; `python langues/make_langues.py` (lancé par `build.ps1`) refait le reste et
  s'arrête s'il manque une traduction.
- Essais : `HC_TEST=1` met au journal les classes ennemies et le brouillard ; `HC_COULEURS=fichier` remplace les couleurs
  du visualiseur ; `HC_NIVEAUX=dossier` donne les niveaux d'origine quand les packs sont empilés ailleurs.

Comment ça marche : `murs.py` nomme les matériaux `acc_<sorte>@<gain>` ; au chargement, le mod écrit la couleur multipliée
par le gain dans leur `baseColorFactor` (dans `mods/ntsc`, jamais dans le pack d'origine), et ajoute un ciel gris
(`sky.glb`, qu'un pack n'a pas le droit de contenir). Le brouillard du niveau est rendu gris à chaque image.

## Publier une version
Monter `version` dans `openrac-mod.json`, lancer `langues/make_langues.py`, faire un commit, puis pousser un tag
`v<version>` : le workflow construit le mod pour chaque système et publie les `.zip` que le lanceur installe. Règles :
[docs/port/MODS.md](https://github.com/OpenRAC/OpenRAC/blob/master/docs/port/MODS.md), section 10.

## Licence
[GPL-3.0-or-later](LICENSE). Ce dépôt ne contient aucun fichier du jeu.
