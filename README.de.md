# Hoher Kontrast (Ratchet & Clank 1, 2 und 3, NTSC-U)

[English](README.md) | [Français](README.fr.md) | [Español](README.es.md) | **Deutsch** | [Italiano](README.it.md)

Der Modus mit hohem Kontrast aus Rayman Legends Retold, für [OpenRAC](https://github.com/OpenRAC/OpenRAC): Gegner, Ratchet
und Objekte in kräftigen Farben vor grauer Umgebung. Ein Mod für alle drei Spiele; er ändert nur das Bild.

![Die drei Spiele](contraste/apercu-trois-jeux.png)

## Installieren
Im OpenRAC-Launcher, Reiter **Mods**: die Adresse dieses Repositorys einfügen (*Add a mod*, dann *Find*) oder die
`.zip`-Datei einer [Version](https://github.com/liolu/haut-contraste/releases) hinzufügen.

Die Packs „graue Umgebung“ und „Wände und Kanten“ enthalten Spieldaten. Sie sind deshalb weder im Repository noch in den
Versionen: Jeder erstellt sie von der eigenen Disc (siehe [Build](README.md#build), auf Englisch). Ohne sie funktioniert
der Mod mit hellem oder dunklem Nebel, und der Betrachter zeigt alles außer den Kantenstreifen.

## Benutzen
1. Im Launcher den Mod einschalten und **Hoher Kontrast** auf *Mit dem grauen Pack* stellen.
2. In den Packs des Spiels **nur eines** dieser beiden Paare einschalten, „Wände und Kanten“ nach dem grauen Pack:
   - *graue Umgebung (dunkel)* + *Wände und Kanten (dunkel)*: helle Wände, dunkle Böden;
   - *graue Umgebung (hell)* + *Wände und Kanten (hell)*: dunkle Wände, helle Böden.

Ohne Pack *heller Nebel* oder *dunkler Nebel* wählen; das sieht weniger gut aus. Auch ohne hohen Kontrast können Gegner,
Ratchet und Objekte einen leuchtenden Umriss bekommen.

Im Spiel: Pausenmenü > Options > Hoher Kontrast. OpenRAC hat dort nur zwei Plätze für alle Mods: In Ratchet 2 mit dem Mod
*Accessibilité* steht der Eintrag im Hauptmenü unter Options. In Ratchet 3 zeigt OpenRAC die Seiten der Mods noch nicht
an: dort den Launcher benutzen.

## Farben
Eine für jede Art: Gegner, Ratchet, Bolts, besonderer Bolt (Gold, Platin oder Titan), Kisten, Nanotech, Munition,
Sprengkisten, Verbündete (Ratchet 3: die Ranger und Quarks Schiff, in Cyan); mit dem Pack „Wände und Kanten“ auch Wände,
Böden, Pflanzen und Kanten.

Man wählt sie im Launcher, im Spiel (Ratchet 1 und 2) oder im 3D-Betrachter (Knopf **Open** auf der Seite des Mods), der
Level, Modelle und Texturen des gewählten Spiels zeigt. Die Farben des Betrachters gelten für alle drei Spiele; eine
Einstellung im Launcher oder im Menü hat Vorrang. Objekte ändern sich sofort, die Umgebung beim nächsten Laden eines
Levels.

![Der Betrachter](contraste/apercu-visualiseur.png)

## Sprachen
Deutsch, Englisch, Französisch, Spanisch und Italienisch: Einstellung **Sprache / Language** des Mods oder die Liste oben
im Betrachter. Bei *Automatisch* folgt der Mod dem Betrachter, dann Windows. Der Launcher zeigt die neue Sprache, nachdem
das Spiel einmal mit eingeschaltetem Mod gestartet wurde.

## Grenzen
- Nur NTSC-U-Discs. Der Mehrspielermodus von Up Your Arsenal bekommt die Farben des Mods nicht.
- Wasser, Effekte, befreundete Figuren und bewegliche Objekte (Plattformen, Türen) behalten ihre Farben.
- In Ratchet 1 und 3 werden Gegner über eine Liste erkannt: Einzelne können ohne Farbe bleiben.
- Auf beweglichen Plattformen werden Kanten nicht markiert, in kugelförmigen Leveln nur ungenau.

## Bauen und Lizenz
Bauen, Packs erstellen und eine Version veröffentlichen: siehe [englisches README](README.md#build).
Lizenz [GPL-3.0-or-later](LICENSE). Dieses Repository enthält keine Spieldateien.
