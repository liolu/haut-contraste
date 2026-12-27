# Alto contraste (Ratchet & Clank 1, 2 y 3, NTSC-U)

[English](README.md) | [Français](README.fr.md) | **Español** | [Deutsch](README.de.md) | [Italiano](README.it.md)

El modo de alto contraste de Rayman Legends Retold, para [OpenRAC](https://github.com/OpenRAC/OpenRAC): los enemigos,
Ratchet y los objetos en colores lisos sobre un decorado gris. Un solo mod para los tres juegos; solo cambia la imagen.

![Los tres juegos](contraste/apercu-trois-jeux.png)

## Instalar
En el lanzador de OpenRAC, pestaña **Mods**: pega la dirección de este repositorio (*Add a mod* y luego *Find*), o añade
el `.zip` de una [versión](https://github.com/liolu/haut-contraste/releases).

Los packs gris y «paredes y bordes» contienen datos del juego: no están ni en el repositorio ni en las versiones. Cada
uno los crea a partir de su disco (ver [Build](README.md#build), en inglés). Sin ellos, el mod funciona con la niebla
clara u oscura, y el visor lo muestra todo salvo las franjas de los bordes.

## Usar
1. En el lanzador, activa el mod y pon **Alto contraste** en *Con el pack de decorado gris*.
2. En los packs del juego, activa **solo una** de estas dos parejas, con el pack «paredes y bordes» después del gris:
   - *decorado gris (oscuro)* + *paredes y bordes (oscuro)*: paredes claras, suelos oscuros;
   - *decorado gris (claro)* + *paredes y bordes (claro)*: paredes oscuras, suelos claros.

Sin pack, elige *niebla clara* o *niebla oscura*; el resultado es peor. Sin alto contraste, los enemigos, Ratchet y los
objetos pueden llevar igualmente un contorno luminoso.

En el juego: menú de pausa > Options > Alto contraste. OpenRAC solo tiene ahí dos huecos para todos los mods: en Ratchet 2
con el mod *Accessibilité*, la entrada está en el menú principal, en Options. En Ratchet 3, OpenRAC todavía no muestra las
páginas de los mods: usa el lanzador.

## Colores
Uno por cada tipo de cosa: enemigos, Ratchet, tornillos, tornillo especial (oro, platino o titanio), cajas,
nanotecnología, munición, cajas explosivas, aliados (Ratchet 3: los rangers y la nave de Quark, en cian); y con el pack
«paredes y bordes»: paredes, suelos, plantas y bordes.

Se eligen en el lanzador, en el juego (Ratchet 1 y 2) o en el visor 3D (botón **Open** de la página del mod), que muestra
los niveles, modelos y texturas del juego elegido. Los colores del visor valen para los tres juegos; un ajuste del
lanzador o del menú tiene prioridad. Los objetos cambian al instante; el decorado, en la siguiente carga de nivel.

![El visor](contraste/apercu-visualiseur.png)

## Idiomas
Español, inglés, francés, alemán e italiano: ajuste **Idioma / Language** del mod, o la lista de arriba en el visor. En
*Automático*, el mod sigue al visor y después a Windows. El lanzador muestra el nuevo idioma tras iniciar el juego una vez
con el mod activado.

## Límites
- Solo discos NTSC-U. El multijugador de Up Your Arsenal no tiene los colores del mod.
- El agua, los efectos, los personajes amigos y los objetos móviles (plataformas, puertas) conservan sus colores.
- En Ratchet 1 y 3, los enemigos se reconocen con una lista: alguno puede quedar sin color.
- Los bordes no se marcan en las plataformas móviles, y se marcan mal en los niveles esféricos.

## Compilar y licencia
Compilar, crear los packs y publicar una versión: ver el [README en inglés](README.md#build).
Licencia [GPL-3.0-or-later](LICENSE). Este repositorio no contiene ningún archivo del juego.
