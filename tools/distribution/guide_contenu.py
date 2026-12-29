# Contenu du guide complet — exécuté par guide_complet.py (T(), P(), L(), N(), I(), img(), tab()… déjà définis)
# -*- coding: utf-8 -*-

# ───────────────────────────── Couverture ─────────────────────────────
S += [Spacer(1, 30 * mm)]
if os.path.exists(LOGO):
    S += [img(LOGO, "", largeur=W * 0.62)]
S += [Spacer(1, 10 * mm),
      P(T("Guide complet de l'utilisateur", "Complete user guide"), "titre"), Spacer(1, 4 * mm),
      P(T("Programmation conversationnelle façon smarT.NC pour Centroid CNC12 (Acorn, Mill et Router)",
          "smarT.NC-style conversational programming for Centroid CNC12 (Acorn, Mill and Router)"), "stitre"),
      Spacer(1, 12 * mm),
      I("manuel", "", largeur=W * 0.9),
      Spacer(1, 8 * mm),
      P(T("Version de test — décembre 2026", "Test version — December 2026"), "stitre"),
      P(T("Logiciel gratuit, réalisé par un fraiseur pour les fraiseurs.", "Free software, made by a machinist for machinists."), "stitre")]

# ───────────────────────────── Sommaire ─────────────────────────────
toc = TableOfContents(); toc.levelStyles = [st["toc1"], st["toc2"]]
S += [PageBreak(), P(T("Sommaire", "Contents"), "h1"), toc]

# ───────────────────────────── 1. Avant de commencer ─────────────────────────────
S += h1(T("1. Avant de commencer", "1. Before you start"))
S += [P(T(
    "EazySmartNC (EazyNC) est un logiciel de programmation et de pilotage pour les fraiseuses équipées d'une carte Centroid "
    "(Acorn, AcornSix, Oak, Allin1DC) et du logiciel CNC12. On programme la pièce comme sur une commande Heidenhain en mode "
    "smarT.NC : on remplit des formulaires de cycles (surfaçage, poches, perçages, contours…), EazySmartNC écrit le G-code, "
    "le simule en 3D et l'envoie à CNC12 qui pilote la machine.",
    "EazySmartNC (EazyNC) is a programming and control program for milling machines fitted with a Centroid board "
    "(Acorn, AcornSix, Oak, Allin1DC) and the CNC12 software. You program the part the way you would on a Heidenhain control "
    "in smarT.NC mode: you fill in cycle forms (facing, pockets, drilling, contours…), EazySmartNC writes the G-code, "
    "simulates it in 3D and sends it to CNC12, which drives the machine.")),
      P(T("Ce guide décrit toutes les pages du logiciel, puis chaque cycle avec ses paramètres. Les captures ont été faites "
          "hors ligne, sur une pièce de démonstration.",
          "This guide describes every page of the program, then every cycle with its parameters. The screenshots were taken "
          "offline, on a demonstration part; a few of them come from the French version of the program."))]
S += h2(T("1.1 Ce qu'il faut", "1.1 What you need"))
S += L([T("Un PC Windows 10 ou 11 (64 bits). Un écran de 1920 × 1080 est conseillé ; l'écran tactile marche.",
          "A Windows 10 or 11 PC (64-bit). A 1920 × 1080 screen is recommended; touch screens work."),
        T("CNC12 installé et configuré avec son Wizard (version Mill, ou Router depuis décembre 2026).",
          "CNC12 installed and set up with its Wizard (Mill version, or Router since December 2026)."),
        T("La carte allumée et reliée au PC pour usiner. Sans machine, EazySmartNC marche en mode « Hors ligne » : "
          "programmation, simulation et G-code seulement.",
          "The board powered and connected to the PC to machine. Without a machine, EazySmartNC runs in “Offline” mode: "
          "programming, simulation and G-code only.")])
S += [attention(T(
    "EazySmartNC est un logiciel de test, gratuit, sans garantie. Avant d'usiner : faites un rapport CNC12 (Utility → Create Report) "
    "pour garder votre configuration, simulez toujours le programme, lancez la première pièce en avance réduite et gardez la main "
    "sur l'arrêt d'urgence. L'arrêt d'urgence et les sécurités doivent rester câblés en dur, jamais dans un logiciel.",
    "EazySmartNC is free test software, with no warranty. Before machining: make a CNC12 report (Utility → Create Report) "
    "to keep your configuration, always simulate the program, run the first part with a reduced feed and keep your hand "
    "on the emergency stop. The E-stop and safety circuits must stay hardwired, never in software."))]
S += h2(T("1.2 Installation", "1.2 Installation"))
S += N([T("Décompressez le zip de la version (par exemple <b>EazyNC-2026-12-28.zip</b>) dans un dossier à vous, par exemple C:\\EazyNC.",
          "Unzip the release zip (for example <b>EazyNC-2026-12-28.zip</b>) into a folder of your own, for example C:\\EazyNC."),
        T("Lancez <b>EazyNC.exe</b>. Si Windows affiche « Windows a protégé votre ordinateur » (SmartScreen), cliquez "
          "« Informations complémentaires » puis « Exécuter quand même » : le logiciel n'est pas signé.",
          "Run <b>EazyNC.exe</b>. If Windows shows “Windows protected your PC” (SmartScreen), click “More info” then "
          "“Run anyway”: the program is not signed."),
        T("Au premier lancement, réglez la langue, la liaison CNC12 et les unités dans Configuration (chapitre 13).",
          "On first start, set the language, the CNC12 link and the units in Configuration (chapter 13)."),
        T("Plusieurs versions peuvent cohabiter : chaque dossier garde ses propres fichiers.",
          "Several versions can live side by side: each folder keeps its own files.")])
S += h2(T("1.3 Le démarrage", "1.3 Starting up"))
S += [P(T("Si CNC12 n'est pas lancé, EazySmartNC propose trois choix :",
          "If CNC12 is not running, EazySmartNC offers three choices:")),
      I("demarrage", T("La question au démarrage.", "The start-up question."), largeur=W * 0.6)]
S += [tab([(T("Lancer CNC12", "Start CNC12"), T("EazySmartNC démarre CNC12 et s'y relie. La carte doit être allumée.",
                                                  "EazySmartNC starts CNC12 and connects to it. The board must be powered.")),
           (T("Hors ligne", "Offline"), T("Pas de machine : programmation, simulation et G-code. Les commandes machine sont grisées.",
                                           "No machine: programming, simulation and G-code. Machine commands are greyed out.")),
           (T("Quitter", "Quit"), T("Ferme EazySmartNC. La croix de la fenêtre et la touche Échap font la même chose.",
                                     "Closes EazySmartNC. The window close button and the Esc key do the same."))])]
S += [astuce(T("Le mode « Hors ligne » d'EazySmartNC n'est pas le CNC12 « Offline » de Centroid : c'est EazySmartNC seul, sans CNC12. "
               "Idéal pour essayer le logiciel au bureau avant de l'installer à l'atelier.",
               "EazySmartNC's “Offline” mode is not Centroid's CNC12 Offline: it is EazySmartNC alone, without CNC12. "
               "Ideal to try the program at the office before installing it in the shop."))]

# ───────────────────────────── 2. L'écran ─────────────────────────────
S += h1(T("2. L'écran et la navigation", "2. The screen and navigation"))
S += [P(T("L'écran est organisé comme une commande TNC : les modes en haut, la zone de travail au milieu, une barre de "
          "softkeys en bas. Les softkeys changent selon la page.",
          "The screen is laid out like a TNC control: the modes at the top, the work area in the middle, a softkey bar "
          "at the bottom. The softkeys change with the page."))]
S += [tab([(T("Mode manuel", "Manual mode"), T("DRO, jog, broche, palpage, points d'origine, 3D ROT.", "DRO, jog, spindle, probing, datums, 3D ROT.")),
           (T("Exécution", "Execution"), T("Charger un programme, suivre l'usinage bloc par bloc, reprendre en cours.",
                                           "Load a program, follow machining block by block, restart part-way.")),
           ("MDI", T("Taper des lignes de G-code et les exécuter une par une.", "Type G-code lines and run them one at a time.")),
           (T("Programme", "Program"), T("Écrire la pièce avec les cycles (le cœur du logiciel).", "Write the part with cycles (the heart of the program).")),
           ("Simulation", T("Voir l'enlèvement de matière en 3D, vérifier les courses et les avances.",
                            "Watch material removal in 3D, check travel limits and feeds.")),
           (T("Fichiers", "Files"), T("Gestionnaire de fichiers façon TNC.", "TNC-style file manager.")),
           (T("Mode sombre", "Dark mode"), T("Bascule clair / sombre.", "Light / dark switch.")),
           ("Configuration", T("Tous les réglages (chapitre 13).", "All settings (chapter 13)."))],
          col1=38 * mm, entete=(T("Onglet", "Tab"), T("Rôle", "Purpose")))]
S += [P(T("À droite de la barre du haut : l'outil actif, l'avance F, la vitesse S, l'état de la liaison "
          "(« Hors ligne », « CNC12 connecté ») et l'heure.",
          "On the right of the top bar: the active tool, feed F, speed S, the link state "
          "(“Offline”, “CNC12 connected”) and the time.")),
      P(T("Le bouton ◁ à gauche de la barre de softkeys revient à la barre précédente. La disposition de chaque page "
          "(cadres, VCP, softkeys) se change dans Configuration → Disposition (chapitre 14).",
          "The ◁ button on the left of the softkey bar goes back to the previous bar. The layout of each page "
          "(frames, VCP, softkeys) is changed in Configuration → Layout (chapter 14)."))]
S += [I("manuel_sombre", T("Le Mode manuel en mode sombre.", "Manual mode in dark mode."))]

# ───────────────────────────── 3. Mode manuel ─────────────────────────────
S += h1(T("3. Mode manuel", "3. Manual mode"))
S += [I("manuel", T("Mode manuel : DRO, broche et avance, messages CNC12, vue 3D et VCP.",
                    "Manual mode: DRO, spindle and feed, CNC12 messages, 3D view and VCP."))]
S += h2(T("3.1 Ce qu'on voit", "3.1 What you see"))
S += L([T("<b>DRO</b> : position pièce dans l'origine active (G54…). Cliquer sur un axe permet de taper sa valeur pour poser l'origine.",
          "<b>DRO</b>: part position in the active datum (G54…). Click an axis to type its value and set the datum."),
        T("<b>Reste à parcourir</b> et <b>Machine</b> (G53) sous le DRO.", "<b>Distance to go</b> and <b>Machine</b> (G53) under the DRO."),
        T("<b>Broche / Avance</b> : S et F réels avec le pourcentage de correction.", "<b>Spindle / Feed</b>: actual S and F with the override percentage."),
        T("<b>Messages CNC12</b> : les messages et erreurs de CNC12, comme sur son écran.", "<b>CNC12 messages</b>: CNC12 messages and errors, as on its own screen."),
        T("<b>Vue 3D</b> : l'outil et le brut, l'origine active.", "<b>3D view</b>: the tool and the stock, the active datum."),
        T("<b>VCP</b> : le panneau de boutons de CNC12 (jog, broche, arrosage, corrections, Cycle Start, Feed Hold…). "
          "Les touches marchent comme sur le VCP de CNC12.",
          "<b>VCP</b>: the CNC12 button panel (jog, spindle, coolant, overrides, Cycle Start, Feed Hold…). "
          "The keys work as on the CNC12 VCP.")])
S += h2(T("3.2 Softkeys du Mode manuel", "3.2 Manual mode softkeys"))
S += [tab([(T("Broche S · M3/M4/M5", "Spindle S · M3/M4/M5"), T("Taper une vitesse et lancer ou arrêter la broche.", "Type a speed and start or stop the spindle.")),
           (T("Position repos", "Park position"), T("Z monte en haut (G53 Z0), puis X Y vont à la position repos réglée dans Configuration → Programmes.",
                                                     "Z goes up (G53 Z0), then X Y go to the park position set in Configuration → Programs.")),
           (T("Palpage manuel", "Manual probing"), T("Les cycles de palpage (3.3).", "The probing cycles (3.3).")),
           (T("Gestion pt origine", "Datum management"), T("Le tableau des points d'origine (3.4).", "The datum table (3.4).")),
           ("3D ROT", T("Plan d'usinage incliné (3.5).", "Tilted working plane (3.5).")),
           (T("Tableau outil", "Tool table"), T("Le tableau des outils (chapitre 6).", "The tool table (chapter 6).")),
           (T("Quitter EazyNC", "Quit EazyNC"), T("Ferme le logiciel.", "Closes the program."))], col1=46 * mm)]
S += h2(T("3.3 Palpage manuel", "3.3 Manual probing"))
S += [P(T("Les cycles de palpage utilisent les macros de palpage de CNC12 (lues dans le dossier de CNC12) et le palpeur "
          "réglé dans son Wizard. Choisir Extérieur ou Intérieur, puis la fonction :",
          "The probing cycles use the CNC12 probing macros (read from the CNC12 folder) and the probe set in its Wizard. "
          "Choose Outside or Inside, then the function:")),
      I("palpage", T("Palpage manuel : fonctions dans les softkeys, explication dans le cadre.",
                     "Manual probing: functions in the softkeys, explanation in the frame."))]
S += [tab([("ROT", T("Angle de la pièce posée de travers (2 points sur un côté). Le résultat va dans 3D ROT.",
                     "Angle of a part placed askew (2 points on one side). The result goes into 3D ROT.")),
           (T("Coin ROT", "Corner ROT"), T("ROT + origine X/Y sur le coin (2 points par côté).", "ROT + X/Y datum on the corner (2 points per side).")),
           (T("Coin sans ROT", "Corner without ROT"), T("X/Y à l'intersection de 2 côtés quelconques (pentes), sans rotation.",
                                                       "X/Y at the intersection of 2 arbitrary sides (slopes), no rotation.")),
           ("Face", T("Origine sur une face (X, Y ou Z), avec le rayon de l'outil.", "Datum on one face (X, Y or Z), with the tool radius.")),
           (T("Milieu X / Milieu Y", "Middle X / Middle Y"), T("Milieu entre deux faces opposées.", "Middle between two opposite faces.")),
           (T("Centre", "Centre"), T("X puis Y : centre d'une poche, d'un alésage ou d'un îlot.", "X then Y: centre of a pocket, a bore or a boss."))], col1=40 * mm),
      I("palpage_coin_rot", T("Palpage Coin ROT.", "Corner ROT probing."))]
S += h2(T("3.4 Gestion des points d'origine", "3.4 Datum management"))
S += [I("origines", T("Tableau des points d'origine : G54 à G59 puis les origines étendues.",
                      "Datum table: G54 to G59 then the extended datums.")),
      tab([(T("Activer", "Activate"), T("Rend la ligne choisie active.", "Makes the selected line active.")),
           (T("Mémoriser pt d'orig.", "Store datum"), T("Écrit la position actuelle dans la ligne.", "Writes the current position into the line.")),
           (T("Corriger pt d'origine", "Correct datum"), T("Ajoute un décalage à la ligne.", "Adds an offset to the line.")),
           (T("Éditer champ actuel", "Edit current field"), T("Tape une valeur (double-clic sur une case fait pareil).", "Types a value (double-click on a cell does the same).")),
           (T("Copier vers…", "Copy to…"), T("Copie la ligne dans une autre.", "Copies the line to another one.")),
           (T("Verrouiller", "Lock"), T("Protège la ligne.", "Protects the line.")),
           (T("Relire CNC12", "Reload CNC12"), T("Relit les valeurs de CNC12.", "Reloads the values from CNC12."))], col1=46 * mm)]
S += h2(T("3.5 3D ROT (plan incliné)", "3.5 3D ROT (tilted plane)"))
S += [P(T("Comme sur une TNC : la pièce est posée de travers, on mesure son angle (palpage ROT) et la machine usine dans "
          "le repère de la pièce. L'angle (SPC) s'applique au mode manuel et/ou à l'exécution de programme.",
          "As on a TNC: the part is placed askew, its angle is measured (ROT probing) and the machine works in the part's "
          "coordinate system. The angle (SPC) applies to manual mode and/or program execution.")),
      I("rot3d", T("La fenêtre 3D ROT.", "The 3D ROT window."), largeur=W * 0.6)]
S += L([T("Avec le PLC EazySmartNC (chapitre 13.4), le jog et la manivelle suivent l'angle de la pièce en Mode manuel.",
          "With the EazySmartNC PLC (chapter 13.4), jog and handwheel follow the part angle in Manual mode."),
        T("Une icône devant l'origine active montre l'état : origine droite, origine tournée, ou tournée avec jog/manivelle "
          "tourné. L'angle s'affiche en orange (ROT x,xxxx°).",
          "An icon in front of the active datum shows the state: straight datum, rotated datum, or rotated with jog/handwheel "
          "rotated. The angle is shown in orange (ROT x.xxxx°).")])

# ───────────────────────────── 4. MDI ─────────────────────────────
S += h1(T("4. MDI", "4. MDI"))
S += [I("mdi", T("La page MDI : l'éditeur au milieu, les messages CNC12 dessous.", "The MDI page: editor in the middle, CNC12 messages below.")),
      P(T("On tape des lignes de G-code ; Départ cycle exécute la ligne du curseur, puis le curseur passe à la suivante. "
          "Clic ou flèches ↑/↓ pour choisir la ligne. Le programme MDI (mdi.nc) est gardé à la fermeture.",
          "Type G-code lines; Cycle Start runs the line under the cursor, then the cursor moves to the next one. "
          "Click or ↑/↓ arrows to choose the line. The MDI program (mdi.nc) is kept on closing.")),
      P(T("Les softkeys insèrent les mots courants : G0 rapide, G1 droite, G2/G3 arc R, S M broche, T M6 outil, G54… origine, "
          "ligne ↑/↓ et Supprimer ligne. Les messages de CNC12 s'affichent dans le cadre du bas, comme en Mode manuel.",
          "The softkeys insert common words: G0 rapid, G1 line, G2/G3 arc R, S M spindle, T M6 tool, G54… datum, "
          "line ↑/↓ and Delete line. CNC12 messages appear in the bottom frame, as in Manual mode."))]
S += [astuce(T("Avec le PLC EazySmartNC, la broche lancée en MDI reste en marche entre deux lignes.",
               "With the EazySmartNC PLC, a spindle started in MDI keeps running between two lines."))]

# ───────────────────────────── 5. Exécution ─────────────────────────────
S += h1(T("5. Exécution de programme", "5. Program execution"))
S += [I("execution", T("Page Exécution : position, outil, avancement, liste des blocs et vue 3D en direct.",
                       "Execution page: position, tool, progress, block list and live 3D view.")),
      tab([(T("Charger programme", "Load program"), T("Choisir un programme .enc (EazySmartNC) ou .nc.", "Choose a .enc (EazySmartNC) or .nc program.")),
           (T("Blocs / G-code", "Blocks / G-code"), T("Affiche la liste des blocs ou le G-code.", "Shows the block list or the G-code.")),
           (T("Agrandir 3D", "Enlarge 3D"), T("Vue 3D en grand.", "Large 3D view.")),
           (T("Messages CNC12", "CNC12 messages"), T("Les messages de CNC12.", "CNC12 messages.")),
           (T("Exécuter ce bloc", "Run this block"), T("Exécute seulement le bloc choisi.", "Runs only the selected block.")),
           (T("Exécuter à partir du bloc", "Run from block"), T("Reprend le programme au bloc choisi (outil, broche et approche refaits).",
                                                            "Restarts the program at the selected block (tool, spindle and approach redone).")),
           (T("Tableau outil", "Tool table"), T("Le tableau des outils.", "The tool table.")),
           (T("Chercher ligne", "Find line"), T("Va à un numéro de ligne du G-code.", "Goes to a G-code line number."))], col1=46 * mm),
      P(T("Le cadre Sommaire liste les titres de chapitre du programme : double-clic sur un titre pour relancer tout le chapitre. "
          "Le temps écoulé et restant est estimé.",
          "The Summary frame lists the program's chapter titles: double-click a title to restart the whole chapter. "
          "Elapsed and remaining time are estimated."))]
S += [attention(T("Le Départ cycle part du VCP, de la touche du pupitre ou de CNC12. Avec le PLC EazySmartNC, il est protégé : "
                  "il ne part pas tant qu'EazySmartNC n'a pas donné son feu vert.",
                  "Cycle Start comes from the VCP, the panel key or CNC12. With the EazySmartNC PLC it is protected: "
                  "it does not start until EazySmartNC has given its go-ahead."))]

# ───────────────────────────── 6. Outils ─────────────────────────────
S += h1(T("6. Le tableau des outils", "6. The tool table"))
S += [I("outils", T("Tableau des outils : le magasin à gauche, les données de l'outil choisi à droite.",
                    "Tool table: the magazine on the left, the data of the selected tool on the right.")),
      P(T("Le tableau d'EazySmartNC garde le type et la géométrie de chaque outil ; la longueur (H) vient de CNC12. "
          "Les boutons du haut filtrent par type : fraise 2T, fraise 4T, torique, boule, conique, foret, alésoir, taraud, fraise à fileter, autre.",
          "EazySmartNC's table keeps the type and geometry of each tool; the length (H) comes from CNC12. "
          "The buttons at the top filter by type: 2-flute mill, 4-flute mill, bull nose, ball, taper, drill, reamer, tap, thread mill, other.")),
      tab([(T("Identification", "Identification"), T("N° (T), nom, type.", "No. (T), name, type.")),
           (T("Cotes maîtresses", "Main dimensions"), T("Longueur totale, rayon R.", "Overall length, radius R.")),
           (T("Cotes dérivées", "Derived dimensions"), T("Longueur sous pince, utile, de coupe, rayon de queue, de bec, d'épaulement.",
                                                        "Stick-out, usable length, flute length, shank radius, corner radius, shoulder radius.")),
           (T("Géométrie spécifique", "Specific geometry"), T("Angle de rampe, nombre de dents (Z), angle de pointe, pas…",
                                                             "Ramp angle, number of teeth (Z), point angle, pitch…")),
           (T("Usure", "Wear"), T("DL (delta longueur) et DR (delta rayon).", "DL (length delta) and DR (radius delta)."))], col1=40 * mm),
      P(T("Softkeys : Synchroniser CNC12 (relit les longueurs), Envoyer tout à CNC12, Éditer, Nouveau, Supprimer, Sauvegarder. "
          "« Forme depuis STL » donne la silhouette 3D de l'outil à partir d'un fichier STL.",
          "Softkeys: Sync CNC12 (reads the lengths back), Send all to CNC12, Edit, New, Delete, Save. "
          "“Shape from STL” gives the tool's 3D outline from an STL file."))]
S += [astuce(T("Cochez « coupe au centre » pour les fraises qui plongent : les autres sont palpées décalées sur une dent "
               "(macro M6) et les cycles les font descendre en rampe.",
               "Tick “centre cutting” for mills that can plunge: the others are probed offset on one tooth "
               "(M6 macro) and the cycles ramp them down."))]

# ───────────────────────────── 7. Fichiers ─────────────────────────────
S += h1(T("7. Le gestionnaire de fichiers", "7. The file manager"))
S += [I("fichiers", T("Gestionnaire de fichiers : dossiers à gauche, fichiers à droite, aperçu en dessous.",
                      "File manager: folders on the left, files on the right, preview below.")),
      P(T("Comme sur une TNC : arborescence, liste des fichiers avec type, taille et date, et un aperçu de la pièce (vue de dessus) "
          "pour les programmes. Chaque pièce a son dossier : le programme .enc, le G-code .nc, les contours .cnt, les points .pnt, "
          "les plans DXF/PDF et les modèles STEP/STL.",
          "As on a TNC: folder tree, file list with type, size and date, and a part preview (top view) for programs. "
          "Each part has its own folder: the .enc program, the .nc G-code, the .cnt contours, the .pnt points, "
          "the DXF/PDF drawings and the STEP/STL models.")),
      tab([(T("Derniers fichiers", "Last files"), T("Les fichiers ouverts récemment.", "Recently opened files.")),
           (T("Page haut / bas", "Page up / down"), T("Défilement.", "Scrolling.")),
           (T("Effacer, Copier, Marquer, Copier vers…", "Delete, Copy, Mark, Copy to…"), T("Gestion des fichiers (Marquer = sélection multiple).",
                                                                                         "File handling (Mark = multiple selection).")),
           (T("G1 → G0 Fusion", "G1 → G0 Fusion"), T("Repasse en G0 les rapides qu'une licence Fusion perso écrit en G1.",
                                                     "Turns back into G0 the rapids that a Fusion personal licence writes as G1.")),
           (T("Sélect. type", "Select type"), T("Filtre par extension.", "Filters by extension.")),
           (T("Nouveau fichier / dossier", "New file / folder"), T("Crée un programme ou un dossier.", "Creates a program or a folder.")),
           (T("Renommer, Ouvrir", "Rename, Open"), T("Ouvrir charge le fichier dans la bonne page (programme, contour, DXF…).",
                                                    "Open loads the file in the right page (program, contour, DXF…)."))], col1=52 * mm)]

# ───────────────────────────── 8. Programme ─────────────────────────────
S += h1(T("8. Programmer une pièce", "8. Programming a part"))
S += [P(T("Un programme EazySmartNC (.enc) est une liste de blocs, comme une gamme d'usinage : le BLK FORM (le brut), puis "
          "une opération par bloc. À gauche la liste des blocs, au milieu le formulaire du bloc choisi, à droite l'aide "
          "(dessin du paramètre sur lequel on est) ou la vue 3D.",
          "An EazySmartNC program (.enc) is a list of blocks, like a process sheet: the BLK FORM (the stock), then one "
          "operation per block. On the left the block list, in the middle the form of the selected block, on the right the help "
          "(drawing of the current parameter) or the 3D view."))]
S += h2(T("8.1 Le BLK FORM (brut et origine)", "8.1 The BLK FORM (stock and datum)"))
S += [I("blk_dimensions", T("BLK FORM, onglet Dimensions : taille du brut et position de l'origine.",
                            "BLK FORM, Dimensions tab: stock size and datum position.")),
      L([T("<b>Dimensions</b> : brut en X, Y, Z et point d'origine pièce (coin, centre, dessus…).",
           "<b>Dimensions</b>: stock in X, Y, Z and part datum point (corner, centre, top…)."),
         T("<b>Paramètres</b> : Z approche, saut de bride, Z de liaison, retour Z en fin de programme — repris de Configuration → Programmes "
           "à la création, modifiables pour ce programme.",
           "<b>Parameters</b>: approach Z, clearance height, link Z, Z return at end of program — taken from Configuration → Programs "
           "when created, editable for this program."),
         T("<b>Modèle 3D</b> : un STEP ou STL de la pièce, posé sur le brut (chapitre 11). Le brut et l'origine sont alors figés par le modèle.",
           "<b>3D model</b>: a STEP or STL of the part, placed on the stock (chapter 11). Stock and datum are then fixed by the model.")]),
      I("blk_parametres", T("BLK FORM, onglet Paramètres.", "BLK FORM, Parameters tab."))]
S += h2(T("8.2 Ajouter un bloc : les familles de cycles", "8.2 Adding a block: the cycle families"))
S += [P(T("Softkey <b>Cycles</b> : la barre des familles s'affiche. Chaque famille ouvre ses cycles.",
          "<b>Cycles</b> softkey: the family bar appears. Each family opens its cycles.")),
      I("familles", T("La barre des familles.", "The family bar.")),
      tab([(T("Poche / Tenon", "Pocket / Stud"), T("Poche rect., Poche circ., Fraisage de trou, Surfaçage, Rainure, Rainure circ., Tenon rect.",
                                                   "Rect. pocket, Circ. pocket, Hole milling, Facing, Slot, Circ. slot, Rect. stud.")),
           (T("Perçage", "Drilling"), T("Pointage, Perçage (avec débourrage), Alésage.", "Centre drilling, Drilling (with peck), Reaming.")),
           (T("Filetage", "Threading"), T("Taraudage, Filetage intérieur et extérieur à la fraise à fileter.",
                                         "Tapping, Internal and external thread milling.")),
           (T("Contour", "Contour"), T("Contour, Détourage, Poche contour (avec îlots).", "Contour, Profiling, Contour pocket (with islands).")),
           (T("Usinage 3D", "3D machining"), T("Ébauche 3D, Contournage 3D, Finitions Z constant, balayage, escargot, mixte.",
                                               "3D roughing, 3D contouring, Z-level, raster, spiral and mixed finishing.")),
           (T("Insérer .nc", "Insert .nc"), T("Insère un G-code fait ailleurs (Fusion, autre FAO, à la main).",
                                               "Inserts G-code made elsewhere (Fusion, other CAM, by hand).")),
           (T("Titre", "Title"), T("Titre de chapitre pour ranger la gamme.", "Chapter title to organise the process."))],
          col1=34 * mm),
      I("famille_fraisage", T("Famille Poche / Tenon.", "Pocket / Stud family.")),
      I("famille_percage", T("Famille Perçage.", "Drilling family.")),
      I("famille_filetage", T("Famille Filetage.", "Threading family.")),
      I("famille_contours", T("Famille Contour.", "Contour family.")),
      I("famille_3d", T("Famille Usinage 3D.", "3D machining family."))]
S += h2(T("8.3 Le formulaire d'un bloc", "8.3 The block form"))
S += [P(T("Chaque cycle a les mêmes onglets, comme les formulaires smarT.NC :",
          "Every cycle has the same tabs, like smarT.NC forms:")),
      tab([(T("Sommaire", "Summary"), T("Tout l'essentiel sur une page : outil, S, avances, cotes, profondeurs, opérations, positions. "
                                         "C'est là qu'on programme ; les autres onglets servent aux réglages fins.",
                                         "Everything essential on one page: tool, S, feeds, dimensions, depths, operations, positions. "
                                         "This is where you program; the other tabs are for fine settings.")),
           ("Tool", T("Outil, vitesse et avances détaillés (S en tr/min ou Vc, F en mm/min, mm/tour ou mm/dent).",
                      "Detailed tool, speed and feeds (S in rpm or Vc, F in mm/min, mm/rev or mm/tooth).")),
           (T("PM (paramètres machine)", "PM (machining parameters)"), T("Les paramètres d'usinage du cycle : mode de plongée, recouvrement, "
                                                                         "approche, finition…",
                                                                         "The cycle's machining parameters: plunge mode, stepover, approach, finishing…")),
           ("Position", T("Les positions : point seul, liste, ligne, grille, cercle, ou fichier de points .pnt.",
                          "Positions: single point, list, line, grid, circle, or .pnt point file.")),
           (T("Données globales", "Global data"), T("Z approche, saut de bride, avance de positionnement : reprises du programme, modifiables pour ce bloc.",
                                                    "Approach Z, clearance height, positioning feed: taken from the program, editable for this block."))],
          col1=40 * mm),
      P(T("Les trois lignes d'avance du Sommaire, avec leur icône : <b>avance de plongée</b> (descente), <b>avance pendulaire / rampe</b>, "
          "<b>avance de travail</b>. « F-rapide » veut dire descente en G0 jusqu'au Z approche.",
          "The three feed lines in the Summary, with their icon: <b>plunge feed</b> (down), <b>ramp feed</b>, "
          "<b>cutting feed</b>. “F-rapide” means G0 down to the approach Z.")),
      P(T("Le champ <b>Annotation</b>, en haut de chaque bloc, est une note libre (bridage, outil à vérifier…) : elle sort en commentaire "
          "dans le G-code.",
          "The <b>Annotation</b> field at the top of each block is a free note (clamping, tool to check…): it is output as a comment "
          "in the G-code.")),
      P(T("Les boutons <b>Opérations</b> choisissent Ébauche + finition, Ébauche seule ou Finition seule. Le pavé <b>7 8 9 / 4 5 6 / 1 2 3</b> "
          "choisit le point de référence (5 = centre, 7 9 1 3 = un coin) ou le côté d'approche.",
          "The <b>Operations</b> buttons choose Roughing + finishing, Roughing only or Finishing only. The <b>7 8 9 / 4 5 6 / 1 2 3</b> pad "
          "chooses the reference point (5 = centre, 7 9 1 3 = a corner) or the approach side."))]

# ───────────────────────────── 9. Les cycles ─────────────────────────────
S += h1(T("9. Les cycles d'usinage", "9. The machining cycles"))
S += [P(T("Pour chaque cycle : son rôle, ses paramètres du Sommaire et ce qu'on règle dans son onglet PM. Les cotes sont en mm "
          "(ou en pouces si choisi dans Configuration → Unités). Les profondeurs sont négatives, depuis le Z départ.",
          "For each cycle: its purpose, its Summary parameters and what is set in its PM tab. Dimensions are in mm "
          "(or inches if chosen in Configuration → Units). Depths are negative, from the start Z."))]

COMMUNS = [("T", T("Numéro ou nom de l'outil du tableau. Le nom s'affiche à côté.", "Tool number or name from the table. The name shows next to it.")),
           ("S", T("Vitesse de broche (tr/min ou Vc).", "Spindle speed (rpm or Vc).")),
           (T("Avances", "Feeds"), T("Plongée, rampe, travail (mm/min, mm/tr ou mm/dent).", "Plunge, ramp, cutting (mm/min, mm/rev or mm/tooth)."))]
POS = (T("Positions X·Y·Z départ", "Positions X·Y·Z start"), T("Jusqu'à 3 positions dans le Sommaire ; plus (ligne, grille, cercle, fichier .pnt) "
                                                               "dans l'onglet Position. Z départ = dessus de la matière à cet endroit.",
                                                               "Up to 3 positions in the Summary; more (line, grid, circle, .pnt file) "
                                                               "in the Position tab. Start Z = top of the material at that spot."))
SUREP = (T("Surep. lat. / prof.", "Lat. / depth allowance"), T("Surépaisseur laissée par l'ébauche pour la finition.", "Stock left by roughing for finishing."))
OPS = (T("Opérations", "Operations"), T("Ébauche + finition, Ébauche, ou Finition.", "Roughing + finishing, Roughing, or Finishing."))


def cycle(titre, role, rows, imgs, pm=None, note=None):
    out = h2(titre) + [P(role), tab(COMMUNS + rows, col1=40 * mm, entete=(T("Paramètre", "Parameter"), T("Signification", "Meaning")))]
    if pm: out += [P("<b>" + T("Onglet PM", "PM tab") + "</b> : " + pm)]
    if note: out += [astuce(note)]
    for b, leg in imgs: out += [I(b, leg, largeur=W * 0.72, hmax=120 * mm)]
    return out


S += cycle(T("9.1 Surfaçage", "9.1 Facing"),
           T("Surface le dessus du brut avec une fraise à surfacer, en passes parallèles.", "Faces the top of the stock with a face mill, in parallel passes."),
           [(T("1er côté ± / 2e côté ±", "1st side ± / 2nd side ±"), T("Longueur et largeur à surfacer depuis la position (le signe donne le sens).",
                                                                   "Length and width to face from the position (the sign gives the direction).")),
            (T("Rayon angle", "Corner radius"), T("Rayon des coins (0 = vif).", "Corner radius (0 = sharp).")),
            (T("Profondeur / Passe", "Depth / Pass"), T("Profondeur totale et profondeur par passe.", "Total depth and depth per pass.")),
            SUREP, OPS, POS],
           [("surfacage_sommaire", T("Surfaçage, Sommaire.", "Facing, Summary.")),
            ("surfacage_pm", T("Surfaçage, onglet PM.", "Facing, PM tab."))],
           pm=T("stratégie (aller-retour, un sens), recouvrement en % du Ø, dépassement hors matière, approche.",
                "strategy (zigzag, one way), stepover in % of Ø, overrun outside the material, approach."))
S += [I("surfacage_tool", T("Onglet Tool : S en tr/min ou Vc, avances en mm/min, mm/tr ou mm/dent.",
                            "Tool tab: S in rpm or Vc, feeds in mm/min, mm/rev or mm/tooth."), largeur=W * 0.72, hmax=110 * mm),
      I("surfacage_position", T("Onglet Position : motif de points.", "Position tab: point pattern."), largeur=W * 0.72, hmax=110 * mm),
      I("surfacage_globales", T("Onglet Données globales.", "Global data tab."), largeur=W * 0.72, hmax=110 * mm)]

S += cycle(T("9.2 Poche rectangulaire", "9.2 Rectangular pocket"),
           T("Évide une poche rectangulaire, avec ou sans rayon d'angle, tournée ou non.", "Clears a rectangular pocket, with or without corner radius, rotated or not."),
           [(T("Longueur / Largeur", "Length / Width"), T("Cotes de la poche.", "Pocket dimensions.")),
            (T("Rayon angle", "Corner radius"), T("Rayon des coins de la poche (≥ rayon outil pour un angle propre).",
                                                  "Pocket corner radius (≥ tool radius for a clean corner).")),
            (T("Profondeur / Passe", "Depth / Pass"), T("Profondeur finale et profondeur par passe.", "Final depth and depth per pass.")),
            SUREP, OPS,
            (T("Pos. angulaire", "Angular position"), T("Rotation de la poche en degrés.", "Pocket rotation in degrees.")),
            (T("Point de réf.", "Reference point"), T("5 = centre de la poche, 7 9 1 3 = un coin.", "5 = pocket centre, 7 9 1 3 = a corner.")), POS],
           [("pocherect_sommaire", T("Poche rectangulaire, Sommaire.", "Rectangular pocket, Summary.")),
            ("pocherect_pm", T("Poche rectangulaire, onglet PM.", "Rectangular pocket, PM tab."))],
           pm=T("mode de plongée (droite, rampe, hélicoïdale), mode de fraisage (avalant / opposition), recouvrement, passe de finition, "
                "surépaisseur de finition du fond.",
                "plunge mode (straight, ramp, helical), milling direction (climb / conventional), stepover, finishing pass, floor finishing allowance."))

S += cycle(T("9.3 Poche circulaire", "9.3 Circular pocket"),
           T("Évide une poche ronde.", "Clears a round pocket."),
           [(T("Diamètre", "Diameter"), T("Diamètre de la poche.", "Pocket diameter.")),
            (T("Profondeur / Passe", "Depth / Pass"), T("Profondeur finale et par passe.", "Final depth and per pass.")), SUREP, OPS, POS],
           [("pochecirc_sommaire", T("Poche circulaire, Sommaire.", "Circular pocket, Summary.")),
            ("pochecirc_pm", T("Poche circulaire, onglet PM.", "Circular pocket, PM tab."))],
           pm=T("comme la poche rectangulaire (plongée, mode de fraisage, recouvrement, finition).",
                "as the rectangular pocket (plunge, milling direction, stepover, finishing)."))

S += cycle(T("9.4 Fraisage de trou", "9.4 Hole milling"),
           T("Fait un trou en interpolation hélicoïdale, au diamètre fini, sans foret.", "Mills a hole by helical interpolation, to the finished diameter, without a drill."),
           [(T("Ø fini", "Finished Ø"), T("Diamètre du trou.", "Hole diameter.")),
            (T("Profondeur", "Depth"), T("Profondeur du trou.", "Hole depth.")),
            (T("Pas hélico", "Helix pitch"), T("Descente par tour d'hélice.", "Down-feed per helix turn.")), POS],
           [("fraisagetrou_sommaire", T("Fraisage de trou, Sommaire : l'aperçu des positions est en bas.",
                                        "Hole milling, Summary: the position preview is at the bottom.")),
            ("fraisagetrou_pm", T("Fraisage de trou, onglet PM.", "Hole milling, PM tab."))],
           pm=T("pré-perçage, ébauche et finition, sens.", "pre-drilled hole, roughing and finishing, direction."))

S += cycle(T("9.5 Rainure droite", "9.5 Straight slot"),
           T("Usine une rainure oblongue, fermée ou ouverte d'un ou deux côtés.", "Mills an oblong slot, closed or open on one or both sides."),
           [(T("Longueur / Largeur", "Length / Width"), T("Cotes de la rainure.", "Slot dimensions.")),
            (T("Profondeur / Passe", "Depth / Pass"), T("Profondeur finale et par passe.", "Final depth and per pass.")), SUREP, OPS,
            (T("Pos. angulaire", "Angular position"), T("Angle de la rainure.", "Slot angle.")),
            (T("Rainure", "Slot"), T("Fermée, Ouverte 1 côté, Ouverte 2 côtés.", "Closed, Open 1 side, Open 2 sides.")),
            (T("Point de réf.", "Reference point"), T("1 = bout gauche, 3 = milieu, 5 = bout droit.", "1 = left end, 3 = middle, 5 = right end.")), POS],
           [("rainure_sommaire", T("Rainure, Sommaire.", "Slot, Summary.")),
            ("rainure_pm", T("Rainure, onglet PM.", "Slot, PM tab."))],
           pm=T("plongée pendulaire ou hélicoïdale, mode de fraisage, finition.", "reciprocating or helical plunge, milling direction, finishing."))

S += cycle(T("9.6 Rainure circulaire", "9.6 Circular slot"),
           T("Usine une rainure en arc de cercle, ou plusieurs réparties sur un cercle.", "Mills an arc-shaped slot, or several spread on a circle."),
           [(T("Ø primitif", "Pitch Ø"), T("Diamètre du cercle de la rainure.", "Diameter of the slot's circle.")),
            (T("Largeur", "Width"), T("Largeur de la rainure.", "Slot width.")),
            (T("Profondeur / Passe", "Depth / Pass"), T("Profondeur finale et par passe.", "Final depth and per pass.")), SUREP, OPS,
            (T("Angle départ / Ouverture", "Start angle / Opening"), T("Où commence l'arc et son angle.", "Where the arc starts and its angle.")),
            (T("Point de réf.", "Reference point"), T("0 = centre, 1 = départ, 2 = milieu, 3 = fin.", "0 = centre, 1 = start, 2 = middle, 3 = end.")),
            (T("Nombre", "Number"), T("Nombre de rainures sur le cercle.", "Number of slots on the circle.")), POS],
           [("rainurecirc_sommaire", T("Rainure circulaire, Sommaire.", "Circular slot, Summary."))])

S += cycle(T("9.7 Tenon rectangulaire", "9.7 Rectangular stud"),
           T("Usine un tenon (un îlot) en enlevant la matière autour, depuis un brut donné.", "Mills a stud (a boss) by removing the material around it, from a given stock."),
           [(T("Long. / Larg. tenon", "Stud length / width"), T("Cotes finies du tenon.", "Finished stud dimensions.")),
            (T("Rayon angle", "Corner radius"), T("Rayon ou chanfrein des angles (bouton Rayon / Chanfrein).", "Radius or chamfer at the corners (Radius / Chamfer button).")),
            (T("Profondeur / Passe", "Depth / Pass"), T("Hauteur du tenon et profondeur par passe.", "Stud height and depth per pass.")), SUREP, OPS,
            (T("Point de réf.", "Reference point"), T("5 = centre du tenon, 7 9 1 3 = un coin.", "5 = stud centre, 7 9 1 3 = a corner.")),
            (T("Brut", "Stock"), T("Taille du brut autour du tenon : sert à calculer les passes.", "Stock size around the stud: used to compute the passes.")),
            (T("Approche", "Approach"), T("Côté par où l'outil arrive (pavé 1–9).", "Side the tool comes in from (1–9 pad).")), POS],
           [("tenon_sommaire", T("Tenon rectangulaire, Sommaire.", "Rectangular stud, Summary.")),
            ("tenon_pm", T("Tenon rectangulaire, onglet PM.", "Rectangular stud, PM tab."))],
           note=T("Le numéro de position du tenon et de la poche met à jour le dessin et le sommaire du bloc tout de suite.",
                  "The position number of the stud and the pocket updates the drawing and the block summary at once."))

S += cycle(T("9.8 Pointage, perçage, alésage", "9.8 Centre drilling, drilling, reaming"),
           T("Pointage au foret à pointer, perçage avec ou sans débourrage, alésage à l'alésoir.",
             "Spot drilling with a spot drill, drilling with or without pecking, reaming."),
           [(T("Profondeur", "Depth"), T("Profondeur du trou (pointe ou partie cylindrique selon le réglage PM).", "Hole depth (tip or full diameter as set in PM).")),
            (T("Prof. de passe", "Peck depth"), T("0 = d'un coup ; sinon débourrage à chaque passe.", "0 = in one go; otherwise pecking at each pass.")), POS],
           [("percage_sommaire", T("Perçage, Sommaire.", "Drilling, Summary.")),
            ("percage_pm", T("Perçage, onglet PM.", "Drilling, PM tab."))],
           pm=T("débourrage complet ou brise-copeaux, temporisation en fond, retrait.", "full retract or chip break, dwell at the bottom, retract."))

S += cycle(T("9.9 Taraudage", "9.9 Tapping"),
           T("Taraudage rigide ou avec porte-taraud. L'avance est calculée : F = pas × S.", "Rigid or floating tapping. The feed is calculated: F = pitch × S."),
           [(T("Profondeur", "Depth"), T("Profondeur taraudée.", "Tapped depth.")),
            (T("Taraud", "Tap"), T("Norme (ISO métrique gros / fin, UNC, UNF, BSP, NPT…) puis la taille : le pas se remplit.",
                                   "Standard (ISO metric coarse / fine, UNC, UNF, BSP, NPT…) then the size: the pitch fills in.")),
            (T("Pas / Pas à gauche", "Pitch / Left hand"), T("Pas du filet ; cocher pour un filet à gauche (M4).", "Thread pitch; tick for a left-hand thread (M4).")), POS],
           [("taraudage_sommaire", T("Taraudage, Sommaire.", "Tapping, Summary."))])

S += cycle(T("9.10 Filetage intérieur / extérieur à la fraise", "9.10 Internal / external thread milling"),
           T("Filetage à la fraise à fileter en interpolation hélicoïdale (comme les cycles TNC 262 et 267).",
             "Thread milling with a thread mill by helical interpolation (like TNC cycles 262 and 267)."),
           [(T("Ø nominal", "Nominal Ø"), T("Diamètre du filet.", "Thread diameter.")),
            (T("Profondeur", "Depth"), T("Longueur filetée.", "Threaded length.")),
            (T("Filetage / Pas", "Thread / Pitch"), T("Norme et taille ; pas à gauche si coché.", "Standard and size; left hand if ticked.")),
            (T("Filets fraise", "Cutter threads"), T("1 = fraise à un seul filet (fait le filet en tournant tout du long).",
                                                     "1 = single-thread cutter (makes the thread by turning all the way).")), POS],
           [("filetint_sommaire", T("Filetage intérieur, Sommaire.", "Internal thread milling, Summary.")),
            ("filetint_pm", T("Filetage intérieur, onglet PM.", "Internal thread milling, PM tab."))],
           pm=T("sens (avalant / opposition), nombre de passes radiales, approche.", "direction (climb / conventional), number of radial passes, approach."))

S += cycle(T("9.11 Contour", "9.11 Contour"),
           T("Suit un contour ouvert ou fermé (fichier .cnt), à gauche, à droite ou sur le trait.",
             "Follows an open or closed contour (.cnt file), on the left, on the right or on the line."),
           [(T("Opérations", "Operations"), T("Ébauche + finition, Ébauche, Finition.", "Roughing + finishing, Roughing, Finishing.")),
            (T("Z départ / Profondeur", "Start Z / Depth"), T("Surface et profondeur finale.", "Surface and final depth.")),
            (T("Prof. de passe", "Pass depth"), T("Profondeur par passe.", "Depth per pass.")),
            (T("Surép. latérale", "Lateral allowance"), T("Matière laissée pour la finition.", "Material left for finishing.")),
            (T("Mode fraisage", "Milling mode"), T("Avalant, Opposition, Aller-retour.", "Climb, Conventional, Zigzag.")),
            (T("Correction de rayon", "Radius compensation"), T("RL (à gauche), RR (à droite), R0 (sur le trait).", "RL (left), RR (right), R0 (on the line).")),
            (T("Mode d'approche", "Approach mode"), T("Arc tangent, Droite tangente, Perpendiculaire ; rayon et angle d'approche.",
                                                     "Tangent arc, Tangent line, Perpendicular; approach radius and angle.")),
            (T("Dist. point auxiliaire", "Auxiliary point dist."), T("Distance du point de départ avant le contour.", "Distance of the start point before the contour."))],
           [("contour_sommaire", T("Contour, Sommaire.", "Contour, Summary.")),
            ("contour_pm", T("Contour, onglet PM : choix du fichier contour.", "Contour, PM tab: contour file choice."))])

S += cycle(T("9.12 Détourage", "9.12 Profiling"),
           T("Détoure une pièce autour d'un contour fermé, avec plusieurs passes latérales si besoin.",
             "Cuts a part out around a closed contour, with several side passes if needed."),
           [(T("Z départ / Profondeur / Passe", "Start Z / Depth / Pass"), T("Comme le Contour.", "As for Contour.")),
            (T("Mode / Correction / Approche", "Mode / Compensation / Approach"), T("Comme le Contour.", "As for Contour."))],
           [("detourage_sommaire", T("Détourage, Sommaire.", "Profiling, Summary.")),
            ("detourage_pm", T("Détourage, onglet PM.", "Profiling, PM tab."))])

S += cycle(T("9.13 Poche contour (avec îlots)", "9.13 Contour pocket (with islands)"),
           T("Évide une poche de forme quelconque, avec des îlots laissés debout. Une poche plus un ou plusieurs îlots = plusieurs fichiers .cnt.",
             "Clears a pocket of any shape, leaving islands standing. One pocket plus one or more islands = several .cnt files."),
           [OPS,
            (T("Z départ / Profondeur", "Start Z / Depth"), T("Surface et fond de la poche.", "Surface and pocket floor.")),
            (T("Prof. de passe", "Pass depth"), T("Profondeur par passe.", "Depth per pass.")),
            (T("Surép. latérale", "Lateral allowance"), T("Matière laissée pour la finition.", "Material left for finishing.")),
            (T("Mode fraisage", "Milling mode"), T("Avalant ou Opposition.", "Climb or Conventional.")),
            (T("Pré-évidement", "Pre-clearing"), T("Vide = poche simple ; sinon l'outil qui a déjà ébauché (ex. T18) : on ne reprend que les angles.",
                                                  "Empty = plain pocket; otherwise the tool that already roughed (e.g. T18): only the corners are re-machined."))],
           [("pochecontour_sommaire", T("Poche contour, Sommaire.", "Contour pocket, Summary.")),
            ("pochecontour_contours", T("Poche contour : la liste des contours (poche et îlots).", "Contour pocket: the contour list (pocket and islands).")),
            ("pochecontour_pm", T("Poche contour, onglet PM.", "Contour pocket, PM tab."))],
           pm=T("plongée (droite, rampe, hélice), recouvrement, stratégie de reprise (angles seulement, angles puis tour complet, tour complet).",
                "plunge (straight, ramp, helix), stepover, rest strategy (corners only, corners then full lap, full lap)."))

S += h2(T("9.14 Insertion d'un programme .nc", "9.14 Inserting a .nc program"))
S += [P(T("Insère tel quel un G-code fait ailleurs (Fusion, autre FAO, écrit à la main). Il doit avoir la même origine que le programme. "
          "« Convertir G1 → G0 au-dessus de Z » remet en rapide les mouvements qu'une licence Fusion perso écrit en G1.",
          "Inserts G-code made elsewhere (Fusion, other CAM, written by hand) as is. It must use the same datum as the program. "
          "“Convert G1 → G0 above Z” turns back into rapids the moves that a Fusion personal licence writes as G1.")),
      I("insertion_nc", T("Bloc Insertion .nc.", "Insert .nc block."), largeur=W * 0.72, hmax=110 * mm)]
S += h2(T("9.15 Titre de chapitre", "9.15 Chapter title"))
S += [P(T("Regroupe les blocs qui le suivent jusqu'au titre suivant. Double-clic sur le titre dans la liste pour replier ou déplier "
          "le chapitre. Il sort en commentaire dans le G-code, et la page Exécution s'en sert pour relancer tout un chapitre.",
          "Groups the blocks that follow it up to the next title. Double-click the title in the list to fold or unfold the chapter. "
          "It is output as a comment in the G-code, and the Execution page uses it to restart a whole chapter.")),
      I("titre", T("Bloc Titre.", "Title block."), largeur=W * 0.72, hmax=90 * mm)]

# ───────────────────────────── 10. Contours, points, DXF ─────────────────────────────
S += h1(T("10. Contours, points et DXF", "10. Contours, points and DXF"))
S += h2(T("10.1 Le champ contour d'un bloc", "10.1 A block's contour field"))
S += [P(T("Dans un cycle de contour, le champ contour propose : choisir un fichier .cnt, en créer un, l'éditer, ou le prendre dans un DXF.",
          "In a contour cycle, the contour field offers: choose a .cnt file, create one, edit it, or take it from a DXF.")),
      I("champ_contour_sk", T("Les softkeys du champ contour.", "The contour field softkeys."))]
S += h2(T("10.2 L'éditeur de contours (.cnt)", "10.2 The contour editor (.cnt)"))
S += [P(T("Programmation de contour libre comme sur une TNC (FK) : on enchaîne des éléments, le dessin se met à jour. "
          "Un élément peut rester indéterminé tant que les suivants le fixent.",
          "Free contour programming as on a TNC (FK): you chain elements, the drawing updates. An element may stay undetermined "
          "until the following ones fix it.")),
      I("editeur_contour", T("L'éditeur de contours.", "The contour editor.")),
      tab([("L", T("Droite vers un point (X, Y, ou angle et longueur).", "Line to a point (X, Y, or angle and length).")),
           ("CHF", T("Chanfrein entre deux éléments.", "Chamfer between two elements.")),
           ("RND", T("Arrondi entre deux éléments.", "Round between two elements.")),
           ("CC", T("Centre de cercle.", "Circle centre.")),
           ("C", T("Arc autour du dernier CC, jusqu'à un point.", "Arc around the last CC, to a point.")),
           ("CR", T("Arc par son rayon et son point d'arrivée (sens DR+ / DR−).", "Arc by its radius and end point (DR+ / DR− direction).")),
           ("CT", T("Arc tangent à l'élément précédent.", "Arc tangent to the previous element."))], col1=22 * mm),
      I("editeur_contour_cr", T("Saisie d'un arc CR.", "Entering a CR arc."))]
S += h2(T("10.3 Le convertisseur DXF", "10.3 The DXF converter"))
S += [P(T("Ouvre un plan DXF (mm ou pouces) : on clique les éléments pour former un contour, ou les cercles pour faire des points. "
          "Le résultat est enregistré en .cnt ou .pnt dans le dossier de la pièce.",
          "Opens a DXF drawing (mm or inches): click the elements to form a contour, or the circles to make points. "
          "The result is saved as .cnt or .pnt in the part folder.")),
      I("dxf", T("Le convertisseur DXF.", "The DXF converter."))]
S += h2(T("10.4 Positions et fichiers de points (.pnt)", "10.4 Positions and point files (.pnt)"))
S += [P(T("L'onglet Position et le champ points proposent des motifs : point, ligne, grille, cercle (trous répartis), ou un fichier .pnt "
          "(fait à la main ou pris dans un DXF).",
          "The Position tab and the points field offer patterns: point, line, grid, circle (bolt-hole circle), or a .pnt file "
          "(made by hand or taken from a DXF).")),
      I("champ_points_sk", T("Les softkeys du champ points.", "The points field softkeys.")),
      I("points_grille", T("Motif grille, vu en 3D.", "Grid pattern, seen in 3D."), largeur=W * 0.72, hmax=110 * mm),
      I("points_cercle", T("Motif cercle.", "Circle pattern."), largeur=W * 0.72, hmax=110 * mm)]

# ───────────────────────────── 11. Usinage 3D ─────────────────────────────
S += h1(T("11. Usinage 3D (STEP / STL)", "11. 3D machining (STEP / STL)"))
S += [P(T("EazySmartNC calcule l'ébauche et la finition d'une forme 3D à partir d'un modèle STEP ou STL. Le modèle se pose dans le BLK FORM ; "
          "chaque opération 3D est ensuite un bloc.",
          "EazySmartNC computes roughing and finishing of a 3D shape from a STEP or STL model. The model is placed in the BLK FORM; "
          "each 3D operation is then a block."))]
S += h2(T("11.1 Mise en place du modèle", "11.1 Placing the model"))
S += [I("mise_en_place_3d", T("Mise en place : orienter la pièce, choisir le dessus et l'origine.",
                              "Set-up: orient the part, choose the top and the datum.")),
      I("blk_3d_fige", T("BLK FORM figé par le modèle 3D.", "BLK FORM fixed by the 3D model."), largeur=W * 0.72, hmax=110 * mm)]
S += h2(T("11.2 Les opérations 3D", "11.2 The 3D operations"))
S += [tab([(T("Ébauche 3D", "3D roughing"), T("Enlève la matière par couches (Z constant), en laissant une surépaisseur. Les fonds plats sont trouvés et vidés entièrement.",
                                               "Removes material in layers (constant Z), leaving an allowance. Flat floors are found and fully cleared.")),
           (T("Contournage 3D", "3D contouring"), T("Contour pris sur une arête du STEP (bloc Contour).", "Contour taken from an edge of the STEP (Contour block).")),
           (T("Finition Z constant", "Z-level finishing"), T("Pour les parois raides.", "For steep walls.")),
           (T("Finition balayage", "Raster finishing"), T("Lignes parallèles, pour les dessus peu pentus.", "Parallel lines, for shallow tops.")),
           (T("Finition escargot", "Spiral finishing"), T("Balayage en spirale, de l'extérieur ou du centre.", "Spiral raster, from outside or from the centre.")),
           (T("Finition mixte", "Mixed finishing"), T("Z constant sur les parois et balayage ailleurs, selon l'angle de séparation.",
                                                     "Z-level on walls and raster elsewhere, according to the split angle."))], col1=40 * mm),
      P(T("Réglages communs : zone (clic en 3D : zone en vert, cavités exclues en rouge, ou toute la pièce), Z bas de l'usinage, outil, "
          "broche, avances, profondeur de passe ou pas, recouvrement, surépaisseur. « Avancé » donne les réglages fins (reprise de matière restante, "
          "angle des lignes, sens…).",
          "Common settings: zone (click in 3D: zone in green, cavities excluded in red, or the whole part), bottom Z, tool, "
          "spindle, feeds, pass depth or step, stepover, allowance. “Advanced” gives the fine settings (rest machining, "
          "line angle, direction…).")),
      I("ebauche3d", T("Ébauche 3D.", "3D roughing."), largeur=W * 0.72, hmax=120 * mm),
      I("finition3d", T("Finition balayage.", "Raster finishing."), largeur=W * 0.72, hmax=120 * mm),
      I("contournage3d", T("Contournage 3D.", "3D contouring."), largeur=W * 0.72, hmax=120 * mm)]

# ───────────────────────────── 12. Générer, simuler ─────────────────────────────
S += h1(T("12. Générer et simuler", "12. Generating and simulating"))
S += [P(T("Softkey <b>Générer</b> (page Programme) : EazySmartNC écrit le G-code (.nc) à côté du .enc. "
          "La page Simulation montre l'enlèvement de matière bloc par bloc, ou ligne par ligne sur le G-code.",
          "<b>Generate</b> softkey (Program page): EazySmartNC writes the G-code (.nc) next to the .enc. "
          "The Simulation page shows material removal block by block, or line by line on the G-code.")),
      I("simulation_blocs", T("Simulation par blocs.", "Simulation by blocks.")),
      I("simulation_gcode", T("Simulation sur le G-code.", "Simulation on the G-code."))]
S += h2(T("12.1 Les alertes de la simulation", "12.1 Simulation warnings"))
S += L([T("<b>Courses</b> : le programme sort des courses machine réglées dans Configuration → Machine.",
          "<b>Travel</b>: the program goes beyond the machine travel set in Configuration → Machine."),
        T("<b>Avance trop rapide</b> : une ligne demande plus que la vitesse maxi (Max Rate) des axes dans CNC12. "
          "Les 3 premières lignes sont citées avec leur avance ; CNC12 les ferait de toute façon plus lentement.",
          "<b>Feed too fast</b>: a line asks for more than the axes' maximum rate (Max Rate) in CNC12. "
          "The first 3 lines are listed with their feed; CNC12 would run them slower anyway."),
        T("<b>Collision</b> du porte-outil ou des brides, et mouvements rapides dans la matière.",
          "<b>Collision</b> of the holder or the clamps, and rapid moves in the material.")])

# ───────────────────────────── 13. Configuration ─────────────────────────────
S += h1(T("13. Configuration", "13. Configuration"))
S += [P(T("Les réglages sont rangés par onglets à gauche. Ils sont enregistrés tout de suite sur ce PC.",
          "Settings are grouped in tabs on the left. They are saved at once on this PC."))]
S += h2(T("13.1 Machine", "13.1 Machine"))
S += [I("config_machine", T("Machine : la machine en 3D.", "Machine: the machine in 3D.")),
      P(T("Cinq onglets décrivent la machine pour la simulation : courses (lues dans CNC12), table, broche et porte-outil, calage de la pièce.",
          "Five tabs describe the machine for simulation: travel (read from CNC12), table, spindle and holder, part set-up.")),
      I("machine_courses", T("Courses.", "Travel."), largeur=W * 0.8),
      I("machine_table", T("Table.", "Table."), largeur=W * 0.8),
      I("machine_broche", T("Broche.", "Spindle."), largeur=W * 0.8),
      I("machine_calage", T("Calage.", "Set-up."), largeur=W * 0.8)]
S += h2(T("13.2 Langue et affichage", "13.2 Language and display"))
S += [P(T("Langue : français ou anglais (s'applique au prochain démarrage). Affichage : mode clair/sombre, tailles, couleurs de la 3D.",
          "Language: French or English (applies at the next start). Display: light/dark mode, sizes, 3D colours.")),
      I("config_langue", T("Langue.", "Language.")), I("config_affichage", T("Affichage.", "Display."))]
S += h2(T("13.3 Liaison CNC12", "13.3 CNC12 link"))
S += [I("config_liaison", T("Liaison CNC12.", "CNC12 link.")),
      L([T("<b>Dossier de CNC12</b> : Automatique (dossier de CNC12 lancé, sinon C:\\cncm, C:\\cncr, C:\\cnct) ou un dossier choisi avec Parcourir. "
           "C'est ce qui permet d'utiliser CNC12 Router (cncr.exe).",
           "<b>CNC12 folder</b>: Automatic (folder of the running CNC12, otherwise C:\\cncm, C:\\cncr, C:\\cnct) or a folder chosen with Browse. "
           "This is what lets you use CNC12 Router (cncr.exe)."),
         T("<b>Lancement de CNC12</b> au démarrage, et l'état de la liaison.", "<b>Starting CNC12</b> at start-up, and the link state."),
         T("<b>PLC EazySmartNC</b> : la fenêtre d'installation (13.4).", "<b>EazySmartNC PLC</b>: the install window (13.4).")]),
      I("config_liaison_router", T("Avec CNC12 Router : le dossier C:\\cncr est reconnu.", "With CNC12 Router: the C:\\cncr folder is recognised."))]
S += h2(T("13.4 Le PLC EazySmartNC", "13.4 The EazySmartNC PLC"))
S += [P(T("Facultatif. C'est le PLC d'origine de CNC12 avec quelques fonctions en plus, à cocher : jog et manivelle en 3D ROT, "
          "départ cycle protégé, arrêt de la manivelle pendant un programme, broche gardée entre deux lignes MDI. "
          "L'installeur garde une copie du PLC d'origine ; on peut le remettre à tout moment.",
          "Optional. It is the original CNC12 PLC with a few extra functions you can tick: jog and handwheel in 3D ROT, "
          "protected cycle start, handwheel stop during a program, spindle kept between two MDI lines. "
          "The installer keeps a copy of the original PLC; you can put it back at any time.")),
      I("plc_fenetre", T("La fenêtre du PLC.", "The PLC window."), largeur=W * 0.6)]
S += [attention(T("Installer le PLC seulement CNC12 fermé et la carte allumée. Faites un rapport CNC12 avant. "
                  "Pour CNC12 Router, l'installation n'est pas encore proposée.",
                  "Install the PLC only with CNC12 closed and the board powered. Make a CNC12 report first. "
                  "For CNC12 Router, installation is not offered yet."))]
S += h2(T("13.5 Unités et dossiers", "13.5 Units and folders"))
S += [P(T("Unités : mm ou pouces pour la saisie, l'affichage et le G-code (G20/G21). Dossiers : où sont rangés les programmes, "
          "les contours, les outils.",
          "Units: mm or inches for input, display and G-code (G20/G21). Folders: where programs, contours and tools are stored.")),
      I("config_unites", T("Unités.", "Units.")), I("config_dossiers", T("Dossiers.", "Folders."))]
S += h2(T("13.6 Programmes : valeurs par défaut, position repos et macro M6", "13.6 Programs: defaults, park position and M6 macro"))
S += [I("config_programmes", T("Programmes : valeurs par défaut, Position repos, macro M6.", "Programs: defaults, park position, M6 macro.")),
      tab([(T("Z approche", "Approach Z"), T("Rapide jusque-là, puis descente en avance.", "Rapid down to here, then feed down.")),
           (T("Saut de bride", "Clearance height"), T("Absolu (cote pièce), Incrémental (au-dessus du Z départ de chaque bloc), ou Z max machine (G53 Z0).",
                                                       "Absolute (part height), Incremental (above each block's start Z), or machine Z max (G53 Z0).")),
           (T("Z de liaison", "Link Z"), T("Hauteur des déplacements entre deux positions d'un même bloc.", "Height of moves between two positions of one block.")),
           (T("Retour Z en fin de programme", "Z return at end"), T("Par exemple M25 (origine machine).", "For example M25 (machine home)."))], col1=44 * mm)]
S += [h3(T("Position repos", "Park position"))]
S += [P(T("X et Y machine (G53) de la position repos. Le bouton croix prend la position actuelle. Z monte toujours d'abord en haut (G53 Z0). "
          "Pour que la touche PARK de CNC12 fasse la même chose : paramètre machine 413 = 1 dans CNC12 (macro park.mac).",
          "Machine X and Y (G53) of the park position. The cross button takes the current position. Z always goes up first (G53 Z0). "
          "To make the CNC12 PARK key do the same: machine parameter 413 = 1 in CNC12 (park.mac macro)."))]
S += [h3(T("Changement d'outil M6 (palpeur d'outil, sans changeur)", "M6 tool change (tool probe, no tool changer)"))]
S += [P(T("Pour les machines avec un palpeur d'outil fixe (entrée et vitesses réglées dans le Wizard de CNC12) et sans changeur d'outil. Au M6 : "
          "arrêt broche et arrosage, la machine va à la position de changement, on met l'outil, Départ cycle, l'outil est palpé et sa longueur "
          "est écrite dans la table d'outils de CNC12.",
          "For machines with a fixed tool probe (input and speeds set in the CNC12 Wizard) and no tool changer. On M6: "
          "spindle and coolant stop, the machine goes to the change position, you put the tool in, Cycle Start, the tool is probed and its length "
          "is written into the CNC12 tool table."))]
S += L([T("<b>Position de changement</b> : X, Y et Z machine (G53). Z = 0 : l'outil reste en haut.", "<b>Change position</b>: machine X, Y and Z (G53). Z = 0: the tool stays up."),
        T("<b>Palpeur d'outil</b> : X, Y du palpeur et Z de départ du palpage (0 = part d'en haut). Le bouton croix prend la position actuelle.",
          "<b>Tool probe</b>: probe X, Y and probing start Z (0 = starts from the top). The cross button takes the current position."),
        T("« Demander si le même outil a déjà été palpé » : garder sa longueur ou palper à nouveau.",
          "“Ask if the same tool was already probed”: keep its length or probe again."),
        T("Les fraises sans coupe au centre (cochées dans le tableau outils) sont palpées décalées, sur une dent.",
          "Mills without centre cutting (ticked in the tool table) are probed offset, on one tooth."),
        T("<b>Installer la macro M6</b> écrit mfunc6.mac dans CNC12 (l'original est gardé) ; <b>Remettre la macro d'origine</b> le restaure.",
          "<b>Install the M6 macro</b> writes mfunc6.mac in CNC12 (the original is kept); <b>Restore the original macro</b> puts it back.")])
S += [attention(T("Vérifiez la position du palpeur à la main, en jog et lentement, avant le premier M6. "
                  "La macro refuse de s'installer si la position du palpeur n'est pas réglée.",
                  "Check the probe position by hand, jogging slowly, before the first M6. "
                  "The macro refuses to install if the probe position is not set."))]

# ───────────────────────────── 14. Disposition ─────────────────────────────
S += h1(T("14. Disposition des pages et VCP", "14. Page layout and VCP"))
S += [P(T("Configuration → Disposition permet de changer chaque page : déplacer et agrandir les cadres, ajouter des éléments "
          "(DRO, jogs, broche, messages…), changer les softkeys et créer ses propres VCP. Tout est expliqué dans le guide dédié "
          "« Pages, VCP et Configuration » fourni avec la version.",
          "Configuration → Layout lets you change each page: move and resize frames, add elements (DRO, jogs, spindle, messages…), "
          "change the softkeys and create your own VCPs. Everything is explained in the dedicated guide "
          "“Pages, VCP and Configuration” shipped with the release.")),
      I("config_disposition", T("Configuration → Disposition.", "Configuration → Layout.")),
      img(VCP + "c04.png", T("Mode modification : la grille et le panneau des éléments.", "Edit mode: the grid and the element panel.")),
      img(VCP + "c08.png", T("L'atelier VCP.", "The VCP workshop."))]

# ───────────────────────────── 15. Bonnes pratiques ─────────────────────────────
S += h1(T("15. Bonnes pratiques et sécurité", "15. Good practice and safety"))
S += N([T("Faites un rapport CNC12 avant d'installer, et après un problème : c'est la sauvegarde de votre machine.",
          "Make a CNC12 report before installing, and after a problem: it is your machine's backup."),
        T("Programmez dans le Sommaire ; les autres onglets sont pour les cas rares.", "Program in the Summary; the other tabs are for rare cases."),
        T("Générez puis simulez toujours. Lisez les alertes (courses, avance, collision).", "Always generate then simulate. Read the warnings (travel, feed, collision)."),
        T("Vérifiez l'origine et la longueur d'outil avant le premier Départ cycle.", "Check the datum and the tool length before the first Cycle Start."),
        T("Première pièce : avance réduite (correction à 25–50 %), main sur l'arrêt d'urgence ou le Feed Hold.",
          "First part: reduced feed (override at 25–50 %), hand on the E-stop or Feed Hold."),
        T("Arrêt d'urgence et sécurités toujours câblés en dur.", "E-stop and safety circuits always hardwired."),
        T("Avec CNC12 Router relié à la carte : arrêt d'urgence enfoncé et machine hors tension avant « Write Settings », "
          "et jamais deux CNC12 lancés en même temps.",
          "With CNC12 Router connected to the board: E-stop pressed and machine powered off before “Write Settings”, "
          "and never two CNC12 running at the same time.")])
S += h2(T("15.1 Aide et contact", "15.1 Help and contact"))
S += [P(T("Code source et versions : github.com/jbsabrinna-cpu/EazySmartNC. Questions et retours : le groupe Facebook "
          "« Centroid France », Messenger et les forums. N'hésitez pas à envoyer votre rapport CNC12 avec la description du problème.",
          "Source code and releases: github.com/jbsabrinna-cpu/EazySmartNC. Questions and feedback: the “Centroid France” Facebook group, "
          "Messenger and the forums. Feel free to send your CNC12 report with a description of the problem."))]
