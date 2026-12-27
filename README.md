# Haut contraste (Ratchet & Clank 1, 2 et 3, NTSC-U)

Le mode haut contraste de Rayman Legends Retold : les ennemis, Ratchet et les objets en couleurs
pleines sur un decor gris. Un seul mod pour les trois jeux ; il ne change que l'image. Il etait dans le mod
*Accessibilite*, qui garde l'aide au jeu, les commandes, l'alerte et les sons.

![Les trois jeux](contraste/apercu-trois-jeux.png)

*In English: high contrast mode for Ratchet & Clank 1, 2 and 3 on OpenRAC. Enemies, Ratchet and objects in solid
colours over grey scenery, one colour per kind of thing, with a 3D viewer in the launcher. In English, French, Spanish,
German and Italian. NTSC-U discs only.*

## Installer
Lanceur OpenRAC, onglet **Mods** : coller l'adresse de ce depot (*Add from a link*), ou ajouter le `.zip` d'une version.
Les packs gris et "murs et bords" contiennent des donnees du jeu : ils ne sont pas dans le depot ni dans les versions.
Chacun les fait a partir de son disque (voir *Construire*). Sans eux, le mod marche avec *Brouillard clair* ou *sombre*,
et le visualiseur montre tout sauf les bandes des bords.

## Utiliser
1. Au lanceur, activer le mod et regler **Haut contraste** sur *Avec le pack gris*.
2. Dans les packs du jeu, activer **un seul** des deux couples, le pack "murs et bords" apres le gris :
   - *decor gris sombre* + *murs et bords sombre* (murs clairs, sols fonces) ;
   - *decor gris clair* + *murs et bords clair* (murs fonces, sols clairs).

Sans pack : *Brouillard clair* ou *sombre*, moins bien. Sans haut contraste, les ennemis, Ratchet et
les objets peuvent aussi etre entoures d'un contour lumineux.

En jeu : menu pause > Options > Haut contraste. Le port n'y a que deux places pour tous les mods : dans
Ratchet 2 avec le mod Accessibilite, l'entree est au menu principal, sous Options.
Dans Ratchet 3, le port ne montre pas encore les pages des mods : regler au lanceur.

## Couleurs
Une par sorte de chose : ennemis, Ratchet, boulons, boulon special (or, platine ou titane), caisses,
nanotech, munitions, caisses explosives, allies (Ratchet 3 : les rangers et le vaisseau de Quark, en cyan) ; et avec le pack "murs et bords" : murs, sols, plantes, bords.
A choisir au lanceur, en jeu (Ratchet 1 et 2), ou dans le visualiseur 3D (bouton "Open" de la page du mod), qui montre
les niveaux, modeles et textures du jeu choisi. Les couleurs du visualiseur valent pour les trois jeux ; un
reglage du lanceur ou du menu passe avant. Les objets changent tout de suite, le decor au prochain
chargement de niveau.

## Langues
Francais, anglais, espagnol, allemand, italien : reglage **Langue / Language** du mod, ou liste en haut du
visualiseur (qui vaut pour les trois jeux tant que le reglage est sur Automatique ; sinon, la langue de Windows).
Le lanceur n'a pas de traduction des mods : au demarrage du jeu, le mod reecrit sa fiche et celles de ses packs
dans la langue choisie, et le lanceur les montre ensuite.
Tous les textes sont dans `langues/textes.py` ; `python langues/make_langues.py` (lance par `build.ps1`) refait
le reste et s'arrete s'il manque une traduction.

## Limites
- Disques NTSC-U seulement. Le multijoueur d'Up Your Arsenal n'a pas les couleurs du mod.
- L'eau, les effets, les personnages amis et les objets mobiles (plateformes, portes) gardent leurs couleurs.
- Ratchet 1 et 3 : ennemis reconnus par une liste de classes (`src/jeux.inc`). Un ennemi reste sans
  couleur, ou un ami est rouge ? Ajouter ou retirer son numero.
- Les bords ne marquent pas les plateformes mobiles, et marquent mal les niveaux spheriques.

## Construire
- Windows : `powershell -ExecutionPolicy Bypass -File build.ps1` prend le SDK de `sdk.lock`, compile et installe
  dans les trois jeux.
- Ailleurs : les commandes en haut de `CMakeLists.txt`.
- Packs (`contraste/`, niveaux extraits par le lanceur) :
  `python make_pack.py rac1|rac2|rac3 sombre|clair`, puis
  `python make_bords.py rac1 sombre|clair rose murs` ; resultat dans `contraste/dist/`.
- Donnees du visualiseur : `python make_ui.py [jeu]`, apres `jeux.inc` ou les bords (`ui/<jeu>/bords`, hors du depot).
  Les noms d'ennemis de Ratchet 1 viennent d'un depot OpenRAC voisin (`../../OpenRAC`).
- Essais : `HC_TEST=1` met au journal les classes ennemies et le brouillard lu ; `HC_COULEURS=fichier`
  remplace les couleurs du visualiseur ; `HC_NIVEAUX=dossier` donne les niveaux d'origine quand les
  packs sont empiles ailleurs.

Comment : `murs.py` nomme les materiaux `acc_<sorte>@<gain>` ; au chargement, le mod ecrit la couleur x le
gain dans leur `baseColorFactor` (dans `mods/ntsc`, jamais dans le pack d'origine), et y pose un ciel gris
(`sky.glb`, qu'un pack n'a pas le droit de contenir). Le brouillard du niveau est rendu gris a l'image.

## Publier une version
Monter `version` dans `openrac-mod.json`, relancer `langues/make_langues.py`, puis pousser un tag `v<version>` : le
workflow du SDK (`.github/workflows/build.yml`) construit le mod pour chaque systeme et publie les `.zip` et
`SHA256SUMS` que le lanceur installe. Regles : [docs/port/MODS.md](https://github.com/OpenRAC/OpenRAC/blob/master/docs/port/MODS.md),
section 10.

## Licence
GPL-3.0-or-later. Aucun fichier du jeu n'est dans ce depot.
