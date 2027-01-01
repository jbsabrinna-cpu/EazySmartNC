<p align="center"><img src="icons/logo/eazysmartnc-logo-clair.png" alt="EazySmartNC" width="520"></p>

# EazySmartNC

[![Téléchargements](https://img.shields.io/github/downloads/jbsabrinna-cpu/EazySmartNC/total?label=T%C3%A9l%C3%A9chargements&color=4caf50)](https://github.com/jbsabrinna-cpu/EazySmartNC/releases)

🇬🇧 [English version](README.md)

**FAO conversationnelle pour Centroid CNC12, dans l'esprit du SmartNC Heidenhain.**

EazySmartNC (application *EazyNC*) permet de programmer une fraiseuse CNC **sans écrire de G-code** : on remplit des blocs (matière, poches, perçages, contournages…), le logiciel calcule les trajectoires, les simule en 3D et génère un programme `.nc` prêt pour **Centroid CNC12** (Acorn, AcornSix, Oak…).

Écrit en C++ / Qt 6 par un fraiseur, pour des fraiseurs.

> **Version anglaise disponible :** toute l'interface, les commentaires du G-code et l'aide animée existent en anglais. La langue se choisit dans **Configuration > Langue**.

> [!WARNING]
> **Logiciel en phase de test.** EazySmartNC est en cours de développement et de test. Vérifiez toujours le programme en simulation avant d'usiner, et faites le premier passage avec prudence (avance réduite, Z de sécurité).
>
> **Configuration de test du développeur :** Intel Core i3-12100F, 16 Go de RAM, carte graphique NVIDIA RTX 3060, Windows 11, Centroid CNC12 Acorn Mill v5.42.10 avec carte Acorn.
>
> Le logiciel n'a pas encore été essayé sur des PC plus modestes. Avec une carte graphique intégrée (Intel, AMD) ou peu de mémoire, la simulation 3D et le calcul de l'usinage 3D peuvent être lents. Il faut un pilote graphique à jour (OpenGL).
>
> **Liaison avec CNC12 (API Centroid) :** EazyNC lance CNC12, lit l'état de la machine en direct et charge le programme dans CNC12. Le wrapper de l'API est passé en version 2 (voir [Liaison CNC12](#liaison-cnc12--centroidwrapper-v2)). Un premier chevalet en sapin a été usiné avec un programme EazyNC ; la liaison reste en test.

![Simulation d'une poche étagée avec îlots](docs/images/simulation-poche-etagee.gif)

### Télécharger et lancer

Version de test pour Windows 10 / 11 (64 bits) dans les [Releases](https://github.com/jbsabrinna-cpu/EazySmartNC/releases) : dézipper, puis lancer `Start EazyNC.bat`. Rien à installer.

- **SmartScreen :** au premier lancement, Windows peut afficher « Windows a protégé votre ordinateur » (EazyNC n'est pas signé par un éditeur). Cliquer sur **Informations complémentaires**, puis **Exécuter quand même**.
- **Sans CNC12 :** EazyNC sert à programmer, simuler et générer le `.nc`. Les programmes vont dans `Documents\EazyNC`, et une table d'outils d'exemple (8 outils) est proposée au premier lancement.
- **Testé sans CNC12** sur un PC avec carte graphique AMD : démarrage, création d'outil, poche, détourage depuis un DXF, DXF → `.cnt` / `.pnt`, ouverture d'un STEP et simulation OpenGL.

---

## Nouveautés (1er janvier 2027)

- **Petites poches circulaires** : le dégagement de fin de passe ne dépasse plus le centre (il mordait la paroi d'en face : poche ovale). Poche rectangulaire aussi.
- **Molette** : faire défiler une page ne change plus une liste ni un champ à flèches.
- **Poche circulaire** : point 1-9, position angulaire et R entrée/sortie retirés (centre seulement).
- **Nouvelle version** : message au démarrage si une version plus récente est sur GitHub (Configuration → Affichage). Par mail : Watch → Custom → Releases.
- **Ancien PLC** : message si le PLC complet date d'avant le 30/12/2026.
- **Démarrage : soyez patient** : quand EazySmartNC lance CNC12, il attend maintenant que CNC12 ait fini de démarrer avant de se connecter (avant, il pouvait rester bloqué). La connexion, puis la demande de prise d'origine, peuvent mettre un moment : attendez, ne relancez pas.
- **Plateau martyr** (Configuration → Programmes et BLK FORM) : affiché dans la simulation avec son épaisseur et sa place (toute la zone de travail de CNC12, ou un coin depuis l'origine machine + dimensions avec leur sens). Limiter les profondeurs est au choix et **décoché par défaut** : la profondeur tapée part telle quelle dans le G-code.
- **Simulation** : un usinage qui traverse la pièce la traverse aussi à l'écran ; plus de matière qui pend dessous ; temps d'usinage (écoulé / total) dans la barre de lecture ; vitesse par paliers égaux.
- **Clavier comme sur la commande** : haut / bas = champ précédent / suivant, gauche / droite = onglets, entrer / sortir d'un bloc ; flèches dans les tableaux et le gestionnaire de fichiers.
- **Aussi** : onglet Tool de Fraisage trou / Filet avec T et S ; nom du programme sur la page Programme ; police lisible quand la police Heidenhain manque.
- **Table d'outils** : maintenant dans `Documents\EazyNC\tools.json`, la même pour toutes les versions (lancez une fois la nouvelle version avant d'effacer l'ancienne).

## Nouveautés (30 décembre 2026)

### Jog : chacun garde ses réglages
- **Pas du jog pas à pas et de la manivelle** = le x1 du Wizard de CNC12 (paramètre 40), multiplié par 1, 10 ou 100. EazySmartNC le lit : avec un x1 à **0,001 mm**, le jog par le PLC était 10 fois trop lent, c'est corrigé.
- **Vitesses du jog continu** (touche tenue) choisies pour x1, x10 et x100 dans **Configuration → Liaison CNC12 → Jog continu**. Au départ, les valeurs de la config CNC12 ; plafonnées à 98 % de la vitesse maxi. La manivelle tournée vite ne dépasse pas non plus la vitesse du x100. **Réinstallez le PLC EazySmartNC** (Configuration) pour en profiter.

### 3D ROT : l'angle seulement
- Le jog et la manivelle tournés sont **retirés** : au comparateur, l'outil partait de travers pendant le mouvement (jusqu'à 1,4 mm en x100), trop dangereux pour longer une paroi. Le jog et la manivelle restent **toujours en axes machine**.
- La fenêtre 3D ROT ne sert plus qu'à donner l'angle de l'origine : il s'applique aux programmes (angle 0 = pas de rotation).

### Données de coupe
- Softkey **Données de coupe** dans le Sommaire d'un bloc : Vc et fz proposés selon la **matière de la pièce** (aciers, inox, fonte, alu, laiton, bois, plastiques, composites…), la **matière de l'outil** (table d'outils, plaquettes) et l'**opération**. Vos valeurs qui marchent s'enregistrent et sont reproposées.
- Le bloc garde **Vc et fz (ou fu)** ; une ligne montre le S et le F obtenus, **en rouge** si la machine ne suit pas.

### Alertes machine : compte rendu et solutions
- Un clic sur l'encadré rouge de la 3D, ou la softkey **ALERTES MACHINE**, ouvre un compte rendu : ce qui se passe, la conséquence, la solution et les lignes du G-code (hors des courses, palpeur d'outil, **hors capacité de la machine**).

### Et aussi
- **Démarrage** : correction d'un blocage quand EazySmartNC lance CNC12 lui-même (CNC12 Router 6 axes), et une seule fenêtre EazySmartNC même avec un double-clic.
- **POM** : boutons RESET et POM qui clignotent dans le cadre des prises d'origine.
- Logo dans la barre du haut, nom de l'outil dans les pages Manuel et MDI, blocs numérotés dans la page Exécution.

## Nouveautés (29 décembre 2026)

### Stop et reprise avec la reprise de CNC12
- **Stop** (softkey, ou Stop du pupitre pendant l'usinage) met le programme en pause : arrêt avance, broche arrêtée. Trois softkeys en bas, comme sur la TNC : **CONTINUER L'USINAGE** (la broche reprend sa vitesse, puis le programme repart exactement où il était), **DÉGAGEMENT MANUEL** et **STOP INTERNE** (annule le programme).
- **DÉGAGEMENT MANUEL** fait un **TOOL CHECK** de CNC12 : Z remonte tout droit à l'origine machine, jog et manivelle sont libres. Amenez l'outil vers vous pour changer une plaquette, nettoyer, contrôler. Un bandeau rouge rappelle que Z monte tout droit (rainure en T, gorge, filetage).
- **REPRENDRE LE CYCLE** (ou Départ cycle), deux fois : 1/2 CNC12 cherche la ligne, 2/2 il revient au début de la ligne (X et Y ensemble, puis Z), remet la broche et repart. Un cadre montre la ligne et le point de retour avec ce qui reste, jusqu'au point atteint.
- Un TOOL CHECK appuyé hors d'EazySmartNC (VCP de CNC12, Ctrl+T, manivelle) est reconnu aussi.

### Et aussi
- **Deux PLC** : le premier démarrage installe le **PLC sécurité** (Départ protégé, Stop manivelle, broche MDI). Le **PLC complet** (jog par le PLC, manivelle qui suit le 3D ROT) s'installe dans Configuration → Liaison CNC12 → *Fonctions et installation…*. Un report de la machine est demandé avant et gardé dans `Sauvegarde machine`.
- **Page Exécution** : correcteur de longueur actif (H25 · L …), icône 3D ROT et origine active en haut, messages de CNC12 en gros et gras, aux couleurs de CNC12 (thème du Color Picker).
- **Question de CNC12 (M200 / M224)** : le Cycle Start du VCP de CNC12 et le Départ d'EazySmartNC la valident.
- **Démarrage** : les questions du démarrage passent toujours devant (elles pouvaient rester cachées derrière CNC12 ou Qt Creator).
- **Guide complet** (FR + EN, une soixantaine de pages) dans le zip : `EazySmartNC-Guide-complet-FR.pdf`, `EazySmartNC-Complete-guide-EN.pdf`.

## Nouveautés (28 décembre 2026)

### CNC12 Router

EazySmartNC marche aussi avec **CNC12 Router** (`C:\cncr`, `cncr.exe`). Il trouve tout seul le CNC12 qui tourne, sinon `C:\cncm`, `C:\cncr` ou `C:\cnct`. Si les deux sont installés, choisir le dossier dans Configuration → **Liaison CNC12** → *Dossier de CNC12* (**Parcourir…** ou **Automatique**) ; le choix prend effet au prochain démarrage. Le PLC EazySmartNC reste réservé à l'Acorn fraisage pour l'instant : sur un Router, CNC12 garde son PLC d'origine.

### Changement d'outil M6 avec palpeur d'outil

Configuration → **Programmes** : pour les machines avec un palpeur d'outil fixe et sans changeur d'outil. On règle la position de changement (X, Y, Z) et la position du palpeur (X, Y, Z de départ), en tapant les valeurs ou avec la croix « position actuelle ». **Installer la macro M6** écrit `mfunc6.mac` dans le dossier de CNC12 (l'ancien est gardé) ; **Remettre la macro d'origine** revient en arrière. Messages de la macro en français ou en anglais. L'entrée du palpeur et les vitesses de palpage restent réglées dans le Wizard.

### Et aussi

- **Alerte d'avance** : dans la vue 3D, « ⚠ ALERTE MACHINE » signale chaque ligne dont le F dépasse la vitesse maxi des axes qui bougent (lue dans la config CNC12).
- **3D ROT** : en haut du DRO du Mode manuel, une icône montre si l'origine est droite, tournée, ou tournée avec jog et manivelle qui suivent la pièce, avec l'angle en orange.
- **MDI** : les messages CNC12 (historique et dernier message) comme sur le Mode manuel.
- **Démarrage** : la croix de la fenêtre « CNC12 n'est pas lancé » ferme EazySmartNC (bouton **Quitter**), au lieu de lancer CNC12.
- **Tenon et poches** : le numéro de position (point de référence) met bien à jour le dessin, le Sommaire et le G-code.

## Nouveautés (27 décembre 2026)

### Pages modulables et atelier des VCP

Configuration → **Disposition** : chaque morceau des pages Mode manuel, Exécution et MDI se déplace, s'étire et change de couleur, sur la vraie page. Un bouton seul (Départ cycle, Stop…) se pose où on veut. Chaque page garde toujours un Stop et un Feed hold.

L'**atelier des VCP** garde une bibliothèque de vos VCP en vignettes : un clic l'ouvre en grand, avec **Nouveau** (depuis le VCP de CNC12 ou vide), **Dupliquer**, **Renommer** et **Supprimer**. Le VCP d'origine CNC12 est toujours là, en lecture seule. Plusieurs VCP peuvent aller sur une page ; le même VCP sur plusieurs pages se modifie une fois. Un cadre sur une page sert de groupe de boutons.

![Atelier des VCP](docs/images/atelier-vcp.jpg)

### Mode pouces

Configuration → **Unités** : *Automatique* suit CNC12. En pouces, blocs, BLK FORM, table d'outils, contours, fichiers de points, DXF et 3D se saisissent en pouces, et le G-code sort en G20 ; les programmes restent enregistrés en mm.

![Bloc Tenon en pouces](docs/images/pouces-tenon.jpg)

### PLC EazySmartNC à la carte

Au premier lancement, EazySmartNC propose d'installer son PLC, avec une case par fonction (jog par le PLC et 3D ROT, Départ cycle protégé, Stop de la manivelle en pause, broche gardée après une ligne MDI). Le câblage est gardé et le PLC d'origine sauvegardé. Aussi : texte du MDI doublé, reprise après Stop interne sur un fraisage de trou compensé (G41), et le guide *Pages, VCP et Configuration* (PDF, français et anglais) dans le zip.

## Nouveautés (décembre 2026)

### Jog par le PLC : trois avances et manivelle tournée (Acorn fraisage)

> Le jog et la manivelle tournés décrits ci-dessous ont été **retirés le 30 décembre 2026** (voir plus haut) : le jog et la manivelle restent en axes machine.

Avec le **PLC EazyNC** (dossier [`plc/`](plc/), aussi dans le zip de la version), tout le jog passe par le PLC de l'Acorn : touches du VCP, clavier, manivelle sans fil (WMPG-4) et boutons d'EazyNC.

- **Trois avances**, comme sur une manivelle de TNC : prises dans **la configuration CNC12 de votre machine** : **x1** = jog lent, **x10** = 25 % du jog rapide, **x100** = jog rapide (plafonné à la vitesse maxi) ; Z suit ses propres réglages. En INC et à la manivelle : pas de 0,01 / 0,1 / 1 mm. Les touches x1/x10/x100 ne forcent plus le mode INC.
- **Carré tortue / lièvre** au centre de la croix de jog : tortue allumée en x1 et x10, lièvre en x100. Bouton double **INC | CONT** : la moitié active est allumée.
- ~~**3D ROT** : quand une rotation de pièce est active (palpage ROT), le jog **et la manivelle** suivent les axes de la pièce.~~ *Retiré le 30/12/2026 (voir plus haut).* Z est piloté de la même façon. Écart mesuré pendant un mouvement à 45° : 0,001 à 0,007 mm, 0,000 à l'arrêt (voir la remarque sur les réglages des axes ci-dessous).
- **Fins de course en mode tourné** : près d'une course, le mouvement ralentit à 250 mm/min, puis X et Y s'arrêtent ensemble à 0,6 mm.
- **Toute action sur la manivelle allume le mode MPG** : l'écran montre toujours que la manivelle est active.

<p align="center">
<img src="docs/images/pupitre-trois-avances.jpg" alt="Pupitre : trois avances, carré tortue / lièvre, INC | CONT" width="45%">
<img src="docs/images/3drot-reglage.jpg" alt="Réglage 3D ROT" width="50%">
</p>

> [!IMPORTANT]
> Le PLC EazyNC est **seulement pour un Acorn en fraisage avec CNC12 v5.42.10 et le PLC d'origine**. Lisez d'abord [`plc/LISEZMOI_PLC.txt`](plc/LISEZMOI_PLC.txt) : l'installeur sauvegarde votre PLC, compile le nouveau et ne le remplace que si la compilation réussit ; un script remet l'original. À activer dans EazyNC : **Configuration > Liaison CNC12 > Automatique**.
>
> Réglez X et Y avec **la même vitesse maxi et le même temps d'accélération** (assistant CNC12). Chaque axe suit sa propre voie de manivelle : avec X à 3200 et Y à 3500 mm/min, un mouvement à 45° s'écartait de 0,17 mm pendant le déplacement ; avec les mêmes réglages, 0,01 mm.
>
> Merci à Andrew Peters (Centroid) pour la piste de la manivelle pilotée par le PLC.

### MDI façon TNC

La page MDI fonctionne comme le `$MDI` de la TNC, en G-code :

- plusieurs lignes, gardées d'une session à l'autre (`mdi.nc`), qu'on corrige et qu'on relance ; G-code en couleurs et numéros de ligne ;
- **softkeys de saisie guidée** (G0, G1, G2/G3, S/M, T M6, G54…) : la ligne se construit champ par champ dans la ligne de dialogue, comme sur la TNC (X d'abord, softkeys X/Y/Z pour changer d'axe, → suivant, *Ignorer* = NO ENT, *FIN*) ;
- **Exécuter ligne** envoie la ligne du curseur puis passe à la suivante ; les lignes exécutées sont marquées en vert dans la marge, les refusées en rouge.

<p align="center">
<img src="docs/images/mdi-saisie-guidee.jpg" alt="MDI : saisie guidée d'un G1" width="100%">
</p>

Les messages de CNC12 s'affichent dans EazyNC, y compris l'avertissement « appuyer sur F1 » après un changement de PLC ; quitter EazyNC ferme aussi CNC12 (refusé si un programme tourne).

### Version anglaise

EazyNC fonctionne maintenant en **anglais** : menus, softkeys, champs de saisie, messages, commentaires du G-code et les 39 animations d'aide (refaites en anglais). La langue se choisit dans **Configuration > Langue**. Une version de test prête à lancer (compilation Release avec lanceur et notice) est en essai chez des utilisateurs anglophones.

### Points d'origine et palpage façon TNC

- **Tableau des points d'origine** (G54…) : écrits directement dans CNC12 par ses variables système.
- **Tout le palpage en softkeys avec icônes**, comme sur une TNC : on choisit la fonction, puis le sens (X+, X−, Y+, Y−, Z−, Z+), on vient toucher la pièce et on appuie sur la croix **Mémoriser**. Le rayon de l'outil ou du palpeur est pris en compte.
  - **ROT** : rotation de la pièce par deux points sur une arête.
  - **Coin ROT** : deux points sur chaque côté ; écrit la rotation et l'origine X/Y sur le coin, et affiche l'équerrage mesuré du coin.
  - **Coin sans ROT** : deux points sur chaque côté, même si les côtés ne sont pas d'équerre (deux pentes, coin cassé) ; écrit seulement X/Y à l'intersection, la rotation n'est pas touchée.
  - **Face** (X, Y, Z− et Z+, avec cale), **Milieu X**, **Milieu Y**, **Centre** (poche, alésage ou îlot).
- **Écrire origine actuelle** ou **Écrire dans** une autre origine du tableau (G55, G56…), pour toutes les fonctions, y compris la saisie directe par clic sur X / Y / Z du DRO. Une origine verrouillée n'est jamais modifiée.
- **3D ROT** façon TNC : une fois la rotation palpée, le jog à l'écran se déplace selon les axes de la pièce (par pas ou en continu, avec les fins de course).

<p align="center">
<img src="docs/images/palpage-fonctions.jpg" alt="Fonctions de palpage dans les softkeys" width="100%"><br>
<img src="docs/images/palpage-coin-rot.jpg" alt="Coin ROT" width="100%"><br>
<img src="docs/images/palpage-coin-sans-rot.jpg" alt="Coin sans ROT : intersection de deux pentes" width="100%"><br>
<img src="docs/images/palpage-face-z.jpg" alt="Face en Z+ avec cale" width="100%"><br>
<img src="docs/images/origine-ecrire-dans.jpg" alt="Écrire origine actuelle / Écrire dans" width="100%">
</p>

### Saut de bride en Z max machine

À côté du **I** du saut de bride, un bouton **M** : le saut de bride se fait en **`G53 G0 Z0`**, en haut de la course Z, quelle que soit l'origine pièce. Pratique quand la course en Z est courte. Réglable dans le BLK FORM (hérité par tous les blocs) ou bloc par bloc.

<p align="center">
<img src="docs/images/saut-bride-z-machine.jpg" alt="Bouton M du saut de bride dans le BLK FORM" width="48%">
<img src="docs/images/gcode-g53-z0.jpg" alt="G53 G0 Z0 dans le G-code" width="48%">
</p>

### Insertion d'un programme .nc : la matière restante recalculée

Nouveau cycle **Insertion .nc** : un programme fait avec un autre logiciel (Fusion 360, autre FAO, programme fait main…) se place entre deux blocs EazySmartNC. Ce n'est pas un simple copier-coller : EazySmartNC **relit tout le chemin d'outil** du programme inséré, avec la forme des outils, et **recalcule la matière enlevée**. Les blocs qui suivent (finition 3D, reprise, poches) partent donc de la matière qui reste vraiment, que la pièce vienne d'un **STEP** ou d'un **STL**. Tout se voit dans la même simulation.

- Option G1 → G0 pour les programmes de Fusion Personal (rapides écrits en avance de coupe).
- Retour XY de fin retiré et enchaînement sûr (remontée Z machine puis XY) quand le bloc suivant garde le même outil.
- Même principe dans le BLK FORM (**Usinage déjà fait avant**) pour un programme passé à part sur la machine.

<p align="center">
<img src="docs/images/insertion-nc.jpg" alt="Bloc Insertion .nc" width="56%">
<img src="docs/images/insertion-matiere-restante.jpg" alt="Ébauche d'un autre logiciel (orange) puis finition EazySmartNC sur la matière restante (bleu)" width="100%">
</p>

### Les STL comme les STEP

EazySmartNC lit maintenant les **STL** (maillages : reliefs, pièces sculptées, exports de Fusion ou d'un logiciel de modelage) avec les mêmes fonctions que les STEP :

- **mise en place** : sens des axes, origine, brut, puis origine figée ;
- **sélection de la zone** à usiner directement dans la vue 3D : clic sur une **arête** (toute la boucle du contour est prise) ou sur des **faces** ; les faces planes sont reconnues, même inclinées ;
- **contours pris sur le modèle** pour les blocs Contour et Détourage.

<p align="center">
<img src="docs/images/stl-mise-en-place.jpg" alt="Mise en place d'un STL" width="100%"><br>
<img src="docs/images/stl-selection-zone.jpg" alt="Sélection d'un contour et d'une face sur un STL" width="100%">
</p>

### Forme réelle des outils depuis un STL

Dans le **tableau des outils**, le bouton **Forme depuis STL…** lit la forme réelle d'un outil dessiné dans Fusion (corps exporté en STL) : pointe, cou conique, queue. Cette forme sert à la simulation et au calcul 3D (matière restante, cou qui frotte), à la place de la forme standard du type d'outil.

<p align="center"><img src="docs/images/outil-forme-stl.jpg" alt="Tableau des outils : forme d'une micro-fraise à cou conique lue dans un STL" width="100%"></p>

### Contours depuis le modèle 3D

- Bouton **Depuis le modèle 3D** dans les blocs Contour et Détourage : le contour est pris à la hauteur du dessus (après surfaçage), et la zone peut se limiter à une forme (ex. un îlot).
- Nouvelle stratégie de finition **Coins + contour**.
- La **poche contour** tient compte de ce qui a déjà été usiné en Z (surfaçage, contournage, autres poches) : elle ne coupe plus dans le vide.

### Finition 3D : escargot

Nouvelle finition 3 axes en escargot calculée sur le dessin : contour exact, passes concentriques et remplissage des pointes, avec un calcul que l'on peut annuler.

---

## Nouveautés (novembre 2026)

### Mode manuel

Gros DRO pièce (clic sur un axe pour prendre l'origine, le bouton passe en orange), reste à parcourir et position machine réduits, vue 3D de la machine en direct juste en dessous. Les DRO sont fluides : 40 lectures par seconde au lieu de sauts de 2 mm. Softkeys **M**, **S** et **F** pour taper une commande (MDI caché, comme sur TNC), palpage manuel et table d'outils. Nouveau thème vert, gris et bleu-gris, avec un bouton **mode clair / mode sombre**.

![Page Mode manuel](docs/images/mode-manuel.jpg)

### Exécution avec la vue 3D en direct

Le programme en blocs EazyNC ou en G-code, et à côté la vue 3D qui suit la machine réelle : la fraise bouge avec les axes, même en manuel à la manivelle (MPG). Repères « Origine pièce » et « Origine machine ».

![Page Exécution, vue 3D en direct](docs/images/execution-3d-direct.jpg)

### La vraie machine dans la simulation

La machine du développeur est reprise de son assemblage Fusion 360 : bâti, portique qui avance en Y, chariot en X le long de la poutre, ensemble broche qui descend en Z, et table acier 1000 × 1200 mm avec ses taraudages M12 au pas de 100. Tout bouge avec la simulation ou avec la machine réelle. La fraise est dessinée d'après la table d'outils : partie coupante (longueur utile), queue jusqu'au nez de broche (longueur sortie sous pince), puis l'écrou de pince. Quand l'outil change, seul l'ensemble broche monte ou descend.

Autres améliorations de la simulation : vitesse réglable sans paliers (boutons − / +), arêtes noires nettes sur les parois usinées, finition en aller-retour (cycle contour).

![Simulation avec le modèle de la machine](docs/images/simulation-machine.jpg)

### Configuration : plusieurs machines

Bouton **Configuration** en haut des pages, avec une rubrique par réglage : Machine, Langue, Affichage, Liaison CNC12, Unités, Dossiers. Dans **Machine**, chaque machine est un dossier de `machines/` : on en crée une nouvelle, on duplique, on renomme et on choisit la machine active. Une machine se règle en 5 onglets (Type, Courses lues dans CNC12, Table, Broche, Calage). Sans fichier CAO, EazyNC la dessine en blocs d'après ces réglages : portique mobile, table mobile ou fraiseuse à tête fixe, table acier taraudée, à rainures en T ou martyr. Le calage se fait en amenant la broche au-dessus du centre de la table (softkey « Centre table = broche actuelle »). La machine du développeur est fournie dans `machines/Machine-Jb` (modèle importé de Fusion 360) et un routeur d'exemple dans `machines/Exemple-routeur` (voir `machines/LISEZMOI.md`).

![Configuration : rubrique Machine](docs/images/configuration-machine.jpg)

### Liaison CNC12 : CentroidWrapper v2

`CentroidWrapper` est la petite DLL en C qui fait le pont entre EazyNC (Qt / C++) et la DLL .NET de l'API Centroid. La version 2 ajoute :

- **Connexion** : `CNC_IsConnected` (pipe coupé ou non), `CNC_GetCNC12BuildRevision` et `CNC_GetAPIBuildRevision` (versions affichées au démarrage), `CNC_Connect` qui referme proprement l'ancienne connexion.
- **File d'événements** : chaque message de CNC12 est marqué « traité » dès sa réception, ce qui supprime la pile de messages non traités qui débordait vers 1 000 messages. Les événements (message, programme en cours, programme terminé, arrêt de CNC12, M0 / M1 / M2xx en attente…) sont rangés dans une file lue par EazyNC : `CNC_PopEvent`, `CNC_PendingEvents`, `CNC_ClearEvents`, `CNC_GetLastDroEvent`.
- **Réponse aux M0, M1, M200, M201, M222, M224, M225** : `CNC_InboundComm_RespondToM2XX` (continuer ou annuler, avec une valeur pour M222 / M224).
- **Table d'outils en un seul appel** : `CNC_Tool_GetLibrary` lit tous les outils (numéro, H, D, hauteur, diamètre, broche, arrosage, nom) ; `CNC_Tool_SetDescriptionInfo` écrit le nom de l'outil. CNC12 reste maître des hauteurs H mesurées, EazyNC du nom et du diamètre.
- **Mode rafale** : `CNC_SetBurstMode` évite une sauvegarde après chaque commande, par exemple pour écrire toute la table d'outils.

Côté EazyNC : CNC12 est lancé automatiquement au démarrage et EazyNC reste au premier plan ; les positions pièce, machine et reste à parcourir sont lues toutes les 25 ms, et la lecture lente des messages (≈ 300 ms par appel) est sortie de la boucle d'affichage, remplacée par les événements.

---

## Aperçu

### Poche de contour avec îlots

Une ligne par contour : **Poche** ou **Îlot**, avec Z départ et profondeur. L'ordre de la liste compte, comme des calques. Le cycle découpe la hauteur en tranches à chaque cote (fonds de poche, dessus d'îlots) et calcule la zone à vider à chaque passe.

![Saisie d'une poche contour](docs/images/saisie-poche-contour.gif)

### Convertisseur DXF

Sélection d'un contour d'un clic (enchaînement automatique, sens d'usinage, éléments à cocher façon TNC) et des positions de perçage au cadre, avec un filtre par diamètre.

![Convertisseur DXF](docs/images/convertisseur-dxf.gif)

### Aide animée en 3D

Chaque champ de saisie affiche une courte animation 3D dans le cadre AIDE : modes de plongée, profondeur de passe, Z approche et saut de bride, recouvrement, surépaisseurs, avalant / opposition, rayon d'entrée, fraisage de trou… Les poches rondes ont des animations rondes. Les animations sont fabriquées par un petit outil Python fourni dans `tools/anim3d`.

![Aide animée : plongée hélicoïdale](docs/images/aide-plongee-helice.gif)

### Usinage 3D depuis un STEP

Mise en place de la pièce façon Fusion, en trois étapes : le sens des axes machine en cliquant les faces de la boîte pièce (le 3e axe est déduit, l'origine ne bouge pas), l'origine sur la boîte du brut, sur la boîte de la pièce (pavé 3×3 + dessus / milieu / dessous) ou sur un point de la pièce, puis le brut autour de la pièce ou en dimensions fixes. « Calculer et figer » remplit le BLK FORM.

![Mise en place du STEP : sens des axes](docs/images/mise-en-place-axes.png)

![Mise en place du STEP : origine sur la boîte de la pièce](docs/images/mise-en-place-origine.png)

Le bloc Usinage 3D fait ensuite l'ébauche couche par couche (un contour par couche, depuis le brut) et la finition couche par couche à la fraise boule, avec l'origine et le brut figés du BLK FORM.

![Bloc Usinage 3D](docs/images/bloc-usinage3d.png)

### Simulation 3D

Enlèvement de matière en temps réel, une couleur par outil, lecture ligne à ligne du G-code.

![Simulation d'un corps de Telecaster](docs/images/simulation-telecaster.png)

---

## Fonctionnalités

**Programmation par blocs**
- Matière (BLK FORM) avec paramètres hérités par tous les blocs : Z approche, saut de bride, Z liaison, origine.
- Sélection, copie, coupe et insertion de plusieurs blocs.
- Fichiers `.enc` (programme), `.cnt` (contours) et `.pnt` (modèles de points).

**Cycles**
- Poche rectangulaire et poche circulaire.
- **Poche de contour** avec îlots, poches étagées, îlots plus bas que la surface, et Z départ par contour.
- Contournage : extérieur avec ébauche adaptative depuis le brut, ou R0 / RL / RR. Entrées et sorties perpendiculaires, en arc ou en ligne tangente.
- Fraisage de trou (alésage hélicoïdal).
- Perçage simple et débourrage, pointage, alésage.
- Taraudage : cycle à venir.
- Plongée directe, en hélice ou en rampe, à l'avance pendulaire.
- Ébauche et finition séparées : surépaisseurs latérale et fond, finition des fonds et des parois.
- Avalant ou opposition.
- Compensation calculée par EazyNC (Clipper2) : le G-code reste en G40.

**Outils et import**
- Table d'outils : rayon, nombre de dents, angle de rampe. Avances en mm/min, mm/tr ou mm/dent, et vitesse de coupe.
- Convertisseur DXF : contours, positions, origine, mm/pouce, tolérance d'enchaînement.
- Import STEP/IGES optionnel via OpenCASCADE.

**Simulation et machine**
- Simulation 3D (OpenGL) avec légende par outil.
- Modèle 3D de la machine réelle dans la simulation, l'exécution et le mode manuel.
- Pages Mode manuel, Exécution et MDI reliées à CNC12 via l'API Centroid (optionnel) : DRO en direct, outil qui suit la machine, messages CNC12, table d'outils synchronisée.
- Thème clair / sombre.

---

## Compilation

**Environnement testé** : Windows 11, **Qt 6.8 (MSVC 2022, 64 bits)**, Qt Creator, sur Intel Core i3-12100F, 16 Go de RAM, NVIDIA RTX 3060, avec Centroid CNC12 Acorn Mill v5.42.10.

1. Cloner le dépôt et ouvrir `EazyNC.pro` dans Qt Creator.
2. **Icônes TNC** : elles ne sont pas fournies (voir plus bas). Créer des icônes provisoires pour que le projet compile :
   ```
   pip install pillow
   python tools/generer_icones_provisoires.py
   ```
3. Compiler et lancer (kit *Desktop Qt 6.8 MSVC2022 64bit*).
4. Copier `eazync.msg` dans un dossier `lang/` à côté de l'exécutable : ce sont les textes de l'interface.

**Options qmake** (*Projets > Build > qmake > Arguments supplémentaires*)
- `CONFIG+=WITH_OCC` : import STEP/IGES. Nécessite OpenCASCADE via vcpkg ; adapter `VCPKG_ROOT` dans `EazyNC.pro`.
- `DEFINES+=WITH_CENTROID_API` : liaison temps réel avec CNC12. Nécessite le wrapper `CentroidWrapper` (sources dans `CentroidWrapper/`) et la DLL de l'API Centroid, fournie avec l'installation de CNC12.

Sans ces options, EazyNC fonctionne en mode autonome : programmation, simulation et génération du `.nc`.

---

## Ressources non incluses

Le dépôt est public. Ces éléments appartiennent à Heidenhain et ne sont **pas** publiés :

| Élément | Effet | Que faire |
|---|---|---|
| Police `TNC640Global.ttf` | L'interface utilise une police de remplacement | Rien d'obligatoire. Si vous disposez de la police, placez-la à la racine du projet. |
| Icônes `icons/unit/` (94 fichiers, style TNC) | `icons.qrc` ne compile pas sans elles | Lancer `tools/generer_icones_provisoires.py`, ou fournir vos propres icônes (liste dans `docs/icones-tnc-a-fournir.txt`). |

---

## Organisation du code

```
EazyNC.pro                 projet Qt
mainwindow.*               fenêtre principale, softkeys, navigation
programmepage.*            liste des blocs, génération du G-code
uniteditor.* / UnitEditor.ui   pages de saisie des blocs
cycles/                    générateurs de cycles (un fichier par cycle)
gcodeengine.*              en-tête et fin de programme, structures de données
clipper2/ clipper2utils.*  calcul des décalages et booléens (Clipper2)
cadviewwidget.* cadimporter.*   convertisseur DXF / STEP
sim3dwidget.* simulationpage.h  simulation 3D
configpage.*                page Configuration (machines, langue, affichage…)
machinemodel.h machinegeo.h  modèles et dimensions des machines (dossier machines/)
zoneimd.*                  commande manuelle M / S / F et prise d'origine
theme.h                    thème clair / sombre
tooldatabase.* tooltabledialog.*  table d'outils
modules/ CentroidWrapper/  liaison avec CNC12 (optionnel)
icons/                     icônes et images d'aide
docs/images/               captures de ce README
```

---

## Feuille de route

- [ ] Cycle de pré-perçage (avant-trous pour la plongée directe)
- [x] Avalant / opposition dans le cycle de contournage
- [x] Aide animée en 3D pour les champs de saisie
- [ ] Vue 3D STEP : origine par faces et arêtes, reconnaissance des splines
- [ ] Mode pouce (G20)
- [x] Interface en anglais (interface, G-code et aide animée)
- [ ] Réorganisation du code en `src/`, `ui/`, `resources/`

---

## Contribuer

Les retours de fraiseurs et de développeurs sont les bienvenus : ouvrez une *Issue* pour un bug ou une idée de cycle, ou une *Pull Request*.

Développeur : **JB**, fraiseur sur commande numérique (Heidenhain TNC 530 / 620 / 640).

## Licence

EazySmartNC est un logiciel libre, publié sous la **licence publique générale GNU v3.0 (GPL v3)** (voir [LICENSE](LICENSE)).
Vous pouvez l'utiliser, le copier, le modifier et le redistribuer, y compris modifié, à condition de garder le nom de l'auteur et les mentions de copyright, et de publier le code source de votre version sous la même licence GPL v3.

Copyright © 2026 JB — EazySmartNC.

Les composants tiers gardent leur propre licence : Qt (LGPL v3), Clipper2 (Boost), Open CASCADE (LGPL v2.1 avec exception). Les DLL de l'API Centroid CNC12 ne font pas partie du projet et ne sont pas distribuées avec lui.
