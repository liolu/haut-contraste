# Alto contrasto (Ratchet & Clank 1, 2 e 3, NTSC-U)

[English](README.md) | [Français](README.fr.md) | [Español](README.es.md) | [Deutsch](README.de.md) | **Italiano**

La modalità ad alto contrasto di Rayman Legends Retold, per [OpenRAC](https://github.com/OpenRAC/OpenRAC): nemici, Ratchet
e oggetti in colori pieni su uno scenario grigio. Un solo mod per i tre giochi; cambia soltanto l'immagine.

![I tre giochi](contraste/apercu-trois-jeux.png)

## Installare
Nel launcher di OpenRAC, scheda **Mods**: incolla l'indirizzo di questo repository (*Add a mod*, poi *Find*), oppure
aggiungi lo `.zip` di una [versione](https://github.com/liolu/haut-contraste/releases).

I pack grigio e «muri e bordi» contengono dati del gioco: non sono né nel repository né nelle versioni. Ognuno li crea dal
proprio disco (vedi [Build](README.md#build), in inglese). Senza di essi il mod funziona con la nebbia chiara o scura, e
il visualizzatore mostra tutto tranne le strisce dei bordi.

## Usare
1. Nel launcher, attiva il mod e imposta **Alto contrasto** su *Con il pack scenario grigio*.
2. Nei pack del gioco, attiva **una sola** di queste due coppie, con il pack «muri e bordi» dopo quello grigio:
   - *scenario grigio (scuro)* + *muri e bordi (scuro)*: muri chiari, pavimenti scuri;
   - *scenario grigio (chiaro)* + *muri e bordi (chiaro)*: muri scuri, pavimenti chiari.

Senza pack, scegli *nebbia chiara* o *nebbia scura*; il risultato è peggiore. Senza alto contrasto, nemici, Ratchet e
oggetti possono comunque avere un contorno luminoso.

Nel gioco: menu di pausa > Options > Alto contrasto. Lì OpenRAC ha solo due posti per tutti i mod: in Ratchet 2 con il mod
*Accessibilité*, la voce è nel menu principale, sotto Options. In Ratchet 3 OpenRAC non mostra ancora le pagine dei mod:
usa il launcher.

## Colori
Uno per ogni tipo di cosa: nemici, Ratchet, bolt, bolt speciale (oro, platino o titanio), casse, nanotech, munizioni, casse
esplosive, alleati (Ratchet 3: i ranger e la nave di Quark, in ciano); e con il pack «muri e bordi»: muri, pavimenti,
piante e bordi.

Si scelgono nel launcher, nel gioco (Ratchet 1 e 2) o nel visualizzatore 3D (pulsante **Open** nella pagina del mod), che
mostra livelli, modelli e texture del gioco scelto. I colori del visualizzatore valgono per i tre giochi; un'impostazione
del launcher o del menu ha la precedenza. Gli oggetti cambiano subito, lo scenario al caricamento del livello successivo.

![Il visualizzatore](contraste/apercu-visualiseur.png)

## Lingue
Italiano, inglese, francese, spagnolo e tedesco: impostazione **Lingua / Language** del mod, o l'elenco in alto nel
visualizzatore. Su *Automatico* il mod segue il visualizzatore, poi Windows. Il launcher mostra la nuova lingua dopo un
avvio del gioco con il mod attivo.

## Limiti
- Solo dischi NTSC-U. Il multigiocatore di Up Your Arsenal non ha i colori del mod.
- Acqua, effetti, personaggi amici e oggetti mobili (piattaforme, porte) mantengono i loro colori.
- In Ratchet 1 e 3 i nemici sono riconosciuti da un elenco: qualcuno può restare senza colore.
- I bordi non sono segnati sulle piattaforme mobili, e lo sono male nei livelli sferici.

## Compilare e licenza
Compilare, creare i pack e pubblicare una versione: vedi il [README in inglese](README.md#build).
Licenza [GPL-3.0-or-later](LICENSE). Questo repository non contiene file del gioco.
