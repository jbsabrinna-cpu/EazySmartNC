# Machines

Une machine = un dossier : `machines/<nom>/machine.json`, plus des maillages
`.ezm` quand le modèle vient d'un assemblage CAO. Les machines se gèrent dans
EazyNC : bouton **Configuration** en haut des pages, rubrique **Machine**
(nouvelle, dupliquer, renommer, rendre active, calage, enregistrer).
La machine active sert dans toutes les vues 3D (Mode manuel, Exécution,
Simulation).

| Dossier | Contenu |
|---|---|
| `Machine-Jb/` | Machine du développeur, modèle importé de son assemblage Fusion 360 |
| `Exemple-routeur/` | Routeur à portique mobile dessiné en blocs par EazyNC (modèle simple) |
| `Bridgeport-Series-I/` | Fraiseuse à console type Bridgeport série I / Interact 1 (modèle simple) : table 1060 × 410 (860 rainurés, 315 utiles), 3 rainures en T de 16 à 116 d'entraxe, courses X 457 / Y 305 / Z 127 (CNC Bridgeport Series I Interact 1). Valeurs d'exemple, à adapter à sa machine |

## machine.json

| Clé | Rôle |
|---|---|
| `nom` | nom affiché |
| `source` | `simple` (EazyNC dessine la machine en blocs) ou `importee` (fichiers `.ezm`) |
| `type` | `portique` (portique mobile en Y), `table` (table mobile en Y), `col` (fraiseuse, tête fixe) |
| `table` | `L` (X), `W` (Y), `ep`, `matiere` (`acier`, `rainures`, `martyr`, `alu`), `trouD`, `pas`, `depart` |
| `nezHautTable` | nez de broche au-dessus de la table à Z machine 0 (mm) |
| `brocheD` | diamètre de la broche |
| `palpeur` | palpeur d'outil : `D`, `H` |
| `tablePalpeurStep` | position du palpeur d'outil depuis le centre du dessus de table [x, y] |
| `courses` | courses propres à la machine `{X, Y, Z}` (mm) : servent à l'aperçu tant que CNC12 n'a pas donné les siennes |
| `table.rainuresL`, `table.utileW` | longueur rainurée et largeur utile, centrées (0 ou absent = toute la table) |
| `centreTableMachine` | centre de la table en coordonnées machine [x, y] (relevé par « Centre table = broche actuelle ») |
| `nez` | modèle importé : nez de broche dans le repère des maillages [x, y, z] |
| `ecrouH` | hauteur de l’écrou de pince dessiné entre le nez et le bas du corps de broche (24 mm par défaut) |

## Modèle importé (Machine-Jb)

| Fichier | Contenu | Mouvement |
|---|---|---|
| `bati.ezm` | bâti, traverse de renfort | fixe |
| `portique.ezm` | portique | Y |
| `chariot.ezm` | chariot X (patins Z, écrou) | X (+ Y) |
| `z.ezm` | plaque support broche, broche, moteur, vis | Z (+ X, Y) |
| `table.ezm`, `trous.ezm`, `chanfreins.ezm` | table acier 1000 × 1200, taraudages M12 au pas de 100 | fixe |

Repère : mm, origine au centre du dessus de table. Format `.ezm` : en-tête
`EZM1` (6 floats par sommet : position + normale) ou `EZM2` (9 floats :
+ couleur RGB), nombre de sommets, nombre d'indices, puis les sommets et les
indices (uint32). L'import direct d'un assemblage STEP est prévu.
