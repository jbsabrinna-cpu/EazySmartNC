# Machine 3D d'exemple (machine du développeur)

Modèle 3D de la fraiseuse du développeur, exporté de son assemblage Fusion 360,
utilisé par la simulation et par les vues 3D en direct (Mode manuel, Exécution).

| Fichier | Contenu | Mouvement |
|---|---|---|
| `bati.ezm` | bâti, traverse de renfort | fixe |
| `portique.ezm` | portique | Y |
| `chariot.ezm` | chariot X (patins Z, écrou) | X (+ Y) |
| `z.ezm` | plaque support broche, broche, moteur, vis | Z (+ X, Y) |
| `table.ezm`, `trous.ezm`, `chanfreins.ezm` | table acier 1000 × 1200, taraudages M12 au pas de 100 | fixe |
| `machine.json` | nez de broche, position du palpeur d'outil, hauteur du nez au-dessus de la table à Z machine 0 | — |

Repère : mm, origine au centre du dessus de table, X machine = −Y du modèle Fusion,
Y machine = X du modèle.

Format `.ezm` : en-tête `EZM1` (6 floats par sommet : position + normale) ou `EZM2`
(9 floats : + couleur RGB), nombre de sommets, nombre d'indices, puis les sommets
et les indices (uint32).

Sans ce dossier, EazyNC affiche une table simple. Une méthode pour que chacun
configure sa propre machine est en préparation.
