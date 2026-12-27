// Les classes des objets et des ennemis de chaque jeu (contraste/make_ui.py les lit aussi).

constexpr Highlight kObjects1[] = {
    {13, K_BOULONS}, {14, K_BOULONS}, {15, K_BOULONS}, {16, K_BOULONS}, {1134, K_PLATINE},
    {500, K_CAISSES}, {502, K_CAISSES}, {871, K_CAISSES},
    {501, K_NANOTECH}, {806, K_NANOTECH}, {228, K_NANOTECH}, {1220, K_NANOTECH},
    {511, K_MUNITIONS}, {204, K_MUNITIONS}, {213, K_MUNITIONS}, {214, K_MUNITIONS}, {222, K_MUNITIONS},
    {223, K_MUNITIONS}, {224, K_MUNITIONS}, {225, K_MUNITIONS}, {226, K_MUNITIONS}, {1006, K_MUNITIONS},
    {1218, K_MUNITIONS}, {1438, K_MUNITIONS}, {1447, K_MUNITIONS}, {1449, K_MUNITIONS},
    {505, K_EXPLOSIFS},
};
constexpr Highlight kObjects2[] = {
    {0x0D, K_BOULONS}, {0x0E, K_BOULONS}, {0x0F, K_BOULONS}, {0x10, K_BOULONS}, {0x11, K_BOULONS},
    {0x12, K_BOULONS}, {0x13, K_BOULONS}, {0x46E, K_PLATINE}, {0x1F4, K_CAISSES},
    {0x1F5, K_NANOTECH}, {0x200, K_NANOTECH}, {0x326, K_NANOTECH}, {0x11C4, K_NANOTECH},  // la derniere : l'amelioration
    {0x1FF, K_MUNITIONS}, {0x1F9, K_EXPLOSIFS}, {0x94C, K_EXPLOSIFS},
};
constexpr Highlight kObjects3[] = {
    {0x0D, K_BOULONS}, {0x0E, K_BOULONS}, {0x0F, K_BOULONS}, {0x10, K_BOULONS}, {0x11, K_BOULONS},
    {0x12, K_BOULONS}, {0x13, K_BOULONS}, {0x46E, K_PLATINE},
    {0x1F4, K_CAISSES}, {0x1F6, K_CAISSES}, {0x1F7, K_CAISSES}, {0x1F8, K_CAISSES}, {0x1FA, K_CAISSES},
    {0x1F5, K_NANOTECH}, {0x200, K_NANOTECH}, {0x326, K_NANOTECH},
    {0x1FF, K_MUNITIONS}, {0xAE0, K_MUNITIONS}, {0xCDB, K_MUNITIONS}, {0x1F9, K_EXPLOSIFS},
    // Les rangers (jambes, buste, entier) et le vaisseau de Quark (combat final).
    {6886, K_ALLIES}, {6593, K_ALLIES}, {5542, K_ALLIES}, {7239, K_ALLIES}, {7578, K_ALLIES}, {8022, K_ALLIES},
};

// Ratchet & Clank : ceux du mod Difficulty (ennemis, volants, tourelles, chefs), ceux de l'espace,
// les nids et les mines.
constexpr int kEnemies1[] = {
    8, 28, 29, 30, 31, 35, 36, 44, 52, 63, 74, 77, 83, 101, 111, 123, 133, 211, 217, 238, 252, 253,
    294, 326, 333, 340, 344, 347, 427, 455, 459, 563, 568, 572, 573, 574, 577, 578, 580, 621, 623,
    625, 627, 631, 638, 643, 668, 749, 865, 866, 933, 1023, 1041, 1048, 1051, 1059, 1068, 1106,
    1110, 1112, 1126, 1130, 1196, 1199, 1202, 1231, 1246, 1262, 1269, 1346, 1371, 1382, 1422, 1440,
    1445, 1454, 1564, 1885,
};
// Up Your Arsenal : les classes de sorte 5 chargees dans les niveaux solo (HC_TEST=1), sans les pieces
// invisibles, les projectiles (6200 a 6204) ni les vaisseaux rouges et blancs de Veldin (6577, 6836).
constexpr int kEnemies3[] = {
    4220, 4979, 5015, 5016, 5587, 5588, 5625, 5626, 5633, 5646, 5648, 5657, 5662, 5665, 5669, 5675, 5700,
    5718, 5724, 5726, 5731, 5734, 5736, 5758, 5785, 5787, 5799, 5805, 5821, 5834, 5835, 5860, 5861, 5874,
    5876, 5882, 5962, 5963, 5983, 5984, 5985, 5993, 6306, 6317, 6336, 6403, 6410, 6470, 6494, 6503,
    6504, 6505, 6516, 6522, 6523, 6524, 6554, 6555, 6556, 6559, 6589, 6590, 6594, 6598, 6603, 6610, 6618, 6619,
    6623, 6635, 6636, 6641, 6666, 6675, 6680, 6684, 6687, 6734, 6776, 6792, 6800, 6810, 6814, 6840,
    6878, 6909, 6952, 6969, 7005, 7006, 7007, 7018, 7020, 7063, 7066, 7072, 7074, 7075, 7109, 7111,
    7132, 7157, 7158, 7176, 7187, 7189, 7191, 7192, 7243, 7299, 7303, 7375, 7559, 7560, 7561, 7562,
    7563, 7564, 7679, 7680, 7682, 7718, 7728, 7729, 7730, 7815, 7896, 7897, 7898, 7938, 7939, 7940, 7941,
    7943, 7944,
};
