// Fait par langues/make_langues.py : ne pas modifier.
constexpr const char* kLangues[] = {"fr", "en", "es", "de", "it"};
struct Texte {
    const char* cle;
    const char* texte[5];
};
constexpr Texte kTextes[] = {
    {"Allies", {"Alli\303\251s", "Allies", "Aliados", "Verb\303\274ndete", "Alleati"}},
    {"Automatique", {"Automatique", "Automatic", "Autom\303\241tico", "Automatisch", "Automatico"}},
    {"Avec le pack gris", {"Avec le pack gris", "With the grey pack", "Con el pack gris", "Mit dem grauen Pack", "Con il pack grigio"}},
    {"Blanc", {"Blanc", "White", "Blanco", "Wei\303\237", "Bianco"}},
    {"Bleu", {"Bleu", "Blue", "Azul", "Blau", "Blu"}},
    {"Bords (pack murs et bords)", {"Bords (pack murs et bords)", "Edges (walls and edges pack)", "Bordes (pack de paredes)", "Kanten (Pack W\303\244nde/Kanten)", "Bordi (pack muri e bordi)"}},
    {"Boulon special", {"Boulon sp\303\251cial", "Special bolt", "Tornillo especial", "Besonderer Bolt", "Bolt speciale"}},
    {"Boulons", {"Boulons", "Bolts", "Tornillos", "Bolts", "Bolt"}},
    {"Brouillard clair", {"Brouillard clair", "Light fog", "Niebla clara", "Heller Nebel", "Nebbia chiara"}},
    {"Brouillard sombre", {"Brouillard sombre", "Dark fog", "Niebla oscura", "Dunkler Nebel", "Nebbia scura"}},
    {"Caisses", {"Caisses", "Crates", "Cajas", "Kisten", "Casse"}},
    {"Caisses explosives", {"Caisses explosives", "Explosive crates", "Cajas explosivas", "Sprengkisten", "Casse esplosive"}},
    {"Couleurs, une par une...", {"Couleurs, une par une...", "Colours, one by one...", "Colores, uno por uno...", "Farben, einzeln...", "Colori, uno per uno..."}},
    {"Cyan", {"Cyan", "Cyan", "Cian", "Cyan", "Ciano"}},
    {"Du visualiseur", {"Du visualiseur", "From the viewer", "Del visor", "Aus der Ansicht", "Dal visualizzatore"}},
    {"Ennemis surlignes", {"Ennemis surlign\303\251s", "Highlight enemies", "Resaltar enemigos", "Gegner hervorheben", "Evidenzia nemici"}},
    {"Gris", {"Gris", "Grey", "Gris", "Grau", "Grigio"}},
    {"Haut contraste", {"Haut contraste", "High contrast", "Alto contraste", "Hoher Kontrast", "Alto contrasto"}},
    {"Haut contraste : couleurs", {"Haut contraste : couleurs", "High contrast: colours", "Alto contraste: colores", "Hoher Kontrast: Farben", "Alto contrasto: colori"}},
    {"Jaune", {"Jaune", "Yellow", "Amarillo", "Gelb", "Giallo"}},
    {"Langue", {"Langue", "Language", "Idioma", "Sprache", "Lingua"}},
    {"Munitions", {"Munitions", "Ammo", "Munici\303\263n", "Munition", "Munizioni"}},
    {"Murs (pack murs et bords)", {"Murs (pack murs et bords)", "Walls (walls and edges pack)", "Paredes (pack de paredes)", "W\303\244nde (Pack W\303\244nde/Kanten)", "Muri (pack muri e bordi)"}},
    {"Nanotech", {"Nanotech", "Nanotech", "Nanotecnolog\303\255a", "Nanotech", "Nanotech"}},
    {"Noir", {"Noir", "Black", "Negro", "Schwarz", "Nero"}},
    {"Non", {"Non", "No", "No", "Nein", "No"}},
    {"Objets surlignes", {"Objets surlign\303\251s", "Highlight objects", "Resaltar objetos", "Objekte hervorheben", "Evidenzia oggetti"}},
    {"Orange", {"Orange", "Orange", "Naranja", "Orange", "Arancione"}},
    {"Plantes, decor (pack murs et bords)", {"Plantes, d\303\251cor (pack murs et bords)", "Plants (walls and edges pack)", "Plantas (pack de paredes)", "Pflanzen (Pack W\303\244nde/Kanten)", "Piante (pack muri e bordi)"}},
    {"Ratchet surligne", {"Ratchet surlign\303\251", "Highlight Ratchet", "Resaltar a Ratchet", "Ratchet hervorheben", "Evidenzia Ratchet"}},
    {"Retour", {"Retour", "Back", "Volver", "Zur\303\274ck", "Indietro"}},
    {"Rose", {"Rose", "Pink", "Rosa", "Rosa", "Rosa"}},
    {"Rouge", {"Rouge", "Red", "Rojo", "Rot", "Rosso"}},
    {"Sols (pack murs et bords)", {"Sols (pack murs et bords)", "Floors (walls and edges pack)", "Suelos (pack de paredes)", "B\303\266den (Pack W\303\244nde/Kanten)", "Pavimenti (pack muri e bordi)"}},
    {"Vert", {"Vert", "Green", "Verde", "Gr\303\274n", "Verde"}},
    {"Violet", {"Violet", "Purple", "Violeta", "Violett", "Viola"}},
};
struct PackTexte {
    const char* id;
    const char* nom[5];
    const char* description[5];
};
constexpr PackTexte kPacks[] = {
    {"haut-contraste-decor-gris-sombre",
     {"Haut contraste : d\303\251cor gris (sombre)", "High contrast: grey scenery (dark)", "Alto contraste: decorado gris (oscuro)", "Hoher Kontrast: graue Umgebung (dunkel)", "Alto contrasto: scenario grigio (scuro)"},
     {"Le d\303\251cor et le ciel en gris, les personnages et objets en couleur. \303\200 utiliser avec le mod Haut contraste. Apparence seulement.", "Scenery and sky in grey, characters and objects in colour. Use it with the High contrast mod. Looks only.", "El decorado y el cielo en gris, los personajes y objetos en color. Se usa con el mod Alto contraste. Solo cambia el aspecto.", "Umgebung und Himmel in Grau, Figuren und Objekte in Farbe. Zusammen mit dem Mod Hoher Kontrast. Nur das Aussehen.", "Scenario e cielo in grigio, personaggi e oggetti a colori. Da usare con il mod Alto contrasto. Cambia solo l'aspetto."}},
    {"haut-contraste-decor-gris-clair",
     {"Haut contraste : d\303\251cor gris (clair)", "High contrast: grey scenery (light)", "Alto contraste: decorado gris (claro)", "Hoher Kontrast: graue Umgebung (hell)", "Alto contrasto: scenario grigio (chiaro)"},
     {"Le d\303\251cor et le ciel en gris, les personnages et objets en couleur. \303\200 utiliser avec le mod Haut contraste. Apparence seulement.", "Scenery and sky in grey, characters and objects in colour. Use it with the High contrast mod. Looks only.", "El decorado y el cielo en gris, los personajes y objetos en color. Se usa con el mod Alto contraste. Solo cambia el aspecto.", "Umgebung und Himmel in Grau, Figuren und Objekte in Farbe. Zusammen mit dem Mod Hoher Kontrast. Nur das Aussehen.", "Scenario e cielo in grigio, personaggi e oggetti a colori. Da usare con il mod Alto contrasto. Cambia solo l'aspetto."}},
    {"haut-contraste-murs-et-bords-sombre-rose",
     {"Haut contraste : murs et bords (sombre)", "High contrast: walls and edges (dark)", "Alto contraste: paredes y bordes (oscuro)", "Hoher Kontrast: W\303\244nde und Kanten (dunkel)", "Alto contrasto: muri e bordi (scuro)"},
     {"Les murs s\303\251par\303\251s des sols, et les bords o\303\271 l'on peut tomber en couleur. \303\200 placer apr\303\250s le pack gris. \303\200 utiliser avec le mod Haut contraste. Apparence seulement.", "Walls told apart from floors, and the edges you can fall from in colour. Goes after the grey pack. Use it with the High contrast mod. Looks only.", "Las paredes separadas de los suelos y los bordes por los que se puede caer en color. Va despu\303\251s del pack gris. Se usa con el mod Alto contraste. Solo cambia el aspecto.", "W\303\244nde von B\303\266den getrennt, und farbige Kanten, von denen man fallen kann. Kommt nach dem grauen Pack. Zusammen mit dem Mod Hoher Kontrast. Nur das Aussehen.", "I muri distinti dai pavimenti e i bordi da cui si pu\303\262 cadere a colori. Va dopo il pack grigio. Da usare con il mod Alto contrasto. Cambia solo l'aspetto."}},
    {"haut-contraste-murs-et-bords-clair-rose",
     {"Haut contraste : murs et bords (clair)", "High contrast: walls and edges (light)", "Alto contraste: paredes y bordes (claro)", "Hoher Kontrast: W\303\244nde und Kanten (hell)", "Alto contrasto: muri e bordi (chiaro)"},
     {"Les murs s\303\251par\303\251s des sols, et les bords o\303\271 l'on peut tomber en couleur. \303\200 placer apr\303\250s le pack gris. \303\200 utiliser avec le mod Haut contraste. Apparence seulement.", "Walls told apart from floors, and the edges you can fall from in colour. Goes after the grey pack. Use it with the High contrast mod. Looks only.", "Las paredes separadas de los suelos y los bordes por los que se puede caer en color. Va despu\303\251s del pack gris. Se usa con el mod Alto contraste. Solo cambia el aspecto.", "W\303\244nde von B\303\266den getrennt, und farbige Kanten, von denen man fallen kann. Kommt nach dem grauen Pack. Zusammen mit dem Mod Hoher Kontrast. Nur das Aussehen.", "I muri distinti dai pavimenti e i bordi da cui si pu\303\262 cadere a colori. Va dopo il pack grigio. Da usare con il mod Alto contrasto. Cambia solo l'aspetto."}},
    {"haut-contraste-bords-sombre-rose",
     {"Haut contraste : bords (sombre)", "High contrast: edges (dark)", "Alto contraste: bordes (oscuro)", "Hoher Kontrast: Kanten (dunkel)", "Alto contrasto: bordi (scuro)"},
     {"Les bords o\303\271 l'on peut tomber en couleur. \303\200 placer apr\303\250s le pack gris. \303\200 utiliser avec le mod Haut contraste. Apparence seulement.", "The edges you can fall from in colour. Goes after the grey pack. Use it with the High contrast mod. Looks only.", "Los bordes por los que se puede caer en color. Va despu\303\251s del pack gris. Se usa con el mod Alto contraste. Solo cambia el aspecto.", "Farbige Kanten, von denen man fallen kann. Kommt nach dem grauen Pack. Zusammen mit dem Mod Hoher Kontrast. Nur das Aussehen.", "I bordi da cui si pu\303\262 cadere a colori. Va dopo il pack grigio. Da usare con il mod Alto contrasto. Cambia solo l'aspetto."}},
};
