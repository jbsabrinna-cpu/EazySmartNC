# EazyNC — Feuille de route

Ce qui est prévu pour EazyNC, dans l'ordre de travail.
Une case cochée = fonction faite **et validée sur la machine**.

**Règle pour chaque nouvelle fonction** : tous ses textes (fiches, softkeys, messages, alertes) sont traduits en anglais dans `eazync.msg`, et vérifiés en passant EazyNC en anglais avant de cocher la case.

---

## 1. Version de test (en cours)

- [ ] Cycle de taraudage (porte-taraud flottant G84 / G74, tarauds M3 à M24, pas libre, pas à gauche, brise-copeaux par passes)
- [ ] « F-rapide » écrit dans la case partout où le rapide est choisi
- [ ] MDI : plus de FMAX en G1 (le rapide, c'est la touche G0)
- [ ] Machine d'exemple Bridgeport Series I (col de cygne) livrée par défaut
- [ ] Fichiers .cnt et .pnt : le nom est demandé une seule fois, au début
- [ ] Import DXF depuis un bloc : le fichier va dans le bloc sans rouvrir l'éditeur
- [ ] Configuration : réglages par défaut des programmes (Z approche, saut de bride, Z de liaison, M25)
- [ ] PLC « version X » : vitesses de jog adaptées aux réglages de chaque machine
- [ ] Textes en anglais des nouveautés de cette version vérifiés à l'écran
- [ ] Zip de la version pour les testeurs

## 2. Fichiers et pages

- [ ] Bouton « Derniers fichiers » dans le gestionnaire, avec la liste déroulante des derniers programmes, accessible depuis toutes les pages
- [ ] Chaque page (Programme, Simulation, Exécution) garde en mémoire son dernier fichier
- [ ] La page Programme ne charge plus rien d'elle-même dans l'Exécution ni dans CNC12 (on peut programmer pendant l'usinage)
- [ ] Programme régénéré alors qu'il est chargé en Exécution : « nouvelle version disponible, recharger ? »
- [ ] Nouveau programme uniquement par le gestionnaire de fichiers
- [ ] Softkey d'accès au gestionnaire toujours au même endroit sur toutes les pages
- [ ] Cycle Start physique : ne pas démarrer un programme depuis une autre page qu'Exécution
- [ ] Manivelle touchée hors de la page Manuel : bascule vers Manuel ou petit cadre de cotes (à décider)

## 3. Nouveaux blocs

- [ ] Tenon rectangulaire
- [ ] Tenon circulaire
- [ ] Tenon polygone
- [ ] Conversions de coordonnées : décalage d'origine
- [ ] Conversions de coordonnées : rotation
- [ ] Conversions de coordonnées : image miroir
- [ ] Conversions de coordonnées : facteur d'échelle (tous axes et par axe)
- [ ] Annulation des conversions
- [ ] Bloc « Fin de programme »
- [ ] Bloc « Déplacements » (G0 / G1)
- [ ] Bloc « G-code » (saisie avec l'éditeur du MDI)
- [ ] Simulation : alerte quand un G0 passe dans la matière du brut
- [ ] Contour / Détourage : option « Compensation par la commande (G41/G42) » pour la passe de finition, l'ébauche restant calculée par EazyNC
- [ ] Entrées et sorties pour l'ébauche et la finition : point de départ hors matière, droite d'approche (G41/G42 en finition), arc tangent d'entrée, contour, arc tangent de sortie, droite de dégagement (G40 en finition)
- [ ] Réglages : point d'entrée, type d'entrée (arc tangent, droite tangente, droite perpendiculaire), rayon d'arc, longueur d'approche ; alerte si la place manque
- [ ] Simulation de la compensation G41/G42 comme CNC12 ; essai à vide sur la machine

## 4. Matières et conditions de coupe

- [ ] Matière de l'outil dans la table d'outils (ARS, carbure, carbure revêtu, plaquettes…) et nombre de dents
- [ ] Matière usinée dans le BLK FORM
- [ ] Table de préréglages Vc / fz par couple outil / matière, modifiable et gardée en mémoire
- [ ] Ajout de ses propres matières et outils
- [ ] Bouton « Revenir aux valeurs d'origine », export / import de la table
- [ ] S et F proposés automatiquement dans les blocs (modifiables à la main)

## 5. Arrêt, dégagement et retour en position

- [ ] PLC : le bouton Stop arrête l'avance, puis la broche et l'arrosage
- [ ] PLC : jog et manivelle autorisés pendant l'arrêt
- [ ] Cadre « Retour en position » : positions à venir, distances restantes, broche (sens et vitesse), arrosage
- [ ] Retour pas à pas avec Cycle Start : broche, Z sûr, X Y, Z de l'arrêt, reprise de l'usinage
- [ ] Possibilité de remesurer l'outil avant le retour

## 6. Palpage

- [ ] Vérifier que CNC12 (version gratuite) accepte G31 et l'entrée palpeur
- [ ] Demander à Centroid (Andrew) si EazyNC peut proposer ses propres cycles de palpage
- [ ] Cycles : bord X / Y, coin, centre d'alésage, centre de tenon, surface Z, longueur d'outil
- [ ] Inscription automatique de l'origine (G54…)

## 7. Bridage et anticollision

- [ ] Éléments de bridage dans la simulation (bloc, étau, bride) avec position
- [ ] Bridage chargé depuis un STEP ou un STL
- [ ] Porte-outil décrit dans la table d'outils
- [ ] Anticollision : outil et porte-outil contre brides, pièce en rapide, table et courses
- [ ] Arrêt de la simulation sur la ligne fautive, affichée en rouge

## 8. Divers

- [ ] Journaux : toujours écrits à côté d'EazyNC, les 5 dernières sessions gardées (plus d'effacement au démarrage), alerte au démarrage après un plantage
- [ ] Bouton « Créer le rapport » : zip avec crash_log, journal_cnc12, versions EazyNC / CNC12, machine, langue
- [ ] Bouton « Envoyer le rapport » : cadre de texte pour expliquer le problème (+ capture ou .enc au choix), puis messagerie ouverte vers l'adresse dédiée aux retours (adresse à créer par Jb)

- [ ] Avertissement si la version de CNC12 n'est pas celle testée avec le PLC
- [ ] MDI : surlignage jaune de l'invite de saisie
- [ ] Taraudage rigide (avec codeur de broche)

## 9. Anglais et pouces

- [ ] Traduction anglaise complète : tous les textes restants (code, fenêtres Qt Designer, textes construits) et les commentaires du G-code, vérifiés page par page à l'écran
- [x] Sortie du G-code en pouces (G20) : cotes ÷ 25,4, avances en pouces/min, brut « :::: » converti ; simulation, aperçu 2D et temps estimé lisent le G20
- [x] Saisie en pouces dans les blocs et le BLK FORM (cotes, avances in/min, in/tr, in/dent, Vc en SFM) ; programmes toujours enregistrés en mm, valeurs non modifiées gardées exactes
- [x] Pouces aussi dans : table d'outils, éditeur de contours (.cnt), fichiers de points, DXF ($INSUNITS, sinon $MEASUREMENT, sinon l'unité choisie), usinage 3D
- [ ] À tester encore en pouces : éditeur de fichiers de points, arcs de poches/contours dans la simulation
- [ ] Unités en pouces : cotes, avances IPM, vitesse de coupe en SFM (S = SFM × 12 / (π × D)), avance par dent en pouces, table d'outils, contours, points, DXF
- [x] Configuration → Unités : Automatique (lit v300_DefaultUnitsOfMeasure de CNC12 : 20 = pouces, 21 = mm) / Millimètres / Pouces
- [x] Taraudage : toutes les normes (ISO M et MF, UNC, UNF, UNEF, BSW, BSF, G, Rc, NPT, NPS, Pg), pas pouce = 25,4 / filets par pouce
- [ ] Unité enregistrée dans chaque programme (BLK FORM), alerte si elle diffère de celle de CNC12
- [ ] PLC version X : vérifier l'unité des vitesses de jog de cncmcfg.xml sur une machine réglée en pouces
