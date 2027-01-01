{CURRENT}

# ─────────────────────────────────────────────────────────────────
#  EazyNC - Fichier de traduction
#  Format style Centroid CNC12 (.msg)
#
#  Codes ISO :
#    fr : Francais (langue de reference)
#    en : English
#  Pour ajouter d'autres langues, copier-coller une entree avec un
#  autre code ISO 2 caracteres.
# ─────────────────────────────────────────────────────────────────


# ═══════════════════════════════════════════════════════════════
#  MainWindow - barres de mode et softkeys principaux
# ═══════════════════════════════════════════════════════════════

[mainwindow.cpp.mode_manuel]
 fr: "MODE MANUEL"
 en: "MANUAL MODE"

[mainwindow.cpp.mode_programme]
 fr: "PROGRAMME"
 en: "PROGRAM"

[mainwindow.cpp.mode_execution]
 fr: "EXÉCUTION"
 en: "EXECUTION"

[mainwindow.cpp.mode_mdi]
 fr: "MDI"
 en: "MDI"

[mainwindow.cpp.mode_simulation]
 fr: "SIMULATION"
 en: "SIMULATION"

[mainwindow.cpp.mode_fichiers]
 fr: "FICHIERS"
 en: "FILES"

[mainwindow.cpp.lbl_no_program]
 fr: "Aucun programme"
 en: "No program"

# ── Softkeys simulation : groupe 1 (lecture) ────────────────────
[mainwindow.cpp.sk_play]
 fr: "▶ Lecture"
 en: "▶ Play"

[mainwindow.cpp.sk_pause]
 fr: "⏸ Pause"
 en: "⏸ Pause"

[mainwindow.cpp.sk_reset]
 fr: "↺ Reset"
 en: "↺ Reset"

[mainwindow.cpp.sk_goto]
 fr: "Aller à ligne"
 en: "Goto line"

[mainwindow.cpp.sk_fit_all]
 fr: "Tout voir"
 en: "Fit all"

[mainwindow.cpp.sk_zoom_plus]
 fr: "Zoom +"
 en: "Zoom +"

[mainwindow.cpp.sk_zoom_moins]
 fr: "Zoom -"
 en: "Zoom -"

[mainwindow.cpp.sk_brut]
 fr: "Brut"
 en: "Stock"

# ── Softkeys simulation : groupe 2 (affichage) ──────────────────
[mainwindow.cpp.sk_charger_enc]
 fr: "Charger .enc"
 en: "Load .enc"

[mainwindow.cpp.sk_charger_nc]
 fr: "Charger .nc"
 en: "Load .nc"

[mainwindow.cpp.sk_chemin_outil]
 fr: "Chemin outil"
 en: "Tool path"

[mainwindow.cpp.sk_rapides_g0]
 fr: "Rapides G0"
 en: "Rapids G0"

[mainwindow.cpp.sk_plan_2d_3d]
 fr: "Plan 2D/3D"
 en: "2D/3D view"

[mainwindow.cpp.sk_mesure]
 fr: "Mesure"
 en: "Measure"

[mainwindow.cpp.sk_effacer_mesure]
 fr: "Effacer mes."
 en: "Clear meas."

# ── Menu Langue ──────────────────────────────────────────────────
[mainwindow.cpp.menu_langue]
 fr: "Langue"
 en: "Language"

[mainwindow.cpp.menu_langue_fr]
 fr: "Français"
 en: "French"

[mainwindow.cpp.menu_langue_en]
 fr: "Anglais"
 en: "English"


# ═══════════════════════════════════════════════════════════════
#  ProgrammePage - editeur de programme et unites
# ═══════════════════════════════════════════════════════════════

# ── Onglets BLK FORM ────────────────────────────────────────────
[programmepage.cpp.tab_dimensions]
 fr: "📐  Dimensions"
 en: "📐  Dimensions"

[programmepage.cpp.tab_params]
 fr: "⚙️  Paramètres"
 en: "⚙️  Parameters"

# ── Dialogues ────────────────────────────────────────────────────
[programmepage.cpp.dlg_select_contours]
 fr: "Sélectionner les contours"
 en: "Select contours"

[programmepage.cpp.dlg_contour_editor]
 fr: "Éditeur de contour"
 en: "Contour editor"

[programmepage.cpp.save_overlay]
 fr: "  Sauvegarde..."
 en: "  Saving..."


# ═══════════════════════════════════════════════════════════════
#  UnitEditor - editeur de cycles d'usinage
# ═══════════════════════════════════════════════════════════════

[uniteditor.cpp.tab_trou]
 fr: "PM Trou"
 en: "PM Hole"

[uniteditor.cpp.tab_contour]
 fr: "PM Contour"
 en: "PM Contour"


# ═══════════════════════════════════════════════════════════════
#  Sim3DWidget - simulation 3D
# ═══════════════════════════════════════════════════════════════
# (Les softkeys sim sont definis dans mainwindow.cpp ci-dessus.)
# Ajouter ici toute chaine specifique a la sim si besoin.


# ═══════════════════════════════════════════════════════════════
#  ConfigDialog - fenetre de configuration
# ═══════════════════════════════════════════════════════════════

[configdialog.cpp.config_title]
 fr: "Configuration"
 en: "Settings"

[configdialog.cpp.config_tab_language]
 fr: "Langue"
 en: "Language"

[configdialog.cpp.config_language_label]
 fr: "Langue de l'interface :"
 en: "Interface language:"

[configdialog.cpp.config_language_note]
 fr: "Le changement de langue sera appliqué au prochain démarrage d'EazyNC."
 en: "The language change will be applied on the next EazyNC startup."

[configdialog.cpp.config_restart_needed]
 fr: "La langue a été changée.\nRedémarrez EazyNC pour appliquer."
 en: "Language changed.\nRestart EazyNC to apply."

[configdialog.cpp.btn_ok]
 fr: "OK"
 en: "OK"

[configdialog.cpp.btn_cancel]
 fr: "Annuler"
 en: "Cancel"

# ── Bouton Config dans la fenetre principale ───────────────────
[mainwindow.cpp.btn_config]
 fr: "Config"
 en: "Settings"

# ═══ TEXTES (clé = français) ═══

# ═══════════════════════════════════════════════════════════════
#  Textes de l'interface et du G-code, clé = texte français
#  [*] puis  fr: "texte tel qu'écrit dans le code"  et une ligne par langue.
#  Les nombres variables s'écrivent %1, %2… (« Passe %1  Z=%2 »).
# ═══════════════════════════════════════════════════════════════

[*]
 fr: "Choisissez le STEP puis « Mise en place 3D » : sens des axes, origine et brut. « Calculer et figer » remplit le BLK FORM et l'origine ne bouge plus."
 en: "Choose the STEP file, then \"3D set-up\": axis directions, datum and blank. \"Compute and lock\" fills in the BLK FORM and the datum no longer moves."

[*]
 fr: "Calculer et figer"
 en: "Compute and lock"

[*]
 fr: "Débloquer (modifier)"
 en: "Unlock (edit)"

[*]
 fr: "fichier STEP ou IGES"
 en: "STEP or IGES file"

[*]
 fr: "Choisir…"
 en: "Choose…"

[*]
 fr: "RÉGLAGES"
 en: "SETTINGS"

[*]
 fr: "comme le STEP"
 en: "same as the STEP"

[*]
 fr: " du STEP"
 en: " of the STEP"

[*]
 fr: "point de la pièce (STEP  X %1  Y %2  Z %3)"
 en: "point on the workpiece (STEP  X %1  Y %2  Z %3)"

[*]
 fr: " milieu"
 en: " middle"

[*]
 fr: "Z dessous"
 en: "Z bottom"

[*]
 fr: "Z dessus"
 en: "Z top"

[*]
 fr: "Z milieu"
 en: "Z middle"

[*]
 fr: "boîte du brut : "
 en: "blank box: "

[*]
 fr: "autour de la pièce : X ±%1  Y ±%2  dessus %3  dessous %4"
 en: "around the workpiece: X ±%1  Y ±%2  top %3  bottom %4"

[*]
 fr: "fixe %1 × %2 × %3, pièce %4"
 en: "fixed %1 × %2 × %3, workpiece %4"

[*]
 fr: "Voir en 3D…"
 en: "View in 3D…"

[*]
 fr: "🔒  Origine figée"
 en: "🔒  Datum locked"

[*]
 fr: "Origine libre — pas encore figée"
 en: "Datum free — not locked yet"

[*]
 fr: "Pièce (machine) %1 × %2 × %3 mm"
 en: "Workpiece (machine) %1 × %2 × %3 mm"

[*]
 fr: "aucun fichier"
 en: "no file"

[*]
 fr: "pas encore calculé"
 en: "not computed yet"

[*]
 fr: "<b>Axes :</b> %1<br><b>Origine :</b> %2<br><b>Brut :</b> %3"
 en: "<b>Axes:</b> %1<br><b>Datum:</b> %2<br><b>Blank:</b> %3"

[*]
 fr: "Brut dans le repère pièce :  X %1 / %2   Y %3 / %4   Z %5 / %6"
 en: "Blank in the workpiece system:  X %1 / %2   Y %3 / %4   Z %5 / %6"

[*]
 fr: "Choisissez d'abord le fichier STEP ou IGES."
 en: "Choose the STEP or IGES file first."

[*]
 fr: "Impossible de lire le modèle 3D."
 en: "Unable to read the 3D model."

[*]
 fr: "Origine figée"
 en: "Datum locked"

[*]
 fr: "L'origine est figée : les blocs du programme sont calculés à partir d'elle.\nLa débloquer pour la modifier ?"
 en: "The datum is locked: the program blocks are computed from it.\nUnlock it to edit it?"

[*]
 fr: "2  Origine"
 en: "2  Datum"

[*]
 fr: "3  Brut"
 en: "3  Blank"

[*]
 fr: "Cliquez X+, Y+ ou Z+ puis la face de la boîte orange vers laquelle l'axe doit aller. Le 3e axe est déduit. L'origine ne bouge pas."
 en: "Click X+, Y+ or Z+, then the face of the orange box the axis must point to. The 3rd axis is derived. The datum does not move."

[*]
 fr: "Inverser X"
 en: "Flip X"

[*]
 fr: "Inverser Z"
 en: "Flip Z"

[*]
 fr: "Remettre"
 en: "Reset"

[*]
 fr: "Boîte du brut"
 en: "Blank box"

[*]
 fr: "Boîte de la pièce"
 en: "Workpiece box"

[*]
 fr: "Point sur la pièce"
 en: "Point on the workpiece"

[*]
 fr: "     croix cyan sur le brut, ou le pavé"
 en: "     cyan cross on the blank, or the keypad"

[*]
 fr: "     croix orange sur l'encombrement de la pièce, ou le pavé"
 en: "     orange cross on the workpiece envelope, or the keypad"

[*]
 fr: "     sommet, centre de rayon (croix jaune) ou point d'une face"
 en: "     vertex, radius centre (yellow cross) or point on a face"

[*]
 fr: "Dessus"
 en: "Top"

[*]
 fr: "Milieu"
 en: "Middle"

[*]
 fr: "Dessous"
 en: "Bottom"

[*]
 fr: "Autour de la pièce"
 en: "Around the workpiece"

[*]
 fr: "Dimensions fixes"
 en: "Fixed dimensions"

[*]
 fr: "pièce en haut du brut"
 en: "workpiece at the top of the blank"

[*]
 fr: "pièce en bas du brut"
 en: "workpiece at the bottom of the blank"

[*]
 fr: "Surép. X (chaque côté)"
 en: "Allowance X (each side)"

[*]
 fr: "Surép. Y (chaque côté)"
 en: "Allowance Y (each side)"

[*]
 fr: "Longueur X"
 en: "Length X"

[*]
 fr: "Largeur Y"
 en: "Width Y"

[*]
 fr: "Épaisseur Z"
 en: "Thickness Z"

[*]
 fr: "Position Z"
 en: "Z position"

[*]
 fr: "Surép. au-dessus"
 en: "Allowance above"

[*]
 fr: "Surép. en dessous"
 en: "Allowance below"

[*]
 fr: "Voir les axes"
 en: "Show axes"

[*]
 fr: "Fermer"
 en: "Close"

[*]
 fr: "Origine : "
 en: "Datum: "

[*]
 fr: "Pièce :  <b>%1 × %2 × %3</b> mm<br>Brut total :  <b>%4 × %5 × %6</b> mm"
 en: "Workpiece:  <b>%1 × %2 × %3</b> mm<br>Total blank:  <b>%4 × %5 × %6</b> mm"

[*]
 fr: "<b>Axes :</b> %1<br><b>Origine :</b> %2<br><b>Brut :</b> %3<br>Pièce %4 × %5 × %6   Brut %7 × %8 × %9 mm"
 en: "<b>Axes:</b> %1<br><b>Datum:</b> %2<br><b>Blank:</b> %3<br>Workpiece %4 × %5 × %6   Blank %7 × %8 × %9 mm"

[*]
 fr: "Origine libre"
 en: "Datum free"

[*]
 fr: "%1+ : cliquez une face de la boîte orange"
 en: "%1+: click a face of the orange box"

[*]
 fr: "Choisissez d'abord X+, Y+ ou Z+."
 en: "Choose X+, Y+ or Z+ first."

[*]
 fr: "Refusé : %1+ ne peut pas être dans la même direction que %2."
 en: "Refused: %1+ cannot point in the same direction as %2."

[*]
 fr: "%1+ placé, %2+ déduit."
 en: "%1+ set, %2+ derived."

[*]
 fr: "Format non reconnu : "
 en: "Unknown format: "

[*]
 fr: "Fichier introuvable : "
 en: "File not found: "

[*]
 fr: "Aucun contour extrait ("
 en: "No contour extracted ("

[*]
 fr: " entités brutes)"
 en: " raw entities)"

[*]
 fr: "entités →"
 en: "entities →"

[*]
 fr: "Erreur lecture STEP : "
 en: "STEP read error: "

[*]
 fr: "Erreur lecture IGES : "
 en: "IGES read error: "

[*]
 fr: "Shape nulle après lecture"
 en: "Null shape after reading"

[*]
 fr: "segments d'arêtes"
 en: "edge segments"

[*]
 fr: "encombrement Z"
 en: "Z envelope"

[*]
 fr: " non supporté : compilez avec CONFIG+=WITH_OCC"
 en: " not supported: build with CONFIG+=WITH_OCC"

[*]
 fr: "Pas de modèle 3D (fichier DXF ou STEP vide)"
 en: "No 3D model (empty DXF or STEP file)"

[*]
 fr: "   —   %1 couches d'ébauche (orange, %2 fonds plats en jaune), %3 de finition (vert)"
 en: "   —   %1 roughing layers (orange, %2 flat floors in yellow), %3 finishing (green)"

[*]
 fr: "   |   gauche : tourner   droit : déplacer   molette : zoom   double-clic : cadrer   1 dessus  2 face  3 droite  0 iso"
 en: "   |   left: rotate   right: pan   wheel: zoom   double-click: fit   1 top  2 front  3 right  0 iso"

[*]
 fr: "centre de rayon"
 en: "radius centre"

[*]
 fr: "sur face"
 en: "on face"

[*]
 fr: "Point (%1) : X %2  Y %3  Z %4"
 en: "Point (%1): X %2  Y %3  Z %4"

[*]
 fr: "Face %1 %2%3 du %4"
 en: "Face %1 %2%3 of the %4"

[*]
 fr: "pièce"
 en: "workpiece"

[*]
 fr: "Face %1%2 du %3"
 en: "Face %1%2 of the %3"

[*]
 fr: "Cavités exclues : %1 face(s) en rouge — re-clic pour enlever"
 en: "Excluded cavities: %1 face(s) in red — click again to remove"

[*]
 fr: "Contour fermé : %1 points"
 en: "Closed contour: %1 points"

[*]
 fr: "1 arête — cliquez la suivante (elle doit toucher un bout de la chaîne)"
 en: "1 edge — click the next one (it must touch one end of the chain)"

[*]
 fr: "Dernière arête retirée"
 en: "Last edge removed"

[*]
 fr: "%1 arêtes"
 en: "%1 edges"

[*]
 fr: "%1 arêtes (raccord de %2 mm ajouté)"
 en: "%1 edges (%2 mm link added)"

[*]
 fr: "REFUSÉ : cette arête ne touche pas le bout de la chaîne (écart %1 mm)"
 en: "REFUSED: this edge does not touch the end of the chain (gap %1 mm)"

[*]
 fr: "Rien de choisi — cliquez une arête ou des faces."
 en: "Nothing selected — click an edge or faces."

[*]
 fr: "Zone : %1 contour(s), %2 face(s)   —   Z bas %3"
 en: "Zone: %1 contour(s), %2 face(s)   —   Z bottom %3"

[*]
 fr: "Sens des axes : bouton X+ / Y+ / Z+ puis clic sur une face de la boîte orange"
 en: "Axis directions: X+ / Y+ / Z+ button, then click a face of the orange box"

[*]
 fr: "Origine : cliquez une croix de la boîte du brut (coin, milieu, centre)"
 en: "Datum: click a cross on the blank box (corner, middle, centre)"

[*]
 fr: "Origine : cliquez une croix orange de l'encombrement pièce, ou le pavé"
 en: "Datum: click an orange cross on the workpiece envelope, or the keypad"

[*]
 fr: "Origine : cliquez un SOMMET, un CENTRE de rayon (croix jaune) ou un point d'une face"
 en: "Datum: click a VERTEX, a radius CENTRE (yellow cross) or a point on a face"

[*]
 fr: "Origine : cliquez un CENTRE de rayon (croix jaune), un SOMMET, un point de la pièce, ou une FACE du brut / de la pièce (un seul axe). Boutons en bas."
 en: "Datum: click a radius CENTRE (yellow cross), a VERTEX, a point on the workpiece, or a FACE of the blank / workpiece (one axis only). Buttons at the bottom."

[*]
 fr: "EXCLURE : cliquez les faces des cavités (trous, rainures) — elles passent en rouge"
 en: "EXCLUDE: click the faces of the cavities (holes, slots) — they turn red"

[*]
 fr: "ZONE : cliquez une arête (toute la boucle) ou des faces — elles passent en vert"
 en: "ZONE: click an edge (the whole loop) or faces — they turn green"

[*]
 fr: "Contour FERMÉ : cliquez une arête, toute la boucle est prise"
 en: "CLOSED contour: click an edge, the whole loop is taken"

[*]
 fr: "Contour OUVERT : cliquez les arêtes une à une, dans le sens d'usinage"
 en: "OPEN contour: click the edges one by one, in the machining direction"

[*]
 fr: "Chaîne vidée"
 en: "Chain cleared"

[*]
 fr: "Sens inversé"
 en: "Direction reversed"

[*]
 fr: "Calques"
 en: "Layers"

[*]
 fr: "Origine"
 en: "Datum"

[*]
 fr: "Incrémental : décaler l'origine de la valeur tapée"
 en: "Incremental: shift the datum by the value typed"

[*]
 fr: "Effacer depuis la ligne choisie (Suppr)"
 en: "Delete from the selected line (Del)"

[*]
 fr: "Effacer toutes les positions"
 en: "Delete all positions"

[*]
 fr: "Inverser le sens du contour"
 en: "Reverse the contour direction"

[*]
 fr: "Slection"
 en: "Selection"

[*]
 fr: "Ouvrir un DXF"
 en: "Open a DXF"

[*]
 fr: "Tout voir (F)"
 en: "Fit all (F)"

[*]
 fr: "Afficher / masquer la liste des calques"
 en: "Show / hide the layer list"

[*]
 fr: "Définir l'origine : cliquer un élément, puis un de ses points (ou un 2e élément pour leur intersection)"
 en: "Set the datum: click an element, then one of its points (or a 2nd element for their intersection)"

[*]
 fr: "Origine : cliquez sur un élément (droite, cercle, arc), puis sur un de ses points"
 en: "Datum: click an element (line, circle, arc), then one of its points"

[*]
 fr: "Annuler l'origine"
 en: "Cancel the datum"

[*]
 fr: "Mesurer une distance"
 en: "Measure a distance"

[*]
 fr: "Dessin en pouces : convertir en mm (x25,4)"
 en: "Drawing in inches: convert to mm (x25.4)"

[*]
 fr: "Tout sélectionner"
 en: "Select all"

[*]
 fr: "Tout désélectionner"
 en: "Deselect all"

[*]
 fr: "Mode sélection des perçages : cliquer les trous, ou tracer un cadre (clic gauche maintenu)"
 en: "Hole selection mode: click the holes, or drag a box (hold left button)"

[*]
 fr: " : clic sur un trou, ou cadre clic gauche maintenu"
 en: ": click a hole, or drag a box (hold left button)"

[*]
 fr: "Mode sélection de contours : cliquer les éléments du contour"
 en: "Contour selection mode: click the contour elements"

[*]
 fr: "Enregistrer le contour sélectionné (.cnt)"
 en: "Save the selected contour (.cnt)"

[*]
 fr: "Enregistrer les positions des trous sélectionnés (.pnt)"
 en: "Save the positions of the selected holes (.pnt)"

[*]
 fr: "Chargement : "
 en: "Loading: "

[*]
 fr: "Erreur : "
 en: "Error: "

[*]
 fr: "Erreur lecture"
 en: "Read error"

[*]
 fr: "%1 contours chargs - %2"
 en: "%1 contours loaded - %2"

[*]
 fr: "%1 contours\n(aucun slectionn)"
 en: "%1 contours\n(none selected)"

[*]
 fr: "%1 slect. / %2\n%3 ferm(s)\nL tot: %4 mm"
 en: "%1 sel. / %2\n%3 closed\nTotal L: %4 mm"

[*]
 fr: "Origine : X=%1  Y=%2"
 en: "Datum: X=%1  Y=%2"

[*]
 fr: "Aucun cercle dans le dessin"
 en: "No circle in the drawing"

[*]
 fr: "Origine : %1  X=%2  Y=%3"
 en: "Datum: %1  X=%2  Y=%3"

[*]
 fr: "Origine : intersection  X=%1  Y=%2"
 en: "Datum: intersection  X=%1  Y=%2"

[*]
 fr: "Ces deux éléments ne se coupent pas (même prolongés) — le 1er reste sélectionné"
 en: "These two elements do not intersect (even extended) — the 1st one stays selected"

[*]
 fr: "Origine : cliquez sur un élément du dessin"
 en: "Datum: click an element of the drawing"

[*]
 fr: "Cliquez un point (ou un 2e élément pour l'intersection) : il devient une position"
 en: "Click a point (or a 2nd element for the intersection): it becomes a position"

[*]
 fr: "Ouvrir fichier CAO"
 en: "Open CAD file"

[*]
 fr: "CAO"
 en: "CAD"

[*]
 fr: "Cochez les éléments du contour à enregistrer."
 en: "Tick the contour elements to save."

[*]
 fr: "Exporter contour en .cnt"
 en: "Export contour as .cnt"

[*]
 fr: "Impossible d'ecrire : "
 en: "Unable to write: "

[*]
 fr: "Contour exporte :\n%1\n%2 elements%3"
 en: "Contour exported:\n%1\n%2 elements%3"

[*]
 fr: "  (ferme)"
 en: "  (closed)"

[*]
 fr: "Slectionnez au moins un contour avant d'exporter."
 en: "Select at least one contour before exporting."

[*]
 fr: "Contour exporte:\n%1\n%2 elements"
 en: "Contour exported:\n%1\n%2 elements"

[*]
 fr: "Aucune position : activez le mode perçages (Ø) puis cliquez des trous,\ndes points, ou tracez un cadre."
 en: "No position: enable hole mode (Ø), then click holes,\npoints, or drag a box."

[*]
 fr: "Exporter positions en .pnt"
 en: "Export positions as .pnt"

[*]
 fr: "Impossible d'écrire : "
 en: "Unable to write: "

[*]
 fr: "%1 positions exportées dans\n%2\n\n%3"
 en: "%1 positions exported to\n%2\n\n%3"

[*]
 fr: "Extrémité"
 en: "End point"

[*]
 fr: "%1 points proposés — cliquez celui qui devient l'origine (jaune = extrémité, bleu = milieu/quadrant, violet = centre, rouge = intersection), ou cliquez un 2e élément pour prendre leur intersection"
 en: "%1 points offered — click the one that becomes the datum (yellow = end point, blue = midpoint/quadrant, purple = centre, red = intersection), or click a 2nd element to take their intersection"

[*]
 fr: "Origine annulée (retour X=%1 Y=%2) — cliquez un élément pour en choisir une autre"
 en: "Datum cancelled (back to X=%1 Y=%2) — click an element to choose another one"

[*]
 fr: "Position %1 : X=%2  Y=%3"
 en: "Position %1: X=%2  Y=%3"

[*]
 fr: "Recommencer le contour"
 en: "Restart the contour"

[*]
 fr: "Contour ferm"
 en: "Contour closed"

[*]
 fr: " : effacez des lignes ou recommencez"
 en: ": delete lines or start again"

[*]
 fr: "ment non reli"
 en: "Element not connected"

[*]
 fr: " la fin du contour (effacez des lignes, ou recommencez)"
 en: " to the end of the contour (delete lines, or start again)"

[*]
 fr: "Contour %1 : %2 éléments — cochez le dernier à garder (tout ce qui est au-dessus suit)"
 en: "Contour %1: %2 elements — tick the last one to keep (everything above follows)"

[*]
 fr: "fermé"
 en: "closed"

[*]
 fr: "Contour effac"
 en: "Contour deleted"

[*]
 fr: "Contour coup"
 en: "Contour cut"

[*]
 fr: " : cliquez le chemin voulu sur le dessin"
 en: ": click the wanted path on the drawing"

[*]
 fr: "Sens du contour invers"
 en: "Contour direction reversed"

[*]
 fr: "Dessin en pouces : converti en mm (x25,4)"
 en: "Drawing in inches: converted to mm (x25.4)"

[*]
 fr: "Dessin en mm (conversion annul"
 en: "Drawing in mm (conversion cancelled"

[*]
 fr: "EazySmartNC — Calcul du G-code"
 en: "EazySmartNC — Computing the G-code"

[*]
 fr: "Annuler"
 en: "Cancel"

[*]
 fr: "Annulation en cours…"
 en: "Cancelling…"

[*]
 fr: "Un peu de patience…\nEazySmartNC calcule le G-code"
 en: "Please wait…\nEazySmartNC is computing the G-code"

[*]
 fr: "Bloc %1/%2"
 en: "Block %1/%2"

[*]
 fr: "ébauche couche"
 en: "roughing layer"

[*]
 fr: "finition couche"
 en: "finishing layer"

[*]
 fr: "balayage ligne"
 en: "raster line"

[*]
 fr: "Francais"
 en: "French"

[*]
 fr: "Espanol"
 en: "Spanish"

[*]
 fr: "Configuration"
 en: "Settings"

[*]
 fr: "Langue"
 en: "Language"

[*]
 fr: "Affichage"
 en: "Display"

[*]
 fr: "Liaison CNC12"
 en: "CNC12 link"

[*]
 fr: "Unités"
 en: "Units"

[*]
 fr: "Dossiers"
 en: "Folders"

[*]
 fr: "Nouvelle\nmachine"
 en: "New\nmachine"

[*]
 fr: "Dupliquer"
 en: "Duplicate"

[*]
 fr: "Renommer"
 en: "Rename"

[*]
 fr: "Rendre\nactive"
 en: "Make\nactive"

[*]
 fr: "Centre table =\nbroche actuelle"
 en: "Table centre =\ncurrent spindle"

[*]
 fr: "Ouvrir le\ndossier"
 en: "Open\nfolder"

[*]
 fr: "Enregistrer"
 en: "Save"

[*]
 fr: "Langue enregistrée : elle s'appliquera complètement au prochain démarrage d'EazyNC."
 en: "Language saved: it will fully apply the next time EazyNC starts."

[*]
 fr: "Ouvrir\nprogrammes"
 en: "Open\nprograms"

[*]
 fr: "Ouvrir\nmachines"
 en: "Open\nmachines"

[*]
 fr: "Ouvrir\nlangues"
 en: "Open\nlanguages"

[*]
 fr: "Actualiser"
 en: "Refresh"

[*]
 fr: "Une machine = un dossier dans « machines ». La machine active (en vert) sert dans toutes les vues 3D."
 en: "One machine = one folder in \"machines\". The active machine (in green) is used in every 3D view."

[*]
 fr: "Comment la machine bouge par rapport à la table :"
 en: "How the machine moves relative to the table:"

[*]
 fr: "Portique mobile en Y (routeur, comme la machine de Jb)"
 en: "Moving gantry in Y (router)"

[*]
 fr: "Table mobile en Y, portique fixe"
 en: "Table moving in Y, fixed gantry"

[*]
 fr: "Fraiseuse : table en X et Y, tête fixe (col de cygne)"
 en: "Milling machine: table in X and Y, fixed head (C-frame)"

[*]
 fr: "Modèle 3D « Simple » : EazyNC dessine la machine en blocs d'après ces réglages. Modèle « importé » : pièces tirées d'un assemblage CAO (fichiers .ezm du dossier). L'import direct d'un assemblage STEP arrive dans une prochaine version."
 en: "\"Simple\" 3D model: EazyNC draws the machine as blocks from these settings. \"Imported\" model: parts taken from a CAD assembly (.ezm files in the folder). Direct import of a STEP assembly is coming in a future version."

[*]
 fr: "Les courses sont les limites logicielles de CNC12 : elles se règlent dans CNC12, EazyNC les lit après les prises d'origine machine (POM)."
 en: "The travels are the CNC12 software limits: they are set in CNC12, EazyNC reads them after machine homing."

[*]
 fr: "2  Courses"
 en: "2  Travels"

[*]
 fr: "Longueur en X"
 en: "Length in X"

[*]
 fr: "Largeur en Y"
 en: "Width in Y"

[*]
 fr: "Épaisseur"
 en: "Thickness"

[*]
 fr: "Ø taraudage / largeur rainure"
 en: "Tapped hole Ø / slot width"

[*]
 fr: "Pas"
 en: "Pitch"

[*]
 fr: "Premier trou depuis le bord"
 en: "First hole from the edge"

[*]
 fr: "Nez de broche au-dessus de la table (Z machine 0)"
 en: "Spindle nose above the table (machine Z 0)"

[*]
 fr: "Ø de la broche"
 en: "Spindle Ø"

[*]
 fr: "Palpeur d'outil : Ø"
 en: "Tool probe: Ø"

[*]
 fr: "Palpeur d'outil : hauteur sur la table"
 en: "Tool probe: height above the table"

[*]
 fr: "Pour le nez de broche : en Z machine 0, mesurer la distance entre le nez (sans outil) et le dessus de la table."
 en: "For the spindle nose: at machine Z 0, measure the distance between the nose (no tool) and the top of the table."

[*]
 fr: "4  Broche"
 en: "4  Spindle"

[*]
 fr: "Placer la table d'après le palpeur d'outil (G30 P3)"
 en: "Place the table from the tool probe (G30 P3)"

[*]
 fr: "Palpeur : X depuis le centre de la table"
 en: "Tool probe: X from the table centre"

[*]
 fr: "Palpeur : Y depuis le centre de la table"
 en: "Tool probe: Y from the table centre"

[*]
 fr: "Méthode : après les POM, amener la broche à la main au-dessus du centre de la table, puis softkey « Centre table = broche actuelle ». EazyNC relève le centre et, si le palpeur d'outil est connu, sa position sur la table. Vérifier ensuite en déplaçant X et Y : la machine 3D doit suivre."
 en: "Method: after homing, bring the spindle by hand above the centre of the table, then softkey \"Table centre = current spindle\". EazyNC records the centre and, if the tool probe is known, its position on the table. Then check by moving X and Y: the 3D machine must follow."

[*]
 fr: "5  Calage"
 en: "5  Calibration"

[*]
 fr: "Sans CNC12 : machine au repos. Après les prises d'origine machine, elle suit la position réelle. Double-clic : tout voir."
 en: "Without CNC12: machine at rest. After machine homing it follows the real position. Double-click: fit all."

[*]
 fr: "Aucune machine"
 en: "No machine"

[*]
 fr: "softkey « Nouvelle machine »"
 en: "softkey \"New machine\""

[*]
 fr: "Impossible d'écrire machine.json dans\n"
 en: "Unable to write machine.json in\n"

[*]
 fr: "  ·  enregistrée"
 en: "  ·  saved"

[*]
 fr: "Nouvelle machine"
 en: "New machine"

[*]
 fr: "Nom de la machine :"
 en: "Machine name:"

[*]
 fr: "Nom invalide ou déjà utilisé."
 en: "Invalid name or already used."

[*]
 fr: "Impossible de créer le dossier."
 en: "Unable to create the folder."

[*]
 fr: "Nom de la copie :"
 en: "Name of the copy:"

[*]
 fr: " copie"
 en: " copy"

[*]
 fr: "Copie impossible."
 en: "Copy failed."

[*]
 fr: "Nouveau nom :"
 en: "New name:"

[*]
 fr: "Renommage impossible (fichier ouvert ?)."
 en: "Rename failed (file open?)."

[*]
 fr: "Calage"
 en: "Calibration"

[*]
 fr: "Position machine inconnue : CNC12 doit être connecté et les prises d'origine machine (POM) faites."
 en: "Machine position unknown: CNC12 must be connected and machine homing done."

[*]
 fr: "Centre de la table relevé : X %1  Y %2 (coordonnées machine)."
 en: "Table centre recorded: X %1  Y %2 (machine coordinates)."

[*]
 fr: "\nPalpeur d'outil : X %1  Y %2 depuis le centre de la table."
 en: "\nTool probe: X %1  Y %2 from the table centre."

[*]
 fr: "Les textes de l'interface sont dans le fichier eazync.msg (dossier « lang » à côté d'EazyNC), une entrée par texte avec une ligne par langue (fr:, en:…). Pour ajouter une langue, il suffit d'ajouter ses lignes dans ce fichier."
 en: "The interface texts are in the eazync.msg file (\"lang\" folder next to EazyNC), one entry per text with one line per language (fr:, en:…). To add a language, just add its lines to this file."

[*]
 fr: "Français"
 en: "French"

[*]
 fr: "Langue de l'interface"
 en: "Interface language"

[*]
 fr: "La traduction est commencée : le fichier contient déjà les textes des onglets et de plusieurs menus, l'interface les utilisera petit à petit."
 en: "Translation in progress: missing texts stay in French."

[*]
 fr: "Thème de toute l'application (même effet que le bouton en haut)."
 en: "Theme of the whole application (same as the button at the top)."

[*]
 fr: "Mode clair"
 en: "Light mode"

[*]
 fr: "Mode sombre"
 en: "Dark mode"

[*]
 fr: "EazyNC lance CNC12 au démarrage et dialogue avec lui par l'API Centroid (CentroidWrapper v2)."
 en: "EazyNC starts CNC12 at launch and talks to it through the Centroid API (CentroidWrapper v2)."

[*]
 fr: "Pouces (G20) — à venir"
 en: "Inches (G20) — coming"

[*]
 fr: "Le mode pouce est dans la feuille de route."
 en: "Inch mode is on the roadmap."

[*]
 fr: "Où EazyNC range ses fichiers."
 en: "Where EazyNC stores its files."

[*]
 fr: "Lues dans CNC12 :\nX  %1 → %2\nY  %3 → %4\nZ  %5 → %6"
 en: "Read from CNC12:\nX  %1 → %2\nY  %3 → %4\nZ  %5 → %6"

[*]
 fr: "Courses non lues (CNC12 non connecté ou POM non faites)."
 en: "Travels not read (CNC12 not connected or homing not done)."

[*]
 fr: "Palpeur d'outil lu dans CNC12 (G30 P3) : X %1  Y %2."
 en: "Tool probe read from CNC12 (G30 P3): X %1  Y %2."

[*]
 fr: "Palpeur d'outil non lu dans CNC12."
 en: "Tool probe not read from CNC12."

[*]
 fr: "\nCentre de table relevé : X %1  Y %2."
 en: "\nTable centre recorded: X %1  Y %2."

[*]
 fr: "\nCentre de table pas encore relevé."
 en: "\nTable centre not recorded yet."

[*]
 fr: "<i>non trouvé</i>"
 en: "<i>not found</i>"

[*]
 fr: "Programmes"
 en: "Programs"

[*]
 fr: "Machine active"
 en: "Active machine"

[*]
 fr: "Table d'outils"
 en: "Tool table"

[*]
 fr: "Fichier des langues"
 en: "Language file"

[*]
 fr: "Aucun STEP dans le BLK FORM (onglet Modèle 3D)."
 en: "No STEP in the BLK FORM (3D Model tab)."

[*]
 fr: "STEP illisible : "
 en: "Unreadable STEP: "

[*]
 fr: "aucun contour choisi sur le STEP"
 en: "no contour chosen on the STEP"

[*]
 fr: "contour trop petit"
 en: "contour too small"

[*]
 fr: "écriture impossible : "
 en: "unable to write: "

[*]
 fr: "Contournage 3D — choisir le contour sur le STEP"
 en: "3D contouring — choose the contour on the STEP"

[*]
 fr: "Contour fermé\n(un clic = toute la boucle)"
 en: "Closed contour\n(one click = the whole loop)"

[*]
 fr: "Contour ouvert\n(arête par arête)"
 en: "Open contour\n(edge by edge)"

[*]
 fr: "Contour extérieur de la pièce"
 en: "Outside contour of the workpiece"

[*]
 fr: "⇄  Inverser le sens"
 en: "⇄  Reverse direction"

[*]
 fr: "Retirer la dernière"
 en: "Remove the last one"

[*]
 fr: "Vider"
 en: "Clear"

[*]
 fr: "Arêtes (décocher = la chaîne s'arrête avant) :"
 en: "Edges (untick = the chain stops before):"

[*]
 fr: "D vert = départ, flèches jaunes = sens d'usinage.\nAvec RL et un contour extérieur en sens horaire, la fraise est dehors en avalant (M3)."
 en: "Green D = start, yellow arrows = machining direction.\nWith RL and a clockwise outside contour, the cutter is outside in climb milling (M3)."

[*]
 fr: "✔  Valider"
 en: "✔  Confirm"

[*]
 fr: "Arête %1   %2 mm"
 en: "Edge %1   %2 mm"

[*]
 fr: "Rien de choisi."
 en: "Nothing selected."

[*]
 fr: "%1 — %2 points, longueur %3 mm\nZ le plus bas (repère pièce) : %4"
 en: "%1 — %2 points, length %3 mm\nLowest Z (workpiece system): %4"

[*]
 fr: "FERMÉ"
 en: "CLOSED"

[*]
 fr: "OUVERT"
 en: "OPEN"

[*]
 fr: "── Choisir un élément ──"
 en: "── Choose an element ──"

[*]
 fr: "  ENT ↵  Valider"
 en: "  ENT ↵  Confirm"

[*]
 fr: "Clic droit → X/Y"
 en: "Right click → X/Y"

[*]
 fr: "Molette = zoom  |  Bouton milieu = pan  |  F = tout voir"
 en: "Wheel = zoom  |  Middle button = pan  |  F = fit all"

[*]
 fr: "Droite — point final X Y"
 en: "Line — end point X Y"

[*]
 fr: "Chanfrein — longueur"
 en: "Chamfer — length"

[*]
 fr: "Arrondi d'angle — rayon"
 en: "Corner rounding — radius"

[*]
 fr: "Centre de cercle — X Y"
 en: "Circle centre — X Y"

[*]
 fr: "Arc (rayon) — X Y R DR+/-"
 en: "Arc (radius) — X Y R DR+/-"

[*]
 fr: "Arc tangentiel — X Y"
 en: "Tangential arc — X Y"

[*]
 fr: "← Annuler"
 en: "← Cancel"

[*]
 fr: "Supprimer le dernier élément (DEL)"
 en: "Delete the last element (DEL)"

[*]
 fr: "⌫ Supprimer"
 en: "⌫ Delete"

[*]
 fr: "Supprimer l'élément sélectionné dans la liste"
 en: "Delete the element selected in the list"

[*]
 fr: "⟲ Fermer"
 en: "⟲ Close"

[*]
 fr: "Fermer le contour : droite jusqu'au point de départ"
 en: "Close the contour: line to the start point"

[*]
 fr: "⊘ Tout"
 en: "⊘ All"

[*]
 fr: "Effacer tout le contour"
 en: "Clear the whole contour"

[*]
 fr: "💾 Sauvegarder"
 en: "💾 Save"

[*]
 fr: "Sauvegarder le contour (.cnt)"
 en: "Save the contour (.cnt)"

[*]
 fr: "Sauvegarder le contour"
 en: "Save the contour"

[*]
 fr: "Incrémental : la valeur est ajoutée au point précédent"
 en: "Incremental: the value is added to the previous point"

[*]
 fr: "inchangé"
 en: "unchanged"

[*]
 fr: "ou longueur / angle (AN seul + X ou Y possible) :"
 en: "or length / angle (AN alone + X or Y possible):"

[*]
 fr: "ou en polaire autour du CC :"
 en: "or polar around the CC:"

[*]
 fr: "IPR : rayon ajouté à celui du point précédent"
 en: "IPR: radius added to the previous point's"

[*]
 fr: "IPA : angle ajouté à celui du point précédent"
 en: "IPA: angle added to the previous point's"

[*]
 fr: "R négatif = arc de plus de 180°"
 en: "Negative R = arc over 180°"

[*]
 fr: "(R négatif = arc de plus de 180°)"
 en: "(Negative R = arc over 180°)"

[*]
 fr: "Sens"
 en: "Direction"

[*]
 fr: "Point final :"
 en: "End point:"

[*]
 fr: "X fin"
 en: "X end"

[*]
 fr: "Y fin"
 en: "Y end"

[*]
 fr: "Chanfrein entre l'élément d'avant et le suivant :"
 en: "Chamfer between the previous and the next element:"

[*]
 fr: "Long.(mm)"
 en: "Length (mm)"

[*]
 fr: "Arrondi entre l'élément d'avant et le suivant :"
 en: "Rounding between the previous and the next element:"

[*]
 fr: "Rayon(mm)"
 en: "Radius (mm)"

[*]
 fr: "Centre de cercle :"
 en: "Circle centre:"

[*]
 fr: "Arc (autour du dernier CC) :"
 en: "Arc (around the last CC):"

[*]
 fr: "Arc avec rayon :"
 en: "Arc with radius:"

[*]
 fr: "Arc tangentiel :"
 en: "Tangential arc:"

[*]
 fr: "DROITE L"
 en: "LINE L"

[*]
 fr: "CHANFREIN CHF"
 en: "CHAMFER CHF"

[*]
 fr: "ARRONDI RND"
 en: "ROUNDING RND"

[*]
 fr: "── %1 — insérer après [%2] ──"
 en: "── %1 — insert after [%2] ──"

[*]
 fr: "valeur invalide : « %1 »"
 en: "invalid value: \"%1\""

[*]
 fr: "longueur du chanfrein ?"
 en: "chamfer length?"

[*]
 fr: "rayon de l'arrondi ?"
 en: "rounding radius?"

[*]
 fr: "polaire : il faut un CC avant"
 en: "polar: a CC is needed first"

[*]
 fr: "polaire : rayon PR ?"
 en: "polar: radius PR?"

[*]
 fr: "IPR : pas de point précédent"
 en: "IPR: no previous point"

[*]
 fr: "polaire : angle PA ?"
 en: "polar: angle PA?"

[*]
 fr: "IPA : pas de point précédent"
 en: "IPA: no previous point"

[*]
 fr: "polaire : rayon PR doit être > 0"
 en: "polar: radius PR must be > 0"

[*]
 fr: "LEN / AN : il faut un point de départ"
 en: "LEN / AN: a start point is needed"

[*]
 fr: "angle AN ?"
 en: "angle AN?"

[*]
 fr: "longueur LEN doit être > 0"
 en: "length LEN must be > 0"

[*]
 fr: "AN vertical : donner Y ou LEN"
 en: "vertical AN: give Y or LEN"

[*]
 fr: "AN horizontal : donner X ou LEN"
 en: "horizontal AN: give X or LEN"

[*]
 fr: "avec AN : donner LEN, ou X, ou Y"
 en: "with AN: give LEN, or X, or Y"

[*]
 fr: "point de départ : X et Y ?"
 en: "start point: X and Y?"

[*]
 fr: "rayon R ?"
 en: "radius R?"

[*]
 fr: "── Choisir le prochain élément ──"
 en: "── Choose the next element ──"

[*]
 fr: "rien à fermer"
 en: "nothing to close"

[*]
 fr: "le contour est déjà fermé"
 en: "the contour is already closed"

[*]
 fr: "Effacer tout"
 en: "Clear all"

[*]
 fr: "Effacer tout le contour ?"
 en: "Clear the whole contour?"

[*]
 fr: "── Modifier [%1] %2 ──"
 en: "── Edit [%1] %2 ──"

[*]
 fr: "  ✓ Modifier  "
 en: "  ✓ Edit  "

[*]
 fr: "valeur invalide"
 en: "invalid value"

[*]
 fr: "… %1 autres erreurs"
 en: "… %1 more errors"

[*]
 fr: "X− de %1 mm"
 en: "X− by %1 mm"

[*]
 fr: "X+ de %1 mm"
 en: "X+ by %1 mm"

[*]
 fr: "Y− de %1 mm"
 en: "Y− by %1 mm"

[*]
 fr: "Y+ de %1 mm"
 en: "Y+ by %1 mm"

[*]
 fr: "Le contour sort du brut : %1"
 en: "The contour goes outside the blank: %1"

[*]
 fr: "✓ Contour fermé — %1 éléments\nDessiné en sens %2\n(M3 + avalant : fraise %3)"
 en: "✓ Closed contour — %1 elements\nDrawn %2\n(M3 + climb: cutter %3)"

[*]
 fr: "horaire ↻"
 en: "clockwise ↻"

[*]
 fr: "trigo ↺"
 en: "counter-clockwise ↺"

[*]
 fr: "à l'extérieur"
 en: "outside"

[*]
 fr: "à l'intérieur"
 en: "inside"

[*]
 fr: "Contour ouvert\ndépart X%1 Y%2\nfin    X%3 Y%4"
 en: "Open contour\nstart X%1 Y%2\nend    X%3 Y%4"

[*]
 fr: "pas d'angle ici (raccord tangent)"
 en: "no corner here (tangent transition)"

[*]
 fr: "longueur de chanfrein nulle"
 en: "chamfer length is zero"

[*]
 fr: "chanfrein trop grand pour les éléments voisins"
 en: "chamfer too big for the neighbouring elements"

[*]
 fr: "rayon d'arrondi nul"
 en: "rounding radius is zero"

[*]
 fr: "arrondi plus grand que le rayon de l'arc voisin"
 en: "rounding larger than the radius of the neighbouring arc"

[*]
 fr: "arrondi trop grand pour les éléments voisins"
 en: "rounding too big for the neighbouring elements"

[*]
 fr: "droite de longueur nulle"
 en: "zero-length line"

[*]
 fr: "pas de point de départ"
 en: "no start point"

[*]
 fr: "CT : il faut un élément avant (pour la tangente)"
 en: "CT: an element is needed before (for the tangent)"

[*]
 fr: "CT : point final derrière le point de départ"
 en: "CT: end point behind the start point"

[*]
 fr: "C : il faut un CC avant"
 en: "C: a CC is needed before"

[*]
 fr: "C : le départ est sur le centre CC"
 en: "C: the start is on the CC centre"

[*]
 fr: "C : point final pas sur le cercle (R départ %1, R fin %2)"
 en: "C: end point not on the circle (start R %1, end R %2)"

[*]
 fr: "CR : rayon nul"
 en: "CR: zero radius"

[*]
 fr: "CR : point final = point de départ"
 en: "CR: end point = start point"

[*]
 fr: "CR : rayon trop petit (mini %1)"
 en: "CR: radius too small (min %1)"

[*]
 fr: "doit être entre deux éléments"
 en: "must be between two elements"

[*]
 fr: "deux arrondis/chanfreins de suite"
 en: "two roundings/chamfers in a row"

[*]
 fr: "pas d'élément après l'arrondi/chanfrein"
 en: "no element after the rounding/chamfer"

[*]
 fr: " mm/tr )"
 en: " mm/rev )"

[*]
 fr: "  ( ATTENTION avance limitee a 20000 - verifier F )"
 en: "  ( WARNING feed limited to 20000 - check F )"

[*]
 fr: "Appel outil T"
 en: "Tool call T"

[*]
 fr: "Changement outil T"
 en: "Tool change T"

[*]
 fr: "Compensation longueur D"
 en: "Length compensation D"

[*]
 fr: "Broche horaire (M3)"
 en: "Spindle clockwise (M3)"

[*]
 fr: "Broche anti-horaire (M4)"
 en: "Spindle counter-clockwise (M4)"

[*]
 fr: "Attente montee broche (3s)"
 en: "Wait for spindle speed (3s)"

[*]
 fr: "Fonction M1"
 en: "M function 1"

[*]
 fr: "Fonction M2"
 en: "M function 2"

[*]
 fr: "Retrait saut de bride"
 en: "Retract to clearance height"

[*]
 fr: "Arret broche"
 en: "Spindle stop"

[*]
 fr: "Arret arrosage"
 en: "Coolant off"

[*]
 fr: "Debut contour"
 en: "Contour start"

[*]
 fr: "CONTOUR SKIP : aucun fichier .cnt defini"
 en: "CONTOUR SKIPPED: no .cnt file defined"

[*]
 fr: "CONTOUR SKIP : profondeur/passe invalide"
 en: "CONTOUR SKIPPED: invalid depth/pass"

[*]
 fr: "CONTOUR SKIP : lecture %1 echouee"
 en: "CONTOUR SKIPPED: reading %1 failed"

[*]
 fr: "CONTOUR SKIP : contour vide"
 en: "CONTOUR SKIPPED: empty contour"

[*]
 fr: "ERREUR : outil T%1 absent de la table"
 en: "ERROR: tool T%1 not in the tool table"

[*]
 fr: "CONTOUR SKIP : contour invalide"
 en: "CONTOUR SKIPPED: invalid contour"

[*]
 fr: "%1 force + %2 : parcours retourne par rapport au dessin"
 en: "%1 forced + %2: path reversed relative to the drawing"

[*]
 fr: "Sens = %1, fraise a %2 du trait (%3)"
 en: "Direction = %1, cutter %2 of the line (%3)"

[*]
 fr: "dessin corrige"
 en: "drawing corrected"

[*]
 fr: "GAUCHE"
 en: "LEFT"

[*]
 fr: "DROITE"
 en: "RIGHT"

[*]
 fr: "!! FRAISE A L'INTERIEUR DU CONTOUR FERME : seul le bord est usine. Pour vider : cycle Poche contour, ou dessiner dans l'autre sens !!"
 en: "!! CUTTER INSIDE THE CLOSED CONTOUR: only the edge is machined. To clear it: Contour pocket cycle, or draw it the other way !!"

[*]
 fr: "ERREUR : contour ouvert sans BLK FORM valide"
 en: "ERROR: open contour without a valid BLK FORM"

[*]
 fr: "!! CONTOUR OUVERT : les deux extremites doivent etre au bord ou hors du brut (sinon la fraise plongerait dans la matiere) !!"
 en: "!! OPEN CONTOUR: both ends must be on the edge or outside the blank (otherwise the cutter would plunge into the material) !!"

[*]
 fr: "!! CONTOUR OUVERT : le prolongement d'une extremite rentre dans le brut. Dessiner les extremites en sortant du brut !!"
 en: "!! OPEN CONTOUR: the extension of one end goes into the blank. Draw the ends leaving the blank !!"

[*]
 fr: "ERREUR : impossible de refermer le contour ouvert"
 en: "ERROR: unable to close the open contour"

[*]
 fr: "Contour ouvert : matiere enlevee jusqu'au bord du brut"
 en: "Open contour: material removed up to the edge of the blank"

[*]
 fr: "Aller-retour : l'ebauche zone par zone reste en avalant (anneaux autour de la piece)"
 en: "Reciprocating: zone-by-zone roughing stays in climb milling (rings around the workpiece)"

[*]
 fr: "ERREUR : offset impossible (surepaisseur trop grande)"
 en: "ERROR: offset impossible (allowance too large)"

[*]
 fr: "CONTOUR : %1  prof=%2mm  passe=%3mm"
 en: "CONTOUR: %1  depth=%2mm  pass=%3mm"

[*]
 fr: "Plan saut bride"
 en: "Clearance height"

[*]
 fr: "Aller-retour : %1 passe(s)"
 en: "Reciprocating: %1 pass(es)"

[*]
 fr: "Trajectoire centre outil - decalage %1 mm"
 en: "Tool centre path - offset %1 mm"

[*]
 fr: "Position approche"
 en: "Approach position"

[*]
 fr: "Approche Z"
 en: "Z approach"

[*]
 fr: "Plongee hors brut"
 en: "Plunge outside the blank"

[*]
 fr: "Plongee F descente"
 en: "Plunge at plunging feed"

[*]
 fr: "Entree"
 en: "Approach"

[*]
 fr: "Passe %1/%2  Z=%3  (%4)"
 en: "Pass %1/%2  Z=%3  (%4)"

[*]
 fr: "Descente sur place"
 en: "Plunge in place"

[*]
 fr: "Sortie"
 en: "Departure"

[*]
 fr: "Retrait"
 en: "Retract"

[*]
 fr: "Plongee rapide"
 en: "Rapid plunge"

[*]
 fr: "Arc entree"
 en: "Approach arc"

[*]
 fr: "Entree ligne"
 en: "Approach line"

[*]
 fr: "Entree perpendiculaire"
 en: "Perpendicular approach"

[*]
 fr: "Arc sortie"
 en: "Departure arc"

[*]
 fr: "Sortie ligne"
 en: "Departure line"

[*]
 fr: "Sortie perpendiculaire"
 en: "Perpendicular departure"

[*]
 fr: "-- %1 : passes de %2 mm --"
 en: "-- %1: passes of %2 mm --"

[*]
 fr: "R0 SUR LA LIGNE"
 en: "R0 ON THE LINE"

[*]
 fr: "BORD INTERIEUR"
 en: "INSIDE EDGE"

[*]
 fr: "Passe %1  Z=%2  (%3)"
 en: "Pass %1  Z=%2  (%3)"

[*]
 fr: "Passe 1  Z=%1  (aller)"
 en: "Pass 1  Z=%1  (forward)"

[*]
 fr: "Passe %1  Z=%2%3"
 en: "Pass %1  Z=%2%3"

[*]
 fr: "  (pendulaire : sens inverse)"
 en: "  (reciprocating: reverse direction)"

[*]
 fr: "-- FINITION --"
 en: "-- FINISHING --"

[*]
 fr: "Finition %1/%2  Z=%3"
 en: "Finishing %1/%2  Z=%3"

[*]
 fr: "-- EBAUCHE ZONE PAR ZONE --"
 en: "-- ZONE-BY-ZONE ROUGHING --"

[*]
 fr: "-- FINITION FOND SEULE (mode 2) --"
 en: "-- FLOOR FINISHING ONLY (mode 2) --"

[*]
 fr: "ERREUR ebauche : BLK FORM invalide ou absent"
 en: "ERROR roughing: BLK FORM invalid or missing"

[*]
 fr: "Resmat : outil ebauche T%1 (R=%2), offsetMax plafonne a %3"
 en: "Rest material: roughing tool T%1 (R=%2), offsetMax capped at %3"

[*]
 fr: "Resmat ignore : toolRefEbauche invalide ou plus petit que l'outil actuel"
 en: "Rest material ignored: roughing tool invalid or smaller than the current tool"

[*]
 fr: "EBAUCHE SKIP : rien a usiner"
 en: "ROUGHING SKIPPED: nothing to machine"

[*]
 fr: "Approche hors brut"
 en: "Approach outside the blank"

[*]
 fr: "Plan approche Z"
 en: "Z approach plane"

[*]
 fr: "Plongee Z hors brut"
 en: "Z plunge outside the blank"

[*]
 fr: "Entree arc tangent"
 en: "Tangential arc approach"

[*]
 fr: "Entree matiere"
 en: "Entry into material"

[*]
 fr: "Sortie arc tangent"
 en: "Tangential arc departure"

[*]
 fr: "Sortie hors brut"
 en: "Departure outside the blank"

[*]
 fr: "Position plongee matiere"
 en: "Plunge position in material"

[*]
 fr: "Plongee matiere (vertical)"
 en: "Plunge into material (vertical)"

[*]
 fr: "%1 zone(s) poche, %2 passe(s) poche, %3 passe(s) contour"
 en: "%1 pocket zone(s), %2 pocket pass(es), %3 contour pass(es)"

[*]
 fr: "Passe Z %1  Z=%2"
 en: "Pass Z %1  Z=%2"

[*]
 fr: "Phase 1 POCHE (%1 passe(s))"
 en: "Phase 1 POCKET (%1 pass(es))"

[*]
 fr: "Phase 2 CONTOURNAGE (%1 passe(s))"
 en: "Phase 2 CONTOURING (%1 pass(es))"

[*]
 fr: "-- FINITION FOND (passes a Z final) --"
 en: "-- FLOOR FINISHING (passes at final Z) --"

[*]
 fr: "Finition fond poche (%1 passe(s))"
 en: "Pocket floor finishing (%1 pass(es))"

[*]
 fr: "Finition fond contournage (%1 passe(s))"
 en: "Contouring floor finishing (%1 pass(es))"

[*]
 fr: "-- PAS DE CALCUL DE SEGMENTS (passe directe a finition paroi) --"
 en: "-- NO SEGMENT CALCULATION (straight to side finishing) --"

[*]
 fr: "-- FINITION PAROI (passe contour) --"
 en: "-- SIDE FINISHING (contour pass) --"

[*]
 fr: "Finition paroi %1/%2  Z=%3"
 en: "Side finishing %1/%2  Z=%3"

[*]
 fr: "Position hors brut"
 en: "Position outside the blank"

[*]
 fr: "ERREUR : finition du contour ouvert vide"
 en: "ERROR: open contour finishing is empty"

[*]
 fr: "-- FINITION PAROI SKIP (strategie Coins uniquement) --"
 en: "-- SIDE FINISHING SKIPPED (Corners only strategy) --"

[*]
 fr: "BLOC %1 - FRAISAGE DE TROU"
 en: "BLOCK %1 - HOLE MILLING"

[*]
 fr: "ALERTE : fraise trop petite (Ø%1 < %2 requis) — matière non usinée au centre"
 en: "ALERT: cutter too small (Ø%1 < %2 required) — material left in the centre"

[*]
 fr: "ALERTE : angle de rampe %1° dépasse le maxi %2° — augmenter le pas"
 en: "ALERT: ramp angle %1° exceeds the maximum %2° — increase the pitch"

[*]
 fr: "ALERTE : Z liaison (%1) trop bas pour ce motif — la surface la plus haute nécessite Z liaison ≥ %2 (sinon collision en traversant entre positions)"
 en: "ALERT: link Z (%1) too low for this pattern — the highest surface needs link Z ≥ %2 (otherwise collision when moving between positions)"

[*]
 fr: "ALERTE : saut de bride (%1) trop bas pour ce motif — remonter au-dessus de Z%2"
 en: "ALERT: clearance height (%1) too low for this pattern — go above Z%2"

[*]
 fr: "ERREUR : données fraisage trou invalides (Ø, prof ou pas = 0)"
 en: "ERROR: invalid hole milling data (Ø, depth or pitch = 0)"

[*]
 fr: "=== FRAISAGE TROU Ø%1  prof.%2  pas %3mm/tr  mode=%4 ==="
 en: "=== HOLE MILLING Ø%1  depth %2  pitch %3mm/rev  mode=%4 ==="

[*]
 fr: "Eb"
 en: "Rgh"

[*]
 fr: "Eb+Fin"
 en: "Rgh+Fin"

[*]
 fr: "Plan saut de bride"
 en: "Clearance height"

[*]
 fr: "Plan liaison (entre positions)"
 en: "Link plane (between positions)"

[*]
 fr: "!! ATTENTION : fraise trop grosse pour ce trou (arc d'amorce plus petit que l'outil)"
 en: "!! WARNING: cutter too large for this hole (lead-in arc smaller than the tool)"

[*]
 fr: "Point de passage (dans le trou, sans toucher la paroi)"
 en: "Via point (in the hole, without touching the wall)"

[*]
 fr: "Z approche"
 en: "Z approach"

[*]
 fr: " + arc amorce (ébauche)"
 en: " + lead-in arc (roughing)"

[*]
 fr: " + arc amorce vers profil"
 en: " + lead-in arc to profile"

[*]
 fr: "Hélice descendante (ébauche)"
 en: "Helical plunge (roughing)"

[*]
 fr: "Hélice descendante"
 en: "Helical plunge"

[*]
 fr: "Hélice Z→%1"
 en: "Helix Z→%1"

[*]
 fr: "Tour complet au fond"
 en: "Full turn at the bottom"

[*]
 fr: "Tour fond complet (meme avance que l'helice)"
 en: "Full bottom turn (same feed as the helix)"

[*]
 fr: " - retour au centre avant degagement Z"
 en: " - back to centre before Z retract"

[*]
 fr: "Annulation compensation (ébauche)"
 en: "Compensation cancel (roughing)"

[*]
 fr: "Annulation compensation"
 en: "Compensation cancel"

[*]
 fr: "=== PASSE FINITION (Ø nominal) ==="
 en: "=== FINISHING PASS (nominal Ø) ==="

[*]
 fr: "Point de passage (finition)"
 en: "Via point (finishing)"

[*]
 fr: "Z approche finition"
 en: "Finishing Z approach"

[*]
 fr: "Descente directe au centre (finition)"
 en: "Straight plunge at the centre (finishing)"

[*]
 fr: "Descente axiale jusqu'à approche fond"
 en: "Axial plunge down to bottom approach"

[*]
 fr: " + arc amorce (finition)"
 en: " + lead-in arc (finishing)"

[*]
 fr: "Hélice sur approche restante (finition)"
 en: "Helix over the remaining approach (finishing)"

[*]
 fr: "Hélice finition Z→%1"
 en: "Finishing helix Z→%1"

[*]
 fr: "Hélice descendante (finition)"
 en: "Helical plunge (finishing)"

[*]
 fr: "Tour fond finition (meme avance que l'helice)"
 en: "Finishing bottom turn (same feed as the helix)"

[*]
 fr: "Annulation compensation (finition) - retour au centre"
 en: "Compensation cancel (finishing) - back to centre"

[*]
 fr: "═══ PERÇAGE %1  Ø%2  prof.%3  — %4 trou(s) ═══"
 en: "═══ DRILLING %1  Ø%2  depth %3  — %4 hole(s) ═══"

[*]
 fr: "Premier trou"
 en: "First hole"

[*]
 fr: "Cycle G81 percage simple"
 en: "G81 simple drilling cycle"

[*]
 fr: "Cycle G83 debourrage Q="
 en: "G83 peck drilling cycle Q="

[*]
 fr: "Trou %1/%2"
 en: "Hole %1/%2"

[*]
 fr: "Annulation cycle perçage"
 en: "Drilling cycle cancel"

[*]
 fr: "ERREUR HELICO : outil T%1 absent de la table"
 en: "HELICAL ERROR: tool T%1 not in the tool table"

[*]
 fr: "═══ FRAISAGE HÉLICOÏDAL Ø%1  prof.%2  — %3 trou(s) ═══"
 en: "═══ HELICAL MILLING Ø%1  depth %2  — %3 hole(s) ═══"

[*]
 fr: "Centre trou"
 en: "Hole centre"

[*]
 fr: "Déplacement rayon hélice"
 en: "Move to helix radius"

[*]
 fr: "%1 tours, pas=%2 mm/tour"
 en: "%1 turns, pitch=%2 mm/turn"

[*]
 fr: "Tour hélicoïdal %1 → Z=%2"
 en: "Helical turn %1 → Z=%2"

[*]
 fr: "Rattrapage profondeur finale"
 en: "Final depth catch-up"

[*]
 fr: "Tour de finition fond"
 en: "Floor finishing turn"

[*]
 fr: "Finition fond"
 en: "Floor finishing"

[*]
 fr: "Rayon finition paroi"
 en: "Side finishing radius"

[*]
 fr: "Finition paroi"
 en: "Side finishing"

[*]
 fr: "Retour centre"
 en: "Back to centre"

[*]
 fr: "Dégagement Z"
 en: "Z retract"

[*]
 fr: "BLOC %1 - PERCAGE %2"
 en: "BLOCK %1 - DRILLING %2"

[*]
 fr: "AU FORET"
 en: "WITH DRILL"

[*]
 fr: "FRAISAGE HELICOIDALE"
 en: "HELICAL MILLING"

[*]
 fr: "Plongee directe"
 en: "Straight plunge"

[*]
 fr: "Pos. helice XY"
 en: "Helix XY pos."

[*]
 fr: "Approche Z helice"
 en: "Helix Z approach"

[*]
 fr: "Helice"
 en: "Helix"

[*]
 fr: "Pos. rampe XY"
 en: "Ramp XY pos."

[*]
 fr: "Approche Z rampe"
 en: "Ramp Z approach"

[*]
 fr: "Rampe aller"
 en: "Ramp forward"

[*]
 fr: "Rampe retour"
 en: "Ramp back"

[*]
 fr: "BLOC %1 - POCHE CIRCULAIRE"
 en: "BLOCK %1 - CIRCULAR POCKET"

[*]
 fr: "ERREUR : fraise trop grande"
 en: "ERROR: cutter too large"

[*]
 fr: "=== POCHE CIRC. %1  prof.%2 ==="
 en: "=== CIRC. POCKET %1  depth %2 ==="

[*]
 fr: "  Logique modeUsin: 0=Ebauche+Finition  1=Ebauche seule  2=Finition seule"
 en: "  Machining mode: 0=Roughing+Finishing  1=Roughing only  2=Finishing only"

[*]
 fr: "Centre poche circ."
 en: "Circ. pocket centre"

[*]
 fr: "Surep. finition : lat %1  fond %2"
 en: "Finishing allowance: side %1  floor %2"

[*]
 fr: "Degagement paroi"
 en: "Clear from wall"

[*]
 fr: "Saut de bride"
 en: "Clearance height"

[*]
 fr: "-- Ebauche circ. --"
 en: "-- Circ. roughing --"

[*]
 fr: "Passe %1  Z=%2"
 en: "Pass %1  Z=%2"

[*]
 fr: "Fermeture"
 en: "Closing"

[*]
 fr: "-- Finition fond circ. --"
 en: "-- Circ. floor finishing --"

[*]
 fr: "Rapide fond ebauche + approche"
 en: "Rapid to roughed floor + approach"

[*]
 fr: "-- Finition paroi circ. --"
 en: "-- Circ. side finishing --"

[*]
 fr: "Rapide zone ebauchee"
 en: "Rapid in roughed area"

[*]
 fr: "Entree cercle"
 en: "Circle approach"

[*]
 fr: "Cercle finition"
 en: "Finishing circle"

[*]
 fr: "Degagement"
 en: "Clearance"

[*]
 fr: "Fin paroi passe %1 Z=%2"
 en: "Side finishing pass %1 Z=%2"

[*]
 fr: "-- Finition paroi directe (surepLat=0) --"
 en: "-- Direct side finishing (side allowance=0) --"

[*]
 fr: "lecture impossible : "
 en: "unable to read: "

[*]
 fr: "contour vide : "
 en: "empty contour: "

[*]
 fr: "contour non ferme : "
 en: "contour not closed: "

[*]
 fr: "POCHE CONTOUR SKIP : "
 en: "CONTOUR POCKET SKIPPED: "

[*]
 fr: "prise de passe invalide"
 en: "invalid infeed"

[*]
 fr: "outil %1 absent de la table"
 en: "tool %1 not in the tool table"

[*]
 fr: "CONTOUR IGNORE : "
 en: "CONTOUR IGNORED: "

[*]
 fr: "POCHE IGNOREE (profondeur nulle) : "
 en: "POCKET IGNORED (zero depth): "

[*]
 fr: "aucune poche dans la liste"
 en: "no pocket in the list"

[*]
 fr: "ATTENTION : ilot %1 s'arrete a Z%2, fond a Z%3 -> ilot prolonge jusqu'au fond"
 en: "WARNING: island %1 stops at Z%2, floor at Z%3 -> island extended to the floor"

[*]
 fr: "Tranche Z%1 a Z%2 trop etroite pour l'outil D%3"
 en: "Slice Z%1 to Z%2 too narrow for tool D%3"

[*]
 fr: "ATTENTION : au-dessus de Z%1 la zone est supposee DEJA VIDE (poche a Z depart). Descente en avance jusqu'a Z%1."
 en: "WARNING: above Z%1 the area is assumed ALREADY CLEARED (pocket at start Z). Feed plunge down to Z%1."

[*]
 fr: "poche trop etroite pour l'outil D%1"
 en: "pocket too narrow for tool D%1"

[*]
 fr: "POCHE CONTOUR : %1 poche(s), %2 ilot(s), %3 tranche(s), passe=%4"
 en: "CONTOUR POCKET: %1 pocket(s), %2 island(s), %3 slice(s), pass=%4"

[*]
 fr: "  ilot  %1 : Z%2 a Z%3"
 en: "  island  %1: Z%2 to Z%3"

[*]
 fr: "  poche %1 : prof %2"
 en: "  pocket %1: depth %2"

[*]
 fr: "ATTENTION : avance pendulaire non definie -> avance de descente utilisee"
 en: "WARNING: reciprocating feed not set -> plunging feed used"

[*]
 fr: "Helice impossible (zone trop etroite) -> rampe"
 en: "Helix impossible (area too narrow) -> ramp"

[*]
 fr: "Plongee helice"
 en: "Helical plunge"

[*]
 fr: "Rampe impossible (zone trop etroite) -> plongee directe"
 en: "Ramp impossible (area too narrow) -> straight plunge"

[*]
 fr: "Plongee rampe"
 en: "Ramp plunge"

[*]
 fr: "ATTENTION : point d'entree X%1 Y%2 hors zone ou trop pres d'une paroi -> point calcule"
 en: "WARNING: entry point X%1 Y%2 outside the area or too close to a wall -> computed point"

[*]
 fr: "-- EBAUCHE : ae=%1, plongee %2 --"
 en: "-- ROUGHING: ae=%1, plunge %2 --"

[*]
 fr: "Tranche Z%1 a Z%2 : %3 passe(s)"
 en: "Slice Z%1 to Z%2: %3 pass(es)"

[*]
 fr: "-- FINITION FONDS --"
 en: "-- FLOOR FINISHING --"

[*]
 fr: "Fond Z%1"
 en: "Floor Z%1"

[*]
 fr: "-- FINITION PAROIS --"
 en: "-- SIDE FINISHING --"

[*]
 fr: "BLOC %1 - POCHE RECTANGULAIRE"
 en: "BLOCK %1 - RECTANGULAR POCKET"

[*]
 fr: "=== POCHE RECT. %1 x %2  prof.%3 ==="
 en: "=== RECT. POCKET %1 x %2  depth %3 ==="

[*]
 fr: "  Phase3 finition paroi: approche arc tangentiel — NE PAS MODIFIER"
 en: "  Phase 3 side finishing: tangential arc approach"

[*]
 fr: "Centre poche"
 en: "Pocket centre"

[*]
 fr: "-- Ebauche --"
 en: "-- Roughing --"

[*]
 fr: "-- Finition fond --"
 en: "-- Floor finishing --"

[*]
 fr: "Degagement biais"
 en: "Angled clearance"

[*]
 fr: "ATTENTION rayon outil trop grand - rayons de coin non respectes"
 en: "WARNING tool radius too large - corner radii not respected"

[*]
 fr: "-- Finition paroi --"
 en: "-- Side finishing --"

[*]
 fr: "Finition paroi passe %1  Z=%2"
 en: "Side finishing pass %1  Z=%2"

[*]
 fr: "Approche XY"
 en: "XY approach"

[*]
 fr: "Plongee finition paroi"
 en: "Side finishing plunge"

[*]
 fr: "Arc entree tangentiel"
 en: "Tangential approach arc"

[*]
 fr: "Arc sortie tangentiel"
 en: "Tangential departure arc"

[*]
 fr: "BLOC %1 - RAINURE"
 en: "BLOCK %1 - SLOT"

[*]
 fr: "ERREUR : longueur ou largeur nulle"
 en: "ERROR: zero length or width"

[*]
 fr: "ERREUR : rainure fermee plus courte que sa largeur"
 en: "ERROR: closed slot shorter than its width"

[*]
 fr: "ERREUR : rainure ouverte plus courte que le rayon du fond"
 en: "ERROR: open slot shorter than the end radius"

[*]
 fr: "ERREUR : rainure plus etroite que l'outil"
 en: "ERROR: slot narrower than the tool"

[*]
 fr: "ATTENTION surep. laterale > jeu outil/rainure : ebauche sur l'axe"
 en: "WARNING side allowance > tool/slot clearance: roughing on the axis"

[*]
 fr: "ouverte d'un cote"
 en: "open on one side"

[*]
 fr: "ouverte des deux cotes"
 en: "open on both sides"

[*]
 fr: "=== RAINURE %1 x %2  prof.%3  %4%5  ref %6  angle %7 ==="
 en: "=== SLOT %1 x %2  depth %3  %4%5  ref %6  angle %7 ==="

[*]
 fr: " (gauche)"
 en: " (left)"

[*]
 fr: " (droite)"
 en: " (right)"

[*]
 fr: "Descente hors matiere"
 en: "Plunge outside the material"

[*]
 fr: "ATTENTION rainure trop courte et trop etroite : plongee directe"
 en: "WARNING slot too short and too narrow: straight plunge"

[*]
 fr: "Pos. plongee"
 en: "Plunge pos."

[*]
 fr: "Axe"
 en: "Axis"

[*]
 fr: "Pos. rampe"
 en: "Ramp pos."

[*]
 fr: "Rampe"
 en: "Ramp"

[*]
 fr: "Axe au fond"
 en: "Axis at the bottom"

[*]
 fr: "Pos. helice"
 en: "Helix pos."

[*]
 fr: "Tour a plat"
 en: "Flat turn"

[*]
 fr: "Boucle"
 en: "Loop"

[*]
 fr: "Retour axe"
 en: "Back to axis"

[*]
 fr: "Passe en U"
 en: "U pass"

[*]
 fr: "Lignes"
 en: "Lines"

[*]
 fr: "Lignes traversantes"
 en: "Through lines"

[*]
 fr: "Passe Z"
 en: "Pass Z"

[*]
 fr: "-- Finition flancs --"
 en: "-- Side finishing --"

[*]
 fr: "Finition flancs Z"
 en: "Side finishing Z"

[*]
 fr: "Centre rainure"
 en: "Slot centre"

[*]
 fr: "Plongee (zone ebauchee)"
 en: "Plunge (roughed area)"

[*]
 fr: "Flanc"
 en: "Side"

[*]
 fr: "Fin rainure"
 en: "End of slot"

[*]
 fr: "BLOC %1 - SURFACAGE"
 en: "BLOCK %1 - FACE MILLING"

[*]
 fr: "ERREUR : 1er ou 2e cote nul"
 en: "ERROR: 1st or 2nd side length is zero"

[*]
 fr: "ERREUR : 4 parois = une poche (il faut au moins un cote libre)"
 en: "ERROR: 4 walls = a pocket (at least one side must be free)"

[*]
 fr: "aller-retour, changement de ligne dehors"
 en: "reciprocating, stepover outside"

[*]
 fr: "aller-retour, changement de ligne en bord"
 en: "reciprocating, stepover at the edge"

[*]
 fr: "un sens, retour dehors"
 en: "one way, return outside"

[*]
 fr: "un sens, fin de ligne en bord (descente hors matiere)"
 en: "one way, line ends at the edge (plunge outside the material)"

[*]
 fr: "=== SURFACAGE %1 x %2  prof.%3  pas %4  %5%6 ==="
 en: "=== FACE MILLING %1 x %2  depth %3  stepover %4  %5%6 ==="

[*]
 fr: "  sans paroi"
 en: "  no wall"

[*]
 fr: "  parois"
 en: "  walls"

[*]
 fr: "!! surface trop etroite pour l'outil entre les parois"
 en: "!! surface too narrow for the tool between the walls"

[*]
 fr: "-- Finition parois --"
 en: "-- Wall finishing --"

[*]
 fr: "Fin surfacage"
 en: "End of face milling"

[*]
 fr: "modele 3D vide ou introuvable"
 en: "3D model empty or not found"

[*]
 fr: "( Appel outil"
 en: "( Tool call"

[*]
 fr: "Ébauche par couches"
 en: "Roughing by layers"

[*]
 fr: "Finition Z constant"
 en: "Z-level finishing"

[*]
 fr: "Finition balayage"
 en: "Raster finishing"

[*]
 fr: "Finition Z constant puis balayage"
 en: "Z-level then raster finishing"

[*]
 fr: "Finition mixte"
 en: "Mixed finishing"

[*]
 fr: "Contournage"
 en: "Contouring"

[*]
 fr: "Ébauche 3D"
 en: "3D roughing"

[*]
 fr: "Contournage 3D"
 en: "3D contouring"

[*]
 fr: "Finition Z const. + balayage"
 en: "Z-level + raster finishing"

[*]
 fr: "Finition escargot"
 en: "Spiral finishing"

[*]
 fr: "Finition écart constant"
 en: "Constant stepover finishing"

[*]
 fr: "Usinage 3D"
 en: "3D machining"

[*]
 fr: "pas d'ébauche avant : la boule prend toute la matière — ajouter une ébauche avant, ou cocher « Passes en profondeur »"
 en: "no roughing before: the ball mill takes all the material — add a roughing before, or tick \"Depth passes\""

[*]
 fr: "sort de la zone de l'ébauche : matière non ébauchée — mettre l'ébauche sur « Toute la pièce », ou cocher « Passes en profondeur »"
 en: "goes outside the roughed area: unroughed material — set the roughing to \"Whole workpiece\", or tick \"Depth passes\""

[*]
 fr: "!! Usinage 3D : aucune operation"
 en: "!! 3D machining: no operation"

[*]
 fr: "!! ATTENTION : "
 en: "!! WARNING: "

[*]
 fr: "===== USINAGE 3D : "
 en: "===== 3D MACHINING: "

[*]
 fr: "!! aucun fichier 3D"
 en: "!! no 3D file"

[*]
 fr: "Hauteur de securite"
 en: "Safety height"

[*]
 fr: "!! contournage : outil absent ou sans rayon dans le tableau"
 en: "!! contouring: tool missing or without radius in the table"

[*]
 fr: "!! contournage : rien a usiner"
 en: "!! contouring: nothing to machine"

[*]
 fr: "!! contournage : contour de la piece introuvable"
 en: "!! contouring: workpiece contour not found"

[*]
 fr: "CONTOURNAGE  T%1 %2  jusqu'a Z%3  passe %4  surep. %5%6"
 en: "CONTOURING  T%1 %2  down to Z%3  pass %4  allow. %5%6"

[*]
 fr: "  + finition a 0"
 en: "  + finishing at 0"

[*]
 fr: "Fin contournage"
 en: "End of contouring"

[*]
 fr: "Matiere restante : calcul sur le brut deja usine par les operations precedentes"
 en: "Rest material: computed on the blank already machined by the previous operations"

[*]
 fr: "!! ebauche : outil d'ebauche absent ou sans rayon dans le tableau"
 en: "!! roughing: roughing tool missing or without radius in the table"

[*]
 fr: "EBAUCHE  T%1 %2  %3 couches  surep. lat %4 / fond %5"
 en: "ROUGHING  T%1 %2  %3 layers  side allow. %4 / floor %5"

[*]
 fr: "    passes de l'exterieur vers la piece, sens %1, pas %2 mm, entree dans le vide ou en rampe %3 deg"
 en: "    passes from the outside towards the workpiece, direction %1, stepover %2 mm, entry in the air or ramp %3 deg"

[*]
 fr: "Depart dans le vide"
 en: "Start in the air"

[*]
 fr: "Descente dans le vide"
 en: "Plunge in the air"

[*]
 fr: "Entree de cote"
 en: "Side entry"

[*]
 fr: "Entree en rampe"
 en: "Ramp entry"

[*]
 fr: "--- Couche %1/%2  Z%3%4 ---"
 en: "--- Layer %1/%2  Z%3%4 ---"

[*]
 fr: "  (fond plat)"
 en: "  (flat floor)"

[*]
 fr: "    plus de matiere a ce Z"
 en: "    no more material at this Z"

[*]
 fr: "    rien autour de la piece a ce Z"
 en: "    nothing around the workpiece at this Z"

[*]
 fr: "    surfacage de l'exterieur vers le centre"
 en: "    facing from the outside towards the centre"

[*]
 fr: "Fin ebauche"
 en: "End of roughing"

[*]
 fr: "!! finition : outil de finition absent ou sans rayon dans le tableau"
 en: "!! finishing: finishing tool missing or without radius in the table"

[*]
 fr: "FINITION  T%1 %2 (%3)  suit la surface, ecart %4 mm, chemin du centre calcule"
 en: "FINISHING  T%1 %2 (%3)  follows the surface, stepover %4 mm, centre path computed"

[*]
 fr: "FINITION  T%1 %2 (%3)  %4 couches : pas max %5 mm, ecart max %6 mm, chemin du centre calcule"
 en: "FINISHING  T%1 %2 (%3)  %4 layers: max step %5 mm, max stepover %6 mm, centre path computed"

[*]
 fr: "MIXTE : parois (> %1 deg) en Z constant pas %2 mm = ecart x sin %1 deg (hypotenuse <= %3 mm), dessus en ecart constant %3 mm"
 en: "MIXED: walls (> %1 deg) in Z-level step %2 mm = stepover x sin %1 deg (hypotenuse <= %3 mm), top in constant stepover %3 mm"

[*]
 fr: "--- Finition %1/%2  Z%3%4 ---"
 en: "--- Finishing %1/%2  Z%3%4 ---"

[*]
 fr: "  morceau %1"
 en: "  piece %1"

[*]
 fr: "FINITION Z CONSTANT  %1 zone(s), chacune de haut en bas"
 en: "Z-LEVEL FINISHING  %1 zone(s), each from top to bottom"

[*]
 fr: "--- Zone %1 : %2 morceau(x) ---"
 en: "--- Zone %1: %2 piece(s) ---"

[*]
 fr: "--- Finition %1/%2  Z%3 ---"
 en: "--- Finishing %1/%2  Z%3 ---"

[*]
 fr: "--- Finition zone plate Z%1 : vidage, pas %2 ---"
 en: "--- Flat area finishing Z%1: clearing, stepover %2 ---"

[*]
 fr: "FINITION BALAYAGE  %1 lignes a %2 deg, ecart %3 mm, %4"
 en: "RASTER FINISHING  %1 lines at %2 deg, stepover %3 mm, %4"

[*]
 fr: "FINITION ESCARGOT  %1 tours, ecart %2 mm, depart %3, %4"
 en: "SPIRAL FINISHING  %1 turns, stepover %2 mm, start %3, %4"

[*]
 fr: "FINITION ECART CONSTANT  %1 passes, ecart %2 mm mesure le long de la surface, depart exterieur, %3"
 en: "CONSTANT STEPOVER FINISHING  %1 passes, stepover %2 mm measured along the surface, start outside, %3"

[*]
 fr: "--- Remplissage des coutures : %1 morceaux (ecart > %2 mm entre passes) ---"
 en: "--- Seam filling: %1 pieces (stepover > %2 mm between passes) ---"

[*]
 fr: "--- balayage : passe finale sur la surface ---"
 en: "--- raster: final pass on the surface ---"

[*]
 fr: "--- balayage en profondeur : couche Z%1 ---"
 en: "--- raster in depth: layer Z%1 ---"

[*]
 fr: "Fin finition"
 en: "End of finishing"

[*]
 fr: "!! ATTENTION : matiere non ebauchee sous la finition, jusqu'a %1 mm (X%2..%3 Y%4..%5) - ajouter une ebauche ou une reprise"
 en: "!! WARNING: unroughed material under the finishing, up to %1 mm (X%2..%3 Y%4..%5) - add a roughing or a rest machining"

[*]
 fr: "Ouvrir"
 en: "Open"

[*]
 fr: "Voulez-vous copier « %1 » vers le dossier du programme en cours ?\n\n%2\n\nOui : copie (conseillé, le programme le retrouvera toujours)\nNon : l'utiliser là où il est"
 en: "Copy \"%1\" to the folder of the current program?\n\n%2\n\nYes: copy (recommended, the program will always find it)\nNo: use it where it is"

[*]
 fr: "« %1 » existe déjà dans ce dossier. Le remplacer ?\n(Non : garder celui qui y est)"
 en: "\"%1\" already exists in this folder. Replace it?\n(No: keep the one that is there)"

[*]
 fr: "Copie impossible, le fichier est utilisé là où il est."
 en: "Copy failed, the file is used where it is."

[*]
 fr: "« %1 » existe déjà. Le remplacer ?"
 en: "\"%1\" already exists. Replace it?"

[*]
 fr: "POSITION · PIÈCE"
 en: "POSITION · WORKPIECE"

[*]
 fr: "Pièce"
 en: "Workpiece"

[*]
 fr: "Reste"
 en: "To go"

[*]
 fr: "OUTIL"
 en: "TOOL"

[*]
 fr: "S 0 tr/min"
 en: "S 0 rpm"

[*]
 fr: "PUPITRE"
 en: "CONSOLE"

[*]
 fr: "Départ"
 en: "Start"

[*]
 fr: "Arrêt av."
 en: "Feed hold"

[*]
 fr: "Départ cycle : lance le programme chargé dans CNC12"
 en: "Cycle start: runs the program loaded in CNC12"

[*]
 fr: "Arrêt d'avance (feed hold)"
 en: "Feed hold"

[*]
 fr: "Arrêt du cycle"
 en: "Cycle stop"

[*]
 fr: "Reset CNC12 (efface l'alarme)"
 en: "CNC12 reset (clears the alarm)"

[*]
 fr: "▦  BLOCS"
 en: "▦  BLOCKS"

[*]
 fr: "Aucun programme — touche « Charger programme »"
 en: "No program — press \"Load program\""

[*]
 fr: "PROGRAMME"
 en: "PROGRAM"

[*]
 fr: "0:00:00 écoulé"
 en: "0:00:00 elapsed"

[*]
 fr: "VUE 3D — EN DIRECT"
 en: "3D VIEW — LIVE"

[*]
 fr: "Outil"
 en: "Tool"

[*]
 fr: "Parcours"
 en: "Toolpath"

[*]
 fr: "Préparation de la vue 3D…"
 en: "Preparing the 3D view…"

[*]
 fr: "Aucun message de CNC12."
 en: "No message from CNC12."

[*]
 fr: "Programme"
 en: "Program"

[*]
 fr: "G-code pas généré"
 en: "G-code not generated"

[*]
 fr: "USINAGE 3D"
 en: "3D MACHINING"

[*]
 fr: "EBAUCHE"
 en: "ROUGHING"

[*]
 fr: "ÉBAUCHE"
 en: "ROUGHING"

[*]
 fr: "Z CONSTANT"
 en: "Z-LEVEL"

[*]
 fr: "BALAYAGE"
 en: "RASTER"

[*]
 fr: "MIXTE"
 en: "MIXED"

[*]
 fr: "POCHE CONTOUR"
 en: "CONTOUR POCKET"

[*]
 fr: "POCHE CIRC"
 en: "CIRCULAR POCKET"

[*]
 fr: "POCHE"
 en: "POCKET"

[*]
 fr: "FRAISAGE TROU"
 en: "HOLE MILLING"

[*]
 fr: "POINTAGE"
 en: "SPOT DRILLING"

[*]
 fr: "TARAUDAGE"
 en: "TAPPING"

[*]
 fr: "ALESAGE"
 en: "BORING"

[*]
 fr: "SURFACAGE"
 en: "FACE MILLING"

[*]
 fr: "RAINURE CIRC"
 en: "CIRCULAR SLOT"

[*]
 fr: "RAINURE"
 en: "SLOT"

[*]
 fr: "TENON CIRC"
 en: "CIRCULAR STUD"

[*]
 fr: "TENON"
 en: "STUD"

[*]
 fr: "  Programme sans découpage en blocs — voir G-CODE"
 en: "  Program not split into blocks — see G-CODE"

[*]
 fr: "▶ en cours"
 en: "▶ running"

[*]
 fr: "%1 écoulé   ·   ≈ %2 restant"
 en: "%1 elapsed   ·   ≈ %2 left"

[*]
 fr: "POSITION · RESTE À PARCOURIR"
 en: "POSITION · DISTANCE TO GO"

[*]
 fr: "S %1 tr/min"
 en: "S %1 rpm"

[*]
 fr: "CNC12 : "
 en: "CNC12: "

[*]
 fr: "Choisissez d'abord un bloc dans la liste (un clic)."
 en: "Choose a block in the list first (one click)."

[*]
 fr: "Aucun programme chargé."
 en: "No program loaded."

[*]
 fr: "Programme sans blocs EazyNC : impossible de le découper."
 en: "Program without EazyNC blocks: cannot split it."

[*]
 fr: "== %1 : %2 (extrait de %3) =="
 en: "== %1 : %2 (taken from %3) =="

[*]
 fr: "BLOC SEUL"
 en: "SINGLE BLOCK"

[*]
 fr: "A PARTIR DU BLOC"
 en: "FROM BLOCK"

[*]
 fr: "outil remis : programme partiel"
 en: "tool restored: partial program"

[*]
 fr: "Pas d'appel d'outil trouvé dans ce bloc : programme partiel refusé."
 en: "No tool call found in this block: partial program refused."

[*]
 fr: "Écriture impossible : "
 en: "Unable to write: "

[*]
 fr: "BUREAU"
 en: "DESKTOP"

[*]
 fr: "TÉLÉCHARGEMENTS"
 en: "DOWNLOADS"

[*]
 fr: "Convertisseur CAO — "
 en: "CAD converter — "

[*]
 fr: "Vue 3D"
 en: "3D view"

[*]
 fr: "Contours 2D"
 en: "2D contours"

[*]
 fr: "Passe ébauche"
 en: "Roughing pass"

[*]
 fr: "Couches Z"
 en: "Z layers"

[*]
 fr: "Nouveau dossier"
 en: "New folder"

[*]
 fr: "Erreur"
 en: "Error"

[*]
 fr: "Impossible de creer le dossier."
 en: "Unable to create the folder."

[*]
 fr: "Nouveau programme EazyNC"
 en: "New EazyNC program"

[*]
 fr: "Impossible de creer le fichier."
 en: "Unable to create the file."

[*]
 fr: "Impossible de renommer."
 en: "Unable to rename."

[*]
 fr: "Supprimer"
 en: "Delete"

[*]
 fr: "Supprimer \"%1\" ?"
 en: "Delete \"%1\"?"

[*]
 fr: "Impossible de supprimer."
 en: "Unable to delete."

[*]
 fr: "Copier sous le nom"
 en: "Copy as"

[*]
 fr: "Impossible de copier."
 en: "Unable to copy."

[*]
 fr: "TYPE:\nTOUS"
 en: "TYPE:\nALL"

[*]
 fr: "%1 objet(s)"
 en: "%1 item(s)"

[*]
 fr: "%1 Go libres"
 en: "%1 GB free"

[*]
 fr: "%1 Ko"
 en: "%1 KB"

[*]
 fr: "%1 Mo"
 en: "%1 MB"

[*]
 fr: "Nom :"
 en: "Name:"

[*]
 fr: "Aucun fichier selectionne"
 en: "No file selected"

[*]
 fr: "Fichier NC vide"
 en: "Empty NC file"

[*]
 fr: "  — generer le .nc"
 en: "  — generate the .nc"

[*]
 fr: "Erreur .cnt"
 en: ".cnt error"

[*]
 fr: "Erreur DXF"
 en: "DXF error"

[*]
 fr: "BLOC %1"
 en: "BLOCK %1"

[*]
 fr: " mm/dt x"
 en: " mm/tooth x"

[*]
 fr: " | DL=%1mm → ajuster Z de %2mm"
 en: " | DL=%1mm → shift Z by %2mm"

[*]
 fr: "( DL=%1mm : decaler tous les Z de %2mm dans ce bloc )"
 en: "( DL=%1mm : shift every Z by %2mm in this block )"

[*]
 fr: "Correcteur longueur DL"
 en: "Tool length offset DL"

[*]
 fr: "Arrêt broche"
 en: "Spindle stop"

[*]
 fr: "Arrêt arrosage"
 en: "Coolant off"

[*]
 fr: "  Genere par EazyNC"
 en: "  Generated by EazyNC"

[*]
 fr: "Retour Z home, effacer compensation longueur"
 en: "Z home return, cancel tool length compensation"

[*]
 fr: "Retour point de reference (Z)"
 en: "Return to reference point (Z)"

[*]
 fr: "Mode absolu, effacer compensation longueur"
 en: "Absolute mode, cancel tool length compensation"

[*]
 fr: "Plan XY, comp outil inactive"
 en: "XY plane, tool compensation off"

[*]
 fr: "Unites : millimetres"
 en: "Units: millimetres"

[*]
 fr: "Annulation cycles"
 en: "Cancel canned cycles"

[*]
 fr: "Mode absolu"
 en: "Absolute mode"

[*]
 fr: "Retour plan initial cycles"
 en: "Return to initial plane in cycles"

[*]
 fr: "Retour Z home, effacer comp longueur"
 en: "Z home return, cancel length comp."

[*]
 fr: "Effacer comp longueur"
 en: "Cancel length comp."

[*]
 fr: "Comp outil inactif"
 en: "Tool comp. off"

[*]
 fr: "Arrosage Off"
 en: "Coolant off"

[*]
 fr: "Cycles annules"
 en: "Cycles cancelled"

[*]
 fr: "Fin de programme"
 en: "End of program"

[*]
 fr: "ERREUR : diamètre fraise (DR) non défini."
 en: "ERROR: cutter diameter (DR) not set."

[*]
 fr: "ERREUR : fraise Ø%1 mm trop grande pour trou Ø%2 mm."
 en: "ERROR: cutter Ø%1 mm too large for hole Ø%2 mm."

[*]
 fr: "AVERT. : risque d'îlot central — Ø fraise %1 < Ø trou / 3 (%2)."
 en: "WARN.: risk of a central core — cutter Ø %1 < hole Ø / 3 (%2)."

[*]
 fr: "ERREUR : pas hélicoïdal doit être > 0."
 en: "ERROR: helical pitch must be > 0."

[*]
 fr: "AVERT. : pas hélicoïdal supérieur à la profondeur totale."
 en: "WARN.: helical pitch larger than the total depth."

[*]
 fr: "ERREUR : profondeur doit être > 0."
 en: "ERROR: depth must be > 0."

[*]
 fr: "ERREUR : avance de perçage non définie."
 en: "ERROR: drilling feed not set."

[*]
 fr: "ERREUR : vitesse broche non définie."
 en: "ERROR: spindle speed not set."

[*]
 fr: "G53 Z0  ( Degagement Z en haut apres M6 )"
 en: "G53 Z0  ( Z retract to the top after M6 )"

[*]
 fr: "Parois (limites)"
 en: "Walls (limits)"

[*]
 fr: "Contre une paroi l'outil s'arrête, il sort par les côtés libres"
 en: "Against a wall the tool stops, it leaves through the free sides"

[*]
 fr: "Aller-retour, changement de ligne dehors"
 en: "Reciprocating, stepover outside"

[*]
 fr: "Aller-retour, changement de ligne en bord"
 en: "Reciprocating, stepover at the edge"

[*]
 fr: "Un sens, retour dehors en rapide"
 en: "One way, rapid return outside"

[*]
 fr: "Un sens, fin de ligne au bord"
 en: "One way, line ends at the edge"

[*]
 fr: "Escargot (de l'extérieur vers le centre)"
 en: "Spiral (from the outside to the centre)"

[*]
 fr: "Le décalage entre lignes se fait hors de la pièce"
 en: "The stepover between lines is done outside the workpiece"

[*]
 fr: "Le décalage se fait centre outil sur le bord de la pièce"
 en: "The stepover is done with the tool centre on the workpiece edge"

[*]
 fr: "Toutes les lignes dans le même sens, retour dégagé"
 en: "All lines in the same direction, retracted return"

[*]
 fr: "Fin au bord, remontée, redescente hors matière"
 en: "Ends at the edge, retracts, plunges again outside the material"

[*]
 fr: "Boucles fermées qui se resserrent, finit au centre"
 en: "Closed loops getting tighter, ends at the centre"

[*]
 fr: "Plongée hélicoïdale"
 en: "Helical plunge"

[*]
 fr: "Plongée en rampe"
 en: "Ramp plunge"

[*]
 fr: "Plongée directe"
 en: "Straight plunge"

[*]
 fr: "L'outil descend en tournant sur un cercle"
 en: "The tool goes down turning on a circle"

[*]
 fr: "L'outil descend en aller-retour sur une ligne"
 en: "The tool goes down back and forth on a line"

[*]
 fr: "L'outil descend tout droit : avance réduite"
 en: "The tool goes straight down: reduced feed"

[*]
 fr: "Profondeur de passe"
 en: "Plunging depth"

[*]
 fr: "Profondeur totale"
 en: "Total depth"

[*]
 fr: "Passe"
 en: "Pass"

[*]
 fr: "Profondeur"
 en: "Depth"

[*]
 fr: "Z approche et saut de bride"
 en: "Z approach and clearance height"

[*]
 fr: "Rapide jusqu'au Z approche"
 en: "Rapid down to Z approach"

[*]
 fr: "Avance travail sous le Z approche"
 en: "Machining feed below Z approach"

[*]
 fr: "Retour en rapide au saut de bride"
 en: "Rapid return to clearance height"

[*]
 fr: "Recouvrement entre passes"
 en: "Stepover between passes"

[*]
 fr: "Ø outil"
 en: "Tool Ø"

[*]
 fr: "Surépaisseur latérale"
 en: "Side allowance"

[*]
 fr: "surép."
 en: "allow."

[*]
 fr: "Après ébauche : matière laissée sur la paroi"
 en: "After roughing: material left on the wall"

[*]
 fr: "Finition : l'outil enlève la surépaisseur"
 en: "Finishing: the tool removes the allowance"

[*]
 fr: "Surépaisseur de fond"
 en: "Floor allowance"

[*]
 fr: "surép. fond"
 en: "floor allow."

[*]
 fr: "Après ébauche : matière laissée au fond"
 en: "After roughing: material left on the floor"

[*]
 fr: "Finition du fond à la cote"
 en: "Floor finished to size"

[*]
 fr: "Fraisage en avalant (M3)"
 en: "Climb milling (M3)"

[*]
 fr: "Fraisage en opposition (M3)"
 en: "Conventional milling (M3)"

[*]
 fr: "Matière à droite du sens d'avance : copeau épais vers mince"
 en: "Material on the right of the feed direction: thick to thin chip"

[*]
 fr: "Matière à gauche du sens d'avance : copeau mince vers épais"
 en: "Material on the left of the feed direction: thin to thick chip"

[*]
 fr: "Rayon d'angle de la poche"
 en: "Pocket corner radius"

[*]
 fr: "0 = angle vif (le rayon de l'outil reste)"
 en: "0 = sharp corner (the tool radius remains)"

[*]
 fr: "Longueur x largeur"
 en: "Length x width"

[*]
 fr: "Longueur"
 en: "Length"

[*]
 fr: "Largeur"
 en: "Width"

[*]
 fr: "Diamètre de la poche"
 en: "Pocket diameter"

[*]
 fr: "Diamètre"
 en: "Diameter"

[*]
 fr: "Position angulaire"
 en: "Angular position"

[*]
 fr: "Position de la poche"
 en: "Pocket position"

[*]
 fr: "le centre"
 en: "the centre"

[*]
 fr: "le coin %1"
 en: "corner %1"

[*]
 fr: "La poche tourne autour du centre, placé sur le X / Y"
 en: "The pocket rotates around the centre, placed on X / Y"

[*]
 fr: "La poche tourne autour du coin %1, placé sur le X / Y"
 en: "The pocket rotates around corner %1, placed on X / Y"

[*]
 fr: "%1 de la poche se place sur le X / Y"
 en: "%1 of the pocket is placed on X / Y"

[*]
 fr: "Paroi X+"
 en: "Wall X+"

[*]
 fr: "Paroi Y+"
 en: "Wall Y+"

[*]
 fr: "1er côté (± X) et 2e côté (± Y)"
 en: "1st side (± X) and 2nd side (± Y)"

[*]
 fr: "point de départ X / Y"
 en: "start point X / Y"

[*]
 fr: "1er côté −"
 en: "1st side −"

[*]
 fr: "1er côté +"
 en: "1st side +"

[*]
 fr: "2e côté +"
 en: "2nd side +"

[*]
 fr: "Signe − : la surface part vers X−"
 en: "Sign −: the surface goes towards X−"

[*]
 fr: "Signe + : la surface part vers X+"
 en: "Sign +: the surface goes towards X+"

[*]
 fr: "Profondeur à surfacer"
 en: "Depth to face"

[*]
 fr: "L'outil sort complètement de la pièce à chaque passe"
 en: "The tool fully leaves the workpiece on every pass"

[*]
 fr: "Z fond"
 en: "Z floor"

[*]
 fr: "Finition : une passe au Z final"
 en: "Finishing: one pass at final Z"

[*]
 fr: "Surépaisseur latérale (paroi)"
 en: "Side allowance (wall)"

[*]
 fr: "Après ébauche : matière laissée contre la paroi"
 en: "After roughing: material left against the wall"

[*]
 fr: "Finition : l'outil longe la paroi"
 en: "Finishing: the tool runs along the wall"

[*]
 fr: "Rayon d'angle entre parois"
 en: "Corner radius between walls"

[*]
 fr: "Rayon ≥ rayon outil, sinon angle vif (R outil)"
 en: "Radius ≥ tool radius, otherwise sharp corner (tool R)"

[*]
 fr: "pas = recouvrement % × Ø outil"
 en: "stepover = overlap % × tool Ø"

[*]
 fr: "Approche latérale (côté libre)"
 en: "Side approach (free side)"

[*]
 fr: "descente en Z ici"
 en: "Z plunge here"

[*]
 fr: "L'outil descend hors matière puis attaque par le côté"
 en: "The tool goes down outside the material, then cuts from the side"

[*]
 fr: "Longueur et largeur de rainure"
 en: "Slot length and width"

[*]
 fr: "Longueur (bout à bout)"
 en: "Length (end to end)"

[*]
 fr: "Bouts arrondis : rayon = largeur / 2"
 en: "Rounded ends: radius = width / 2"

[*]
 fr: "Point de référence (sur l'axe)"
 en: "Reference point (on the axis)"

[*]
 fr: "1  extrémité gauche"
 en: "1  left end"

[*]
 fr: "2  centre arrondi gauche"
 en: "2  left arc centre"

[*]
 fr: "4  centre arrondi droit"
 en: "4  right arc centre"

[*]
 fr: "5  extrémité droite"
 en: "5  right end"

[*]
 fr: "point de référence"
 en: "reference point"

[*]
 fr: "La rainure tourne autour du point de référence"
 en: "The slot rotates around the reference point"

[*]
 fr: "Rainure fermée (prisonnière)"
 en: "Closed slot"

[*]
 fr: "Descente en rampe le long de l'axe"
 en: "Ramp plunge along the axis"

[*]
 fr: "Puis tours le long des flancs"
 en: "Then loops along the sides"

[*]
 fr: "Rainure ouverte d'un côté"
 en: "Slot open on one side"

[*]
 fr: "Descente hors matière, entrée par le bout ouvert"
 en: "Plunge outside the material, entry through the open end"

[*]
 fr: "Passe en U le long des flancs et du fond"
 en: "U pass along the sides and the end"

[*]
 fr: "Rainure ouverte des deux côtés"
 en: "Slot open on both sides"

[*]
 fr: "Descente hors matière, lignes traversantes"
 en: "Plunge outside the material, through lines"

[*]
 fr: "Changement de ligne hors de la pièce"
 en: "Stepover outside the workpiece"

[*]
 fr: "Flancs en avalant (sens trigo vu de dessus)"
 en: "Sides in climb milling (counter-clockwise seen from above)"

[*]
 fr: "Rainures en T"
 en: "T-slots"

[*]
 fr: "Martyr bois"
 en: "Wooden spoilboard"

[*]
 fr: "Aluminium lisse"
 en: "Smooth aluminium"

[*]
 fr: "Acier taraudé"
 en: "Tapped steel"

[*]
 fr: "interface en francais sans traduction."
 en: "interface in French without translation."

[*]
 fr: "%1 — REFUSÉ par CNC12 (code %2) : rien n'a été exécuté. N'appuie PAS sur Départ cycle : ça lancerait le programme chargé%3."
 en: "%1 — REFUSED by CNC12 (code %2): nothing was executed. Do NOT press Cycle start: it would run the loaded program%3."

[*]
 fr: "⚠ IMD "
 en: "⚠ MDI "

[*]
 fr: "taille mini"
 en: "minimum size"

[*]
 fr: "non communiquée"
 en: "not reported"

[*]
 fr: "connecté"
 en: "connected"

[*]
 fr: "non connecté"
 en: "not connected"

[*]
 fr: "à faire"
 en: "to do"

[*]
 fr: "Programme terminé : "
 en: "Program finished: "

[*]
 fr: "Connexion à CNC12 perdue — relancer EazyNC après CNC12"
 en: "Connection to CNC12 lost — restart EazyNC after CNC12"

[*]
 fr: "CNC12 a été mis à jour depuis la dernière compilation d'EazyNC.\n\nRecompile EazyNC pour reprendre la nouvelle CentroidAPI.dll, puis vérifie la liaison (DRO, chargement d'un programme)."
 en: "CNC12 has been updated since EazyNC was last built.\n\nRebuild EazyNC to pick up the new CentroidAPI.dll, then check the link (DRO, loading a program)."

[*]
 fr: "CNC12 ne répond pas : relancer EazyNC une fois CNC12 démarré"
 en: "CNC12 is not responding: restart EazyNC once CNC12 has started"

[*]
 fr: "CNC12 connecté"
 en: "CNC12 connected"

[*]
 fr: "⚙ Configuration"
 en: "⚙ Settings"

[*]
 fr: "Origine : valeur, tangence ou centrage"
 en: "Datum: value, touch-off or centring"

[*]
 fr: "Avance"
 en: "Feed"

[*]
 fr: "Broche"
 en: "Spindle"

[*]
 fr: "Aucun message"
 en: "No message"

[*]
 fr: "Reste à parcourir"
 en: "Distance to go"

[*]
 fr: "Outil inconnu"
 en: "Unknown tool"

[*]
 fr: "CNC12 non connecté"
 en: "CNC12 not connected"

[*]
 fr: "Origine %1 refusée : CNC12 est en mode IMD ou un programme tourne — fais Échap dans CNC12 puis recommence"
 en: "Datum %1 refused: CNC12 is in MDI mode or a program is running — press Esc in CNC12 and try again"

[*]
 fr: "Origine %1 : le DRO n'affiche pas la valeur voulue, vérifie dans CNC12"
 en: "Datum %1: the DRO does not show the wanted value, check in CNC12"

[*]
 fr: "Origine %1 refusée par CNC12 (code %2)"
 en: "Datum %1 refused by CNC12 (code %2)"

[*]
 fr: "▶ marche"
 en: "▶ on"

[*]
 fr: "■ arrêt"
 en: "■ off"

[*]
 fr: "Déplacement"
 en: "Jog"

[*]
 fr: "▶ départ"
 en: "▶ start"

[*]
 fr: "Arrêt interne"
 en: "Internal stop"

[*]
 fr: "Pause des axes (Feed Hold) — reprise avec ▶ départ"
 en: "Axes pause (Feed Hold) — resume with ▶ start"

[*]
 fr: "Annule le programme (Cycle Cancel) — pas de reprise"
 en: "Cancels the program (Cycle Cancel) — no resume"

[*]
 fr: "⌂ POM  (points de référence)"
 en: "⌂ HOME  (machine reference points)"

[*]
 fr: "DÉPART CYCLE"
 en: "CYCLE START"

[*]
 fr: "RAPIDE"
 en: "RAPID"

[*]
 fr: "LENT"
 en: "SLOW"

[*]
 fr: "Origine X"
 en: "Datum X"

[*]
 fr: "Definir X piece a :"
 en: "Set workpiece X to:"

[*]
 fr: "Origine Y"
 en: "Datum Y"

[*]
 fr: "Definir Y piece a :"
 en: "Set workpiece Y to:"

[*]
 fr: "Origine Z"
 en: "Datum Z"

[*]
 fr: "Definir Z piece a :"
 en: "Set workpiece Z to:"

[*]
 fr: "Palpage\nmanuel"
 en: "Manual\nprobing"

[*]
 fr: "Nouveau programme"
 en: "New program"

[*]
 fr: "Charger (.enc)..."
 en: "Load (.enc)..."

[*]
 fr: "Générer\nG-code"
 en: "Generate\nG-code"

[*]
 fr: "G-code à jour"
 en: "G-code up to date"

[*]
 fr: "Le programme a changé : G-code à régénérer"
 en: "The program has changed: G-code to regenerate"

[*]
 fr: "Définir le brut"
 en: "Define the blank"

[*]
 fr: "Tous les usinages"
 en: "All machining operations"

[*]
 fr: "SÉLECT.\nBLOC"
 en: "SELECT\nBLOCK"

[*]
 fr: "COUPER\nBLOC"
 en: "CUT\nBLOCK"

[*]
 fr: "INSÉRER\nBLOC"
 en: "INSERT\nBLOCK"

[*]
 fr: "COPIER\nBLOC"
 en: "COPY\nBLOCK"

[*]
 fr: "SUPPRIMER\nBLOC"
 en: "DELETE\nBLOCK"

[*]
 fr: "QUITTER\nSÉLECTION"
 en: "EXIT\nSELECTION"

[*]
 fr: "BLOC\nSUIVANT ▼"
 en: "NEXT\nBLOCK ▼"

[*]
 fr: "INSÉRER\nDERNIER\nBLOC"
 en: "INSERT\nLAST\nBLOCK"

[*]
 fr: "CHARGER\nPROGRAMME"
 en: "LOAD\nPROGRAM"

[*]
 fr: "BLOCS /\nG-CODE"
 en: "BLOCKS /\nG-CODE"

[*]
 fr: "AGRANDIR\n3D"
 en: "ENLARGE\n3D"

[*]
 fr: "CHERCHER\nLIGNE"
 en: "FIND\nLINE"

[*]
 fr: "EXÉCUTER\nCE BLOC"
 en: "RUN\nTHIS BLOCK"

[*]
 fr: "EXÉCUTER À\nPARTIR DU BLOC"
 en: "RUN FROM\nTHIS BLOCK"

[*]
 fr: "Exécuter un bloc"
 en: "Run a block"

[*]
 fr: "Un programme tourne dans CNC12 : attendez la fin ou arrêtez-le."
 en: "A program is running in CNC12: wait for the end or stop it."

[*]
 fr: "Touchez d'abord un bloc dans la liste des blocs (il passe en bleu)."
 en: "First touch a block in the block list (it turns blue)."

[*]
 fr: "%1 « %2 » — programme complet : %3"
 en: "%1 \"%2\" — full program: %3"

[*]
 fr: "bloc seul"
 en: "single block"

[*]
 fr: "à partir de"
 en: "from"

[*]
 fr: "Chercher une ligne"
 en: "Find a line"

[*]
 fr: "Ligne du G-code :"
 en: "G-code line:"

[*]
 fr: "Goto ligne"
 en: "Go to line"

[*]
 fr: "Brut"
 en: "Blank"

[*]
 fr: "Charger .enc"
 en: "Load .enc"

[*]
 fr: "Charger .nc"
 en: "Load .nc"

[*]
 fr: "Chemin outil"
 en: "Tool path"

[*]
 fr: "Rapides G0"
 en: "G0 rapids"

[*]
 fr: "Plan 2D/3D"
 en: "2D/3D plane"

[*]
 fr: "Mesure"
 en: "Measure"

[*]
 fr: "Effacer mes."
 en: "Clear meas."

[*]
 fr: "Réglages\nmachine"
 en: "Machine\nsettings"

[*]
 fr: "« %1 » ouvert mais G-code PAS GÉNÉRÉ (page Programme → Générer G-code)."
 en: "\"%1\" open but G-code NOT GENERATED (Program page → Generate G-code)."

[*]
 fr: "« %1 » MODIFIÉ dans la page Programme : G-code pas régénéré."
 en: "\"%1\" MODIFIED in the Program page: G-code not regenerated."

[*]
 fr: "aucun programme"
 en: "no program"

[*]
 fr: "⚠ %1\nCNC12 a « %2 » chargé. NE PAS faire Départ cycle."
 en: "⚠ %1\nCNC12 has \"%2\" loaded. Do NOT press Cycle start."

[*]
 fr: "⚠ CNC12 EXÉCUTE « %1 » — ce n'est PAS le programme affiché (« %2 »)."
 en: "⚠ CNC12 IS RUNNING \"%1\" — it is NOT the program shown (\"%2\")."

[*]
 fr: "⚠ CNC12 a « %1 » chargé, pas « %2 » : envoi en cours… NE PAS faire Départ cycle."
 en: "⚠ CNC12 has \"%1\" loaded, not \"%2\": sending… Do NOT press Cycle start."

[*]
 fr: "chargé dans CNC12 ✓"
 en: "loaded in CNC12 ✓"

[*]
 fr: "non envoyé : "
 en: "not sent: "

[*]
 fr: "chargement dans CNC12…"
 en: "loading into CNC12…"

[*]
 fr: "CNC12 n'a pas confirmé le chargement (20 s, code %1)"
 en: "CNC12 did not confirm the loading (20 s, code %1)"

[*]
 fr: "en attente : un programme tourne dans CNC12"
 en: "waiting: a program is running in CNC12"

[*]
 fr: "Le G-code n'est pas à jour.\nLe générer maintenant ?"
 en: "The G-code is not up to date.\nGenerate it now?"

[*]
 fr: "Oui"
 en: "Yes"

[*]
 fr: "Non"
 en: "No"

[*]
 fr: "FICHIERS"
 en: "FILES"

[*]
 fr: "☀ Mode clair"
 en: "☀ Light mode"

[*]
 fr: "☾ Mode sombre"
 en: "☾ Dark mode"

[*]
 fr: "%1 tr/min"
 en: "%1 rpm"

[*]
 fr: "  Sauvegarde..."
 en: "  Saving..."

[*]
 fr: "Aucun programme"
 en: "No program"

[*]
 fr: "G-codes actifs : "
 en: "Active G-codes: "

[*]
 fr: "  decalage %1 %2 %3"
 en: "  offset %1 %2 %3"

[*]
 fr: "  -- POM non faites"
 en: "  -- homing not done"

[*]
 fr: "Poche / Tenon"
 en: "Pocket / Stud"

[*]
 fr: "Perçage"
 en: "Drilling"

[*]
 fr: "Filetage"
 en: "Threading"

[*]
 fr: "Poche rect."
 en: "Rect. pocket"

[*]
 fr: "Poche circ."
 en: "Circ. pocket"

[*]
 fr: "Fraisage trou"
 en: "Hole milling"

[*]
 fr: "Surfaçage"
 en: "Face milling"

[*]
 fr: "Rainure"
 en: "Slot"

[*]
 fr: "Poche contour"
 en: "Contour pocket"

[*]
 fr: "CNC12 attend ta réponse"
 en: "CNC12 is waiting for your answer"

[*]
 fr: "✕ Annuler le cycle"
 en: "✕ Cancel the cycle"

[*]
 fr: "✓ Valider"
 en: "✓ Confirm"

[*]
 fr: "▶ Continuer (Départ cycle)"
 en: "▶ Continue (Cycle start)"

[*]
 fr: "⚠  Points de référence machine perdus"
 en: "⚠  Machine reference points lost"

[*]
 fr: "⌂  Faire les POM"
 en: "⌂  Home the machine"

[*]
 fr: "Plus tard"
 en: "Later"

[*]
 fr: "Le logiciel CNC12 a été éteint : la machine ne connaît plus sa position.<br><br><b>1.</b> Appuyez sur <b>RESET</b> tant qu'il clignote.<br><b>2.</b> Puis sur <b>POM</b> (points de référence machine), avant tout déplacement."
 en: "The CNC12 software was shut down: the machine no longer knows its position.<br><br><b>1.</b> Press <b>RESET</b> as long as it flashes.<br><b>2.</b> Then <b>POM</b> to home the machine (machine reference points) before any move."

[*]
 fr: "Le logiciel CNC12 a été éteint : la machine ne connaît plus sa position.<br><br>Veuillez passer sur les <b>points de référence machine (POM)</b> avant tout déplacement."
 en: "The CNC12 software was shut down: the machine no longer knows its position.<br><br>Please home the machine (<b>machine reference points</b>) before any move."

[*]
 fr: "Opérations d'usinage"
 en: "Machining operations"

[*]
 fr: "Ebauche + Finition"
 en: "Roughing + Finishing"

[*]
 fr: "Ebauche"
 en: "Roughing"

[*]
 fr: "Finition"
 en: "Finishing"

[*]
 fr: " [attend Depart]"
 en: " [waiting for Start]"

[*]
 fr: "REFUSE code %1"
 en: "REFUSED code %1"

[*]
 fr: "CNC12 n'est pas connecté"
 en: "CNC12 is not connected"

[*]
 fr: "Fichier introuvable : %1"
 en: "File not found: %1"

[*]
 fr: "Un programme tourne dans CNC12 : envoi impossible"
 en: "A program is running in CNC12: cannot send"

[*]
 fr: "API Centroid absente (mode autonome)"
 en: "Centroid API missing (standalone mode)"

[*]
 fr: "Fichiers de points (.pnt)"
 en: "Point files (.pnt)"

[*]
 fr: "Nouveau fichier de points"
 en: "New point file"

[*]
 fr: "Ligne — %1 pts"
 en: "Line — %1 pts"

[*]
 fr: "Grille %1×%2"
 en: "Grid %1×%2"

[*]
 fr: "Cercle Ø%1 — %2 pts"
 en: "Circle Ø%1 — %2 pts"

[*]
 fr: "Tableau — %1 pts"
 en: "Table — %1 pts"

[*]
 fr: "Cadre %1×%2"
 en: "Frame %1×%2"

[*]
 fr: "Ligne"
 en: "Line"

[*]
 fr: "Grille"
 en: "Grid"

[*]
 fr: "Cercle"
 en: "Circle"

[*]
 fr: "Tableau"
 en: "Table"

[*]
 fr: "Cadre"
 en: "Frame"

[*]
 fr: "Éditeur de fichier de points"
 en: "Point file editor"

[*]
 fr: "Motifs créés :"
 en: "Patterns created:"

[*]
 fr: "Supprimer le motif sélectionné"
 en: "Delete the selected pattern"

[*]
 fr: "Paramètres du motif :"
 en: "Pattern parameters:"

[*]
 fr: "Tableau : saisie manuelle à venir."
 en: "Table: manual entry coming."

[*]
 fr: "Points calculés pour ce motif :"
 en: "Points computed for this pattern:"

[*]
 fr: "Ajouter :"
 en: "Add:"

[*]
 fr: "Aperçu (tous motifs combinés) :"
 en: "Preview (all patterns combined):"

[*]
 fr: "X départ"
 en: "X start"

[*]
 fr: "Y départ"
 en: "Y start"

[*]
 fr: "Nb points"
 en: "No. of points"

[*]
 fr: "Z départ"
 en: "Z start"

[*]
 fr: "Pas X"
 en: "Pitch X"

[*]
 fr: "Pas Y"
 en: "Pitch Y"

[*]
 fr: "Nb colonnes"
 en: "No. of columns"

[*]
 fr: "Nb lignes"
 en: "No. of rows"

[*]
 fr: "Inclinaison (°)"
 en: "Tilt (°)"

[*]
 fr: "Nb points côté X"
 en: "No. of points on X side"

[*]
 fr: "Nb points côté Y"
 en: "No. of points on Y side"

[*]
 fr: "Points sur le pourtour uniquement\n(coins inclus, intérieur vide)."
 en: "Points on the outline only\n(corners included, inside empty)."

[*]
 fr: "Angle départ"
 en: "Start angle"

[*]
 fr: "Incrément (°)"
 en: "Increment (°)"

[*]
 fr: "%1 position%2 au total (tous motifs)"
 en: "%1 position%2 in total (all patterns)"

[*]
 fr: "Fichier de points"
 en: "Point file"

[*]
 fr: "Ajoutez au moins un motif avant d'enregistrer."
 en: "Add at least one pattern before saving."

[*]
 fr: "Aucune position définie"
 en: "No position defined"

[*]
 fr: "En-tête programme"
 en: "Program header"

[*]
 fr: "Définition du brut (BLK FORM)"
 en: "Blank definition (BLK FORM)"

[*]
 fr: "Déplacement rapide"
 en: "Rapid move"

[*]
 fr: "Positionnement"
 en: "Positioning"

[*]
 fr: "Déplacement G00 sans usinage"
 en: "G00 move without machining"

[*]
 fr: "Interpolation lin."
 en: "Linear interpolation"

[*]
 fr: "Interpolation linéaire G01"
 en: "G01 linear interpolation"

[*]
 fr: "Cycle de perçage G81"
 en: "G81 drilling cycle"

[*]
 fr: "Perçage débourrant"
 en: "Peck drilling"

[*]
 fr: "Perçage avec débourrage G83"
 en: "G83 peck drilling"

[*]
 fr: "Pointage"
 en: "Spot drilling"

[*]
 fr: "Pointage / centrage G82"
 en: "G82 spot drilling / centring"

[*]
 fr: "Taraudage"
 en: "Tapping"

[*]
 fr: "Taraudage G84"
 en: "G84 tapping"

[*]
 fr: "Alésage"
 en: "Boring"

[*]
 fr: "Alésage G85"
 en: "G85 boring"

[*]
 fr: "Filetage foret"
 en: "Drill threading"

[*]
 fr: "Filetage avec foret-taraud"
 en: "Threading with a drill-tap"

[*]
 fr: "Poche rectangulaire"
 en: "Rectangular pocket"

[*]
 fr: "Fraisage"
 en: "Milling"

[*]
 fr: "Poche rectangulaire avec Clipper2"
 en: "Rectangular pocket with Clipper2"

[*]
 fr: "Poche circulaire"
 en: "Circular pocket"

[*]
 fr: "Poche circulaire avec Clipper2"
 en: "Circular pocket with Clipper2"

[*]
 fr: "Fraisage de trou"
 en: "Hole milling"

[*]
 fr: "Alésage hélicoïdal avec compensation G41"
 en: "Helical boring with G41 compensation"

[*]
 fr: "Rainure rectangulaire"
 en: "Rectangular slot"

[*]
 fr: "Rainure circulaire"
 en: "Circular slot"

[*]
 fr: "Fraisage de contour"
 en: "Contour milling"

[*]
 fr: "Surfaçage de face"
 en: "Face milling"

[*]
 fr: "Tenon rectangulaire"
 en: "Rectangular stud"

[*]
 fr: "Tenon circulaire"
 en: "Circular stud"

[*]
 fr: "Filetage fraise"
 en: "Thread milling"

[*]
 fr: "Filetage avec fraise à fileter"
 en: "Threading with a thread mill"

[*]
 fr: "Gravure texte"
 en: "Text engraving"

[*]
 fr: "Divers"
 en: "Miscellaneous"

[*]
 fr: "Gravure de texte"
 en: "Engraving text"

[*]
 fr: "Rotation origine"
 en: "Datum rotation"

[*]
 fr: "Rotation du système de coordonnées"
 en: "Coordinate system rotation"

[*]
 fr: "Facteur échelle"
 en: "Scaling factor"

[*]
 fr: "Miroir"
 en: "Mirror"

[*]
 fr: "Symétrie / Miroir"
 en: "Symmetry / Mirror image"

[*]
 fr: "Inclinaison plan"
 en: "Plane tilt"

[*]
 fr: "Inclinaison du plan de travail"
 en: "Tilting the working plane"

[*]
 fr: "Changement outil"
 en: "Tool change"

[*]
 fr: "Utilitaires"
 en: "Utilities"

[*]
 fr: "Appel outil M6"
 en: "M6 tool call"

[*]
 fr: "Appel sous-programme M98"
 en: "M98 subprogram call"

[*]
 fr: "Insérer G-code"
 en: "Insert G-code"

[*]
 fr: "Insérer une ligne G-code directe"
 en: "Insert a direct G-code line"

[*]
 fr: "Fin programme M30"
 en: "M30 end of program"

[*]
 fr: "BLOC"
 en: "BLOCK"

[*]
 fr: "Traverse le brut : profondeur %1 -> %2 (martyr %3 mm)"
 en: "Goes through the blank: depth %1 -> %2 (spoilboard %3 mm)"

[*]
 fr: "Origine piece"
 en: "Workpiece datum"

[*]
 fr: "!! BLOC %1 - %2 IGNORE : %3 !!"
 en: "!! BLOCK %1 - %2 IGNORED: %3 !!"

[*]
 fr: "POCHE RECT."
 en: "RECT. POCKET"

[*]
 fr: "POCHE CIRC."
 en: "CIRC. POCKET"

[*]
 fr: "PERCAGE"
 en: "DRILLING"

[*]
 fr: "PERCAGE DEBOURRAGE"
 en: "PECK DRILLING"

[*]
 fr: "RAINURE CIRC."
 en: "CIRCULAR SLOT"

[*]
 fr: "TENON RECT."
 en: "RECT. STUD"

[*]
 fr: "TENON CIRC."
 en: "CIRC. STUD"

[*]
 fr: "== BLOC %1 : %2 : %3 =="
 en: "== BLOCK %1 : %2 : %3 =="

[*]
 fr: "aucune donnee"
 en: "no data"

[*]
 fr: "profondeur ou passe nulle"
 en: "zero depth or pass"

[*]
 fr: "cycle taraudage pas encore programme"
 en: "tapping cycle not programmed yet"

[*]
 fr: "profondeur nulle"
 en: "zero depth"

[*]
 fr: "origine non figee dans le BLK FORM (Modele 3D)"
 en: "datum not locked in the BLK FORM (3D Model)"

[*]
 fr: "aucun contour defini"
 en: "no contour defined"

[*]
 fr: "aucun contour dessine"
 en: "no contour drawn"

[*]
 fr: "!! ATTENTION : CONTOUR %1 HORS DU BRUT (%2 mm) !!"
 en: "!! WARNING: CONTOUR %1 OUTSIDE THE BLANK (%2 mm) !!"

[*]
 fr: "T%1 deja en broche : pas de changement d'outil"
 en: "T%1 already in the spindle: no tool change"

[*]
 fr: "1. Origine  →  2. Choisir / chaîner le contour  →  3. Export .cnt : le contour est mis dans le bloc"
 en: "1. Datum  →  2. Choose / chain the contour  →  3. Export .cnt: the contour goes into the block"

[*]
 fr: "1. Origine  →  2. Choisir les trous ou points  →  3. Export .pnt : les positions sont mises dans le bloc"
 en: "1. Datum  →  2. Choose the holes or points  →  3. Export .pnt: the positions go into the block"

[*]
 fr: "Dimensions invalides"
 en: "Invalid dimensions"

[*]
 fr: "⚙️  Paramètres"
 en: "⚙️  Parameters"

[*]
 fr: "🧊  Modèle 3D"
 en: "🧊  3D Model"

[*]
 fr: "DÉFINITION DU BRUT"
 en: "BLANK DEFINITION"

[*]
 fr: "Dimensions du brut et origine pièce (X0 Y0 Z0)."
 en: "Blank dimensions and workpiece datum (X0 Y0 Z0)."

[*]
 fr: "🔒  Brut figé par le modèle 3D (origine figée) : ces cotes ne se tapent plus ici.\nPour les changer : onglet « Modèle 3D » → « Débloquer », puis refiger."
 en: "🔒  Blank locked by the 3D model (datum locked): these dimensions are no longer typed here.\nTo change them: \"3D Model\" tab → \"Unlock\", then lock again."

[*]
 fr: "AXE"
 en: "AXIS"

[*]
 fr: "−  valeur min"
 en: "−  min value"

[*]
 fr: "+  valeur max"
 en: "+  max value"

[*]
 fr: "I : la valeur max est la dimension du brut\n(comptée depuis la valeur min)"
 en: "I: the max value is the blank size\n(counted from the min value)"

[*]
 fr: "ℹ  L'origine pièce X0 Y0 Z0 correspond à X−=0, Y−=0, Z+=0.\n    Valeurs négatives = dans la matière (Z−), positives = au-dessus (Z+)."
 en: "ℹ  The workpiece datum X0 Y0 Z0 is at X−=0, Y−=0, Z+=0.\n    Negative values = in the material (Z−), positive = above (Z+)."

[*]
 fr: "PARAMÈTRES GÉNÉRAUX"
 en: "GLOBAL PARAMETERS"

[*]
 fr: "Ces valeurs sont héritées par défaut par tous les blocs qui suivent.\nUn bloc peut redéfinir sa propre valeur localement (badge rouge)."
 en: "These values are inherited by default by all the following blocks.\nA block can override its own value locally (red badge)."

[*]
 fr: "Définir"
 en: "Set"

[*]
 fr: "Numéro d'origine"
 en: "Datum number"

[*]
 fr: "Hérité par tous les blocs\nDécocher = ne pas écrire G54-G59 dans le G-code"
 en: "Inherited by all blocks\nUntick = do not write G54-G59 in the G-code"

[*]
 fr: "I : saut de bride au-dessus du Z départ de chaque bloc\n(sinon : cote Z absolue)"
 en: "I: clearance height above the start Z of each block\n(otherwise: absolute Z value)"

[*]
 fr: "Z saut de bride"
 en: "Clearance height Z"

[*]
 fr: "Z haut pour déplacements sécurisés au-dessus des brides"
 en: "High Z for safe moves above the clamps"

[*]
 fr: "Z liaison"
 en: "Link Z"

[*]
 fr: "Z intermédiaire entre usinages sans obstacle\n(plus bas que saut de bride → plus rapide)"
 en: "Intermediate Z between operations without obstacles\n(lower than the clearance height → faster)"

[*]
 fr: "Z juste au-dessus de la matière avant plongée"
 en: "Z just above the material before plunging"

[*]
 fr: "Avance de liaison"
 en: "Link feed"

[*]
 fr: "Vitesse pour les déplacements entre usinages\n(0 = G0 rapide)"
 en: "Speed for the moves between operations\n(0 = G0 rapid)"

[*]
 fr: "M25 (origine machine)"
 en: "M25 (machine home)"

[*]
 fr: "G28 (point de référence)"
 en: "G28 (reference point)"

[*]
 fr: "Plateau martyr"
 en: "Spoilboard"

[*]
 fr: "Usinage qui traverse le brut : descend de cette valeur\nsous le brut, dans le martyr (0 = pile au dessous du brut)."
 en: "Machining that goes through the blank: goes this far\nbelow the blank, into the spoilboard (0 = exactly under the blank)."

[*]
 fr: "Retour Z prog."
 en: "Prog. Z return"

[*]
 fr: "M25 : sécurité machine réelle, mais affichage\nchemin outil décalé dans le viewer CNC12.\nG28 : même mouvement, viewer correct\n(comme Fusion 360 \"Safe Retracts: G28\")."
 en: "M25: real machine safety, but the toolpath display\nis offset in the CNC12 viewer.\nG28: same move, correct viewer\n(like Fusion 360 \"Safe Retracts: G28\")."

[*]
 fr: "  PROGRAMME"
 en: "  PROGRAM"

[*]
 fr: "Éditeur de contour — %1"
 en: "Contour editor — %1"

[*]
 fr: "Nouveau"
 en: "New"

[*]
 fr: "✓  Sauvegarder et fermer"
 en: "✓  Save and close"

[*]
 fr: "Éditeur de contour"
 en: "Contour editor"

[*]
 fr: "Le contour a été modifié.\nFermer sans sauvegarder ?"
 en: "The contour has been modified.\nClose without saving?"

[*]
 fr: "Nom du contour"
 en: "Contour name"

[*]
 fr: "Nom du contour :"
 en: "Contour name:"

[*]
 fr: "Impossible de lire : "
 en: "Unable to read: "

[*]
 fr: "Ouvrir contour .cnt"
 en: "Open .cnt contour"

[*]
 fr: "Nouveau contour"
 en: "New contour"

[*]
 fr: "Importer un DXF"
 en: "Import a DXF"

[*]
 fr: "\n\nMettez d'abord le STEP en place dans le BLK FORM (onglet Modèle 3D) et figez l'origine."
 en: "\n\nFirst place the STEP in the BLK FORM (3D Model tab) and lock the datum."

[*]
 fr: "  AIDE"
 en: "  HELP"

[*]
 fr: "clic : faces de l'opération"
 en: "click: faces of the operation"

[*]
 fr: "⤢  Agrandir"
 en: "⤢  Enlarge"

[*]
 fr: "Longueur x Largeur de la poche (mm)"
 en: "Pocket length x width (mm)"

[*]
 fr: "Diametre de la poche (mm)"
 en: "Pocket diameter (mm)"

[*]
 fr: "Profondeur totale depuis Z0 (mm)"
 en: "Total depth from Z0 (mm)"

[*]
 fr: "Profondeur par passe (mm)"
 en: "Depth per pass (mm)"

[*]
 fr: "Surcote laterale pour la finition (mm)"
 en: "Side allowance for finishing (mm)"

[*]
 fr: "Surcote fond pour la finition (mm)"
 en: "Floor allowance for finishing (mm)"

[*]
 fr: "Surep. finition (mm) : + laisse de la matiere, - enleve plus (correction de cote)"
 en: "Finishing allowance (mm): + leaves material, - removes more (size correction)"

[*]
 fr: "Rayon de coin (mm) - 0 = angle vif"
 en: "Corner radius (mm) - 0 = sharp corner"

[*]
 fr: "Recouvrement entre passes (%)"
 en: "Stepover between passes (%)"

[*]
 fr: "Distance d approche au-dessus de Z0 (mm)"
 en: "Approach distance above Z0 (mm)"

[*]
 fr: "Finition : passe au diametre nominal"
 en: "Finishing: pass at the nominal diameter"

[*]
 fr: "Ebauche : helice avec surep."
 en: "Roughing: helix with allowance"

[*]
 fr: "Eb+Fin : ebauche puis finition"
 en: "Rgh+Fin: roughing then finishing"

[*]
 fr: "Point : une seule position X / Y"
 en: "Point: a single X / Y position"

[*]
 fr: "Ligne : positions regulierement espacees entre P1 et P2"
 en: "Line: evenly spaced positions between P1 and P2"

[*]
 fr: "Grille : X/Y de depart, pas X / pas Y, nb de colonnes et de lignes"
 en: "Grid: start X/Y, X pitch / Y pitch, no. of columns and rows"

[*]
 fr: "Cercle : centre, rayon, nb de positions, angles de depart et de fin"
 en: "Circle: centre, radius, no. of positions, start and end angles"

[*]
 fr: "Tableau : liste de positions saisies une par une"
 en: "Table: list of positions entered one by one"

[*]
 fr: "Helicoidale : descente en helice, la plus douce pour l'outil"
 en: "Helical: helical plunge, the gentlest for the tool"

[*]
 fr: "Rampe : descente en aller-retour selon l'angle de rampe de l'outil"
 en: "Ramp: back-and-forth plunge at the tool's ramp angle"

[*]
 fr: "Directe : descente verticale, avance de plongee reduite"
 en: "Straight: vertical plunge, reduced plunging feed"

[*]
 fr: "En avalant : meilleur etat de surface, a privilegier"
 en: "Climb milling: better surface finish, preferred"

[*]
 fr: "En opposition : utile sur croute dure ou machine avec jeu"
 en: "Conventional milling: useful on hard scale or a machine with backlash"

[*]
 fr: "1er cote (X) et 2e cote (Y) depuis le point de depart : le signe donne le sens (+ ou -)"
 en: "1st side (X) and 2nd side (Y) from the start point: the sign gives the direction (+ or -)"

[*]
 fr: "Profondeur a enlever depuis le dessus du brut (mm)"
 en: "Depth to remove from the top of the blank (mm)"

[*]
 fr: "Profondeur de chaque passe (mm)"
 en: "Depth of each pass (mm)"

[*]
 fr: "Matiere laissee au fond par l'ebauche, enlevee en finition (mm)"
 en: "Material left on the floor by roughing, removed when finishing (mm)"

[*]
 fr: "Matiere laissee contre les parois par l'ebauche, enlevee en finition (mm)"
 en: "Material left against the walls by roughing, removed when finishing (mm)"

[*]
 fr: "Rayon dans l'angle entre deux parois (mm)"
 en: "Radius in the corner between two walls (mm)"

[*]
 fr: "Pas lateral entre lignes en % du diametre outil"
 en: "Side stepover between lines in % of the tool diameter"

[*]
 fr: "Distance entre l'outil et la piece au depart, cote libre (mm)"
 en: "Distance between the tool and the workpiece at the start, free side (mm)"

[*]
 fr: "Cotes avec paroi : l'outil s'arrete contre, et finit la paroi"
 en: "Sides with a wall: the tool stops against it, then finishes the wall"

[*]
 fr: "Aller-retour, decalage de ligne hors de la piece"
 en: "Reciprocating, stepover outside the workpiece"

[*]
 fr: "Aller-retour, decalage de ligne au bord de la piece"
 en: "Reciprocating, stepover at the edge of the workpiece"

[*]
 fr: "Un seul sens, retour hors piece en rapide"
 en: "One way, rapid return outside the workpiece"

[*]
 fr: "Un seul sens, fin de ligne au bord, redescente toujours hors matiere"
 en: "One way, line ends at the edge, always plunges outside the material"

[*]
 fr: "Escargot : boucles de l'exterieur vers le centre"
 en: "Spiral: loops from the outside to the centre"

[*]
 fr: "Longueur de bout a bout et largeur de la rainure (bouts arrondis R = largeur/2)"
 en: "End-to-end length and width of the slot (rounded ends R = width/2)"

[*]
 fr: "Rainure fermee : descente en rampe le long de l'axe, puis tours"
 en: "Closed slot: ramp plunge along the axis, then loops"

[*]
 fr: "Ouverte d'un cote : descente hors matiere devant le bout ouvert"
 en: "Open on one side: plunge outside the material in front of the open end"

[*]
 fr: "Ouverte des deux cotes : lignes traversantes, descente hors matiere"
 en: "Open on both sides: through lines, plunge outside the material"

[*]
 fr: "Point de reference sur l'axe : extremites, centres des arrondis ou centre"
 en: "Reference point on the axis: ends, arc centres or centre"

[*]
 fr: "Rotation de la rainure autour du point de reference (degres)"
 en: "Rotation of the slot around the reference point (degrees)"

[*]
 fr: "Poche"
 en: "Pocket"

[*]
 fr: "Percage"
 en: "Drilling"

[*]
 fr: "Alesage"
 en: "Boring"

[*]
 fr: "Trou"
 en: "Hole"

[*]
 fr: "Surfacage"
 en: "Face milling"

[*]
 fr: "Enregistrer le programme"
 en: "Save the program"

[*]
 fr: "  ✓  %1 enregistre  ·  %2 bloc%3"
 en: "  ✓  %1 saved  ·  %2 block%3"

[*]
 fr: "• %1 — opération %2 : %3"
 en: "• %1 — operation %2: %3"

[*]
 fr: "Attention"
 en: "Warning"

[*]
 fr: "Une finition descend dans de la matière non ébauchée :\n\n%1\n\nGénérer le G-code quand même ?"
 en: "A finishing operation goes down into unroughed material:\n\n%1\n\nGenerate the G-code anyway?"

[*]
 fr: "  Calcul du G-code annulé  "
 en: "  G-code calculation cancelled  "

[*]
 fr: "  ✓  G-code généré  ·  %1 lignes  "
 en: "  ✓  G-code generated  ·  %1 lines  "

[*]
 fr: "  Calcul annulé  "
 en: "  Calculation cancelled  "

[*]
 fr: "  ✓  Chemin outil calculé  ·  %1 lignes  "
 en: "  ✓  Toolpath computed  ·  %1 lines  "

[*]
 fr: "%1  Matiere  %2×%3  ep%4"
 en: "%1  Material  %2×%3  th.%4"

[*]
 fr: "%1  Matiere"
 en: "%1  Material"

[*]
 fr: "%1  Poche rect.%2"
 en: "%1  Rect. pocket%2"

[*]
 fr: "%1  Poche circ.%2"
 en: "%1  Circ. pocket%2"

[*]
 fr: "%1  Fraisage trou%2"
 en: "%1  Hole milling%2"

[*]
 fr: "%1  Percage%2"
 en: "%1  Drilling%2"

[*]
 fr: "%1  Perc. debourr.%2"
 en: "%1  Peck drilling%2"

[*]
 fr: "%1  Pointage%2"
 en: "%1  Spot drilling%2"

[*]
 fr: "%1  Taraudage%2"
 en: "%1  Tapping%2"

[*]
 fr: "%1  Alesage%2"
 en: "%1  Boring%2"

[*]
 fr: "%1  Surfaçage%2"
 en: "%1  Face milling%2"

[*]
 fr: "  ouverte 2 côtés"
 en: "  open 2 sides"

[*]
 fr: "%1  Rainure%2"
 en: "%1  Slot%2"

[*]
 fr: "%1  Rainure circ.%2"
 en: "%1  Circ. slot%2"

[*]
 fr: "%1  Tenon rect.%2"
 en: "%1  Rect. stud%2"

[*]
 fr: "%1  Tenon circ.%2"
 en: "%1  Circ. stud%2"

[*]
 fr: " — choisir le contour sur le STEP"
 en: " — choose the contour on the STEP"

[*]
 fr: "%1  Contournage 3D%2"
 en: "%1  3D contouring%2"

[*]
 fr: " — définir contour"
 en: " — define contour"

[*]
 fr: "  +%1 îlot%2"
 en: "  +%1 island%2"

[*]
 fr: "%1  Poche contour%2"
 en: "%1  Contour pocket%2"

[*]
 fr: "%1  Usinage 3D%2"
 en: "%1  3D machining%2"

[*]
 fr: " — choisir le fichier 3D"
 en: " — choose the 3D file"

[*]
 fr: "  zone choisie"
 en: "  selected zone"

[*]
 fr: "  toute la pièce"
 en: "  whole workpiece"

[*]
 fr: "  ⟳ à recalculer"
 en: "  ⟳ to recompute"

[*]
 fr: "Perc. debourr."
 en: "Peck drill."

[*]
 fr: "Contour 3D"
 en: "3D contour"

[*]
 fr: "Rainure circ."
 en: "Circ. slot"

[*]
 fr: "Tenon rect."
 en: "Rect. stud"

[*]
 fr: "Tenon circ."
 en: "Circ. stud"

[*]
 fr: "⤡  Réduire"
 en: "⤡  Reduce"

[*]
 fr: "Matiere"
 en: "Material"

[*]
 fr: "Percage debourr."
 en: "Peck drilling"

[*]
 fr: "(aucun programme)"
 en: "(no program)"

[*]
 fr: "Aucun segment"
 en: "No segment"

[*]
 fr: "Bord ébauche"
 en: "Roughing edge"

[*]
 fr: "Bord finition"
 en: "Finishing edge"

[*]
 fr: "OCC désactivé (heightmap active)"
 en: "OCC disabled (heightmap active)"

[*]
 fr: "Origine pièce"
 en: "Workpiece datum"

[*]
 fr: "Origine machine"
 en: "Machine home"

[*]
 fr: "<b>Point 1</b> : X=<b>%1</b>  Y=<b>%2</b>  Z=<b>%3</b> mm<br>Distance origine : <b>%4 mm</b>"
 en: "<b>Point 1</b>: X=<b>%1</b>  Y=<b>%2</b>  Z=<b>%3</b> mm<br>Distance to datum: <b>%4 mm</b>"

[*]
 fr: "<br><b>Point 2</b> : X=<b>%1</b>  Y=<b>%2</b>  Z=<b>%3</b> mm<br>Distance origine : <b>%4 mm</b><br><hr style='margin:4px 0'>ΔX=<b>%5</b>  ΔY=<b>%6</b>  ΔZ=<b>%7</b> mm<br>Distance 3D : <b>%8 mm</b>   Distance XY : <b>%9 mm</b>"
 en: "<br><b>Point 2</b>: X=<b>%1</b>  Y=<b>%2</b>  Z=<b>%3</b> mm<br>Distance to datum: <b>%4 mm</b><br><hr style='margin:4px 0'>ΔX=<b>%5</b>  ΔY=<b>%6</b>  ΔZ=<b>%7</b> mm<br>3D distance: <b>%8 mm</b>   XY distance: <b>%9 mm</b>"

[*]
 fr: "Debut du programme"
 en: "Program start"

[*]
 fr: "Rembobiner (x1, x2, x4, x8)"
 en: "Rewind (x1, x2, x4, x8)"

[*]
 fr: "Passe precedente"
 en: "Previous pass"

[*]
 fr: "Lecture / Pause"
 en: "Play / Pause"

[*]
 fr: "Passe suivante"
 en: "Next pass"

[*]
 fr: "Avance rapide (x2, x4, x8, x16)"
 en: "Fast forward (x2, x4, x8, x16)"

[*]
 fr: "Fin du programme"
 en: "Program end"

[*]
 fr: "Vue en perspective / orthogonale"
 en: "Perspective / orthographic view"

[*]
 fr: "Ligne %1 : hors des courses de la machine"
 en: "Line %1: outside the machine travels"

[*]
 fr: "Ligne %1 : T%2 descend sur le palpeur d'outil"
 en: "Line %1: T%2 goes down onto the tool probe"

[*]
 fr: "… et %1 autre(s)"
 en: "… and %1 more"

[*]
 fr: "⚠ ALERTE MACHINE"
 en: "⚠ MACHINE ALERT"

[*]
 fr: "( WARN sim: sous-fichier non trouve %1 )"
 en: "( WARN sim: subfile not found %1 )"

[*]
 fr: "%1 blocs  |  %2 lignes NC"
 en: "%1 blocks  |  %2 NC lines"

[*]
 fr: "Fichier NC  |  %1 lignes"
 en: "NC file  |  %1 lines"

[*]
 fr: "  —  ▶ Play pour simuler"
 en: "  —  ▶ Play to simulate"

[*]
 fr: "Vitesse : %1x"
 en: "Speed: %1x"

[*]
 fr: "◧ Vue 3D"
 en: "◧ 3D view"

[*]
 fr: "▦ Plan 2D"
 en: "▦ 2D plan"

[*]
 fr: "Aller à la ligne :"
 en: "Go to line:"

[*]
 fr: "📏 Mesure ON"
 en: "📏 Measure ON"

[*]
 fr: "📏 Mesure"
 en: "📏 Measure"

[*]
 fr: "Simulation EazyNC"
 en: "EazyNC simulation"

[*]
 fr: "Vitesse : 10x"
 en: "Speed: 10x"

[*]
 fr: "Plus lent"
 en: "Slower"

[*]
 fr: "Plus rapide"
 en: "Faster"

[*]
 fr: "G-code programme"
 en: "Program G-code"

[*]
 fr: "(aucun programme chargé)"
 en: "(no program loaded)"

[*]
 fr: "Chemin"
 en: "Path"

[*]
 fr: "✕ Effacer"
 en: "✕ Clear"

[*]
 fr: "Fraise 2T"
 en: "2-flute end mill"

[*]
 fr: "Fraise 4T"
 en: "4-flute end mill"

[*]
 fr: "Foret"
 en: "Drill"

[*]
 fr: "Torique"
 en: "Bull nose"

[*]
 fr: "Boule"
 en: "Ball nose"

[*]
 fr: "Conique"
 en: "Taper"

[*]
 fr: "Taraud"
 en: "Tap"

[*]
 fr: "Alésoir"
 en: "Reamer"

[*]
 fr: "Autre"
 en: "Other"

[*]
 fr: "Nom outil"
 en: "Tool name"

[*]
 fr: "Long. mm"
 en: "Length mm"

[*]
 fr: "Lu mm"
 en: "Usable L mm"

[*]
 fr: "R bec mm"
 en: "Corner R mm"

[*]
 fr: "R ép. mm"
 en: "Shoulder R mm"

[*]
 fr: "R pointe mm"
 en: "Tip R mm"

[*]
 fr: "Dents"
 en: "Teeth"

[*]
 fr: "Tableau des outils — EazyNC"
 en: "Tool table — EazyNC"

[*]
 fr: "Rechercher par description..."
 en: "Search by description..."

[*]
 fr: "Rechercher par numéro T ou description..."
 en: "Search by T number or description..."

[*]
 fr: "TABLEAU DES OUTILS"
 en: "TOOL TABLE"

[*]
 fr: "Sélectionnez un outil"
 en: "Select a tool"

[*]
 fr: "↺  Synchroniser CNC12"
 en: "↺  Sync CNC12"

[*]
 fr: "Relit la table d'outils de CNC12 (hauteurs H mesurées, numéros H / D)"
 en: "Reads the CNC12 tool table again (measured H heights, H / D numbers)"

[*]
 fr: "⇪  Envoyer tout à CNC12"
 en: "⇪  Send all to CNC12"

[*]
 fr: "Recopie le nom et le diamètre de chaque outil d'EazyNC dans CNC12 (les hauteurs H mesurées par CNC12 ne sont pas touchées)"
 en: "Copies the name and diameter of every EazyNC tool into CNC12 (the H heights measured by CNC12 are not touched)"

[*]
 fr: "⚠  CNC12 n'est pas connecté"
 en: "⚠  CNC12 is not connected"

[*]
 fr: "Envoyer à CNC12"
 en: "Send to CNC12"

[*]
 fr: "Recopier le nom et le diamètre des %1 outils d'EazyNC dans la table de CNC12 ?\n\nLes hauteurs H mesurées par CNC12 ne sont pas modifiées."
 en: "Copy the name and diameter of the %1 EazyNC tools into the CNC12 table?\n\nThe H heights measured by CNC12 are not changed."

[*]
 fr: "✓  %1 / %2 outils envoyés à CNC12"
 en: "✓  %1 / %2 tools sent to CNC12"

[*]
 fr: "🔒  Éditer"
 en: "🔒  Edit"

[*]
 fr: "🔓  Verrouiller"
 en: "🔓  Lock"

[*]
 fr: "Mode édition — double-cliquez pour modifier  ·  Ø calculé depuis R automatiquement  ·  Long. = valeur Centroid (lecture seule)"
 en: "Edit mode — double-click to edit  ·  Ø computed from R automatically  ·  Length = Centroid value (read only)"

[*]
 fr: "+  Nouveau"
 en: "+  New"

[*]
 fr: "−  Supprimer"
 en: "−  Delete"

[*]
 fr: "💾  Sauvegarder"
 en: "💾  Save"

[*]
 fr: "✓  Utiliser cet outil"
 en: "✓  Use this tool"

[*]
 fr: "  ·  Long=%1 mm"
 en: "  ·  Length=%1 mm"

[*]
 fr: "  ·  %1 dents"
 en: "  ·  %1 teeth"

[*]
 fr: "Supprimer T%1 — %2 ?"
 en: "Delete T%1 — %2?"

[*]
 fr: "✓  Sauvegardé dans tools.json"
 en: "✓  Saved in tools.json"

[*]
 fr: "✓  Rechargé"
 en: "✓  Reloaded"

[*]
 fr: "DONNÉES TECHNOLOGIQUES"
 en: "TECHNOLOGY DATA"

[*]
 fr: "Nom de l'outil"
 en: "Tool name"

[*]
 fr: "COTES MAÎTRESSES"
 en: "MASTER DIMENSIONS"

[*]
 fr: "Longueur totale (L)"
 en: "Overall length (L)"

[*]
 fr: "Rayon (R)"
 en: "Radius (R)"

[*]
 fr: "COTES DÉRIVÉES"
 en: "DERIVED DIMENSIONS"

[*]
 fr: "Longueur sous pince"
 en: "Length out of holder"

[*]
 fr: "Longueur utile (Lu)"
 en: "Usable length (Lu)"

[*]
 fr: "Longueur coupe LCUTS"
 en: "Cutting length LCUTS"

[*]
 fr: "Rayon de queue"
 en: "Shank radius"

[*]
 fr: "Rayon de bec (R2)"
 en: "Corner radius (R2)"

[*]
 fr: "Rayon épaulement"
 en: "Shoulder radius"

[*]
 fr: "GÉOMÉTRIE SPÉCIFIQUE"
 en: "SPECIFIC GEOMETRY"

[*]
 fr: "Angle de pointe (°)"
 en: "Point angle (°)"

[*]
 fr: "Rayon de pointe (mm)"
 en: "Tip radius (mm)"

[*]
 fr: "Angle de rampe (°)"
 en: "Ramp angle (°)"

[*]
 fr: "Pas filetage (Pitch)"
 en: "Thread pitch"

[*]
 fr: "Nombre de dents (Z)"
 en: "Number of teeth (Z)"

[*]
 fr: "USURE"
 en: "WEAR"

[*]
 fr: "DL (delta longueur)"
 en: "DL (length delta)"

[*]
 fr: "DR (delta rayon)"
 en: "DR (radius delta)"

[*]
 fr: "(Aide visuelle\nselon le champ sélectionné)"
 en: "(Visual help\nfor the selected field)"

[*]
 fr: "Valider"
 en: "Confirm"

[*]
 fr: "✓  Outil T"
 en: "✓  Tool T"

[*]
 fr: " enregistré"
 en: " saved"

[*]
 fr: " · nom et Ø envoyés à CNC12"
 en: " · name and Ø sent to CNC12"

[*]
 fr: " · ⚠ envoi CNC12 échoué"
 en: " · ⚠ sending to CNC12 failed"

[*]
 fr: "Hauteur H mesurée par CNC12 (macro M6) — lecture seule"
 en: "H height measured by CNC12 (M6 macro) — read only"

[*]
 fr: "(Aide : help_%1.png\n à créer)"
 en: "(Help: help_%1.png\n to be created)"

[*]
 fr: "Valeur héritée du BLK FORM"
 en: "Value inherited from the BLK FORM"

[*]
 fr: "Valeur modifiée localement\nCliquer pour restaurer la valeur du BLK FORM"
 en: "Value changed locally\nClick to restore the BLK FORM value"

[*]
 fr: "Numéro / nom"
 en: "Number / name"

[*]
 fr: "Vitesse broche S (tr/min)"
 en: "Spindle speed S (rpm)"

[*]
 fr: "Sens de rotation"
 en: "Direction of rotation"

[*]
 fr: "Avance plongée (mm/min)"
 en: "Plunging feed (mm/min)"

[*]
 fr: "Avance rampe (mm/min)"
 en: "Ramp feed (mm/min)"

[*]
 fr: "Avance travail (mm/min)"
 en: "Machining feed (mm/min)"

[*]
 fr: "Correction longueur DL (mm)"
 en: "Length correction DL (mm)"

[*]
 fr: "Correction rayon DR (mm)"
 en: "Radius correction DR (mm)"

[*]
 fr: "Correction rayon d'angle DR2 (mm)"
 en: "Corner radius correction DR2 (mm)"

[*]
 fr: "Fonction M 1"
 en: "M function 1"

[*]
 fr: "Fonction M 2"
 en: "M function 2"

[*]
 fr: "M3  (sens horaire)"
 en: "M3  (clockwise)"

[*]
 fr: "M4  (sens anti-horaire)"
 en: "M4  (counter-clockwise)"

[*]
 fr: "0 = pas de correction"
 en: "0 = no correction"

[*]
 fr: "ex. M8 (arrosage)"
 en: "e.g. M8 (coolant)"

[*]
 fr: "ex. M7 (brouillard)"
 en: "e.g. M7 (mist)"

[*]
 fr: "BROCHE"
 en: "SPINDLE"

[*]
 fr: "AVANCES"
 en: "FEEDS"

[*]
 fr: "CORRECTIONS OUTIL"
 en: "TOOL CORRECTIONS"

[*]
 fr: "FONCTIONS M"
 en: "M FUNCTIONS"

[*]
 fr: "I : saut de bride au-dessus du Z départ du bloc\n(sinon : cote Z absolue)"
 en: "I: clearance height above the start Z of the block\n(otherwise: absolute Z value)"

[*]
 fr: "Rayon"
 en: "Radius"

[*]
 fr: "Contour (cliquer pour choisir)"
 en: "Contour (click to choose)"

[*]
 fr: "Aucun contour - cliquer ici"
 en: "No contour - click here"

[*]
 fr: "Aucun fichier"
 en: "No file"

[*]
 fr: "Ø fini"
 en: "Finished Ø"

[*]
 fr: "Pas hélico"
 en: "Helix pitch"

[*]
 fr: "Diametre"
 en: "Diameter"

[*]
 fr: "GÉOMÉTRIE"
 en: "GEOMETRY"

[*]
 fr: "Traversant"
 en: "Through hole"

[*]
 fr: "mm — obligatoire"
 en: "mm — required"

[*]
 fr: "mm — 0 = passes constantes"
 en: "mm — 0 = constant passes"

[*]
 fr: "Réduction de passe"
 en: "Pass reduction"

[*]
 fr: "Passe minimale"
 en: "Minimum pass"

[*]
 fr: "mm — 0 = désactivé"
 en: "mm — 0 = disabled"

[*]
 fr: "Profondeur brise-copeaux"
 en: "Chip-breaking depth"

[*]
 fr: "Retrait brise-copeaux"
 en: "Chip-breaking retract"

[*]
 fr: "DIVERS"
 en: "MISCELLANEOUS"

[*]
 fr: "s — 0 = pas de pause"
 en: "s — 0 = no dwell"

[*]
 fr: "Tempo fond"
 en: "Dwell at bottom"

[*]
 fr: "SÉCURITÉS"
 en: "SAFETY"

[*]
 fr: "mm au-dessus du brut"
 en: "mm above the blank"

[*]
 fr: "Approche"
 en: "Approach"

[*]
 fr: "Avance liaison"
 en: "Link feed"

[*]
 fr: "N° origine"
 en: "Datum no."

[*]
 fr: "Z approche — hérité du BLK FORM"
 en: "Z approach — inherited from the BLK FORM"

[*]
 fr: "Z saut de bride — hérité du BLK FORM"
 en: "Clearance height Z — inherited from the BLK FORM"

[*]
 fr: "Z liaison — hérité du BLK FORM"
 en: "Link Z — inherited from the BLK FORM"

[*]
 fr: "Avance liaison — héritée du BLK FORM"
 en: "Link feed — inherited from the BLK FORM"

[*]
 fr: "Numéro d'origine — hérité du BLK FORM"
 en: "Datum number — inherited from the BLK FORM"

[*]
 fr: "PM Trou"
 en: "Hole PM"

[*]
 fr: "Z de la surface où commence l'usinage (0 = dessus du brut). La profondeur se compte depuis ce Z."
 en: "Z of the surface where machining starts (0 = top of the blank). The depth is counted from this Z."

[*]
 fr: "Profondeur Z"
 en: "Z depth"

[*]
 fr: "Surcote latérale"
 en: "Side allowance"

[*]
 fr: "Surcote fond"
 en: "Floor allowance"

[*]
 fr: "Passe finition"
 en: "Finishing pass"

[*]
 fr: "Recouvrement entre passes d'ebauche (% du diametre outil)"
 en: "Overlap between roughing passes (% of the tool diameter)"

[*]
 fr: "Step-over ebauche"
 en: "Roughing stepover"

[*]
 fr: "FRAISAGE"
 en: "MILLING"

[*]
 fr: "FINITION"
 en: "FINISHING"

[*]
 fr: "Contour complet"
 en: "Full contour"

[*]
 fr: "Coins uniquement"
 en: "Corners only"

[*]
 fr: "Stratégie"
 en: "Strategy"

[*]
 fr: "Outil ébauche"
 en: "Roughing tool"

[*]
 fr: "Reference de l'outil d'ebauche precedent (ex: T1).\nUtilise par 'Coins uniquement' pour calculer la zone residuelle."
 en: "Reference of the previous roughing tool (e.g. T1).\nUsed by 'Corners only' to compute the rest area."

[*]
 fr: "PLONGÉE Z"
 en: "Z PLUNGE"

[*]
 fr: "Rapide  G0"
 en: "Rapid  G0"

[*]
 fr: "Avance  F descente"
 en: "Feed  F plunge"

[*]
 fr: "Descente rapide G0 (point d'approche hors matiere)"
 en: "G0 rapid plunge (approach point outside the material)"

[*]
 fr: "Descente G1 a l'avance F descente"
 en: "G1 plunge at plunging feed"

[*]
 fr: "Plongée"
 en: "Plunge"

[*]
 fr: "— aucun contour —"
 en: "— no contour —"

[*]
 fr: "Fichier"
 en: "File"

[*]
 fr: "✏  Dessiner"
 en: "✏  Draw"

[*]
 fr: "📁  Ouvrir un .cnt"
 en: "📁  Open a .cnt"

[*]
 fr: "🧊  Choisir le contour sur le STEP"
 en: "🧊  Choose the contour on the STEP"

[*]
 fr: "CONTOURS DE LA POCHE"
 en: "POCKET CONTOURS"

[*]
 fr: "Poche : Z départ 0 = profondeur totale depuis le dessus,  Z départ < 0 = profondeur depuis ce Z.\nÎlot : Z départ = dessus de l'îlot, profondeur = hauteur.   L'ordre compte (calques)."
 en: "Pocket: start Z 0 = total depth from the top,  start Z < 0 = depth from this Z.\nIsland: start Z = top of the island, depth = height.   The order matters (layers)."

[*]
 fr: "+  Ajouter (.cnt)"
 en: "+  Add (.cnt)"

[*]
 fr: "−  Retirer"
 en: "−  Remove"

[*]
 fr: "Contour .cnt fermé à ajouter"
 en: "Closed .cnt contour to add"

[*]
 fr: "PLONGÉE DANS LA MATIÈRE"
 en: "PLUNGING INTO THE MATERIAL"

[*]
 fr: "Directe"
 en: "Straight"

[*]
 fr: "Hélice"
 en: "Helix"

[*]
 fr: "Plongée droite en avance de descente (fraise à coupe au centre ou avant-trou)"
 en: "Straight plunge at plunging feed (centre-cutting end mill or pilot hole)"

[*]
 fr: "Descente en hélice, angle = angle de rampe de l'outil"
 en: "Helical plunge, angle = tool ramp angle"

[*]
 fr: "Descente en rampe le long de la première passe"
 en: "Ramp plunge along the first pass"

[*]
 fr: "Imposer le point (plongée directe)"
 en: "Force the point (straight plunge)"

[*]
 fr: "Position d'entrée"
 en: "Entry position"

[*]
 fr: "ENTRÉE MATIÈRE"
 en: "APPROACH"

[*]
 fr: "SORTIE MATIÈRE"
 en: "DEPARTURE"

[*]
 fr: "Z départ (surface)"
 en: "Start Z (surface)"

[*]
 fr: "Prof. de passe"
 en: "Plunging depth"

[*]
 fr: "Surép. latérale"
 en: "Side allow."

[*]
 fr: "PM Contour"
 en: "Contour PM"

[*]
 fr: "Avance de liaison — héritée du BLK FORM"
 en: "Link feed — inherited from the BLK FORM"

[*]
 fr: "Sélectionner\ndans tableau"
 en: "Select\nfrom table"

[*]
 fr: "S  tr/min"
 en: "S  rpm"

[*]
 fr: " tr/min"
 en: " rpm"

[*]
 fr: "F rapide"
 en: "F rapid"

[*]
 fr: "Choisir STEP"
 en: "Choose STEP"

[*]
 fr: "Nouveau .cnt"
 en: "New .cnt"

[*]
 fr: "Fichier .cnt"
 en: ".cnt file"

[*]
 fr: "Éditer .cnt"
 en: "Edit .cnt"

[*]
 fr: "Éditer"
 en: "Edit"

[*]
 fr: "Hélicoïdale"
 en: "Helical"

[*]
 fr: "En avalant"
 en: "Climb milling"

[*]
 fr: "En opposition"
 en: "Conventional milling"

[*]
 fr: "Fichier de points : "
 en: "Point file: "

[*]
 fr: "Ligne  %1 pts"
 en: "Line  %1 pts"

[*]
 fr: "Grille  %1x%2"
 en: "Grid  %1x%2"

[*]
 fr: "Cercle  %1 pts"
 en: "Circle  %1 pts"

[*]
 fr: "Tableau  %1 pts"
 en: "Table  %1 pts"

[*]
 fr: "— nouveau contour —"
 en: "— new contour —"

[*]
 fr: "Vitesse de coupe Vc (m/min)"
 en: "Cutting speed Vc (m/min)"

[*]
 fr: "Avance plongée (%1)"
 en: "Plunging feed (%1)"

[*]
 fr: "Avance rampe (%1)"
 en: "Ramp feed (%1)"

[*]
 fr: "Avance travail (%1)"
 en: "Machining feed (%1)"

[*]
 fr: "Position angulaire (°)"
 en: "Angular position (°)"

[*]
 fr: "0 = pas de rotation"
 en: "0 = no rotation"

[*]
 fr: "Îlot"
 en: "Island"

[*]
 fr: "PM Poche contour"
 en: "Contour pocket PM"

[*]
 fr: "Mode fraisage"
 en: "Milling mode"

[*]
 fr: "Avalant"
 en: "Climb"

[*]
 fr: "Opposition"
 en: "Conventional"

[*]
 fr: "Avalant (broche M3)"
 en: "Climb (spindle M3)"

[*]
 fr: "Aller-retour : 1re passe dans le bon sens, puis on descend sur place\net la passe suivante revient dans l'autre sens (pas de rapide entre les passes)"
 en: "Reciprocating: 1st pass in the right direction, then plunge in place\nand the next pass comes back the other way (no rapid between passes)"

[*]
 fr: "Correction de rayon"
 en: "Radius compensation"

[*]
 fr: "RL : fraise à gauche du trait dessiné"
 en: "RL: cutter on the left of the drawn line"

[*]
 fr: "RR : fraise à droite du trait dessiné"
 en: "RR: cutter on the right of the drawn line"

[*]
 fr: "R0 : centre fraise sur le trait (rainure, gravure)"
 en: "R0: cutter centre on the line (slot, engraving)"

[*]
 fr: "Arc tangent"
 en: "Tangential arc"

[*]
 fr: "Droite tangente"
 en: "Tangential line"

[*]
 fr: "Perpendiculaire"
 en: "Perpendicular"

[*]
 fr: "Rayon d'approche"
 en: "Approach radius"

[*]
 fr: "Angle au centre"
 en: "Centre angle"

[*]
 fr: "Dist. point auxiliaire"
 en: "Aux. point dist."

[*]
 fr: "Ø avant-trou"
 en: "Pilot hole Ø"

[*]
 fr: "Pas hélicoïdal"
 en: "Helical pitch"

[*]
 fr: "Surépaisseur lat."
 en: "Side allow."

[*]
 fr: "Recommandé si la fraise a une faible longueur de coupe (LU)"
 en: "Recommended if the cutter has a short cutting length (LU)"

[*]
 fr: "Possible seulement si la LU de l'outil couvre toute la profondeur"
 en: "Only possible if the tool LU covers the whole depth"

[*]
 fr: "Descente finition"
 en: "Finishing plunge"

[*]
 fr: "AVANCE"
 en: "FEED"

[*]
 fr: "Avance contour"
 en: "Contour feed"

[*]
 fr: "Avance plongée"
 en: "Plunging feed"

[*]
 fr: "SENS"
 en: "DIRECTION"

[*]
 fr: "Sens fraisage"
 en: "Milling direction"

[*]
 fr: "Z approche hérité BLK FORM"
 en: "Z approach inherited from BLK FORM"

[*]
 fr: "Z saut de bride hérité BLK FORM"
 en: "Clearance height Z inherited from BLK FORM"

[*]
 fr: "Z liaison hérité BLK FORM"
 en: "Link Z inherited from BLK FORM"

[*]
 fr: "Avance liaison héritée BLK FORM"
 en: "Link feed inherited from BLK FORM"

[*]
 fr: "PM Fraisage trou"
 en: "Hole milling PM"

[*]
 fr: "Positions gérées par le fichier de points ci-dessus.\nClique dedans pour changer/éditer le fichier."
 en: "Positions handled by the point file above.\nClick in it to change/edit the file."

[*]
 fr: "— contour à choisir sur le STEP —"
 en: "— contour to choose on the STEP —"

[*]
 fr: "STEP : à choisir"
 en: "STEP: to be chosen"

[*]
 fr: "STEP : %1 points"
 en: "STEP: %1 points"

[*]
 fr: "1er +"
 en: "1st +"

[*]
 fr: "1er −"
 en: "1st −"

[*]
 fr: "hachuré = paroi   ●  = point programmé"
 en: "hatched = wall   ●  = programmed point"

[*]
 fr: "SURFAÇAGE"
 en: "FACE MILLING"

[*]
 fr: "Aller-retour, changement de ligne à l'extérieur"
 en: "Reciprocating, stepover outside"

[*]
 fr: "Aller-retour, changement de ligne en bord de surface"
 en: "Reciprocating, stepover at the edge of the surface"

[*]
 fr: "Un seul sens, retour en rapide à l'extérieur"
 en: "One way, rapid return outside"

[*]
 fr: "Un seul sens, fin de ligne en bord, redescente toujours hors matière"
 en: "One way, line ends at the edge, always plunges outside the material"

[*]
 fr: "Escargot de l'extérieur vers le centre"
 en: "Spiral from the outside to the centre"

[*]
 fr: "Parois (limites) — un côté au moins reste libre"
 en: "Walls (limits) — at least one side stays free"

[*]
 fr: "●  point de référence  —  gris = matière"
 en: "●  reference point  —  grey = material"

[*]
 fr: "Type de rainure"
 en: "Slot type"

[*]
 fr: "Fermée"
 en: "Closed"

[*]
 fr: "Ouverte 1 côté"
 en: "Open 1 side"

[*]
 fr: "Ouverte 2 côtés"
 en: "Open 2 sides"

[*]
 fr: "Côté ouvert"
 en: "Open side"

[*]
 fr: "Gauche"
 en: "Left"

[*]
 fr: "Droite"
 en: "Right"

[*]
 fr: "Extrémité gauche"
 en: "Left end"

[*]
 fr: "Centre de l'arrondi gauche"
 en: "Centre of the left arc"

[*]
 fr: "Centre de la rainure"
 en: "Slot centre"

[*]
 fr: "Centre de l'arrondi droit"
 en: "Centre of the right arc"

[*]
 fr: "Extrémité droite"
 en: "Right end"

[*]
 fr: "Approche latérale (côté ouvert)"
 en: "Side approach (open side)"

[*]
 fr: "Largeur de rainure"
 en: "Slot width"

[*]
 fr: "PM rainure"
 en: "Slot PM"

[*]
 fr: "1er côté (± X)"
 en: "1st side (± X)"

[*]
 fr: "Longueur de poche"
 en: "Pocket length"

[*]
 fr: "2e côté (± Y)"
 en: "2nd side (± Y)"

[*]
 fr: "Largeur de poche"
 en: "Pocket width"

[*]
 fr: "Rayon d'angle (parois)"
 en: "Corner radius (walls)"

[*]
 fr: "Rayon angle"
 en: "Corner radius"

[*]
 fr: "1er côté ±"
 en: "1st side ±"

[*]
 fr: "2e côté ±"
 en: "2nd side ±"

[*]
 fr: "PM surfaçage"
 en: "Face milling PM"

[*]
 fr: "PM poche"
 en: "Pocket PM"

[*]
 fr: "Vue 3D — choisir la zone (arêtes / faces)"
 en: "3D view — choose the zone (edges / faces)"

[*]
 fr: "Zone (vert)"
 en: "Zone (green)"

[*]
 fr: "Exclure cavités (rouge)"
 en: "Exclude cavities (red)"

[*]
 fr: "Clic en 3D"
 en: "Click in 3D"

[*]
 fr: "Recalculer les couches"
 en: "Recompute the layers"

[*]
 fr: "Ébauche (orange)"
 en: "Roughing (orange)"

[*]
 fr: "Finition (vert)"
 en: "Finishing (green)"

[*]
 fr: "Surfaçage (bleu)"
 en: "Face milling (blue)"

[*]
 fr: "Afficher les déplacements rapides (G0) du chemin outil"
 en: "Show the rapid moves (G0) of the toolpath"

[*]
 fr: "Afficher"
 en: "Show"

[*]
 fr: "ORIGINE PIÈCE ET BRUT"
 en: "WORKPIECE DATUM AND BLANK"

[*]
 fr: "du brut"
 en: "of the blank"

[*]
 fr: "de la pièce"
 en: "of the workpiece"

[*]
 fr: "dessus du brut"
 en: "top of the blank"

[*]
 fr: "dessus de la pièce"
 en: "top of the workpiece"

[*]
 fr: "dessous de la pièce"
 en: "bottom of the workpiece"

[*]
 fr: "X0 Y0 : coin / milieu"
 en: "X0 Y0: corner / middle"

[*]
 fr: "Z0 sur le"
 en: "Z0 on the"

[*]
 fr: "autour de la pièce (surépaisseurs)"
 en: "around the workpiece (allowances)"

[*]
 fr: "dimensions fixes (planche)"
 en: "fixed dimensions (board)"

[*]
 fr: "Surép. en X (chaque côté)"
 en: "Allowance in X (each side)"

[*]
 fr: "Surép. en Y (chaque côté)"
 en: "Allowance in Y (each side)"

[*]
 fr: "Remplir le BLK FORM avec ce brut"
 en: "Fill the BLK FORM with this blank"

[*]
 fr: "\n✔ BLK FORM rempli."
 en: "\n✔ BLK FORM filled."

[*]
 fr: "OPÉRATIONS"
 en: "OPERATIONS"

[*]
 fr: "▲ Monter"
 en: "▲ Move up"

[*]
 fr: "▼ Descendre"
 en: "▼ Move down"

[*]
 fr: "+ Ébauche + Finition"
 en: "+ Roughing + Finishing"

[*]
 fr: "RÉGLAGES DE L'OPÉRATION"
 en: "OPERATION SETTINGS"

[*]
 fr: "Toute la pièce"
 en: "Whole workpiece"

[*]
 fr: "Efface la zone de cette opération : elle usine toute la pièce"
 en: "Clears the zone of this operation: it machines the whole workpiece"

[*]
 fr: "Z bas de l'usinage"
 en: "Machining bottom Z"

[*]
 fr: "Découper plus bas de"
 en: "Cut lower by"

[*]
 fr: "Tableau outils…"
 en: "Tool table…"

[*]
 fr: "Fu  mm/tr"
 en: "Fu  mm/rev"

[*]
 fr: "Fz  mm/dent"
 en: "Fz  mm/tooth"

[*]
 fr: "Avance de plongée"
 en: "Plunging feed"

[*]
 fr: "Outil d'ébauche"
 en: "Roughing tool"

[*]
 fr: "Recouvrement"
 en: "Stepover"

[*]
 fr: "Les deux (aller-retour)"
 en: "Both (reciprocating)"

[*]
 fr: "Sens d'usinage"
 en: "Machining direction"

[*]
 fr: "Voir les couches d'ébauche"
 en: "Show the roughing layers"

[*]
 fr: "Finition de contour : une passe à 0 mm sur toute la hauteur"
 en: "Contour finishing: one pass at 0 mm over the whole height"

[*]
 fr: "Même unité que l'avance (mm/min, mm/tr ou mm/dent). 0 = même avance que l'ébauche."
 en: "Same unit as the feed (mm/min, mm/rev or mm/tooth). 0 = same feed as roughing."

[*]
 fr: "Avance de finition"
 en: "Finishing feed"

[*]
 fr: "Avalant (concordance)"
 en: "Climb (down-cut)"

[*]
 fr: "Entrée / sortie en arc, rayon"
 en: "Arc approach / departure, radius"

[*]
 fr: "Contour pris dans le modèle 3D à Z bas (la pièce, ou les faces choisies) — même origine et même brut que l'ébauche."
 en: "Contour taken from the 3D model at bottom Z (the workpiece, or the chosen faces) — same datum and same blank as the roughing."

[*]
 fr: "Finition Z constant (parois raides)"
 en: "Z-level finishing (steep walls)"

[*]
 fr: "Finition balayage (dessus peu pentus)"
 en: "Raster finishing (shallow tops)"

[*]
 fr: "Finition mixte (Z constant sur les parois, balayage ailleurs)"
 en: "Mixed finishing (Z-level on the walls, raster elsewhere)"

[*]
 fr: "Outil de finition"
 en: "Finishing tool"

[*]
 fr: "Pente au-dessus de laquelle on passe en Z constant (les deux finitions se recouvrent d'environ 1 mm)"
 en: "Slope above which Z-level is used (the two finishes overlap by about 1 mm)"

[*]
 fr: "Angle de séparation"
 en: "Split angle"

[*]
 fr: "Passes en profondeur, max"
 en: "Depth passes, max"

[*]
 fr: "Le balayage est refait de haut en bas par couches (à plat sous la couche),\npour ne pas prendre toute la matière d'un coup sans ébauche avant."
 en: "The raster is done again from top to bottom in layers (flat under the layer),\nso as not to take all the material at once without a roughing before."

[*]
 fr: "Avancé ▸"
 en: "Advanced ▸"

[*]
 fr: "Avancé ▾"
 en: "Advanced ▾"

[*]
 fr: "Balayage"
 en: "Raster"

[*]
 fr: "Escargot"
 en: "Spiral"

[*]
 fr: "Écart constant"
 en: "Constant stepover"

[*]
 fr: "Écart constant : passes à la même distance les unes des autres LE LONG de la surface (plat et pentes), reliées en spirale"
 en: "Constant stepover: passes at the same distance from one another ALONG the surface (flat and slopes), linked as a spiral"

[*]
 fr: "Angle des lignes : 0 = selon X, 90 = selon Y, auto = dans la plus grande longueur"
 en: "Line angle: 0 = along X, 90 = along Y, auto = along the longest length"

[*]
 fr: "De l'extérieur"
 en: "From the outside"

[*]
 fr: "Du centre"
 en: "From the centre"

[*]
 fr: "Bord de zone : arrêt au bord des faces choisies (point de contact), sortie dans le prolongement de la surface"
 en: "Zone edge: stops at the edge of the chosen faces (contact point), leaves in the extension of the surface"

[*]
 fr: "✔  Valider : calculer le chemin outil"
 en: "✔  Confirm: compute the toolpath"

[*]
 fr: "Usinage 3D — "
 en: "3D machining — "

[*]
 fr: " — choix de la zone"
 en: " — choosing the zone"

[*]
 fr: "Valider la zone"
 en: "Confirm the zone"

[*]
 fr: "toute la pièce — cliquez des faces dans la vue 3D pour la limiter"
 en: "whole workpiece — click faces in the 3D view to limit it"

[*]
 fr: "%1 face(s), %2 contour(s) — clic dans la vue 3D : ajouter / retirer"
 en: "%1 face(s), %2 contour(s) — click in the 3D view: add / remove"

[*]
 fr: "   —   %1 opération(s)"
 en: "   —   %1 operation(s)"

[*]
 fr: "\n%1 fond(s) plat(s) trouvé(s), en orange dans la vue — Z %2 (vidés entièrement en finition)"
 en: "\n%1 flat floor(s) found, in orange in the view — Z %2 (fully cleared when finishing)"

[*]
 fr: "\n%1 face(s) de cavité exclue(s) (rouge) : pas usinées ici"
 en: "\n%1 cavity face(s) excluded (red): not machined here"

[*]
 fr: "« Valider » pour calculer et voir le chemin outil de ce bloc"
 en: "\"Confirm\" to compute and see the toolpath of this block"

[*]
 fr: "Enlève la matière par couches à Z fixe, du bord du brut vers la pièce. Laisse une surépaisseur et des marches pour la finition."
 en: "Removes the material in layers at fixed Z, from the edge of the blank towards the workpiece. Leaves an allowance and steps for finishing."

[*]
 fr: "Toujours en premier, avec une fraise plate assez grosse"
 en: "Always first, with a large enough flat end mill"

[*]
 fr: "Ne finit pas les surfaces courbes (marches)"
 en: "Does not finish curved surfaces (steps)"

[*]
 fr: "Dessus peu pentus, galbes doux"
 en: "Shallow tops, gentle curves"

[*]
 fr: "Parois raides : les passes s'écartent sur la pente"
 en: "Steep walls: the passes spread on the slope"

[*]
 fr: "L'outil fait le tour de la pièce à une hauteur fixe, puis descend d'un pas et recommence."
 en: "The tool goes around the workpiece at a fixed height, then goes down one step and starts again."

[*]
 fr: "Parois raides, flancs"
 en: "Steep walls, sides"

[*]
 fr: "Dessus plats : les tours s'écartent sur le plat"
 en: "Flat tops: the loops spread on the flat"

[*]
 fr: "Pièces avec dessus galbé et flancs (chevalet)"
 en: "Parts with a curved top and sides (guitar bridge)"

[*]
 fr: "Z constant sur toute la pièce, puis un balayage sur toute la pièce."
 en: "Z-level on the whole workpiece, then a raster on the whole workpiece."

[*]
 fr: "Sûr : tout est repassé deux fois"
 en: "Safe: everything is gone over twice"

[*]
 fr: "Plus long que la finition mixte"
 en: "Longer than mixed finishing"

[*]
 fr: "Fait le tour du contour de la pièce avec une fraise plate : passes en Z avec une surépaisseur, puis une passe de finition à 0 sur toute la hauteur. Entrée et sortie en arc tangent."
 en: "Goes around the workpiece contour with a flat end mill: Z passes with an allowance, then a finishing pass at 0 over the whole height. Tangential arc approach and departure."

[*]
 fr: "Flancs verticaux, bord de la pièce net jusqu'en bas"
 en: "Vertical sides, workpiece edge clean down to the bottom"

[*]
 fr: "Ne finit pas les dessus galbés (boule)"
 en: "Does not finish curved tops (ball nose)"

[*]
 fr: "Reprise crayon (plus tard)"
 en: "Pencil rest machining (later)"

[*]
 fr: "Passe seulement au fond des angles rentrants, là où la grosse boule n'a pas pu descendre."
 en: "Only goes into the bottom of inside corners, where the big ball nose could not go down."

[*]
 fr: "Après une finition, avec une boule plus petite"
 en: "After a finishing, with a smaller ball nose"

[*]
 fr: "Outil (fraise plate)"
 en: "Tool (flat end mill)"

[*]
 fr: "toute la pièce"
 en: "whole workpiece"

[*]
 fr: "outil ?"
 en: "tool?"

[*]
 fr: "%1. %2\n     Zone : %3    ·    %4"
 en: "%1. %2\n     Zone: %3    ·    %4"

[*]
 fr: "▤ Surfaçage"
 en: "▤ Face milling"

[*]
 fr: "≋ Ébauche"
 en: "≋ Roughing"

[*]
 fr: "◠ Finition"
 en: "◠ Finishing"

[*]
 fr: "◯ Perçage"
 en: "◯ Drilling"

[*]
 fr: "→ choisir l'outil (Ø) pour calculer S"
 en: "→ choose the tool (Ø) to compute S"

[*]
 fr: "→ S %1 tr/min   F %2 mm/min   F plongée %3 mm/min"
 en: "→ S %1 rpm   F %2 mm/min   plunge F %3 mm/min"

[*]
 fr: "   (nb de dents manquant)"
 en: "   (number of teeth missing)"

[*]
 fr: "   Pièce %1 × %2 × %3 mm"
 en: "   Workpiece %1 × %2 × %3 mm"

[*]
 fr: "Choisissez d'abord le fichier 3D."
 en: "Choose the 3D file first."

[*]
 fr: "Ouvrez la vue 3D une fois pour lire l'encombrement de la pièce."
 en: "Open the 3D view once to read the workpiece envelope."

[*]
 fr: "Brut %1 × %2 × %3 mm   —   dans le repère pièce :  X %4 / %5   Y %6 / %7   Z %8 / %9\nPièce :  X %10 / %11   Y %12 / %13   Z %14 / %15"
 en: "Blank %1 × %2 × %3 mm   —   in the workpiece system:  X %4 / %5   Y %6 / %7   Z %8 / %9\nWorkpiece:  X %10 / %11   Y %12 / %13   Z %14 / %15"

[*]
 fr: "Aucune opération d'ébauche."
 en: "No roughing operation."

[*]
 fr: "%1 couches, de Z %2 à Z %3 (passe %4 mm)%5\nZ : %6%7"
 en: "%1 layers, from Z %2 to Z %3 (pass %4 mm)%5\nZ: %6%7"

[*]
 fr: ", dont %1 sur fond plat (*)"
 en: ", including %1 on a flat floor (*)"

[*]
 fr: "\n(outil d'ébauche sans rayon : zone non agrandie)"
 en: "\n(roughing tool without radius: area not enlarged)"

[*]
 fr: "Couches d'ébauche — "
 en: "Roughing layers — "

[*]
 fr: "Couches cachées pendant la sélection — « Recalculer les couches » pour les voir"
 en: "Layers hidden during selection — \"Recompute the layers\" to see them"

[*]
 fr: "« Recalculer les couches » pour les voir dans la vue 3D"
 en: "\"Recompute the layers\" to see them in the 3D view"

[*]
 fr: "%1 couches, de Z %2 à Z %3 (vue 3D à droite)"
 en: "%1 layers, from Z %2 to Z %3 (3D view on the right)"

[*]
 fr: "Écart max entre passes"
 en: "Max stepover between passes"

[*]
 fr: "crête ≈ %1 mm"
 en: "scallop ≈ %1 mm"

[*]
 fr: " sur les parois — dessus peu pentu : bien plus (mixte conseillé)"
 en: " on the walls — shallow top: much more (mixed recommended)"

[*]
 fr: " partout (parois : pas Z auto %1 mm)"
 en: " everywhere (walls: auto Z step %1 mm)"

[*]
 fr: "fraise plate : passes jointives"
 en: "flat end mill: touching passes"

[*]
 fr: "pas plus grand que l'outil !"
 en: "step larger than the tool!"

[*]
 fr: "Softkeys M, S, F pour taper une commande · clic sur X, Y, Z pour l'origine"
 en: "M, S, F softkeys to type a command · click X, Y, Z for the datum"

[*]
 fr: "Entrée pour valider, puis ▶ départ pour exécuter · Échap pour annuler"
 en: "Enter to confirm, then ▶ start to execute · Esc to cancel"

[*]
 fr: "  (attend ▶ départ)"
 en: "  (waiting for ▶ start)"

[*]
 fr: "ex. 8, 9, 3 S1000"
 en: "e.g. 8, 9, 3 S1000"

[*]
 fr: "Valeur"
 en: "Value"

[*]
 fr: "Tangence"
 en: "Touch-off"

[*]
 fr: "Centrage"
 en: "Centring"

[*]
 fr: "Sans rayon"
 en: "Without radius"

[*]
 fr: "Cavité"
 en: "Cavity"

[*]
 fr: "X et Y"
 en: "X and Y"

[*]
 fr: "Prendre point 1"
 en: "Take point 1"

[*]
 fr: "Prendre point %1 : palpage %2%3 (%4)"
 en: "Take point %1: probing %2%3 (%4)"

[*]
 fr: "côté −"
 en: "− side"

[*]
 fr: "côté +"
 en: "+ side"

[*]
 fr: "Palpage manuel"
 en: "Manual probing"

[*]
 fr: "Origine %1"
 en: "Datum %1"

[*]
 fr: "Palpage "
 en: "Probing "

[*]
 fr: "Décaler l'origine %1 de %2\nPosition actuelle : %1 = %3   →   devient %1 = %4"
 en: "Shift datum %1 by %2\nCurrent position: %1 = %3   →   becomes %1 = %4"

[*]
 fr: "Position actuelle : %1 = %2   →   devient %1 = %3"
 en: "Current position: %1 = %2   →   becomes %1 = %3"

[*]
 fr: "Pointe outil : Z = %1 + cale %2 = %3"
 en: "Tool tip: Z = %1 + gauge %2 = %3"

[*]
 fr: "Sans rayon : %1 = %2"
 en: "Without radius: %1 = %2"

[*]
 fr: "Centre outil : %1 = %2 %3 %4 = %5"
 en: "Tool centre: %1 = %2 %3 %4 = %5"

[*]
 fr: "Longueur %1 mesurée (%2) : %3"
 en: "Length %1 measured (%2): %3"

[*]
 fr: "écart + D"
 en: "gap + D"

[*]
 fr: "écart − D"
 en: "gap − D"

[*]
 fr: "\nLongueur Y mesurée : %1"
 en: "\nY length measured: %1"

[*]
 fr: "Tangente une face puis « Prendre point »"
 en: "Touch a face, then \"Take point\""

[*]
 fr: "Origine %1 décalée de %2"
 en: "Datum %1 shifted by %2"

[*]
 fr: "Origine %1 = %2"
 en: "Datum %1 = %2"

[*]
 fr: "Tangence Z : face %1, cale %2"
 en: "Z touch-off: face %1, gauge %2"

[*]
 fr: "Palpage %1%2 : face %3, R %4"
 en: "Probing %1%2: face %3, R %4"

[*]
 fr: " sans rayon"
 en: " without radius"

[*]
 fr: "Centrage %1 %2 : milieu = %3, longueur %4"
 en: "Centring %1 %2: middle = %3, length %4"

[*]
 fr: "cavité"
 en: "cavity"

[*]
 fr: "îlot"
 en: "island"

[*]
 fr: "Extérieur"
 en: "Outside"

[*]
 fr: "Intérieur"
 en: "Inside"

[*]
 fr: "Que veux-tu faire ?"
 en: "What do you want to do?"

[*]
 fr: "Origine sur une face"
 en: "Datum on a face"

[*]
 fr: "une face, en tenant compte du rayon de l'outil"
 en: "one face, taking the tool radius into account"

[*]
 fr: "deux faces opposées en X"
 en: "two opposite faces in X"

[*]
 fr: "deux faces opposées en Y"
 en: "two opposite faces in Y"

[*]
 fr: "Centre X et Y (le tour)"
 en: "Centre X and Y (all round)"

[*]
 fr: "X puis Y : centre d'une poche, d'un alésage ou d'un îlot"
 en: "X then Y: centre of a pocket, a bore or an island"

[*]
 fr: "Recommencer"
 en: "Start again"

[*]
 fr: "Retour"
 en: "Back"

[*]
 fr: "le fond"
 en: "the floor"

[*]
 fr: "le dessus"
 en: "the top"

[*]
 fr: "la paroi côté %1%2"
 en: "the wall on side %1%2"

[*]
 fr: "la face côté %1%2"
 en: "the face on side %1%2"

[*]
 fr: "Tangente une face, puis clique la flèche du sens dans lequel tu es venu."
 en: "Touch a face, then click the arrow of the direction you came from."

[*]
 fr: "Palpage Z− : tu es descendu sur %1."
 en: "Z− probing: you came down onto %1."

[*]
 fr: "Palpage %1 : tu as touché %2."
 en: "Probing %1: you touched %2."

[*]
 fr: "Longueur X mesurée : %1"
 en: "X length measured: %1"

[*]
 fr: "Longueur Y mesurée : %1"
 en: "Y length measured: %1"

[*]
 fr: "Mesure terminée : tape la valeur du milieu et valide."
 en: "Measurement done: type the middle value and confirm."

[*]
 fr: "Tangente %1 ou %2, puis clique sa flèche bleue."
 en: "Touch %1 or %2, then click its blue arrow."

[*]
 fr: "Tangente %1, puis clique %2."
 en: "Touch %1, then click %2."

[*]
 fr: "Palpage Z− : face %1, cale %2"
 en: "Z− probing: face %1, gauge %2"

[*]
 fr: "Palpage %1 : face %2, R %3"
 en: "Probing %1: face %2, R %3"

[*]
 fr: "intérieur"
 en: "inside"

[*]
 fr: "extérieur"
 en: "outside"

[*]
 fr: "EazyNC - Gestionnaire fichiers"
 en: "EazyNC - File manager"

[*]
 fr: "EazyNC : Gestionnaire de fichiers"
 en: "EazyNC: File manager"

[*]
 fr: "CNC12 connecte"
 en: "CNC12 connected"

[*]
 fr: "Chemin :"
 en: "Path:"

[*]
 fr: "REPERTOIRES"
 en: "FOLDERS"

[*]
 fr: "Nom"
 en: "Name"

[*]
 fr: "Nom fichier"
 en: "File name"

[*]
 fr: "Taille"
 en: "Size"

[*]
 fr: "Heure"
 en: "Time"

[*]
 fr: "0 objet(s)"
 en: "0 item(s)"

[*]
 fr: "-- Go libres"
 en: "-- GB free"

[*]
 fr: "PAGE\nhaut"
 en: "PAGE\nup"

[*]
 fr: "Remonter dans la liste"
 en: "Move up in the list"

[*]
 fr: "PAGE\nbas"
 en: "PAGE\ndown"

[*]
 fr: "Descendre dans la liste"
 en: "Move down in the list"

[*]
 fr: "EFFACER"
 en: "DELETE"

[*]
 fr: "Supprimer le fichier selectionne"
 en: "Delete the selected file"

[*]
 fr: "COPIER"
 en: "COPY"

[*]
 fr: "Copier le fichier selectionne"
 en: "Copy the selected file"

[*]
 fr: "Filtrer par type de fichier"
 en: "Filter by file type"

[*]
 fr: "NOUVEAU\nFICHIER"
 en: "NEW\nFILE"

[*]
 fr: "Creer un nouveau programme"
 en: "Create a new program"

[*]
 fr: "NOUVEAU\nDOSSIER"
 en: "NEW\nFOLDER"

[*]
 fr: "Creer un nouveau dossier"
 en: "Create a new folder"

[*]
 fr: "RENOMMER"
 en: "RENAME"

[*]
 fr: "Renommer le fichier selectionne"
 en: "Rename the selected file"

[*]
 fr: "OUVRIR"
 en: "OPEN"

[*]
 fr: "Ouvrir le fichier selectionne"
 en: "Open the selected file"

[*]
 fr: "CNC12 : connexion..."
 en: "CNC12: connecting..."

[*]
 fr: "S: 0 tr/min"
 en: "S: 0 rpm"

[*]
 fr: "BROCHE OVR"
 en: "SPINDLE OVR"

[*]
 fr: "AVANCE OVR"
 en: "FEED OVR"

[*]
 fr: "Historique MDI"
 en: "MDI history"

[*]
 fr: "Commande G-code :"
 en: "G-code command:"

[*]
 fr: "Ex: G0 X0 Y0 Z50  ou  S1000 M3"
 en: "E.g.: G0 X0 Y0 Z50  or  S1000 M3"

[*]
 fr: "Zone aperçu simulation — à implémenter"
 en: "Simulation preview area — to be implemented"

[*]
 fr: "Gestion\nOrigines"
 en: "Datum\nmanagement"

[*]
 fr: "Tableau\nOutil"
 en: "Tool\ntable"

[*]
 fr: "Quitter\nEazyNC >"
 en: "Quit\nEazyNC >"

[*]
 fr: "Tous\nusinages"
 en: "All\noperations"

[*]
 fr: "Sélect.\nbloc"
 en: "Select\nblock"

[*]
 fr: "Poche\ncirc."
 en: "Circ.\npocket"

[*]
 fr: "Charger\n.enc"
 en: "Load\n.enc"

[*]
 fr: "Enreg.\n.enc"
 en: "Save\n.enc"

[*]
 fr: "Copier\nbloc"
 en: "Copy\nblock"

[*]
 fr: "Coller\nbloc"
 en: "Paste\nblock"

[*]
 fr: "Couper\nbloc"
 en: "Cut\nblock"

[*]
 fr: "Supprimer\nbloc"
 en: "Delete\nblock"

[*]
 fr: "Insérer\nbloc"
 en: "Insert\nblock"

[*]
 fr: "Enr enc"
 en: "Save enc"

[*]
 fr: "Quitter\nsélection"
 en: "Exit\nselection"

[*]
 fr: "Marquer\nbloc suiv."
 en: "Mark\nnext block"

[*]
 fr: "Copier"
 en: "Copy"

[*]
 fr: "Découper"
 en: "Cut"

[*]
 fr: "Tableau\noutil"
 en: "Tool\ntable"

[*]
 fr: "Operations d'usinage"
 en: "Machining operations"

[*]
 fr: "Sommaire"
 en: "Summary"

[*]
 fr: "Numero ou nom outil"
 en: "Tool number or name"

[*]
 fr: "Vitesse broche"
 en: "Spindle speed"

[*]
 fr: "Avance descente"
 en: "Plunging feed"

[*]
 fr: "Avance pendulaire"
 en: "Reciprocating feed"

[*]
 fr: "Avance travail"
 en: "Machining feed"

[*]
 fr: "Rectangulaire"
 en: "Rectangular"

[*]
 fr: "Circulaire"
 en: "Circular"

[*]
 fr: "Surep. lat."
 en: "Side allow."

[*]
 fr: "Surep. prof."
 en: "Floor allow."

[*]
 fr: "Fonction M :"
 en: "M function:"

[*]
 fr: "Diametre de poche"
 en: "Pocket diameter"

[*]
 fr: "Surep. laterale"
 en: "Side allowance"

[*]
 fr: "Surep. profondeur"
 en: "Floor allowance"

[*]
 fr: "Surep. fin. laterale"
 en: "Fin. side allowance"

[*]
 fr: "0  (+ laisse / - enleve)"
 en: "0  (+ leaves / - removes)"

[*]
 fr: "Surep. fin. fond"
 en: "Fin. floor allowance"

[*]
 fr: "R entree/sortie"
 en: "Approach/departure R"

[*]
 fr: "0 = rayon coin"
 en: "0 = corner radius"

[*]
 fr: "Pos. angulaire"
 en: "Angular pos."

[*]
 fr: "Nb usinages"
 en: "No. of operations"

[*]
 fr: "Nombre de points"
 en: "Number of points"

[*]
 fr: "Nombre de points :"
 en: "Number of points:"

[*]
 fr: "Creer tableau"
 en: "Create table"

[*]
 fr: "Inserer lignes"
 en: "Insert rows"

[*]
 fr: "Ajouter en fin"
 en: "Add at the end"

[*]
 fr: "Donnees globales"
 en: "Global data"

[*]
 fr: "Distance approche"
 en: "Approach distance"

[*]
 fr: "Facteur recouvrement"
 en: "Stepover factor"

[*]
 fr: "Positionnement F"
 en: "Positioning F"

[*]
 fr: "Déplacement en G0 (vitesse maximum)"
 en: "G0 move (maximum speed)"

[*]
 fr: "Vitesse de positionnement en mm/min"
 en: "Positioning speed in mm/min"

[*]
 fr: "MODÈLE 3D — MISE EN PLACE DU PROGRAMME"
 en: "3D MODEL — PROGRAM SET-UP"

[*]
 fr: "MODÈLE"
 en: "MODEL"

[*]
 fr: "Mise en place 3D…"
 en: "3D set-up…"

[*]
 fr: "boîte du brut"
 en: "blank box"

[*]
 fr: "boîte de la pièce"
 en: "workpiece box"

[*]
 fr: "autour de la pièce"
 en: "around the workpiece"

[*]
 fr: "X milieu"
 en: "X middle"

[*]
 fr: "Y milieu"
 en: "Y middle"

[*]
 fr: "X milieu  Y milieu"
 en: "X middle  Y middle"

[*]
 fr: "du STEP"
 en: "of the STEP"

[*]
 fr: "pièce en haut"
 en: "workpiece at the top"

[*]
 fr: "pièce en bas"
 en: "workpiece at the bottom"

[*]
 fr: "fixe %1 × %2 × %3, pièce en haut"
 en: "fixed %1 × %2 × %3, workpiece at the top"

[*]
 fr: "fixe %1 × %2 × %3, pièce en bas"
 en: "fixed %1 × %2 × %3, workpiece at the bottom"

[*]
 fr: "dessus %1"
 en: "top %1"

[*]
 fr: "dessous %1"
 en: "bottom %1"

[*]
 fr: "BRISE-COPEAUX"
 en: "CHIP BREAKING"

[*]
 fr: "Aller-retour"
 en: "Reciprocating"

[*]
 fr: "Correction\nde rayon"
 en: "Radius\ncompensation"

[*]
 fr: "Mode\nd'approche"
 en: "Approach\nmode"

[*]
 fr: "Prof/passe"
 en: "Depth/pass"

[*]
 fr: "Mode\nfraisage"
 en: "Milling\nmode"

[*]
 fr: "mm/tour"
 en: "mm/rev"

[*]
 fr: "G0 F-Rapide"
 en: "G0 F rapid"

[*]
 fr: "Mode de fraisage"
 en: "Milling mode"

[*]
 fr: "Mode de plongee"
 en: "Plunge mode"

[*]
 fr: "Modele de points"
 en: "Point pattern"

[*]
 fr: "MODÈLE 3D"
 en: "3D MODEL"

[*]
 fr: "G0 (rouge)"
 en: "G0 (red)"

[*]
 fr: "<span style='color:#C02020;font-weight:bold;'>Origine et brut : le BLK FORM n'est pas figé.</span><br>Faites la mise en place dans BLK FORM → Modèle 3D, puis « Calculer et figer »."
 en: "<span style='color:#C02020;font-weight:bold;'>Datum and blank: the BLK FORM is not locked.</span><br>Do the set-up in BLK FORM → 3D Model, then \"Compute and lock\"."

[*]
 fr: "Là où l'outil d'ébauche est trop gros pour passer, l'ébauche laisse plus de matière ;\nla finition en tient compte."
 en: "Where the roughing tool is too big to get through, the roughing leaves more material;\nthe finishing takes it into account."

[*]
 fr: "<span style='color:#808080;font-size:9pt;'>Sélectionner un paramètre<br>pour voir l'aide</span>"
 en: "<span style='color:#808080;font-size:9pt;'>Select a parameter<br>to see the help</span>"

[*]
 fr: "Sélectionner un paramètre"
 en: "Select a parameter"

[*]
 fr: "pour voir l'aide"
 en: "to see the help"

[*]
 fr: "Matière / fixation"
 en: "Material / clamping"

[*]
 fr: "Aperçu 3D — machine active"
 en: "3D preview — active machine"

[*]
 fr: "▶\nDépart"
 en: "▶\nStart"

[*]
 fr: "❚❚\nArrêt av."
 en: "❚❚\nFeed hold"

[*]
 fr: "Matière"
 en: "Material"

[*]
 fr: "Matière pleine / transparente"
 en: "Solid / transparent material"

[*]
 fr: "G0 Rapide"
 en: "G0 Rapid"

[*]
 fr: "G1 Usinage"
 en: "G1 Cutting"

[*]
 fr: "non trouvé"
 en: "not found"

[*]
 fr: "Millimètres (G21)"
 en: "Millimetres (G21)"

[*]
 fr: "Commande manuelle"
 en: "Manual command"

[*]
 fr: "Origine sur une face\nune face, en tenant compte du rayon de l'outil"
 en: "Datum on a face\none face, taking the tool radius into account"

[*]
 fr: "Milieu en X\ndeux faces opposées en X"
 en: "Middle in X\ntwo opposite faces in X"

[*]
 fr: "Milieu en Y\ndeux faces opposées en Y"
 en: "Middle in Y\ntwo opposite faces in Y"

[*]
 fr: "Milieu en X"
 en: "Middle in X"

[*]
 fr: "Milieu en Y"
 en: "Middle in Y"

[*]
 fr: "Centre X et Y (le tour)\nX puis Y : centre d'une poche, d'un alésage ou d'un îlot"
 en: "Centre X and Y (all round)\nX then Y: centre of a pocket, a bore or an island"

[*]
 fr: "tr/min"
 en: "rpm"

[*]
 fr: "Axe palpé"
 en: "Probed axis"

[*]
 fr: "Sens de palpage"
 en: "Probing direction"

[*]
 fr: "Cale / papier sous l'outil"
 en: "Gauge / paper under the tool"

[*]
 fr: "Cale / papier"
 en: "Gauge / paper"

[*]
 fr: "valeur"
 en: "value"

[*]
 fr: "Position pièce (mm) · clic sur l'axe pour l'origine"
 en: "Workpiece position (mm) · click the axis for the datum"

[*]
 fr: "Position pièce (mm) - clic sur l'axe pour l'origine"
 en: "Workpiece position (mm) - click the axis for the datum"

[*]
 fr: "Messages CNC12"
 en: "CNC12 messages"

[*]
 fr: "MESSAGES\nCNC12"
 en: "CNC12\nMESSAGES"

[*]
 fr: "mm/dent"
 en: "mm/tooth"

[*]
 fr: "Modèle de points"
 en: "Point pattern"

[*]
 fr: "Avance rampe (mm/dent)"
 en: "Ramp feed (mm/tooth)"

[*]
 fr: "Avance travail (mm/dent)"
 en: "Machining feed (mm/tooth)"

[*]
 fr: "Avance plongée (mm/dent)"
 en: "Plunging feed (mm/tooth)"

[*]
 fr: "Avance rampe (mm/tr)"
 en: "Ramp feed (mm/rev)"

[*]
 fr: "Avance travail (mm/tr)"
 en: "Machining feed (mm/rev)"

[*]
 fr: "Avance plongée (mm/tr)"
 en: "Plunging feed (mm/rev)"

[*]
 fr: "contour fermé"
 en: "closed contour"

[*]
 fr: "contour ouvert"
 en: "open contour"

[*]
 fr: "%1 opération(s)"
 en: "%1 operation(s)"

[*]
 fr: "%1 fond(s) plat(s) trouvé(s), en orange dans la vue"
 en: "%1 flat floor(s) found, in orange in the view"

[*]
 fr: "(vidés entièrement en finition)"
 en: "(fully cleared when finishing)"

[*]
 fr: "%1 face(s) de cavité exclue(s) (rouge)"
 en: "%1 cavity face(s) excluded (red)"

[*]
 fr: "pas usinées ici"
 en: "not machined here"

[*]
 fr: "🔒 Origine et brut"
 en: "🔒 Datum and blank"

[*]
 fr: "BLK FORM (figé)"
 en: "BLK FORM (locked)"

[*]
 fr: "Dans le repère pièce"
 en: "In the workpiece system"

[*]
 fr: "clic dans la vue 3D"
 en: "click in the 3D view"

[*]
 fr: "ajouter / retirer"
 en: "add / remove"

[*]
 fr: "sur les parois"
 en: "on the walls"

[*]
 fr: "dessus peu pentu"
 en: "shallow top"

[*]
 fr: "bien plus (mixte conseillé)"
 en: "much more (mixed recommended)"

[*]
 fr: "%1 écoulé"
 en: "%1 elapsed"

[*]
 fr: "≈ %1 restant"
 en: "≈ %1 left"

[*]
 fr: "%1 blocs"
 en: "%1 blocks"

[*]
 fr: "%1 lignes NC"
 en: "%1 NC lines"

[*]
 fr: "▶ Play pour simuler"
 en: "▶ Play to simulate"

[*]
 fr: "Matière usinée"
 en: "Machined material"

[*]
 fr: "Fraise"
 en: "Cutter"

[*]
 fr: "coupe"
 en: "cutting"

[*]
 fr: "dans le vide"
 en: "in the air"

[*]
 fr: "Modèle importé (CAO)"
 en: "Imported model (CAD)"

[*]
 fr: "Modèle simple"
 en: "Simple model"

[*]
 fr: "Connexion"
 en: "Connection"

[*]
 fr: "Version CNC12"
 en: "CNC12 version"

[*]
 fr: "Version API"
 en: "API version"

[*]
 fr: "Prises d'origine machine (POM)"
 en: "Machine homing"

[*]
 fr: "lancé automatiquement par EazyNC"
 en: "started automatically by EazyNC"

[*]
 fr: "Ebauche par couches"
 en: "Roughing by layers"

[*]
 fr: "Trous"
 en: "Holes"

[*]
 fr: "Roughing 3D"
 en: "3D roughing"

[*]
 fr: "pas"
 en: "stepover"

[*]
 fr: "Prises d'origine machine"
 en: "Machine homing"

[*]
 fr: "POM"
 en: "homing"

[*]
 fr: "ep%1"
 en: "th.%1"

[*]
 fr: "ouverte droite"
 en: "open right"

[*]
 fr: "ouverte gauche"
 en: "open left"

[*]
 fr: "2e +"
 en: "2nd +"

[*]
 fr: "2e −"
 en: "2nd −"

[*]
 fr: "zone choisie"
 en: "selected zone"

[*]
 fr: "ouvert"
 en: "open"

[*]
 fr: "parois"
 en: "walls"

[*]
 fr: "passe %1"
 en: "pass %1"

[*]
 fr: "pas %1"
 en: "stepover %1"

[*]
 fr: "Degagement Z en haut apres M6"
 en: "Z retract to the top after M6"

[*]
 fr: "=== RAINURE %1 x %2"
 en: "=== SLOT %1 x %2"

[*]
 fr: "prof.%1"
 en: "depth %1"

[*]
 fr: "fermee"
 en: "closed"

[*]
 fr: "ouverte d'un cote (gauche)"
 en: "open on one side (left)"

[*]
 fr: "ouverte d'un cote (droite)"
 en: "open on one side (right)"

[*]
 fr: "=== SURFACAGE %1 x %2"
 en: "=== FACE MILLING %1 x %2"

[*]
 fr: "parois X-"
 en: "walls X-"

[*]
 fr: "MAGASIN OUTILS"
 en: "TOOL MAGAZINE"

[*]
 fr: "Selectionner un parametre"
 en: "Select a parameter"

[*]
 fr: "Un peu de patience…\nEazySmartNC calcule le G-code."
 en: "Please wait…\nEazySmartNC is computing the G-code."

[*]
 fr: "définir contour"
 en: "define contour"

[*]
 fr: "choisir le contour sur le STEP"
 en: "choose the contour on the STEP"

[*]
 fr: "choisir le fichier 3D"
 en: "choose the 3D file"

[*]
 fr: "── DROITE L ──"
 en: "── LINE L ──"

[*]
 fr: "── CHANFREIN CHF ──"
 en: "── CHAMFER CHF ──"

[*]
 fr: "── ARRONDI RND ──"
 en: "── ROUNDING RND ──"

[*]
 fr: "longueur"
 en: "length"

[*]
 fr: "rayon"
 en: "radius"

[*]
 fr: "Convertisseur CAO"
 en: "CAD converter"

[*]
 fr: " NC   ID   Élément"
 en: " NC   ID   Element"

[*]
 fr: "Tolérance de chaînage"
 en: "Chaining tolerance"

[*]
 fr: "restant"
 en: "left"

[*]
 fr: "Axes :"
 en: "Axes:"

[*]
 fr: "Brut :"
 en: "Blank:"

[*]
 fr: "Origine :"
 en: "Datum:"

[*]
 fr: "Matière usinée :"
 en: "Machined material:"

[*]
 fr: "Fraise :"
 en: "Cutter:"

[*]
 fr: "Connexion :"
 en: "Connection:"

[*]
 fr: "Version CNC12 :"
 en: "CNC12 version:"

[*]
 fr: "Version API :"
 en: "API version:"

[*]
 fr: "Prises d'origine machine (POM) :"
 en: "Machine homing:"

[*]
 fr: "CNC12 :"
 en: "CNC12:"

[*]
 fr: "Choisissez l'outil (double-clic ou « Utiliser cet outil »)  ·  pour modifier la table : softkey « Tableau Outil »"
 en: "Choose the tool (double-click or « Use this tool »)  ·  to edit the table: « Tool table » softkey"

[*]
 fr: "  ·  double-clic ou « Utiliser cette origine »"
 en: "  ·  double-click or « Use this datum »"

[*]
 fr: "  ·  double-clic sur une case pour la modifier"
 en: "  ·  double-click a cell to edit it"

[*]
 fr: "  ·  verrouillée"
 en: "  ·  locked"

[*]
 fr: "Activer"
 en: "Activate"

[*]
 fr: "Angle (degrés) :"
 en: "Angle (degrees):"

[*]
 fr: "CHOIX DE L'ORIGINE PIÈCE"
 en: "WORKPIECE DATUM SELECTION"

[*]
 fr: "CNC12 connecté · valeurs machine du zéro pièce"
 en: "CNC12 connected · machine values of the workpiece zero"

[*]
 fr: "CNC12 ne répond pas comme prévu (valeur non écrite)"
 en: "CNC12 did not respond as expected (value not written)"

[*]
 fr: "CNC12 non connecté · dernier relevé : %1"
 en: "CNC12 not connected · last reading: %1"

[*]
 fr: "CNC12 refuse : programme ou IMD en cours"
 en: "CNC12 refuses: program or MDI running"

[*]
 fr: "Choisissez une case Doc, X, Y, Z ou SPC"
 en: "Select a Doc, X, Y, Z or SPC cell"

[*]
 fr: "Code"
 en: "Code"

[*]
 fr: "Copier l'origine"
 en: "Copy datum"

[*]
 fr: "Copier l'origine %1 (%2) vers l'origine n° :"
 en: "Copy datum %1 (%2) to datum no.:"

[*]
 fr: "Copier\nvers…"
 en: "Copy\nto…"

[*]
 fr: "Correction (mm)"
 en: "Correction (mm)"

[*]
 fr: "Corriger le point d'origine"
 en: "Correct the datum"

[*]
 fr: "Corriger\npt d'origine"
 en: "Correct\ndatum"

[*]
 fr: "Doc"
 en: "Doc"

[*]
 fr: "Doc (16 caractères max) :"
 en: "Doc (16 characters max):"

[*]
 fr: "Fin"
 en: "End"

[*]
 fr: "GESTION DES POINTS D'ORIGINE"
 en: "PRESET MANAGEMENT"

[*]
 fr: "Gestion des points d'origine — EazyNC"
 en: "Preset management — EazyNC"

[*]
 fr: "L'origine %1 (%2) n'est pas vide.\nL'écraser avec l'origine %3 ?"
 en: "Datum %1 (%2) is not empty.\nOverwrite it with datum %3?"

[*]
 fr: "Locked"
 en: "Locked"

[*]
 fr: "Mettre la position actuelle de l'outil comme zéro pièce\nde l'origine %1 (%2), axes : %3 ?\n\nPosition machine : %4"
 en: "Set the current tool position as workpiece zero\nof datum %1 (%2), axes: %3?\n\nMachine position: %4"

[*]
 fr: "Mémoriser le point d'origine"
 en: "Save datum"

[*]
 fr: "Mémoriser\npt d'orig."
 en: "Save\ndatum"

[*]
 fr: "NO"
 en: "NO"

[*]
 fr: "Nom de l'origine"
 en: "Datum name"

[*]
 fr: "Origine %1 déverrouillée"
 en: "Datum %1 unlocked"

[*]
 fr: "Origine %1 — axe %2"
 en: "Datum %1 — axis %2"

[*]
 fr: "Position machine du zéro pièce (mm) :"
 en: "Machine position of the workpiece zero (mm):"

[*]
 fr: "Relire\nCNC12"
 en: "Reload\nCNC12"

[*]
 fr: "Rotation de base (SPC)"
 en: "Basic rotation (SPC)"

[*]
 fr: "Sélectionnez l'origine à copier"
 en: "Select the datum to copy"

[*]
 fr: "Sélectionnez une origine"
 en: "Select a datum"

[*]
 fr: "Utiliser\ncette origine"
 en: "Use\nthis datum"

[*]
 fr: "Verrouiller /\nDéverrouiller"
 en: "Lock /\nUnlock"

[*]
 fr: "X Y Z (tous les axes)"
 en: "X Y Z (all axes)"

[*]
 fr: "aucun"
 en: "none"

[*]
 fr: "refus de CNC12 (code %1)"
 en: "refused by CNC12 (code %1)"

[*]
 fr: "valeur relue différente de la valeur écrite"
 en: "value read back differs from the value written"

[*]
 fr: "Éditer\nchamp actuel"
 en: "Edit\ncurrent field"

[*]
 fr: "⚠  Activation refusée : %1"
 en: "⚠  Activation refused: %1"

[*]
 fr: "⚠  CNC12 n'est pas connecté : impossible de modifier les origines"
 en: "⚠  CNC12 is not connected: datums cannot be changed"

[*]
 fr: "⚠  CNC12 n'est pas connecté : valeurs du dernier relevé"
 en: "⚠  CNC12 is not connected: values from the last reading"

[*]
 fr: "⚠  Origine %1 verrouillée : déverrouillez-la d'abord"
 en: "⚠  Datum %1 is locked: unlock it first"

[*]
 fr: "✓  Nom de l'origine %1 enregistré"
 en: "✓  Name of datum %1 saved"

[*]
 fr: "✓  Origine %1 %2 : %3 → %4"
 en: "✓  Datum %1 %2: %3 → %4"

[*]
 fr: "✓  Origine %1 : position actuelle mémorisée (%2)"
 en: "✓  Datum %1: current position saved (%2)"

[*]
 fr: "✓  Origine %1 copiée vers l'origine %2"
 en: "✓  Datum %1 copied to datum %2"

[*]
 fr: "✓  Origine %1 modifiée"
 en: "✓  Datum %1 changed"

[*]
 fr: "✓  Origine active : %1"
 en: "✓  Active datum: %1"

[*]
 fr: "✓  Origines relues dans CNC12"
 en: "✓  Datums reloaded from CNC12"

[*]
 fr: "🔒  Origine %1 verrouillée"
 en: "🔒  Datum %1 locked"

[*]
 fr: "Gestion\npt origine"
 en: "Preset\nmanagement"

[*]
 fr: "Origine pièce active (Gestion pt origine)"
 en: "Active workpiece datum (Preset management)"

[*]
 fr: "⚠  Position de l'axe %1 illisible"
 en: "⚠  Axis %1 position unreadable"

[*]
 fr: "fichier temporaire impossible à écrire"
 en: "temporary file cannot be written"

[*]
 fr: "CNC12 n'a pas exécuté l'écriture : revenez à l'écran principal de CNC12 (pas dans un menu) et recommencez"
 en: "CNC12 did not execute the write: go back to the CNC12 main screen (not in a menu) and try again"

[*]
 fr: "Rotation de base (ROT)"
 en: "Basic rotation (ROT)"

[*]
 fr: "Rotation de base (ROT)\n2 points sur un même côté : l'angle de la pièce posée de travers"
 en: "Basic rotation (ROT)\n2 points on the same side: angle of a part clamped out of square"

[*]
 fr: "2 points sur un même côté : l'angle de la pièce posée de travers"
 en: "2 points on the same side: angle of a part clamped out of square"

[*]
 fr: "Palpage rotation"
 en: "Probing rotation"

[*]
 fr: "Numéro dans tableau ?"
 en: "Number in table?"

[*]
 fr: "⊕ Prendre le point"
 en: "⊕ Take point"

[*]
 fr: "Initial. rotation de base"
 en: "Reset basic rotation"

[*]
 fr: "Écrire dans le tableau"
 en: "Write to table"

[*]
 fr: "un côté le long de Y"
 en: "a side along Y"

[*]
 fr: "un côté le long de X"
 en: "a side along X"

[*]
 fr: "Point 1 : viens tangenter %1 en %2, puis « Prendre le point »."
 en: "Point 1: touch %1 in %2, then « Take point »."

[*]
 fr: "Point 2 : sur le même côté, le plus loin possible du point 1, toujours en %1, puis « Prendre le point »."
 en: "Point 2: on the same side, as far as possible from point 1, still in %1, then « Take point »."

[*]
 fr: "Points trop proches (moins de 5 mm) : recommence en les écartant."
 en: "Points too close (less than 5 mm): start again with more distance."

[*]
 fr: "Angle mesuré. Choisis l'origine et écris-le dans le tableau."
 en: "Angle measured. Choose the datum and write it to the table."

[*]
 fr: "Angle de rotation basique : %1"
 en: "Basic rotation angle: %1"

[*]
 fr: "Angle de rotation basique : —"
 en: "Basic rotation angle: —"

[*]
 fr: "  (verrouillée)"
 en: "  (locked)"

[*]
 fr: "  · active"
 en: "  · active"

[*]
 fr: "⚠  Origine %1 verrouillée (Gestion pt origine)"
 en: "⚠  Datum %1 locked (Preset management)"

[*]
 fr: "✓  Rotation %1 écrite dans l'origine %2"
 en: "✓  Rotation %1 written to datum %2"

[*]
 fr: "\nOrigine active : la rotation s'applique tout de suite (programmes et DRO)."
 en: "\nActive datum: the rotation applies immediately (programs and DRO)."

[*]
 fr: "Rotation de base origine %1 = %2"
 en: "Basic rotation datum %1 = %2"

[*]
 fr: "⚠  CNC12 refuse : programme ou IMD en cours"
 en: "⚠  CNC12 refuses: program or MDI running"

[*]
 fr: "⚠  CNC12 n'a pas exécuté l'écriture : revenez à l'écran principal de CNC12 (pas dans un menu) et recommencez"
 en: "⚠  CNC12 did not execute the write: go back to the CNC12 main screen (not in a menu) and try again"

[*]
 fr: "⚠  refus de CNC12 (code %1)"
 en: "⚠  refused by CNC12 (code %1)"

[*]
 fr: "3D ROT — rotation de base"
 en: "3D ROT — basic rotation"

[*]
 fr: "INCLIN. PLAN D'USINAGE (3D ROT)"
 en: "TILT WORKING PLANE (3D ROT)"

[*]
 fr: "— (CNC12 non connecté)"
 en: "— (CNC12 not connected)"

[*]
 fr: "Origine active"
 en: "Active datum"

[*]
 fr: "Actif"
 en: "Active"

[*]
 fr: "Inactif"
 en: "Inactive"

[*]
 fr: "Exécution de programme"
 en: "Program run"

[*]
 fr: "Mode Manuel"
 en: "Manual operation"

[*]
 fr: "Superpos. manivelle"
 en: "Handwheel superimp."

[*]
 fr: "Système Machine (M-CS)"
 en: "Machine system (M-CS)"

[*]
 fr: "La manivelle reste dans les axes de la machine (CNC12 la gère seul).\nMode Manuel actif : en INCR, le jog X/Y d'EazyNC suit l'angle (fins de course contrôlées)."
 en: "The handwheel stays in the machine axes (CNC12 handles it alone).\nManual operation active: in INCR, EazyNC X/Y jog follows the angle (travel limits checked)."

[*]
 fr: "✓  Origine %1 : angle mis de côté (3D ROT inactif)"
 en: "✓  Datum %1: angle put aside (3D ROT inactive)"

[*]
 fr: "   ROT inactif"
 en: "   ROT inactive"

[*]
 fr: " · jog tourné"
 en: " · rotated jog"

[*]
 fr: " · jog tourné %1°"
 en: " · rotated jog %1°"

[*]
 fr: "jog tourné : passe en INCR (×1 / ×10 / ×100), le jog continu tourné viendra ensuite"
 en: "rotated jog: switch to INCR (×1 / ×10 / ×100), rotated continuous jog comes later"

[*]
 fr: "jog tourné refusé : courses machine inconnues (faire la POM)"
 en: "rotated jog refused: machine travel unknown (home the machine)"

[*]
 fr: "fin de course : jog tourné %1 arrêté à %2 mm de la limite"
 en: "travel limit: rotated jog %1 stopped %2 mm from the limit"

[*]
 fr: "jog tourné refusé par CNC12 (code %1) : CNC12 doit être sur son écran principal"
 en: "rotated jog refused by CNC12 (code %1): CNC12 must be on its main screen"

[*]
 fr: "fin de course : déplacement raccourci"
 en: "travel limit: move shortened"

[*]
 fr: "La manivelle reste dans les axes de la machine (CNC12 la gère seul).\nMode Manuel actif : le jog X/Y d'EazyNC (INCR et continu) suit l'angle, fins de course contrôlées."
 en: "The handwheel stays in the machine axes (CNC12 handles it alone).\nManual operation active: EazyNC X/Y jog (INCR and continuous) follows the angle, travel limits checked."

[*]
 fr: "Axes de la pièce si Mode Manuel actif (PLC EazyNC)"
 en: "Part axes when manual operation is active (EazyNC PLC)"

[*]
 fr: "Mode Manuel actif : le jog (VCP, clavier, boutons EazyNC) et la manivelle suivent l'angle de la pièce, fins de course contrôlées (X et Y s'arrêtent ensemble). Il faut le PLC EazyNC (dossier PLC de la version)."
 en: "Manual operation active: jog (VCP, keyboard, EazyNC buttons) and handwheel follow the part angle, travel limits checked (X and Y stop together). Needs the EazyNC PLC (PLC folder of the release)."

[*]
 fr: "Fonctions de palpage"
 en: "Probing functions"

[*]
 fr: "Choisis la fonction dans les softkeys en bas :\n  ROT : angle de la pièce posée de travers (2 points sur un côté)\n  Coin : ROT + origine X/Y sur le coin (3e point sur l'autre côté)\n  Face : origine sur une face (X, Y ou Z), avec le rayon de l'outil\n  Milieu X / Milieu Y : milieu entre deux faces opposées\n  Centre : X puis Y, centre d'une poche, d'un alésage ou d'un îlot"
 en: "Choose the function in the softkeys below:\n  ROT: angle of a part clamped out of square (2 points on one side)\n  Corner: ROT + X/Y datum on the corner (3rd point on the other side)\n  Face: datum on a face (X, Y or Z), with the tool radius\n  Middle X / Middle Y: middle between two opposite faces\n  Center: X then Y, center of a pocket, a bore or a boss"

[*]
 fr: "Point 1 : choisis le sens dans les softkeys (%1), viens tangenter %2, puis « Mémoriser »."
 en: "Point 1: choose the direction in the softkeys (%1), touch %2, then « Memorize »."

[*]
 fr: "Point 2 : sur le même côté, le plus loin possible du point 1, toujours en %1, puis « Mémoriser »."
 en: "Point 2: on the same side, as far as possible from point 1, still in %1, then « Memorize »."

[*]
 fr: "Point 3 (coin) : choisis X+ ou X− selon le côté à palper."
 en: "Point 3 (corner): choose X+ or X− depending on the side to probe."

[*]
 fr: "Point 3 (coin) : choisis Y+ ou Y− selon le côté à palper."
 en: "Point 3 (corner): choose Y+ or Y− depending on the side to probe."

[*]
 fr: "Point 3 : viens tangenter l'autre côté en %1, puis « Mémoriser »."
 en: "Point 3: touch the other side in %1, then « Memorize »."

[*]
 fr: "Angle et coin mesurés. Choisis l'origine et « Écrire » : angle + X + Y dans le tableau."
 en: "Angle and corner measured. Choose the datum and « Write »: angle + X + Y to the table."

[*]
 fr: "Angle mesuré. Choisis l'origine et « Écrire » dans le tableau."
 en: "Angle measured. Choose the datum and « Write » to the table."

[*]
 fr: "Écart P1–P2 : %1"
 en: "P1–P2 distance: %1"

[*]
 fr: "Coin (machine) : X %1  Y %2"
 en: "Corner (machine): X %1  Y %2"

[*]
 fr: "Coin (machine) : —"
 en: "Corner (machine): —"

[*]
 fr: "R palpeur"
 en: "Probe R"

[*]
 fr: "✓  Rotation %1 + coin X %2 Y %3 écrits dans l'origine %4"
 en: "✓  Rotation %1 + corner X %2 Y %3 written to datum %4"

[*]
 fr: "Palpage coin origine %1 : %2, X %3, Y %4"
 en: "Corner probing datum %1: %2, X %3, Y %4"

[*]
 fr: "ROT"
 en: "ROT"

[*]
 fr: "Coin"
 en: "Corner"

[*]
 fr: "Face"
 en: "Face"

[*]
 fr: "Milieu X"
 en: "Middle X"

[*]
 fr: "Milieu Y"
 en: "Middle Y"

[*]
 fr: "Centre"
 en: "Center"

[*]
 fr: "Mémoriser"
 en: "Memorize"

[*]
 fr: "Initial. ROT"
 en: "Reset ROT"

[*]
 fr: "Écrire"
 en: "Write"

[*]
 fr: "Manivelle : la main revient à CNC12 (axes machine)"
 en: "Handwheel: control goes back to CNC12 (machine axes)"

[*]
 fr: "Manivelle tournée impossible : courses machine inconnues (faire la POM)"
 en: "Rotated handwheel impossible: machine travel unknown (home the machine)"

[*]
 fr: "Manivelle tournée : impossible de fermer MpgClient, la manivelle reste à CNC12"
 en: "Rotated handwheel: cannot close MpgClient, the handwheel stays with CNC12"

[*]
 fr: "Manivelle tournée : CNC12 n'a pas lancé la boucle (commande annulée, rien en attente). La manivelle reste à CNC12."
 en: "Rotated handwheel: CNC12 did not start the loop (command cancelled, nothing pending). The handwheel stays with CNC12."

[*]
 fr: "Manivelle tournée : CNC12 refuse la boucle (code %1). La manivelle reste à CNC12."
 en: "Rotated handwheel: CNC12 refuses the loop (code %1). The handwheel stays with CNC12."

[*]
 fr: "Manivelle tournée : EazyNC a la main, X et Y suivent la pièce (%1°). Stop ou Feed Hold de la manivelle rend la main à CNC12."
 en: "Rotated handwheel: EazyNC has control, X and Y follow the part (%1°). Handwheel Stop or Feed Hold gives control back to CNC12."

[*]
 fr: "⚠ Manivelle : MpgClient n'a pas redémarré, la manivelle ne marche plus dans CNC12 (relancer CNC12)"
 en: "⚠ Handwheel: MpgClient did not restart, the handwheel no longer works in CNC12 (restart CNC12)"

[*]
 fr: "Manivelle : bouton appuyé, la main revient à CNC12"
 en: "Handwheel: button pressed, control goes back to CNC12"

[*]
 fr: "Manivelle : boucle arrêtée dans CNC12 (Cycle Stop ?), la main revient à CNC12"
 en: "Handwheel: loop stopped in CNC12 (Cycle Stop?), control goes back to CNC12"

[*]
 fr: "Manivelle : fin de course, arrêt à %1 mm de la limite"
 en: "Handwheel: travel limit, stopped %1 mm from the limit"

[*]
 fr: "Manivelle : rendue à CNC12 le temps d'une commande"
 en: "Handwheel: given back to CNC12 for a command"

[*]
 fr: "EazyNC : MpgClient (manivelle) était arrêté, il est relancé"
 en: "EazyNC: MpgClient (handwheel) was stopped, it has been restarted"

[*]
 fr: "EazyNC : manivelle tournée active, jog continu indisponible (manivelle ou INCR)"
 en: "EazyNC: rotated handwheel active, continuous jog unavailable (handwheel or INCR)"

[*]
 fr: " · manivelle tournée"
 en: " · rotated handwheel"

[*]
 fr: "Manivelle en 3D ROT"
 en: "Handwheel in 3D ROT"

[*]
 fr: "CNC12 fait la manivelle dans les axes machine, sans la rotation de la pièce."
 en: "CNC12 moves the handwheel in machine axes, without the part rotation."

[*]
 fr: "Automatique : quand une rotation est active en mode manuel, EazyNC prend la manivelle et X / Y suivent les axes de la pièce"
 en: "Automatic: when a rotation is active in manual mode, EazyNC takes the handwheel and X / Y follow the part axes"

[*]
 fr: "Décoché : la manivelle reste toujours à CNC12 (axes machine). Coché : EazyNC ferme MpgClient, lit la manivelle et pilote une petite boucle dans CNC12, puis rend la main dès qu'on quitte la rotation, la page Manuel, ou qu'on appuie sur un bouton de la manivelle. Pendant ce temps : pas de jog continu (manivelle ou INCR), et un Cycle Stop rend aussi la main."
 en: "Unchecked: the handwheel always stays with CNC12 (machine axes). Checked: EazyNC closes MpgClient, reads the handwheel and drives a small loop in CNC12, then gives control back as soon as you leave the rotation or the Manual page, or press a handwheel button. Meanwhile: no continuous jog (handwheel or INCR), and a Cycle Stop also gives control back."

[*]
 fr: "Manivelle : Stop, mouvement arrêté et main rendue à CNC12"
 en: "Handwheel: Stop, motion stopped and control given back to CNC12"

[*]
 fr: "Manivelle : Feed Hold, mouvement arrêté et main rendue à CNC12"
 en: "Handwheel: Feed Hold, motion stopped and control given back to CNC12"

[*]
 fr: "Manivelle tournée : bouton ignoré (Cycle Start, broche, macros et =0 seulement quand CNC12 a la main)"
 en: "Rotated handwheel: button ignored (Cycle Start, spindle, macros and =0 only when CNC12 has control)"

[*]
 fr: "Manivelle : la boucle n'a pas redémarré après le jog, la main revient à CNC12"
 en: "Handwheel: the loop did not restart after the jog, control goes back to CNC12"

[*]
 fr: "MARQUER"
 en: "MARK"

[*]
 fr: "Marquer / démarquer le fichier sélectionné (barre d'espace)"
 en: "Mark / unmark the selected file (space bar)"

[*]
 fr: "COPIER\nVERS…"
 en: "COPY\nTO…"

[*]
 fr: "Copier les fichiers marqués (ou le fichier sélectionné) dans un autre dossier"
 en: "Copy the marked files (or the selected file) to another folder"

[*]
 fr: "Copier vers"
 en: "Copy to"

[*]
 fr: "Marquez d'abord les fichiers à copier (softkey MARQUER ou barre d'espace)."
 en: "First mark the files to copy (MARK softkey or space bar)."

[*]
 fr: "Copier vers…"
 en: "Copy to…"

[*]
 fr: "Fichiers à copier : "
 en: "Files to copy: "

[*]
 fr: "Choisissez le dossier cible :"
 en: "Choose the target folder:"

[*]
 fr: "Copier ici"
 en: "Copy here"

[*]
 fr: "Le dossier cible est le dossier courant : rien à copier."
 en: "The target folder is the current folder: nothing to copy."

[*]
 fr: "Le fichier existe déjà dans le dossier cible :\n"
 en: "The file already exists in the target folder:\n"

[*]
 fr: "\nLe remplacer ?"
 en: "\nReplace it?"

[*]
 fr: " fichier(s) copié(s) dans :\n"
 en: " file(s) copied to:\n"

[*]
 fr: "\n\nNon copié(s) : "
 en: "\n\nNot copied: "

[*]
 fr: "Ø avant-trou (%1) supérieur ou égal au Ø fini (%2)"
 en: "Pilot hole Ø (%1) greater than or equal to finished Ø (%2)"

[*]
 fr: "Outil T%1 sans diamètre dans la table : contrôle de la fraise impossible"
 en: "Tool T%1 has no diameter in the tool table: cutter check impossible"

[*]
 fr: "Fraise trop petite : Ø%1, il faut au moins Ø%2 pour vider le centre ((Ø fini − Ø avant-trou) / 2). De la matière restera au centre."
 en: "Cutter too small: Ø%1, at least Ø%2 is needed to clear the centre ((finished Ø − pilot hole Ø) / 2). Material will be left in the centre."

[*]
 fr: "Fraise trop grosse : Ø%1 pour un trou de Ø%2."
 en: "Cutter too large: Ø%1 for a Ø%2 hole."

[*]
 fr: "Fraise trop grosse pour ce trou : l'arc d'entrée serait plus petit que l'outil."
 en: "Cutter too large for this hole: the lead-in arc would be smaller than the tool."

[*]
 fr: "Longueur rainurée (centrée)"
 en: "Slotted length (centred)"

[*]
 fr: "Largeur utile (centrée, goulottes autour)"
 en: "Usable width (centred, coolant troughs around)"

[*]
 fr: "toute la table"
 en: "whole table"

[*]
 fr: "Pas de vis"
 en: "Thread pitch"

[*]
 fr: "Pas à gauche (G74, broche M4)"
 en: "Left-hand thread (G74, spindle M4)"

[*]
 fr: "Profondeur par passe (brise-copeaux)"
 en: "Depth per pass (chip breaking)"

[*]
 fr: "Pas libre (pas fin…)"
 en: "Custom pitch (fine thread…)"

[*]
 fr: "Avance calculée : F = pas × S. Porte-taraud flottant. CNC12 : potentiomètre d'avance et FEED HOLD inactifs pendant le taraudage."
 en: "Feed computed: F = pitch × S. Floating tap holder. CNC12: feed override and FEED HOLD do not work while tapping."

[*]
 fr: "Réglages par défaut des programmes"
 en: "Default program settings"

[*]
 fr: "Chaque nouveau programme (BLK FORM) part de ces valeurs. Les programmes déjà faits gardent les leurs."
 en: "Every new program (BLK FORM) starts from these values. Existing programs keep their own."

[*]
 fr: "Absolu (cote pièce)"
 en: "Absolute (part coordinate)"

[*]
 fr: "Incrémental (au-dessus du départ)"
 en: "Incremental (above the start)"

[*]
 fr: "Coordonnée machine (G53)"
 en: "Machine coordinate (G53)"

[*]
 fr: "Mode du saut de bride"
 en: "Clamp clearance mode"

[*]
 fr: "Z de liaison"
 en: "Z link height"

[*]
 fr: "Retour à l'origine machine en fin de programme (M25)"
 en: "Return to machine home at end of program (M25)"

[*]
 fr: "Enregistré tout de suite, sur ce PC. Chacun garde ses propres réglages."
 en: "Saved immediately on this PC. Everyone keeps their own settings."

[*]
 fr: "Nom du fichier (.%1) :"
 en: "File name (.%1):"

[*]
 fr: "Caractères interdits dans un nom de fichier : \\ / : * ? \" < > |"
 en: "Characters not allowed in a file name: \\ / : * ? \" < > |"

[*]
 fr: "« %1.%2 » existe déjà dans ce dossier.\nChoisissez un autre nom."
 en: "“%1.%2” already exists in this folder.\nPlease choose another name."

[*]
 fr: "F-rapide"
 en: "F-rapid"

[*]
 fr: "Retour Z en fin de programme"
 en: "Z return at end of program"

[*]
 fr: "DERNIERS\nFICHIERS"
 en: "RECENT\nFILES"

[*]
 fr: "Liste des derniers programmes ouverts"
 en: "List of recently opened programs"

[*]
 fr: "Aucun fichier ouvert pour l'instant"
 en: "No file opened yet"

[*]
 fr: "Nouvelle version"
 en: "New version"

[*]
 fr: "Le G-code de « %1 » n'est pas encore généré.\nOuvrez-le dans la page Programme et faites « Générer G-code »."
 en: "The G-code of “%1” has not been generated yet.\nOpen it in the Program page and press “Generate G-code”."

[*]
 fr: "« %1 » est le programme chargé en Exécution.\n\nRecharger la nouvelle version dans l'Exécution et dans CNC12 ?"
 en: "“%1” is the program loaded in Execution.\n\nReload the new version into Execution and CNC12?"


# ═══════════════════════════════════════════════════════════════
#  Traduction complétée le 2026-12-23
# ═══════════════════════════════════════════════════════════════

[*]
 fr: "fichier"
 en: "file"

[*]
 fr: "L'origine du modèle 3D n'est pas figée dans le BLK FORM."
 en: "The 3D model origin is not locked in the BLK FORM."

[*]
 fr: "Choisir le contour sur le modèle 3D"
 en: "Pick the contour on the 3D model"

[*]
 fr: "Contours par niveau (clic = choisir) :"
 en: "Contours by level (click = pick):"

[*]
 fr: "(aucun)"
 en: "(none)"

[*]
 fr: "Clic : choisir cette partie pour « Exécuter ce bloc » / « Exécuter à partir du bloc »"
 en: "Click: pick this part for “Run this block” / “Run from block”"

[*]
 fr: "Outil T"
 en: "Tool T"

[*]
 fr: "Pas de chapitre ni de bloc"
 en: "No chapter or block"

[*]
 fr: "profondeur"
 en: "depth"

[*]
 fr: "avance"
 en: "feed"

[*]
 fr: "angle +"
 en: "angle +"

[*]
 fr: "M : saut de bride en Z max machine (G53 Z0)"
 en: "M: clamp clearance at machine Z max (G53 Z0)"

[*]
 fr: "en haut de la course Z, quelle que soit l'origine pièce"
 en: "at the top of Z travel, whatever the work offset"

[*]
 fr: "%1 × %2 (pas ISO)"
 en: "%1 × %2 (ISO pitch)"

[*]
 fr: "mm — 0 = d'un coup"
 en: "mm — 0 = in one go"

[*]
 fr: "Coins + contour"
 en: "Corners + contour"

[*]
 fr: "Nettoie d'abord les coins que l'outil d'ébauche n'a pas pu faire,"
 en: "First cleans the corners the roughing tool could not reach,"

[*]
 fr: "puis repasse tout le contour."
 en: "then goes round the whole contour again."

[*]
 fr: "CONTOUR"
 en: "CONTOUR"

[*]
 fr: "🧊  Depuis le modèle 3D"
 en: "🧊  From the 3D model"

[*]
 fr: "Choisir le contour sur le modèle 3D (STEP ou STL) du BLK FORM"
 en: "Pick the contour on the BLK FORM 3D model (STEP or STL)"

[*]
 fr: "Contour"
 en: "Contour"

[*]
 fr: "Cliquer un contour sur le modèle 3D du BLK FORM (STEP ou STL) :"
 en: "Click a contour on the BLK FORM 3D model (STEP or STL):"

[*]
 fr: "sur un STL, les bords des surfaces planes (fond, dessus du cadre)"
 en: "on an STL, the edges of flat faces (floor, top of the frame)"

[*]
 fr: "sont proposés. Z départ et profondeur sont remplis tout seuls."
 en: "are offered. Start Z and depth are filled in automatically."

[*]
 fr: "▭  Brut (poche ouverte)"
 en: "▭  Stock (open pocket)"

[*]
 fr: "Poche ouverte : le rectangle du brut agrandi (la fraise sort du brut)."
 en: "Open pocket: the stock rectangle enlarged (the cutter goes outside the stock)."

[*]
 fr: "Ajoutez ensuite l'îlot (ex. bord intérieur du cadre) depuis le modèle 3D :"
 en: "Then add the island (e.g. inner edge of the frame) from the 3D model:"

[*]
 fr: "la profondeur de la poche prend celle de l'îlot."
 en: "the pocket depth takes the island depth."

[*]
 fr: "Modèle de points :"
 en: "Point pattern:"

[*]
 fr: "STEP %1 — contour %2, %3 points"
 en: "STEP %1 — contour %2, %3 points"

[*]
 fr: "Angle °"
 en: "Angle °"

[*]
 fr: "Sélectionnez un outil  ·  modifiez-le à droite puis « Valider »  ·  « Éditer » pour ajouter ou supprimer"
 en: "Select a tool  ·  edit it on the right then “Confirm”  ·  “Edit” to add or delete"

[*]
 fr: "PALPAGE LONGUEUR (JAUGE)"
 en: "LENGTH PROBING (GAUGE)"

[*]
 fr: "Centre (coupe au centre)"
 en: "Center (center cutting)"

[*]
 fr: "Bord : décalé du rayon R"
 en: "Edge: offset by radius R"

[*]
 fr: "Grande avance : décalé de R − R2"
 en: "High feed: offset by R − R2"

[*]
 fr: "Où le palpeur d'outil touche la fraise pendant le M6."
 en: "Where the tool setter touches the cutter during M6."

[*]
 fr: "Fraise sans coupe au centre (plaquettes, grande avance) :"
 en: "Cutter not center cutting (inserts, high feed):"

[*]
 fr: "la macro décale l'outil en X+ de cette valeur avant de palper."
 en: "the macro shifts the tool in X+ by this value before probing."

[*]
 fr: "Décalage X+ palpage (mm)"
 en: "Probing X+ offset (mm)"

[*]
 fr: "Lire la forme réelle de l'outil dans un STL (dessiné dans Fusion :"
 en: "Read the real tool shape from an STL (drawn in Fusion:"

[*]
 fr: "clic droit sur le corps > Enregistrer en tant que maillage > STL)."
 en: "right-click the body > Save As Mesh > STL)."

[*]
 fr: "L'usinage 3D tient alors compte du vrai cou, du cône et de l'épaulement."
 en: "3D machining then takes the real neck, taper and shoulder into account."

[*]
 fr: "Passe d'abord en mode Éditer."
 en: "Switch to Edit mode first."

[*]
 fr: "Forme de l'outil (STL)"
 en: "Tool shape (STL)"

[*]
 fr: "Forme lue (%1 points), de la pointe vers la queue :"
 en: "Shape read (%1 points), from tip to shank:"

[*]
 fr: "Vérifie les champs puis Valider."
 en: "Check the fields then Confirm."

[*]
 fr: "R2 vide : renseigner le rayon de bec (R2) de la grande avance"
 en: "R2 empty: enter the corner radius (R2) of the high-feed cutter"

[*]
 fr: "Décalage en X+ au-dessus du palpeur d'outil avant de palper la longueur"
 en: "X+ offset above the tool setter before probing the length"

[*]
 fr: "Longueur physique de l'outil (n'est pas envoyée à CNC12 : la hauteur H reste celle mesurée par CNC12)"
 en: "Physical tool length (not sent to CNC12: the H height stays the one measured by CNC12)"

[*]
 fr: "Centre X="
 en: "Center X="

[*]
 fr: "RÉGION"
 en: "REGION"

[*]
 fr: "origine"
 en: "origin"

[*]
 fr: "• Contour du relief : silhouette de ce qui dépasse du fond plat (personnage d'un portrait)"
 en: "• Relief outline: silhouette of what rises above the flat floor (figure of a portrait)"

[*]
 fr: "• Parties non planes : tout sauf les grandes surfaces planes (pour la boule)"
 en: "• Non-flat areas: everything except large flat faces (for the ball mill)"

[*]
 fr: "• Parties planes : fond, dessus du cadre... (fraise plate à grand pas)"
 en: "• Flat areas: floor, top of the frame... (flat end mill, large stepover)"

[*]
 fr: "Contour du relief"
 en: "Relief outline"

[*]
 fr: "Débord autour de la silhouette (mm) :"
 en: "Overlap around the silhouette (mm):"

[*]
 fr: "l'outil travaille jusqu'à cette distance au-delà du pied du relief."
 en: "the tool works up to this distance beyond the foot of the relief."

[*]
 fr: "Débord sur les parties planes (mm) :"
 en: "Overlap onto flat areas (mm):"

[*]
 fr: "recouvrement avec la finition des plats."
 en: "overlap with the flat-area finishing."

[*]
 fr: "Parties planes (fraise plate)"
 en: "Flat areas (flat end mill)"

[*]
 fr: "Débord (mm, négatif = rentrer dans les plats) :"
 en: "Overlap (mm, negative = stay inside the flats):"

[*]
 fr: "Seulement la matière restante, plus de"
 en: "Only remaining stock, more than"

[*]
 fr: "Reprise : la matière laissée par les opérations précédentes (blocs d'avant) est calculée ;"
 en: "Rest machining: the stock left by previous operations (earlier blocks) is calculated;"

[*]
 fr: "cette finition ne passe que là où il en reste plus que le seuil"
 en: "this finishing only passes where more than the threshold remains"

[*]
 fr: "(ex. : copier le bloc de la boule, mettre une fraise plus petite, cocher)."
 en: "(e.g. copy the ball mill block, set a smaller cutter, tick)."

[*]
 fr: "Angle"
 en: "Angle"

[*]
 fr: "Réglages changés : « Valider » pour recalculer le chemin outil"
 en: "Settings changed: “Confirm” to recalculate the toolpath"

[*]
 fr: "Modèle 3D"
 en: "3D model"

[*]
 fr: "%1 (automatique), débord %2 mm"
 en: "%1 (automatic), overlap %2 mm"

[*]
 fr: "outil"
 en: "tool"

[*]
 fr: "passe"
 en: "pass"

[*]
 fr: ", %1 contour(s)"
 en: ", %1 contour(s)"

[*]
 fr: "ebauche"
 en: "roughing"

[*]
 fr: "🔒 Origine et brut : BLK FORM (figé)"
 en: "🔒 Origin and stock: BLK FORM (locked)"

[*]
 fr: "Brut %1 × %2 × %3 mm%4"
 en: "Stock %1 × %2 × %3 mm%4"

[*]
 fr: "Dans le repère pièce :  X %5 / %6   Y %7 / %8   Z %9 / %10"
 en: "In part coordinates:  X %5 / %6   Y %7 / %8   Z %9 / %10"

[*]
 fr: "Figez d'abord l'origine dans le BLK FORM (Modèle 3D)."
 en: "Lock the origin in the BLK FORM first (3D model)."

[*]
 fr: "✔ Chemin outil calculé"
 en: "✔ Toolpath calculated"

[*]
 fr: "Opérations"
 en: "Operations"

[*]
 fr: "Ébauche + finition"
 en: "Roughing + finishing"

[*]
 fr: "Ébauche"
 en: "Roughing"

[*]
 fr: "outil qui a ébauché, ex : T19"
 en: "tool that roughed, e.g. T19"

[*]
 fr: "Outil qui a déjà ébauché la poche (ex : T19)."
 en: "Tool that already roughed the pocket (e.g. T19)."

[*]
 fr: "L'outil de cette unit enlève seulement la matière restante"
 en: "The tool of this unit removes only the remaining stock"

[*]
 fr: "jusqu'aux surépaisseurs, puis fait les passes de finition."
 en: "down to the allowances, then makes the finishing passes."

[*]
 fr: "Contour seul"
 en: "Contour only"

[*]
 fr: "Seulement les angles où l'outil de pré-évidement a laissé de la matière"
 en: "Only the corners where the pre-clearing tool left stock"

[*]
 fr: "Les angles d'abord, puis le tour complet, à chaque profondeur"
 en: "Corners first, then the full contour, at each depth"

[*]
 fr: "Le tour complet, sans passage spécial dans les angles"
 en: "The full contour, with no special pass in the corners"

[*]
 fr: "Surép. finition"
 en: "Finish allowance"

[*]
 fr: "Laissée par les passes en profondeur, enlevée par une dernière passe."
 en: "Left by the depth passes, removed by a last pass."

[*]
 fr: "0 = pas de passe de finition séparée."
 en: "0 = no separate finishing pass."

[*]
 fr: "Profondeur de passe de la finition (libre)."
 en: "Finishing depth of cut (free)."

[*]
 fr: "Vide ou 0 = la même que la profondeur de passe."
 en: "Empty or 0 = same as the depth of cut."

[*]
 fr: "Correction par côté, comme le DR de la TNC."
 en: "Correction per side, like the TNC DR."

[*]
 fr: "Négatif = enlève plus. Écart mesuré sur une cote ÷ 2."
 en: "Negative = removes more. Measured error on a dimension ÷ 2."

[*]
 fr: "= profondeur de passe"
 en: "= depth of cut"

[*]
 fr: "0   (par côté, - = enlève plus)"
 en: "0   (per side, - = removes more)"

[*]
 fr: "Point de réf."
 en: "Ref. point"

[*]
 fr: "5 = centre de la poche sur X/Y"
 en: "5 = pocket center in X/Y"

[*]
 fr: "7 9 1 3 = un coin"
 en: "7 9 1 3 = a corner"

[*]
 fr: "1 = bout gauche · 3 = milieu · 5 = bout droit"
 en: "1 = left end · 3 = middle · 5 = right end"

[*]
 fr: "Positions  (X · Y · Z départ)"
 en: "Positions  (X · Y · start Z)"

[*]
 fr: "Pré-évidement"
 en: "Pre-clearing"

[*]
 fr: "vide = contour simple ; ex : T18 (grosse fraise d'avant)"
 en: "empty = simple contour; e.g. T18 (big cutter used before)"

[*]
 fr: "+ %1 autre(s) position(s) dans l'onglet Position"
 en: "+ %1 more position(s) in the Position tab"

[*]
 fr: "Softkey Broche pour lancer la broche (S, M3/M4/M5) · clic sur X, Y, Z pour l'origine"
 en: "Spindle softkey to start the spindle (S, M3/M4/M5) · click X, Y, Z for the origin"

[*]
 fr: "Vitesse de broche puis Entrée · Ignorer = vitesse inchangée · Échap pour annuler"
 en: "Spindle speed then Enter · Skip = speed unchanged · Esc to cancel"

[*]
 fr: "Sens ?"
 en: "Direction?"

[*]
 fr: "Softkeys : M3 droite · M4 gauche · M5 arrêt — la commande part tout de suite (broche en AUTO) · Entrée = vitesse seule"
 en: "Softkeys: M3 clockwise · M4 counterclockwise · M5 stop — the command is sent at once (spindle in AUTO) · Enter = speed only"

[*]
 fr: "Milieu ="
 en: "Middle ="

[*]
 fr: "Choisis la fonction dans les softkeys en bas :"
 en: "Choose the function in the softkeys below:"

[*]
 fr: "ROT : angle de la pièce posée de travers (2 points sur un côté)"
 en: "ROT: angle of a part set down crooked (2 points on one side)"

[*]
 fr: "Coin ROT : ROT + origine X/Y sur le coin (2 points par côté)"
 en: "ROT corner: ROT + X/Y origin on the corner (2 points per side)"

[*]
 fr: "Coin sans ROT : X/Y à l'intersection de 2 côtés quelconques (pentes), rotation non touchée"
 en: "Corner without ROT: X/Y at the intersection of any 2 sides (slopes), rotation unchanged"

[*]
 fr: "Face : origine sur une face (X, Y ou Z), avec le rayon de l'outil"
 en: "Face: origin on a face (X, Y or Z), with the tool radius"

[*]
 fr: "Milieu X / Milieu Y : milieu entre deux faces opposées"
 en: "Middle X / Middle Y: middle between two opposite faces"

[*]
 fr: "Centre : X puis Y, centre d'une poche, d'un alésage ou d'un îlot"
 en: "Center: X then Y, center of a pocket, a bore or a boss"

[*]
 fr: "Coin sans ROT"
 en: "Corner without ROT"

[*]
 fr: "Coin ROT"
 en: "ROT corner"

[*]
 fr: "Tangente une face, puis choisis dans les softkeys le sens dans lequel tu es venu."
 en: "Touch off a face, then choose in the softkeys the direction you came from."

[*]
 fr: "Palpage Z+ : tu es monté sous %1."
 en: "Probing Z+: you came up under %1."

[*]
 fr: "Outil : Z = %1 − cale %2 = %3"
 en: "Tool: Z = %1 − gauge %2 = %3"

[*]
 fr: "Centre ="
 en: "Center ="

[*]
 fr: "Mesure terminée : tape la valeur du milieu, puis « Écrire »."
 en: "Measurement done: type the middle value, then “Write”."

[*]
 fr: "Tangente %1 en %2, puis « Mémoriser »."
 en: "Touch off %1 in %2, then “Store”."

[*]
 fr: "Choisis le sens %1 ou %2 dans les softkeys (%3 ou %4)."
 en: "Choose direction %1 or %2 in the softkeys (%3 or %4)."

[*]
 fr: "Choisis le sens %1 dans les softkeys, tangente %2, puis « Mémoriser »."
 en: "Choose direction %1 in the softkeys, touch off %2, then “Store”."

[*]
 fr: "Milieu %1 %2 = %3 · longueur %4"
 en: "Middle %1 %2 = %3 · length %4"

[*]
 fr: "coin X / Y"
 en: "corner X / Y"

[*]
 fr: "la 1re pente"
 en: "the 1st slope"

[*]
 fr: "Point 3 : choisis le sens (X+ X− Y+ Y−) pour palper la 2e pente."
 en: "Point 3: choose the direction (X+ X− Y+ Y−) to probe the 2nd slope."

[*]
 fr: "Point 4 : sur ce même côté, le plus loin possible du point 3, toujours en %1, puis « Mémoriser »."
 en: "Point 4: on the same side, as far as possible from point 3, still in %1, then “Store”."

[*]
 fr: "Coin impossible : points 3–4 trop proches ou côtés presque parallèles. « Recommencer »."
 en: "Corner impossible: points 3–4 too close or sides almost parallel. “Restart”."

[*]
 fr: "Coin mesuré : « Écrire origine actuelle » ou « Écrire dans » le n° choisi (X + Y, la rotation n'est pas touchée)."
 en: "Corner measured: “Write active origin” or “Write to” the chosen no. (X + Y, rotation unchanged)."

[*]
 fr: "Angle et coin mesurés : « Écrire origine actuelle » ou « Écrire dans » le n° choisi (angle + X + Y)."
 en: "Angle and corner measured: “Write active origin” or “Write to” the chosen no. (angle + X + Y)."

[*]
 fr: "Angle mesuré : « Écrire origine actuelle » ou « Écrire dans » le n° choisi."
 en: "Angle measured: “Write active origin” or “Write to” the chosen no."

[*]
 fr: "Angle entre les côtés : %1"
 en: "Angle between sides: %1"

[*]
 fr: "Angle entre les côtés : —"
 en: "Angle between sides: —"

[*]
 fr: "Équerrage du coin : %1"
 en: "Corner squareness: %1"

[*]
 fr: "⚠  Origine active inconnue (CNC12 non connecté ?)"
 en: "⚠  Active origin unknown (CNC12 not connected?)"

[*]
 fr: "✓  Coin X %1 Y %2 écrit dans l'origine %3 (rotation non modifiée)"
 en: "✓  Corner X %1 Y %2 written to origin %3 (rotation unchanged)"

[*]
 fr: "Palpage coin sans ROT origine %1 : X %2, Y %3"
 en: "Corner probing without ROT, origin %1: X %2, Y %3"

[*]
 fr: "COIN"
 en: "CORNER"

[*]
 fr: "CENTRE"
 en: "CENTER"

[*]
 fr: "Écrire dans"
 en: "Write to"

[*]
 fr: "Programme Fusion 360 (licence perso) : remet les déplacements rapides en G0"
 en: "Fusion 360 program (personal licence): puts rapid moves back to G0"

[*]
 fr: "Fusion licence perso sort les rapides à l'avance de coupe."
 en: "Fusion personal licence outputs rapids at cutting feed."

[*]
 fr: "Les mouvements qui restent au-dessus de ce Z (dessus du brut + marge)"
 en: "Moves that stay above this Z (top of stock + margin)"

[*]
 fr: "passent en G0 ; les descentes se font en G0 jusqu'à ce Z puis en G1."
 en: "become G0; plunges go in G0 down to this Z, then in G1."

[*]
 fr: "Z du dessus du brut + marge :"
 en: "Z of stock top + margin:"

[*]
 fr: "Aucun déplacement au-dessus de Z%1 : rien à convertir."
 en: "No move above Z%1: nothing to convert."

[*]
 fr: "Impossible d'écrire"
 en: "Cannot write"

[*]
 fr: "%1 déplacements passés en G0 (dont %2 découpés Z / XY)."
 en: "%1 moves changed to G0 (of which %2 split Z / XY)."

[*]
 fr: "Fichier : %3"
 en: "File: %3"

[*]
 fr: "Arc (centre CC) — X Y DR+/-"
 en: "Arc (center CC) — X Y DR+/-"

[*]
 fr: "angle"
 en: "angle"

[*]
 fr: "CENTRE CC"
 en: "CENTER CC"

[*]
 fr: "USINAGE DÉJÀ FAIT AVANT (AUTRE LOGICIEL)"
 en: "MACHINING ALREADY DONE BEFORE (OTHER SOFTWARE)"

[*]
 fr: "Programme .nc passé avant celui-ci (ex. ébauche Fusion) : il est rejoué pour connaître la matière restante (reprise, entrées dans le vide, poches)."
 en: ".nc program run before this one (e.g. Fusion roughing): it is replayed to know the remaining stock (rest machining, entries in air, pockets)."

[*]
 fr: "aucun — le brut est entier"
 en: "none — the stock is whole"

[*]
 fr: "Choisissez d'abord le fichier STEP, IGES ou STL."
 en: "Choose the STEP, IGES or STL file first."

[*]
 fr: "Impossible d'ouvrir"
 en: "Cannot open"

[*]
 fr: "Barre de softkeys précédente / retour"
 en: "Previous softkey bar / back"

[*]
 fr: "Machine"
 en: "Machine"

[*]
 fr: "Ma machine"
 en: "My machine"

[*]
 fr: "Courses de cette machine (machine.json) :"
 en: "Travels of this machine (machine.json):"

[*]
 fr: "Utilisées pour l'aperçu tant que CNC12 n'a pas donné les siennes."
 en: "Used for the preview until CNC12 gives its own."

[*]
 fr: "Zone à usiner : cliquez une ARÊTE (toute la boucle est prise) ou des FACES. Elles passent en vert ; re-clic pour enlever.   (orange = fonds plats trouvés)"
 en: "Area to machine: click an EDGE (the whole loop is taken) or FACES. They turn green; click again to remove.   (orange = flat floors found)"

[*]
 fr: "brut"
 en: "stock"

[*]
 fr: "EazyNC s'est fermé anormalement la dernière fois."
 en: "EazySmartNC closed abnormally last time."

[*]
 fr: "Le journal de cette session est gardé dans le dossier « journaux » d'EazyNC :"
 en: "The log of that session is kept in EazySmartNC's “journaux” folder:"

[*]
 fr: "Envoyez-le avec une description de ce que vous faisiez : il aide à trouver la cause."
 en: "Send it with a description of what you were doing: it helps find the cause."

[*]
 fr: "Ouvrir le dossier"
 en: "Open folder"

[*]
 fr: "Saut de bride : Z max machine"
 en: "Clamp clearance: machine Z max"

[*]
 fr: "largeur"
 en: "width"

[*]
 fr: "fichier vide"
 en: "empty file"

[*]
 fr: "aucun outil choisi"
 en: "no tool selected"

[*]
 fr: "!! ATTENTION : poche ebauchee par %1 (bloc %2) mais \"Outil d'ebauche\" vide : la matiere que %1 n'a pas pu atteindre ne sera pas reprise -> mettre %1 !!"
 en: "!! WARNING: pocket roughed by %1 (block %2) but \"Roughing tool\" empty: stock %1 could not reach will not be removed -> enter %1 !!"

[*]
 fr: "Le titre regroupe les blocs qui le suivent, jusqu'au titre suivant : comme un chapitre et ses paragraphes. Double-clic sur le titre dans la liste pour replier ou déplier."
 en: "The title groups the blocks that follow it, up to the next title: like a chapter and its paragraphs. Double-click the title in the list to collapse or expand."

[*]
 fr: "Dans le G-code il sort en commentaire ( == CHAPITRE : … == ) et la page Exécution l'affiche pour retrouver ou relancer tout le chapitre."
 en: "In the G-code it is output as a comment ( == CHAPITRE : … == ) and the Execution page shows it to find or rerun the whole chapter."

[*]
 fr: "ex. USINAGE DES M12"
 en: "e.g. M12 HOLES MACHINING"

[*]
 fr: "Poche depuis le modèle 3D"
 en: "Pocket from the 3D model"

[*]
 fr: "Mettez d'abord le modèle (STEP ou STL) dans le BLK FORM (onglet Modèle 3D) et figez l'origine."
 en: "First put the model (STEP or STL) in the BLK FORM (3D model tab) and lock the origin."

[*]
 fr: "Une poche demande un contour fermé."
 en: "A pocket needs a closed contour."

[*]
 fr: "%1 autre(s) contour(s) au même niveau avec de la matière au-dessus"
 en: "%1 other contour(s) at the same level with stock above"

[*]
 fr: "(mèches, autres parties du relief...)."
 en: "(strands of hair, other parts of the relief...)."

[*]
 fr: "Les ajouter comme îlots ?"
 en: "Add them as islands?"

[*]
 fr: "Contour depuis le modèle 3D"
 en: "Contour from the 3D model"

[*]
 fr: "Poche ouverte"
 en: "Open pocket"

[*]
 fr: "note libre sur ce bloc (bridage, outil à vérifier…) — sort en commentaire dans le G-code"
 en: "free note on this block (clamping, tool to check…) — output as a comment in the G-code"

[*]
 fr: "1re cote (X) et 2e cote (Y) depuis le point de départ : le signe donne le sens (+ ou -)"
 en: "1st dimension (X) and 2nd dimension (Y) from the start point: the sign gives the direction (+ or -)"

[*]
 fr: "Profondeur à enlever depuis le dessus du brut (mm)"
 en: "Depth to remove from the top of the stock (mm)"

[*]
 fr: "Matière laissée au fond par l'ébauche, enlevée en finition (mm)"
 en: "Stock left on the floor by roughing, removed by finishing (mm)"

[*]
 fr: "Matière laissée contre les parois par l'ébauche, enlevée en finition (mm)"
 en: "Stock left on the walls by roughing, removed by finishing (mm)"

[*]
 fr: "Pas latéral entre lignes en % du diamètre outil"
 en: "Stepover between lines in % of tool diameter"

[*]
 fr: "Distance entre l'outil et la pièce au départ, côté libre (mm)"
 en: "Distance between tool and part at start, free side (mm)"

[*]
 fr: "Côtés avec paroi : l'outil s'arrête contre, et finit la paroi"
 en: "Sides with a wall: the tool stops against it and finishes the wall"

[*]
 fr: "Aller-retour, décalage de ligne hors de la pièce"
 en: "Zigzag, line step outside the part"

[*]
 fr: "Aller-retour, décalage de ligne au bord de la pièce"
 en: "Zigzag, line step at the part edge"

[*]
 fr: "Un seul sens, retour hors pièce en rapide"
 en: "One direction, rapid return outside the part"

[*]
 fr: "Un seul sens, fin de ligne au bord, redescente toujours hors matière"
 en: "One direction, line ends at the edge, plunge always outside stock"

[*]
 fr: "Escargot : boucles de l'extérieur vers le centre"
 en: "Spiral: loops from outside to center"

[*]
 fr: "Longueur de bout à bout et largeur de la rainure (bouts arrondis R = largeur/2)"
 en: "End-to-end length and slot width (rounded ends R = width/2)"

[*]
 fr: "Rainure fermée : descente en rampe le long de l'axe, puis tours"
 en: "Closed slot: ramp down along the axis, then loops"

[*]
 fr: "Ouverte d'un côté : descente hors matière devant le bout ouvert"
 en: "Open on one side: plunge outside stock in front of the open end"

[*]
 fr: "Ouverte des deux côtés : lignes traversantes, descente hors matière"
 en: "Open on both sides: through lines, plunge outside stock"

[*]
 fr: "Point de référence sur l'axe : extrémités, centres des arrondis ou centre"
 en: "Reference point on the axis: ends, arc centers or center"

[*]
 fr: "Rotation de la rainure autour du point de référence (degrés)"
 en: "Slot rotation about the reference point (degrees)"

[*]
 fr: "Ce bloc ou un bloc d'avant a changé : « Valider » pour recalculer le chemin outil"
 en: "This block or an earlier one changed: “Confirm” to recalculate the toolpath"

[*]
 fr: "%1  Matière  %2×%3  ep%4"
 en: "%1  Material  %2×%3  th%4"

[*]
 fr: "%1  Matière"
 en: "%1  Material"

[*]
 fr: "(titre à saisir)"
 en: "(enter a title)"

[*]
 fr: "— choisir le fichier"
 en: "— choose the file"

[*]
 fr: "Double-clic : replier / déplier le chapitre"
 en: "Double-click: collapse / expand the chapter"

[*]
 fr: "Détourage"
 en: "Profiling"

[*]
 fr: "contour"
 en: "contour"

[*]
 fr: "%1 — CNC12 non connecté : rien envoyé"
 en: "%1 — CNC12 not connected: nothing sent"

[*]
 fr: "C:/cncm/cncm.exe, lancé automatiquement par EazyNC"
 en: "C:/cncm/cncm.exe, started automatically by EazySmartNC"

[*]
 fr: "programme"
 en: "program"

[*]
 fr: "Un programme est en cours dans CNC12."
 en: "A program is running in CNC12."

[*]
 fr: "Arrête-le avant de quitter EazyNC."
 en: "Stop it before closing EazySmartNC."

[*]
 fr: "Tortue : x1 / x10 (un clic bascule) — Lièvre : x100, vitesse maxi"
 en: "Turtle: x1 / x10 (one click toggles) — Hare: x100, max speed"

[*]
 fr: "Origine %1 : %2 est verrouillée (Gestion pt origine)"
 en: "Origin %1: %2 is locked (Origin management)"

[*]
 fr: "Origine %1 : %2 a une rotation (%3°) — écris dans l'origine active, ou active %2 avant de palper"
 en: "Origin %1: %2 has a rotation (%3°) — write to the active origin, or activate %2 before probing"

[*]
 fr: "origine active"
 en: "active origin"

[*]
 fr: "Origine %1 : la valeur relue n'est pas celle voulue, vérifie dans CNC12"
 en: "Origin %1: the value read back is not the one wanted, check in CNC12"

[*]
 fr: "Jog incrémental (un pas par appui)"
 en: "Incremental jog (one step per press)"

[*]
 fr: "Pause des axes (Feed Hold)"
 en: "Axis pause (Feed Hold)"

[*]
 fr: "▶ départ : rien à reprendre. En Mode manuel, il ne lance pas le programme (la commande Broche s'exécute tout de suite ; le programme se lance depuis la page Exécution)."
 en: "▶ start: nothing to resume. In Manual mode it does not start the program (the Spindle command runs at once; the program is started from the Execution page)."

[*]
 fr: "Broche en MAN : passe en AUTO, puis renvoie %1"
 en: "Spindle in MAN: switch to AUTO, then send %1 again"

[*]
 fr: "AUTO non confirmé : %1 n'est pas envoyé. Vérifie le bouton AUTO/MAN."
 en: "AUTO not confirmed: %1 is not sent. Check the AUTO/MAN button."

[*]
 fr: "Journal (lignes envoyées)"
 en: "Log (lines sent)"

[*]
 fr: "Affichée"
 en: "Shown"

[*]
 fr: "Cachée"
 en: "Hidden"

[*]
 fr: "« %1 » : G-code pas à jour (page Programme → Générer G-code)."
 en: "“%1”: G-code out of date (Program page → Generate G-code)."

[*]
 fr: "« %1 » régénéré pendant l'usinage : la nouvelle version sera à recharger après."
 en: "“%1” regenerated during machining: reload the new version afterwards."

[*]
 fr: "« %1 » régénéré mais PAS rechargé : l'Exécution a l'ancienne version."
 en: "“%1” regenerated but NOT reloaded: Execution has the old version."

[*]
 fr: "broche"
 en: "spindle"

[*]
 fr: "Insérer .nc"
 en: "Insert .nc"

[*]
 fr: "EazyNC : limite dynamique axe %1 atteinte, mouvement tourné bloqué"
 en: "EazySmartNC: dynamic limit of axis %1 reached, rotated move blocked"

[*]
 fr: "EazyNC : jog refusé, courses machine inconnues (faire la POM)"
 en: "EazySmartNC: jog refused, machine travels unknown (home the machine)"

[*]
 fr: "EazyNC : fin de course, jog %1 arrêté à 0,5 mm de la limite"
 en: "EazySmartNC: limit reached, jog %1 stopped 0.5 mm from the limit"

[*]
 fr: "INSERTION D'UN PROGRAMME .NC"
 en: "INSERT A .NC PROGRAM"

[*]
 fr: "FICHIER"
 en: "FILE"

[*]
 fr: "Programme à insérer"
 en: "Program to insert"

[*]
 fr: "Choisissez le programme .nc à insérer."
 en: "Choose the .nc program to insert."

[*]
 fr: "aucun changement d'outil"
 en: "no tool change"

[*]
 fr: "%1 rapides repassés en G0"
 en: "%1 rapids changed back to G0"

[*]
 fr: "retour XY machine de fin retiré (l'outil reste au-dessus de la pièce)"
 en: "end machine XY return removed (the tool stays above the part)"

[*]
 fr: "Programme MDI"
 en: "MDI program"

[*]
 fr: "mdi.nc · gardé à la fermeture"
 en: "mdi.nc · kept on close"

[*]
 fr: "Clic ou flèches ↑/↓ pour choisir la ligne · « Exécuter ligne » (ou ▶ départ) l'exécute, puis le curseur passe à la suivante"
 en: "Click or ↑/↓ arrows to choose the line · “Run line” (or ▶ start) runs it, then the cursor moves to the next"

[*]
 fr: "Exécuter"
 en: "Run"

[*]
 fr: "précédent"
 en: "previous"

[*]
 fr: "Correction de rayon ? R0 = G40 (sans) · RL = G41 (à gauche) · RR = G42 (à droite) · Ignorer = inchangé"
 en: "Radius compensation? R0 = G40 (none) · RL = G41 (left) · RR = G42 (right) · Skip = unchanged"

[*]
 fr: "Avance F ? en mm/min"
 en: "Feed F? in mm/min"

[*]
 fr: "Rayon de l'arc R ? (CR) · négatif = arc de plus de 180°"
 en: "Arc radius R? (CR) · negative = arc over 180°"

[*]
 fr: "Sens de rotation ? DR− = G2 (sens horaire) · DR+ = G3 (sens trigo)"
 en: "Direction? DR− = G2 (clockwise) · DR+ = G3 (counterclockwise)"

[*]
 fr: "Vitesse de broche S ? en tr/min · Ignorer si pas de S"
 en: "Spindle speed S? in rpm · Skip if no S"

[*]
 fr: "Fonction M ? M3 = broche à droite · M4 = à gauche · M5 = arrêt · ou tape un autre M"
 en: "M function? M3 = spindle clockwise · M4 = counterclockwise · M5 = stop · or type another M"

[*]
 fr: "Numéro d'outil T ? : le bloc T… M6 puis G43 H… (longueur) est créé"
 en: "Tool number T?: the T… M6 then G43 H… (length) block is created"

[*]
 fr: "Origine G ? : 54 à 59 (G54 = origine 1)"
 en: "Origin G?: 54 to 59 (G54 = origin 1)"

[*]
 fr: "Envoyée à CNC12"
 en: "Sent to CNC12"

[*]
 fr: "Prêt"
 en: "Ready"

[*]
 fr: "Sélection"
 en: "Selection"

[*]
 fr: "Mesure : %1 mm  |  Dx=%2  Dy=%3  Angle=%4 deg"
 en: "Measure: %1 mm  |  Dx=%2  Dy=%3  Angle=%4 deg"

[*]
 fr: "Export : %1  (%2 éléments)"
 en: "Export: %1  (%2 elements)"

[*]
 fr: "Contour exporté :"
 en: "Contour exported:"

[*]
 fr: "%2 éléments%3"
 en: "%2 elements%3"

[*]
 fr: "(fermé)"
 en: "(closed)"

[*]
 fr: "Sélectionnez au moins un contour avant d'exporter."
 en: "Select at least one contour before exporting."

[*]
 fr: "%2 éléments"
 en: "%2 elements"

[*]
 fr: "Mise à l'échelle"
 en: "Scaling"

[*]
 fr: "Sous-programme"
 en: "Subprogram"

[*]
 fr: "Aucune avance rapide donnee : rien a convertir."
 en: "No rapid feed given: nothing to convert."

[*]
 fr: "machine"
 en: "machine"

[*]
 fr: "Partie simulée jusqu'au bout."
 en: "Part simulated to the end."

[*]
 fr: "Clic sur la surface pour mesurer."
 en: "Click on the surface to measure."

[*]
 fr: "Pas de chapitre ni de bloc (programme sans repères EazySmartNC)"
 en: "No chapter or block (program without EazySmartNC markers)"

[*]
 fr: "Préparation du parcours… « %1 » sera simulé dès que c'est prêt"
 en: "Preparing the toolpath… “%1” will be simulated as soon as it is ready"

[*]
 fr: "Simulation à partir de : %1 (ligne %2)"
 en: "Simulation from: %1 (line %2)"

[*]
 fr: "Simulation de : %1 (lignes %2 à %3)"
 en: "Simulation of: %1 (lines %2 to %3)"

[*]
 fr: "Sommaire — clic : simuler"
 en: "Summary — click: simulate"

[*]
 fr: "Clic : simuler seulement ce chapitre ou ce bloc"
 en: "Click: simulate only this chapter or block"

[*]
 fr: "À partir de"
 en: "From"

[*]
 fr: "Clic : simuler de ce chapitre ou ce bloc jusqu'à la fin du programme"
 en: "Click: simulate from this chapter or block to the end of the program"

[*]
 fr: "Clic sur un chapitre ou un bloc : la matière d'avant est calculée, puis seule cette partie est simulée"
 en: "Click a chapter or block: the earlier stock is calculated, then only this part is simulated"

[*]
 fr: "Charger un programme .enc ou un fichier .nc dans la simulation"
 en: "Load an .enc program or an .nc file into the simulation"

[*]
 fr: "Programme EazyNC (.enc)"
 en: "EazySmartNC program (.enc)"

[*]
 fr: "Fichier G-code (.nc)"
 en: "G-code file (.nc)"

[*]
 fr: "Aucun programme — bouton « Charger »"
 en: "No program — “Load” button"

[*]
 fr: "Clic sur un bloc : simuler"
 en: "Click a block: simulate"

[*]
 fr: "Clic sur un bloc : la matière d'avant est calculée, puis le bloc est simulé"
 en: "Click a block: the earlier stock is calculated, then the block is simulated"

[*]
 fr: "Centre X"
 en: "Center X"

[*]
 fr: "Centre Y"
 en: "Center Y"

[*]
 fr: "( ATTENTION S limitee a %1 tr/min, broche maxi - le calcul donnait %2 : verifier la Vc )"
 en: "( WARNING S limited to %1 rpm, spindle max - calculation gave %2: check Vc )"

[*]
 fr: "ATTENTION S limitee a %1 tr/min, broche maxi - le calcul donnait %2 : verifier la Vc"
 en: "WARNING S limited to %1 rpm, spindle max - calculation gave %2: check Vc"

[*]
 fr: "Z approche au-dessus de la passe"
 en: "Approach Z above the pass"

[*]
 fr: "> rayon coin"
 en: "> corner radius"

[*]
 fr: ": rayons non respectes dans la poche"
 en: ": radii not respected in the pocket"

[*]
 fr: "ERREUR TARAUDAGE : pas de vis non renseigne - aucun mouvement"
 en: "TAPPING ERROR: thread pitch not set - no motion"

[*]
 fr: "ERREUR TARAUDAGE : vitesse de broche nulle - aucun mouvement"
 en: "TAPPING ERROR: spindle speed zero - no motion"

[*]
 fr: "═══ TARAUDAGE %1 pas %2 %3  prof.%4  — %5 trou(s) ═══"
 en: "═══ TAPPING %1 pitch %2 %3  depth %4  — %5 hole(s) ═══"

[*]
 fr: "S=%1 tr/min  F = pas x S = %2 mm/min  (porte-taraud flottant)"
 en: "S=%1 rpm  F = pitch x S = %2 mm/min  (floating tap holder)"

[*]
 fr: "CNC12 : potentiometre d'avance et FEED HOLD inactifs pendant le taraudage"
 en: "CNC12: feed override and FEED HOLD inactive during tapping"

[*]
 fr: "Passe %1/%2"
 en: "Pass %1/%2"

[*]
 fr: "Fin du cycle"
 en: "End of cycle"

[*]
 fr: "BLOC %1 - TARAUDAGE"
 en: "BLOCK %1 - TAPPING"

[*]
 fr: "POCHE DEJA FAITE (au-dessus du surfacage) :"
 en: "POCKET ALREADY DONE (above facing):"

[*]
 fr: "Surfacage deja fait plus haut : poche commencee a Z%1 (dessus de la matiere)"
 en: "Facing already done above: pocket started at Z%1 (top of stock)"

[*]
 fr: "Tranche Z%1 a Z%2 deja videe par les blocs d'avant : sautee"
 en: "Slice Z%1 to Z%2 already cleared by earlier blocks: skipped"

[*]
 fr: "poche deja videe par les blocs d'avant"
 en: "pocket already cleared by earlier blocks"

[*]
 fr: "ATTENTION : outil d'ebauche %1 absent de la table -> reprise ignoree, toute la poche est videe"
 en: "WARNING: roughing tool %1 not in the table -> rest machining ignored, the whole pocket is cleared"

[*]
 fr: "ATTENTION : outil d'ebauche %1 (D%2) pas plus gros que T%3 (D%4) -> rien a reprendre"
 en: "WARNING: roughing tool %1 (D%2) not larger than T%3 (D%4) -> nothing to rest-machine"

[*]
 fr: "ATTENTION : tranche Z%1 a Z%2 : il reste de la matiere que T%3 (D%4) ne peut pas atteindre"
 en: "WARNING: slice Z%1 to Z%2: stock remains that T%3 (D%4) cannot reach"

[*]
 fr: "Reprise : %1 a tout atteint, pas de matiere restante pour T%2"
 en: "Rest machining: %1 reached everything, no remaining stock for T%2"

[*]
 fr: "Reprise des restes entre passes"
 en: "Rest machining between passes"

[*]
 fr: "Paroi Z%1 a Z%2 : %3 passe(s)"
 en: "Wall Z%1 to Z%2: %3 pass(es)"

[*]
 fr: "Aller-retour non gere par le bloc Contour : passes en avalant"
 en: "Zigzag not handled by the Contour block: climb passes"

[*]
 fr: "!! ATTENTION : outil de pre-evidement %1 absent de la table -> contour seul !!"
 en: "!! WARNING: pre-clearing tool %1 not in the table -> contour only !!"

[*]
 fr: "!! Coins : seulement pour un contour ferme avec RL/RR -> contour seul !!"
 en: "!! Corners: only for a closed contour with RL/RR -> contour only !!"

[*]
 fr: "!! ATTENTION : T%1 n'est pas plus petite que l'outil de pre-evidement %2 : pas de matiere dans les angles !!"
 en: "!! WARNING: T%1 is not smaller than pre-clearing tool %2: no stock in the corners !!"

[*]
 fr: "!! Bloc du pre-evidement %1 introuvable plus haut sur ce contour : surepaisseur laissee comptee 0 !!"
 en: "!! Pre-clearing block %1 not found above on this contour: allowance left counted as 0 !!"

[*]
 fr: "Pas de matiere dans les angles"
 en: "No stock in the corners"

[*]
 fr: "Debut angle"
 en: "Corner start"

[*]
 fr: "-- CONTOUR : %1, surep. %2%3%4 --"
 en: "-- CONTOUR: %1, allow. %2%3%4 --"

[*]
 fr: "R0 sur le trait"
 en: "R0 on the line"

[*]
 fr: "fraise a l'exterieur"
 en: "cutter outside"

[*]
 fr: "fraise a l'interieur"
 en: "cutter inside"

[*]
 fr: ", finition %1"
 en: ", finishing %1"

[*]
 fr: "Rien a usiner (strategie Coins sans matiere dans les angles)"
 en: "Nothing to machine (Corners strategy with no stock in the corners)"

[*]
 fr: "Strategie : coins + contour"
 en: "Strategy: corners + contour"

[*]
 fr: "Passe %1/%2  Z=%3"
 en: "Pass %1/%2  Z=%3"

[*]
 fr: "!! ATTENTION : passe de finition %1 plus grande que la longueur de coupe de T%2 (%3) !!"
 en: "!! WARNING: finishing pass %1 larger than the cutting length of T%2 (%3) !!"

[*]
 fr: "-- FINITION : %1 passe(s) --"
 en: "-- FINISHING: %1 pass(es) --"

[*]
 fr: "Passes eloignees reduites aux zones utiles (coins du brut)"
 en: "Far passes reduced to useful areas (stock corners)"

[*]
 fr: "!! Reprise : pas d'operation avant ce bloc, toute la zone est usinee"
 en: "!! Rest machining: no operation before this block, the whole area is machined"

[*]
 fr: "Reprise : matiere restante > %1 mm sur %2 mm2 (%3 zones)"
 en: "Rest machining: remaining stock > %1 mm over %2 mm2 (%3 areas)"

[*]
 fr: "centre"
 en: "center"

[*]
 fr: "--- %1 tours a pas constant (rayons concentriques R%2 dans les angles) + %3 passes de remplissage ---"
 en: "--- %1 constant-step loops (concentric radii R%2 in the corners) + %3 fill passes ---"

[*]
 fr: "--- Degrossissage sur le chemin de finition : %1 passe(s) de %2 mm la ou il reste jusqu'a %3 mm ---"
 en: "--- Roughing on the finishing path: %1 pass(es) of %2 mm where up to %3 mm remains ---"

[*]
 fr: "Machine Coord."
 en: "Machine Coord."

[*]
 fr: "MACHINE COORD."
 en: "MACHINE COORD."

[*]
 fr: "Le titre regroupe les blocs qui le suivent, jusqu'au titre suivant : comme un chapitre et ses paragraphes. Double-clic sur le titre dans la liste pour replier ou déplier le chapitre."
 en: "The title groups the blocks that follow it, up to the next title: like a chapter and its paragraphs. Double-click the title in the list to collapse or expand the chapter."

[*]
 fr: "CNC12 : programme PLC modifié détecté. CNC12 conseille de redémarrer la commande (couper puis remettre la carte), sinon résultats imprévisibles. Si CNC12 affiche son avertissement, appuyer sur F1 dans CNC12 pour continuer."
 en: "CNC12: modified PLC program detected. CNC12 advises restarting the control (power the board off and on), otherwise results are unpredictable. If CNC12 shows its warning, press F1 in CNC12 to continue."

[*]
 fr: "Le programme choisi (Fusion, autre FAO, fait main…) est inséré tel quel à cet endroit de la gamme. Il doit être dans la même origine que ce programme. Les blocs placés après en tiennent compte (matière restante, reprise, poches)."
 en: "The chosen program (Fusion, other CAM, hand-written…) is inserted as is at this point of the sequence. It must use the same origin as this program. Blocks placed after it take it into account (remaining stock, rest machining, pockets)."

[*]
 fr: "Fusion perso sort les rapides en G1 à l'avance de coupe. Cochez pour les repasser en G0 : les mouvements qui restent au-dessus du Z donné passent en G0, les descentes se font en G0 jusqu'à ce Z puis en G1."
 en: "Fusion personal outputs rapids as G1 at cutting feed. Tick to change them back to G0: moves that stay above the given Z become G0, plunges go in G0 down to this Z, then in G1."

[*]
 fr: "Cote %1 ? · tape la valeur (− pour changer le signe) · touches ou softkeys X/Y/Z pour changer d'axe · ENT = suivant · Ignorer (NO ENT) si pas de %1 · « ; » = commentaire · FIN = bloc terminé"
 en: "Coordinate %1? · type the value (− to change the sign) · X/Y/Z keys or softkeys to change axis · ENT = next · Skip (NO ENT) if no %1 · “;” = comment · END = block done"

[*]
 fr: "Plus de 3 positions, ligne, grille, cercle : onglet Position"
 en: "More than 3 positions, line, grid, circle: Position tab"

[*]
 fr: "Point de jauge"
 en: "Gauge point"

[*]
 fr: "Valeur libre"
 en: "Free value"

[*]
 fr: "Forme depuis STL…"
 en: "Shape from STL…"

[*]
 fr: "Effacer forme"
 en: "Clear shape"

[*]
 fr: "Forme depuis STL"
 en: "Shape from STL"

[*]
 fr: "Forme STL : pointe Ø%1, queue Ø%2, %3 points"
 en: "STL shape: tip Ø%1, shank Ø%2, %3 points"

[*]
 fr: "Forme STL — L %1"
 en: "STL shape — L %1"

[*]
 fr: "FACE PLANE"
 en: "FLAT FACE"

[*]
 fr: "Zone auto ▾"
 en: "Auto area ▾"

[*]
 fr: "Zones automatiques :"
 en: "Automatic areas:"

[*]
 fr: "Parties non planes (boule)"
 en: "Non-flat areas (ball mill)"

[*]
 fr: "Parties non planes"
 en: "Non-flat areas"

[*]
 fr: "Parties planes"
 en: "Flat areas"

[*]
 fr: ": %1 m en usinage, %2 m en rapide (rouge)"
 en: ": %1 m cutting, %2 m rapid (red)"

[*]
 fr: "Impossible de lire"
 en: "Cannot read"

[*]
 fr: "Usinage fait avant"
 en: "Machining done before"

[*]
 fr: "en bas"
 en: "at the bottom"

[*]
 fr: "en haut"
 en: "at the top"

[*]
 fr: "Mise en place —"
 en: "Setup —"

[*]
 fr: "STL vide ou illisible"
 en: "STL empty or unreadable"

[*]
 fr: "STL vide ou illisible :"
 en: "STL empty or unreadable:"

[*]
 fr: "Profil introuvable"
 en: "Profile not found"

[*]
 fr: "Barre de softkeys suivante"
 en: "Next softkey bar"

[*]
 fr: "INSERTION NC"
 en: "NC INSERT"

[*]
 fr: "( Fin de l'insertion )"
 en: "( End of insert )"

[*]
 fr: "Fin de l'insertion"
 en: "End of insert"

[*]
 fr: "TITRE DE CHAPITRE"
 en: "CHAPTER TITLE"

[*]
 fr: "Mode de plongee : Helice / Rampe / Directe"
 en: "Plunge mode: Helix / Ramp / Direct"

[*]
 fr: "CNC12 non connecte"
 en: "CNC12 not connected"

[*]
 fr: "Jog continu"
 en: "Continuous jog"

[*]
 fr: "Message CNC12 — M%1"
 en: "CNC12 message — M%1"

[*]
 fr: "Message de CNC12"
 en: "Message from CNC12"

[*]
 fr: "CNC12 occupe (deplacement precedent)"
 en: "CNC12 busy (previous move)"

[*]
 fr: "mouvement en cours"
 en: "move in progress"

[*]
 fr: "delai depasse"
 en: "timeout"

[*]
 fr: "RAPIDES FUSION (LICENCE PERSO)"
 en: "FUSION RAPIDS (PERSONAL LICENCE)"

[*]
 fr: "Convertir G1 → G0 au-dessus de Z"
 en: "Convert G1 → G0 above Z"

[*]
 fr: "Dessin en pouces détecté : converti en mm"
 en: "Drawing in inches detected: converted to mm"

[*]
 fr: "Vue dessus — X / Y"
 en: "Top view — X / Y"

[*]
 fr: "Vue de face — X / Z"
 en: "Front view — X / Z"

[*]
 fr: "Vue lat. — Y / Z"
 en: "Side view — Y / Z"

[*]
 fr: "2 clics = distance entre points."
 en: "2 clicks = distance between points."

[*]
 fr: "Descente hors matiere (F-rapide)"
 en: "Plunge outside stock (F-rapid)"

[*]
 fr: "Brise-copeaux : %1 passes de %2 mm, ressortie complete entre chaque"
 en: "Chip breaking: %1 passes of %2 mm, full retract between each"

[*]
 fr: "Matiere deja enlevee au-dessus de Z%1 (blocs d'avant) : tranche commencee a Z%1"
 en: "Stock already removed above Z%1 (earlier blocks): slice started at Z%1"

[*]
 fr: "-- REPRISE MATIERE RESTANTE apres %1 (D%2) : ae=%3, plongee %4 --"
 en: "-- REST MACHINING after %1 (D%2): ae=%3, plunge %4 --"

[*]
 fr: "Pre-evidement %1 (R%2) : surepaisseur laissee %3"
 en: "Pre-clearing %1 (R%2): allowance left %3"

[*]
 fr: "ERREUR : decalage impossible (surepaisseur trop grande ?)"
 en: "ERROR: offset impossible (allowance too large?)"

[*]
 fr: "forme STL"
 en: "STL shape"

[*]
 fr: "Fin degrossissage"
 en: "End of roughing"

[*]
 fr: "A DROITE (G84 M3)"
 en: "RIGHT-HAND (G84 M3)"

[*]
 fr: "A GAUCHE (G74 M4)"
 en: "LEFT-HAND (G74 M4)"

[*]
 fr: "SOMMAIRE"
 en: "SUMMARY"

[*]
 fr: "Charger"
 en: "Load"

[*]
 fr: "Seulement"
 en: "Only"

[*]
 fr: "%1 o"
 en: "%1 B"

[*]
 fr: "%1 Ko"
 en: "%1 KB"

[*]
 fr: "%1 Mo"
 en: "%1 MB"

[*]
 fr: "Modèle simple (blocs)"
 en: "Simple model (blocks)"

[*]
 fr: "G0\nrapide"
 en: "G0\nrapid"

[*]
 fr: "G1\ndroite"
 en: "G1\nline"

[*]
 fr: "G2 / G3\narc R"
 en: "G2 / G3\narc R"

[*]
 fr: "▲\nligne"
 en: "▲\nline"

[*]
 fr: "▼\nligne"
 en: "▼\nline"

[*]
 fr: "Supprimer\nligne"
 en: "Delete\nline"

[*]
 fr: "Exécuter\nligne ▶"
 en: "Run\nline ▶"

[*]
 fr: "M3\ndroite"
 en: "M3\nCW"

[*]
 fr: "M4\ngauche"
 en: "M4\nCCW"

[*]
 fr: "M5\narrêt"
 en: "M5\nstop"

[*]
 fr: "%1 ligne(s)"
 en: "%1 line(s)"

[*]
 fr: "Effacer"
 en: "Clear"

[*]
 fr: "Reprise"
 en: "Rest machining"

[*]
 fr: "Titre"
 en: "Title"

[*]
 fr: "Coins"
 en: "Corners"

[*]
 fr: "Correction"
 en: "Correction"

[*]
 fr: "Pos. angulaire (°)"
 en: "Angular pos. (°)"

[*]
 fr: "►\nsuivant"
 en: "►\nnext"

[*]
 fr: "Ignorer\n(NO ENT)"
 en: "Skip\n(NO ENT)"

[*]
 fr: "FIN\n(END)"
 en: "END\n(END)"

[*]
 fr: "porte-taraud flottant"
 en: "floating tap holder"

[*]
 fr: "CNC%1 : connexion…"
 en: "CNC%1: connecting…"

[*]
 fr: "Convertir G%1 → G%2 au-dessus de Z"
 en: "Convert G%1 → G%2 above Z"

[*]
 fr: "Écrire origine\nactuelle"
 en: "Write active\norigin"

[*]
 fr: "sk sélectionner dans tableau"
 en: "softkey: select in table"

[*]
 fr: "Position pièce (mm)"
 en: "Workpiece position (mm)"

[*]
 fr: "Unités du G-code"
 en: "G-code units"

[*]
 fr: "EazySmartNC calcule en millimètres. En pouces, le G-code sort converti : G20, cotes en pouces, avances en pouces/min."
 en: "EazySmartNC computes in millimetres. In inches, the G-code is converted on output: G20, dimensions in inches, feeds in inches/min."

[*]
 fr: "Automatique : comme CNC12"
 en: "Automatic: same as CNC12"

[*]
 fr: "Pouces (G20)"
 en: "Inches (G20)"

[*]
 fr: "pouces"
 en: "inches"

[*]
 fr: "millimètres"
 en: "millimetres"

[*]
 fr: "inconnue (cncmcfg.xml introuvable)"
 en: "unknown (cncmcfg.xml not found)"

[*]
 fr: "CNC12 est réglé en : %1.  Le G-code sortira en : %2."
 en: "CNC12 is set to: %1.  The G-code will be output in: %2."

[*]
 fr: "pouces (G20)"
 en: "inches (G20)"

[*]
 fr: "millimètres (G21)"
 en: "millimetres (G21)"

[*]
 fr: "Pour l'instant, la saisie dans les blocs reste en millimètres (Vc en m/min). Après un changement d'unité, régénérer le G-code des programmes."
 en: "For now, values in the blocks are still entered in millimetres (Vc in m/min). After changing units, regenerate the programs' G-code."

[*]
 fr: "Norme"
 en: "Standard"

[*]
 fr: "ISO métrique pas gros (M)"
 en: "ISO metric coarse (M)"

[*]
 fr: "ISO métrique pas fin (MF)"
 en: "ISO metric fine (MF)"

[*]
 fr: "Unifié pas gros (UNC)"
 en: "Unified coarse (UNC)"

[*]
 fr: "Unifié pas fin (UNF)"
 en: "Unified fine (UNF)"

[*]
 fr: "Unifié extra fin (UNEF)"
 en: "Unified extra fine (UNEF)"

[*]
 fr: "Whitworth pas gros (BSW)"
 en: "Whitworth coarse (BSW)"

[*]
 fr: "Whitworth pas fin (BSF)"
 en: "Whitworth fine (BSF)"

[*]
 fr: "Gaz cylindrique (G / BSPP)"
 en: "Pipe parallel (G / BSPP)"

[*]
 fr: "Gaz conique (Rc / BSPT)"
 en: "Pipe taper (Rc / BSPT)"

[*]
 fr: "Américain conique (NPT / NPTF)"
 en: "American taper pipe (NPT / NPTF)"

[*]
 fr: "Américain cylindrique (NPS / NPSM)"
 en: "American straight pipe (NPS / NPSM)"

[*]
 fr: "Presse-étoupe (Pg)"
 en: "Cable gland (Pg)"

[*]
 fr: "%1  —  %2 filets/pouce (%3 mm)"
 en: "%1  —  %2 TPI (%3 mm)"

[*]
 fr: "%1  —  pas %2 mm"
 en: "%1  —  pitch %2 mm"

[*]
 fr: "Unites : pouces"
 en: "Units: inches"

[*]
 fr: "En pouces, les blocs et le BLK FORM se saisissent en pouces : cotes, avances en pouces/min, pouces/tour ou pouces/dent, Vc en SFM. Les programmes restent enregistrés en mm : on peut changer d'unité à tout moment, puis régénérer le G-code."
 en: "In inches, blocks and the BLK FORM are entered in inches: dimensions, feeds in inches/min, inches/rev or inches/tooth, Vc in SFM. Programs are still saved in mm: you can change units at any time, then regenerate the G-code."

[*]
 fr: "Restent en mm pour l'instant : table d'outils, éditeur de contours (.cnt), fichiers de points, DXF et usinage 3D. Le pas des tarauds est en mm (pouce : 25,4 / filets par pouce)."
 en: "Still in mm for now: tool table, contour editor (.cnt), point files, DXF and 3D machining. Tap pitch is in mm (inch: 25.4 / threads per inch)."

[*]
 fr: "Position pièce (in) · clic sur l'axe pour l'origine"
 en: "Workpiece position (in) · click the axis for the datum"

[*]
 fr: "Position pièce (in)"
 en: "Workpiece position (in)"

[*]
 fr: "Dessin en pouces (écrit dans le DXF)"
 en: "Drawing in inches (stated in the DXF)"

[*]
 fr: "DXF sans unité : lu en pouces (bouton mm/inch pour changer)"
 en: "DXF without units: read in inches (mm/inch button to change)"

[*]
 fr: "DXF sans unité : lu en mm (bouton mm/inch pour changer)"
 en: "DXF without units: read in mm (mm/inch button to change)"

[*]
 fr: "Dessin en pouces"
 en: "Drawing in inches"

[*]
 fr: "Dessin en mm"
 en: "Drawing in mm"

[*]
 fr: "Table d'outils, contours, fichiers de points, convertisseur DXF et usinage 3D suivent aussi l'unité. Un DXF sans unité écrite est lu dans l'unité choisie. Le pas des tarauds reste en mm (pouce : 25,4 / filets par pouce)."
 en: "Tool table, contours, point files, DXF converter and 3D machining also follow the units. A DXF with no units stated is read in the chosen units. Tap pitch stays in mm (inch: 25.4 / threads per inch)."
[*]
 fr: "Dessin en mm : converti en pouces"
 en: "Drawing in mm: converted to inches"

[*]
 fr: "Cycle G82 pointage, tempo %1 s"
 en: "G82 spot drilling cycle, dwell %1 s"

[*]
 fr: "Cycle G85 alesage (sortie en avance)"
 en: "G85 reaming cycle (feed out)"

[*]
 fr: "✏  Nouveau (dessiner)"
 en: "✏  New (draw)"

[*]
 fr: "Crée un nouveau contour .cnt (nom demandé) et ouvre l'éditeur.\nAjouté à la liste : poche si la liste est vide, sinon îlot."
 en: "Creates a new .cnt contour (name asked) and opens the editor.\nAdded to the list: pocket if the list is empty, otherwise island."

[*]
 fr: "BLOC %1 - POINTAGE"
 en: "BLOCK %1 - SPOT DRILLING"

[*]
 fr: "BLOC %1 - ALESAGE"
 en: "BLOCK %1 - REAMING"


[*]
 fr: "BLOC %1 - RAINURE CIRCULAIRE"
 en: "BLOCK %1 - CIRCULAR SLOT"

[*]
 fr: "ERREUR : diametre primitif ou largeur nul"
 en: "ERROR: pitch diameter or width is zero"

[*]
 fr: "ERREUR : rayon primitif plus petit que la demi-largeur"
 en: "ERROR: pitch radius smaller than half the width"

[*]
 fr: "ERREUR : angle d'ouverture nul"
 en: "ERROR: opening angle is zero"

[*]
 fr: "ERREUR : angle d'ouverture trop grand (max %1 deg)"
 en: "ERROR: opening angle too large (max %1 deg)"

[*]
 fr: "=== RAINURE CIRC. D%1 larg.%2  depart %3  ouverture %4  prof.%5  ref %6 ==="
 en: "=== CIRCULAR SLOT D%1 width %2  start %3  opening %4  depth %5  ref %6 ==="

[*]
 fr: "%1 rainures, increment %2 deg"
 en: "%1 slots, increment %2 deg"

[*]
 fr: "Rainure %1/%2  %3 -> %4 deg"
 en: "Slot %1/%2  %3 -> %4 deg"

[*]
 fr: "Milieu rainure"
 en: "Slot middle"

[*]
 fr: "Rainure suivante"
 en: "Next slot"

[*]
 fr: "Fin rainure circ."
 en: "End of circular slot"

[*]
 fr: "RAINURE CIRCULAIRE"
 en: "CIRCULAR SLOT"

[*]
 fr: "Point de référence (position X / Y)"
 en: "Reference point (X / Y position)"

[*]
 fr: "Centre du cercle"
 en: "Circle centre"

[*]
 fr: "Centre de l'arrondi de départ"
 en: "Centre of start rounding"

[*]
 fr: "Milieu de la rainure"
 en: "Middle of the slot"

[*]
 fr: "Centre de l'arrondi de fin"
 en: "Centre of end rounding"

[*]
 fr: "+ sens trigo, − sens horaire"
 en: "+ counterclockwise, − clockwise"

[*]
 fr: "Angle d'ouverture (°)"
 en: "Opening angle (°)"

[*]
 fr: "Incrément angulaire (°)"
 en: "Angle increment (°)"

[*]
 fr: "Nombre d'usinages"
 en: "Number of repetitions"

[*]
 fr: "Ø cercle primitif"
 en: "Pitch circle Ø"

[*]
 fr: "Ø primitif"
 en: "Pitch Ø"

[*]
 fr: "Angle de départ (°)"
 en: "Start angle (°)"

[*]
 fr: "PM rainure circ."
 en: "Circ. slot parameters"

[*]
 fr: "0 = centre · 1 = départ · 2 = milieu · 3 = fin"
 en: "0 = centre · 1 = start · 2 = middle · 3 = end"

[*]
 fr: "Ouverture (°)"
 en: "Opening (°)"

[*]
 fr: "Nombre"
 en: "Count"

[*]
 fr: "Angle départ (°)"
 en: "Start angle (°)"

[*]
 fr: "Ø cercle primitif et largeur"
 en: "Pitch circle Ø and width"

[*]
 fr: "Le cercle primitif passe au milieu de la rainure"
 en: "The pitch circle runs through the middle of the slot"

[*]
 fr: "Point de référence"
 en: "Reference point"

[*]
 fr: "0  centre du cercle"
 en: "0  circle centre"

[*]
 fr: "1  centre de l'arrondi de départ"
 en: "1  centre of start rounding"

[*]
 fr: "2  milieu de la rainure"
 en: "2  middle of the slot"

[*]
 fr: "3  centre de l'arrondi de fin"
 en: "3  centre of end rounding"

[*]
 fr: "Angle de départ et angle d'ouverture"
 en: "Start angle and opening angle"

[*]
 fr: "départ"
 en: "start"

[*]
 fr: "ouverture"
 en: "opening"

[*]
 fr: "Angles mesurés aux centres des arrondis, depuis +X"
 en: "Angles measured at the rounding centres, from +X"

[*]
 fr: "Incrément angulaire et nombre d'usinages"
 en: "Angle increment and number of repetitions"

[*]
 fr: "incrément"
 en: "increment"

[*]
 fr: "Rainures tournées autour du centre du cercle"
 en: "Slots rotated around the circle centre"

[*]
 fr: "Rainure circulaire : rampe puis tours"
 en: "Circular slot: ramp then loops"

[*]
 fr: "Descente en rampe le long de l'arc, puis tours le long des flancs"
 en: "Ramp down along the arc, then loops along the walls"

[*]
 fr: "Ø du cercle qui passe au milieu de la rainure, et largeur de la rainure"
 en: "Ø of the circle through the middle of the slot, and slot width"

[*]
 fr: "Point donné en X / Y : centre du cercle, centre d'un arrondi ou milieu de la rainure"
 en: "Point given in X / Y: circle centre, a rounding centre or slot middle"

[*]
 fr: "Angle de départ et angle d'ouverture, mesurés aux centres des arrondis (+ = sens trigo)"
 en: "Start and opening angles, measured at the rounding centres (+ = counterclockwise)"

[*]
 fr: "Rainures répétées : chacune tournée de l'incrément autour du centre du cercle"
 en: "Repeated slots: each rotated by the increment around the circle centre"

[*]
 fr: "Trier :"
 en: "Sort:"

[*]
 fr: "N° d'outil"
 en: "Tool number"

[*]
 fr: "Type puis Ø"
 en: "Type then Ø"

[*]
 fr: "Ordre d'affichage du tableau (les numéros d'outil ne changent pas)"
 en: "Display order of the table (tool numbers do not change)"

[*]
 fr: "Tous"
 en: "All"

[*]
 fr: "Tous les outils, par numéro"
 en: "All tools, by number"

[*]
 fr: "Seulement ce type d'outil, du plus petit au plus grand Ø"
 en: "Only this tool type, smallest to largest Ø"

[*]
 fr: "Position\nrepos"
 en: "Park\nposition"

[*]
 fr: "Position repos"
 en: "Park position"

[*]
 fr: "Envoyer la machine en position repos ?\n\nMême chose que la touche PARK de CNC12 : la machine part tout de suite à sa position de repos."
 en: "Send the machine to its park position?\n\nSame as the CNC12 PARK key: the machine moves to its park position right away."

[*]
 fr: "Envoyer la machine en position repos ?\n\n1) Z remonte en rapide à Z %1 machine\n2) puis X et Y ensemble à X %2  Y %3 machine"
 en: "Send the machine to its park position?\n\n1) Z goes up at rapid to machine Z %1\n2) then X and Y together to machine X %2  Y %3"

[*]
 fr: "%1 machine (G53)"
 en: "Machine %1 (G53)"

[*]
 fr: "La softkey « Position repos » du Mode manuel remonte d'abord Z, puis X et Y ensemble, en rapide (G0), en coordonnées machine. 0 = origine machine (les POM)."
 en: "The Manual mode « Park position » softkey moves Z up first, then X and Y together, at rapid (G0), in machine coordinates. 0 = machine home."

[*]
 fr: "Rapide jusqu'au Z approche, puis descente en avance"
 en: "Rapid down to the approach Z, then feed"

[*]
 fr: "approche"
 en: "approach"

[*]
 fr: "Saut de bride : absolu"
 en: "Clearance height: absolute"

[*]
 fr: "Cote Z depuis l'origine pièce (Z0), au-dessus des brides"
 en: "Z from the part origin (Z0), above the clamps"

[*]
 fr: "saut de bride"
 en: "clearance"

[*]
 fr: "Z0 pièce"
 en: "Part Z0"

[*]
 fr: "Saut de bride : incrémental"
 en: "Clearance height: incremental"

[*]
 fr: "Au-dessus du Z départ de chaque bloc : la même hauteur au-dessus de chaque surface"
 en: "Above each block's start Z: the same height above each surface"

[*]
 fr: "bloc 1"
 en: "block 1"

[*]
 fr: "bloc 2"
 en: "block 2"

[*]
 fr: "M25 : l'outil remonte à l'origine machine (tout en haut)"
 en: "M25: the tool goes up to machine home (top)"

[*]
 fr: "G53 Z0 : en haut de la course, quelle que soit l'origine pièce"
 en: "G53 Z0: top of travel, whatever the part origin"

[*]
 fr: "Z max machine"
 en: "Machine Z max"

[*]
 fr: "Entre deux positions du même bloc : on reste bas, juste au-dessus de la pièce"
 en: "Between two positions of the same block: stay low, just above the part"

[*]
 fr: "liaison"
 en: "link"

[*]
 fr: "Coché : remonte au saut de bride"
 en: "Checked: goes up to clearance"

[*]
 fr: "Décoché : reste au Z liaison"
 en: "Unchecked: stays at link Z"

[*]
 fr: "Une bride entre deux positions : l'outil passe au-dessus"
 en: "A clamp between two positions: the tool goes over it"

[*]
 fr: "Rien entre les positions : plus rapide"
 en: "Nothing between the positions: faster"

[*]
 fr: "⚠ bride !"
 en: "⚠ clamp!"

[*]
 fr: "1) Z remonte tout en haut  2) puis X et Y ensemble"
 en: "1) Z goes all the way up  2) then X and Y together"

[*]
 fr: "Entre deux positions : remonter au saut de bride (brides)"
 en: "Between two positions: go up to clearance (clamps)"

[*]
 fr: "Z liaison : entre deux positions du même bloc, l'outil reste juste au-dessus de la pièce"
 en: "Link Z: between two positions of the same block, the tool stays just above the part"

[*]
 fr: "Coché : entre deux positions, l'outil remonte au saut de bride (s'il y a une bride entre les deux)"
 en: "Checked: between two positions, the tool goes up to clearance (if a clamp is in between)"

[*]
 fr: "Z liaison (position suivante)"
 en: "Link Z (next position)"

[*]
 fr: "Z liaison (entre les trous)"
 en: "Link Z (between holes)"

[*]
 fr: "0 = d'un coup (G81) ; sinon débourrage par passes (G83)"
 en: "0 = in one go (G81); otherwise peck drilling (G83)"

[*]
 fr: "0 = d'un coup"
 en: "0 = in one go"

[*]
 fr: "Tempo fond (s)"
 en: "Dwell (s)"

[*]
 fr: "Pause au fond du trou, en secondes"
 en: "Dwell at the bottom of the hole, in seconds"

[*]
 fr: "Pas à gauche"
 en: "Left-hand thread"

[*]
 fr: "Avance calculée : F = %1 × %2 = %3 mm/min"
 en: "Computed feed: F = %1 × %2 = %3 mm/min"

[*]
 fr: "Avance calculée : F = pas × S (vitesse S à renseigner)"
 en: "Computed feed: F = pitch × S (enter speed S)"

[*]
 fr: "mm — 0 = d'un coup (G81), sinon débourrage G83"
 en: "mm — 0 = in one go (G81), otherwise peck G83"

[*]
 fr: "Filetage intérieur à la fraise à fileter"
 en: "Inside thread milling (thread mill)"

[*]
 fr: "Filetage extérieur à la fraise à fileter"
 en: "Outside thread milling (thread mill)"

[*]
 fr: "FRAISAGE FILET INT."
 en: "INSIDE THREAD MILLING"

[*]
 fr: "FRAISAGE FILET EXT."
 en: "OUTSIDE THREAD MILLING"

[*]
 fr: "Filet int."
 en: "Inside thread"

[*]
 fr: "Filet ext."
 en: "Outside thread"

[*]
 fr: "PM Filet int."
 en: "PM inside thread"

[*]
 fr: "PM Filet ext."
 en: "PM outside thread"

[*]
 fr: "FILETAGE"
 en: "THREAD"

[*]
 fr: "Pas du filetage"
 en: "Thread pitch"

[*]
 fr: "Fraise à fileter"
 en: "Thread mill"

[*]
 fr: "Fraise à 1 filet : une hélice sur toute la profondeur"
 en: "Single-row thread mill: one helix over the whole depth"

[*]
 fr: "Fraise à plusieurs filets, aussi longue que le filetage : un seul tour"
 en: "Multi-row thread mill as long as the thread: a single turn"

[*]
 fr: "Fraise à plusieurs filets, plus courte : un tour, on remonte, un tour…"
 en: "Shorter multi-row thread mill: one turn, move up, one turn…"

[*]
 fr: "Filets de la fraise"
 en: "Rows on the cutter"

[*]
 fr: "nombre de filets sur la fraise"
 en: "number of thread rows on the cutter"

[*]
 fr: "Avance d'entrée en arc"
 en: "Arc approach feed"

[*]
 fr: "mm/min — vide = avance de fraisage"
 en: "mm/min — empty = milling feed"

[*]
 fr: "CHANFREIN EN TÊTE"
 en: "FRONT CHAMFER"

[*]
 fr: "mm — 0 = pas de chanfrein"
 en: "mm — 0 = no chamfer"

[*]
 fr: "Profondeur du chanfrein"
 en: "Chamfer depth"

[*]
 fr: "Décalage vers la pièce"
 en: "Offset toward the part"

[*]
 fr: "Avance du chanfrein"
 en: "Chamfer feed"

[*]
 fr: "Ø nominal du filetage"
 en: "Nominal thread Ø"

[*]
 fr: "Profondeur filetée"
 en: "Thread depth"

[*]
 fr: "Avance de fraisage"
 en: "Milling feed"

[*]
 fr: "Avance de descente"
 en: "Plunge feed"

[*]
 fr: "Ø nominal"
 en: "Nominal Ø"

[*]
 fr: "Fraise à fileter T%1 trop grosse pour ce filetage"
 en: "Thread mill T%1 too big for this thread"

[*]
 fr: "Fraise T%1 Ø%2 trop grosse pour ce filetage"
 en: "Cutter T%1 Ø%2 too big for this thread"

[*]
 fr: "Centre de la fraise sur un cercle de Ø%1"
 en: "Cutter centre on a Ø%1 circle"

[*]
 fr: "Attention : la fraise T%1 est au pas %2, le filetage au pas %3"
 en: "Warning: cutter T%1 has pitch %2, the thread has pitch %3"

[*]
 fr: "Ta fraise a environ %1 filets (longueur de coupe / pas)"
 en: "Your cutter has about %1 rows (cutting length / pitch)"

[*]
 fr: "Outil T%1 sans diamètre dans le tableau : trajectoire impossible à calculer"
 en: "Tool T%1 has no diameter in the table: path cannot be computed"

[*]
 fr: "%1 tour(s) d'hélice, sans s'arrêter"
 en: "%1 helix turn(s), without stopping"

[*]
 fr: "Un seul tour d'hélice : la fraise doit couvrir toute la profondeur"
 en: "A single helix turn: the cutter must cover the whole depth"

[*]
 fr: "%1 tour(s) séparés, décalés de (filets de la fraise × pas)"
 en: "%1 separate turn(s), shifted by (cutter rows × pitch)"

[*]
 fr: "Outil T%1 sans diamètre dans la table : le filetage ne peut pas être calculé"
 en: "Tool T%1 has no diameter in the table: the thread cannot be computed"

[*]
 fr: "Fraise trop grosse : Ø%1 pour un filetage de Ø%2."
 en: "Cutter too big: Ø%1 for a Ø%2 thread."

[*]
 fr: "T%1 n'est pas une fraise à fileter dans le tableau d'outils"
 en: "T%1 is not a thread mill in the tool table"

[*]
 fr: "À fileter"
 en: "Thread mill"

[*]
 fr: "Filetage normalisé"
 en: "Standard thread"

[*]
 fr: "choisir…"
 en: "choose…"

[*]
 fr: "Tableau outil"
 en: "Tool table"

[*]
 fr: "Taraud %1"
 en: "Tap %1"

[*]
 fr: "Fraise à fileter pas %1"
 en: "Thread mill pitch %1"

[*]
 fr: "Filet extérieur : Ø, profondeur, pas"
 en: "Outside thread: Ø, depth, pitch"

[*]
 fr: "Filet intérieur : Ø, profondeur, pas"
 en: "Inside thread: Ø, depth, pitch"

[*]
 fr: "Ø nominal = Ø extérieur de la vis (M10 → 10)"
 en: "Nominal Ø = outside Ø of the screw (M10 → 10)"

[*]
 fr: "Ø nominal = Ø de la vis (M10 → 10), pas le Ø de perçage"
 en: "Nominal Ø = screw Ø (M10 → 10), not the drill Ø"

[*]
 fr: "Fraise multi-filets longue : un seul tour"
 en: "Long multi-row cutter: a single turn"

[*]
 fr: "Fraise à 1 filet : hélice sur toute la profondeur"
 en: "Single-row cutter: helix over the whole depth"

[*]
 fr: "Fraise multi-filets courte : tours décalés"
 en: "Short multi-row cutter: shifted turns"

[*]
 fr: "La fraise monte d'un pas à chaque tour, sans s'arrêter"
 en: "The cutter rises one pitch per turn, without stopping"

[*]
 fr: "Toutes les dents coupent ensemble : un tour suffit"
 en: "All rows cut together: one turn is enough"

[*]
 fr: "Un tour, on monte du nombre de filets de la fraise, un tour…"
 en: "One turn, move up by the cutter rows, one turn…"

[*]
 fr: "Entrée et sortie en demi-cercle"
 en: "Semicircle approach and departure"

[*]
 fr: "Départ dehors,"
 en: "Starts outside,"

[*]
 fr: "Départ au centre,"
 en: "Starts at the centre,"

[*]
 fr: "arrivée en douceur"
 en: "smooth arrival"

[*]
 fr: "sur le filet"
 en: "on the thread"

[*]
 fr: "Avance d'entrée :"
 en: "Approach feed:"

[*]
 fr: "vide = avance de fraisage"
 en: "empty = milling feed"

[*]
 fr: "La sortie refait un demi-cercle avant de remonter"
 en: "The exit makes another semicircle before retracting"

[*]
 fr: "sens trigo"
 en: "counterclockwise"

[*]
 fr: "sens horaire"
 en: "clockwise"

[*]
 fr: "monte"
 en: "rises"

[*]
 fr: "descend"
 en: "goes down"

[*]
 fr: "Pas à droite : la fraise part du fond et remonte"
 en: "Right-hand: the cutter starts at the bottom and rises"

[*]
 fr: "Pas à droite : la fraise part du haut et descend au fond"
 en: "Right-hand: the cutter starts at the top and goes down"

[*]
 fr: "Pas à droite / pas à gauche"
 en: "Right-hand / left-hand thread"

[*]
 fr: "à gauche"
 en: "left-hand"

[*]
 fr: "à droite"
 en: "right-hand"

[*]
 fr: "À gauche : même trajectoire, la fraise monte au lieu de descendre (et inversement)"
 en: "Left-hand: same path, the cutter rises instead of going down (and vice versa)"

[*]
 fr: "Chanfrein en tête (filet extérieur)"
 en: "Front chamfer (outside thread)"

[*]
 fr: "décalage"
 en: "offset"

[*]
 fr: "Un tour à cette profondeur, la fraise rentrée du décalage vers la pièce"
 en: "One turn at this depth, the cutter moved in by the offset"

[*]
 fr: "Ø nominal du filetage (M10 → 10), profondeur filetée et pas"
 en: "Nominal thread Ø (M10 → 10), thread depth and pitch"

[*]
 fr: "Ø nominal du filetage (M10 → 10), longueur filetée et pas"
 en: "Nominal thread Ø (M10 → 10), thread length and pitch"

[*]
 fr: "Fraise à plusieurs filets aussi longue que le filetage : un seul tour d'hélice"
 en: "Multi-row cutter as long as the thread: a single helix turn"

[*]
 fr: "Fraise à un filet : une hélice continue sur toute la profondeur"
 en: "Single-row cutter: one continuous helix over the whole depth"

[*]
 fr: "Fraise à un filet : une hélice continue sur toute la longueur"
 en: "Single-row cutter: one continuous helix over the whole length"

[*]
 fr: "Fraise plus courte que le filetage : un tour, on décale du nombre de filets de la fraise, un tour…"
 en: "Cutter shorter than the thread: one turn, shift by the cutter rows, one turn…"

[*]
 fr: "En avalant (conseillé) : G3, la fraise part du fond et remonte (pas à droite)"
 en: "Climb (recommended): G3, the cutter starts at the bottom and rises (right-hand)"

[*]
 fr: "En opposition : G2, la fraise part du haut et descend (pas à droite)"
 en: "Conventional: G2, the cutter starts at the top and goes down (right-hand)"

[*]
 fr: "En avalant (conseillé) : G2, la fraise part du haut et descend (pas à droite)"
 en: "Climb (recommended): G2, the cutter starts at the top and goes down (right-hand)"

[*]
 fr: "En opposition : G3, la fraise part du bas et remonte (pas à droite)"
 en: "Conventional: G3, the cutter starts at the bottom and rises (right-hand)"

[*]
 fr: "Entrée en demi-cercle depuis le centre du trou, sortie de la même façon"
 en: "Semicircle approach from the hole centre, same for the exit"

[*]
 fr: "Entrée en demi-cercle depuis l'extérieur du tenon, sortie de la même façon"
 en: "Semicircle approach from outside the stud, same for the exit"

[*]
 fr: "Pas à gauche : même trajectoire, mais la fraise monte au lieu de descendre (et inversement)"
 en: "Left-hand: same path, but the cutter rises instead of going down (and vice versa)"

[*]
 fr: "Chanfrein en tête : un tour à cette profondeur, fraise rentrée du décalage vers la pièce. 0 = pas de chanfrein"
 en: "Front chamfer: one turn at this depth, cutter moved in by the offset. 0 = no chamfer"

[*]
 fr: "Sélectionner"
 en: "Select"

[*]
 fr: "✓  Sélectionner"
 en: "✓  Select"

[*]
 fr: "Cliquez sur l'outil puis « Sélectionner », ou double-cliquez dessus"
 en: "Click the tool then « Select », or double-click it"

[*]
 fr: "1 = fraise à un seul filet"
 en: "1 = single-row cutter"

[*]
 fr: "Filets fraise"
 en: "Cutter rows"

[*]
 fr: "Un seul tour : la fraise couvre toute la profondeur"
 en: "A single turn: the cutter covers the whole depth"

[*]
 fr: "%1 tours, la fraise remonte de %2 mm entre deux tours"
 en: "%1 turns, the cutter moves up %2 mm between turns"

[*]
 fr: "1 : la fraise fait l'hélice sur toute la profondeur"
 en: "1: the cutter makes the helix over the whole depth"

[*]
 fr: "Fraise aussi longue que le filetage : un seul tour"
 en: "Cutter as long as the thread: a single turn"

[*]
 fr: "Un tour, la fraise remonte de (filets × pas), un tour…"
 en: "One turn, the cutter moves up (rows × pitch), one turn…"

[*]
 fr: "Nombre de filets (dents) sur la hauteur de la fraise. 1 = hélice sur toute la profondeur"
 en: "Number of thread rows on the cutter. 1 = helix over the whole depth"

[*]
 fr: "Nombre de filets (dents) sur la hauteur de la fraise. 1 = hélice sur toute la longueur"
 en: "Number of thread rows on the cutter. 1 = helix over the whole length"

[*]
 fr: "Avance de travail"
 en: "Working feed"

[*]
 fr: "Cercle partiel"
 en: "Partial circle"

[*]
 fr: "Partiel"
 en: "Partial"

[*]
 fr: "Cercle partiel : arc de points, avec un incrément d'angle"
 en: "Partial circle: arc of points with an angle increment"

[*]
 fr: "Cercle partiel  %1 pts"
 en: "Partial circle  %1 pts"

[*]
 fr: "Un filet"
 en: "Single row"

[*]
 fr: "Plusieurs filets"
 en: "Multi-row"

[*]
 fr: "Nombre de filets"
 en: "Number of rows"

[*]
 fr: "filets sur la hauteur de la fraise"
 en: "rows along the cutter"

[*]
 fr: "Angle de la dent (°)"
 en: "Tooth angle (°)"

[*]
 fr: "60 métrique, 55 Whitworth…"
 en: "60 metric, 55 Whitworth…"

[*]
 fr: "Fraise T%1 : %2 filets au pas %3"
 en: "Cutter T%1: %2 rows, pitch %3"

[*]
 fr: "Fraise T%1 : un seul filet"
 en: "Cutter T%1: single row"

[*]
 fr: "Hors ligne (sans CNC12)"
 en: "Offline (no CNC12)"

[*]
 fr: "Mode hors ligne"
 en: "Offline mode"

[*]
 fr: "Pour programmer sans machine : au bureau, ou pour essayer EazyNC."
 en: "To program without a machine: at the office, or to try EazyNC."

[*]
 fr: "Hors ligne : ne pas lancer CNC12 et ne pas s'y connecter"
 en: "Offline: do not start CNC12 and do not connect to it"

[*]
 fr: "Programmation, simulation et G-code restent disponibles. Exécution, mode manuel et table d'outils CNC12 ne sont pas reliés à la machine. Prend effet au prochain démarrage d'EazyNC."
 en: "Programming, simulation and G-code stay available. Run, manual mode and the CNC12 tool table are not linked to the machine. Takes effect the next time EazyNC starts."

[*]
 fr: "CNC12 n'est pas lancé.\n\nLancer CNC12 pour piloter la machine, ou travailler hors ligne (programmation, simulation et G-code seulement) ?"
 en: "CNC12 is not running.\n\nStart CNC12 to drive the machine, or work offline (programming, simulation and G-code only)?"

[*]
 fr: "Lancer CNC12"
 en: "Start CNC12"

[*]
 fr: "Hors ligne"
 en: "Offline"

[*]
 fr: "BRUT DU TENON"
 en: "STUD BLANK"

[*]
 fr: "plus grand que le tenon"
 en: "larger than the stud"

[*]
 fr: "Longueur du brut"
 en: "Blank length"

[*]
 fr: "Largeur du brut"
 en: "Blank width"

[*]
 fr: "Approche latérale (hors du brut)"
 en: "Side approach (outside the blank)"

[*]
 fr: "Longueur du tenon"
 en: "Stud length"

[*]
 fr: "Largeur du tenon"
 en: "Stud width"

[*]
 fr: "Rayon d'angle du tenon"
 en: "Stud corner radius"

[*]
 fr: "Long. tenon"
 en: "Stud length"

[*]
 fr: "Larg. tenon"
 en: "Stud width"

[*]
 fr: "PM tenon"
 en: "PM stud"

[*]
 fr: "tenon"
 en: "stud"

[*]
 fr: "hachuré = matière enlevée  —  gris = tenon"
 en: "hatched = material removed  —  grey = stud"

[*]
 fr: "Cotes du brut"
 en: "Blank dimensions"

[*]
 fr: "Usinage du tenon"
 en: "Stud machining"

[*]
 fr: "Tenon : longueur, largeur, rayon"
 en: "Stud: length, width, radius"

[*]
 fr: "longueur du brut"
 en: "blank length"

[*]
 fr: "larg. brut"
 en: "blank width"

[*]
 fr: "Brut centré sur le tenon : la matière hachurée est enlevée"
 en: "Blank centred on the stud: the hatched material is removed"

[*]
 fr: "L'outil descend hors du brut, puis tourne autour du tenon"
 en: "The tool plunges outside the blank, then goes round the stud"

[*]
 fr: "Tours de l'extérieur vers le tenon, puis finition du flanc"
 en: "Laps from the outside in to the stud, then side finishing"

[*]
 fr: "Cotes du tenon fini, point de référence et angle comme la poche"
 en: "Finished stud size, reference point and angle like the pocket"

[*]
 fr: "Longueur, largeur et rayon d'angle du tenon fini. Point de référence et angle comme la poche"
 en: "Length, width and corner radius of the finished stud. Reference point and angle like the pocket"

[*]
 fr: "Longueur et largeur du brut, centré sur le tenon : la matière autour est enlevée"
 en: "Length and width of the blank, centred on the stud: the material around it is removed"

[*]
 fr: "Distance entre l'outil et le brut quand il descend : la descente se fait hors matière (mm)"
 en: "Distance between the tool and the blank when it plunges: the plunge is outside the material (mm)"

[*]
 fr: "Tours de l'extérieur vers le tenon, puis un tour de finition au profil fini"
 en: "Laps from the outside in to the stud, then one finishing lap on the final profile"

[*]
 fr: "5 = centre du tenon sur X/Y\n7 9 1 3 = un coin"
 en: "5 = stud centre on X/Y\n7 9 1 3 = a corner"

[*]
 fr: "5 = centre de la poche sur X/Y\n7 9 1 3 = un coin"
 en: "5 = pocket centre on X/Y\n7 9 1 3 = a corner"

[*]
 fr: "Angles du tenon"
 en: "Stud corners"

[*]
 fr: "Chanfrein"
 en: "Chamfer"

[*]
 fr: "Position d'approche"
 en: "Approach position"

[*]
 fr: "la fraise descend hors du brut\nà cet endroit, puis tourne\nautour du tenon"
 en: "the cutter plunges outside the blank\nhere, then goes round\nthe stud"

[*]
 fr: "Chanfrein des angles (côté)"
 en: "Corner chamfer (side)"

[*]
 fr: "Angles"
 en: "Corners"

[*]
 fr: "Journal de diagnostic"
 en: "Diagnostic log"

[*]
 fr: "Pour nous aider à comprendre un problème chez vous (fenêtres, jog, vitesses)."
 en: "To help us understand a problem on your machine (windows, jog, speeds)."

[*]
 fr: "Noter en détail dans le journal : fenêtres au premier plan, boutons du pupitre, vitesses mesurées"
 en: "Log in detail: foreground windows, control panel buttons, measured speeds"

[*]
 fr: "Lecture seule : rien n'est envoyé à CNC12. Le journal est dans le dossier « journaux » à côté d'EazyNC.exe : envoyez-le avec votre rapport."
 en: "Read only: nothing is sent to CNC12. The log is in the « journaux » folder next to EazyNC.exe: send it with your report."

[*]
 fr: "Changement d'outil M6 (palpeur d'outil, sans changeur)"
 en: "M6 tool change (tool touch-off probe, no tool changer)"

[*]
 fr: "Pour les machines avec un palpeur d'outil fixe (entrée et vitesses réglées dans le Wizard de CNC12) et sans changeur d'outil. Au M6 : arrêt broche et arrosage, la machine va à la position de changement, vous mettez l'outil, Cycle Start, l'outil est palpé et sa longueur est enregistrée dans la table d'outils de CNC12. Les fraises sans coupe au centre (cochées dans le Tableau outils) sont palpées décalées, sur une dent."
 en: "For machines with a fixed tool touch-off probe (input and speeds set up in the CNC12 Wizard) and no tool changer. On M6: spindle and coolant stop, the machine goes to the tool change position, you put the tool in, Cycle Start, the tool is probed and its length is stored in the CNC12 tool table. Cutters that do not cut at the center (ticked in the Tool table) are probed offset, on a tooth."

[*]
 fr: "Z de changement, machine (G53)"
 en: "Tool change Z, machine (G53)"

[*]
 fr: "X machine (G53)"
 en: "Machine X (G53)"

[*]
 fr: "Y machine (G53)"
 en: "Machine Y (G53)"

[*]
 fr: "Prendre X Y Z\nposition actuelle"
 en: "Take X Y Z\ncurrent position"

[*]
 fr: "Amenez la machine à l'endroit où vous changez l'outil, puis appuyez : X, Y et Z machine sont mémorisés"
 en: "Move the machine to where you change the tool, then press: machine X, Y and Z are stored"

[*]
 fr: "Demander si le même outil a déjà été palpé (garder sa longueur ou palper à nouveau)"
 en: "Ask when the same tool was already probed (keep its length or probe again)"

[*]
 fr: "Installer la macro M6"
 en: "Install the M6 macro"

[*]
 fr: "Remettre la macro d'origine"
 en: "Restore the original macro"

[*]
 fr: "Z remonte toujours en haut (Z0 machine) avant d'aller en X Y, puis descend au Z de changement (0 = reste en haut). Pour le palpage : Z remonte en haut, X Y vont au palpeur, Z descend au Z de départ (0 = part d'en haut), puis l'outil descend jusqu'au contact. La position du palpeur se règle ici ; l'entrée du palpeur et les vitesses de palpage restent celles du Wizard. Les messages de la macro sont dans la langue d'EazySmartNC au moment de l'installation."
 en: "Z always goes up to the top (machine Z0) before moving in X Y, then down to the tool change Z (0 = stays at the top). For probing: Z goes up, X Y go to the probe, Z goes down to the start Z (0 = starts from the top), then the tool moves down until contact. The probe position is set here; the probe input and probing speeds stay those of the Wizard. The macro messages are in the EazySmartNC language at installation time."

[*]
 fr: "CNC12 introuvable (%1)."
 en: "CNC12 not found (%1)."

[*]
 fr: "Macro M6 d'EazySmartNC installée dans %1."
 en: "EazySmartNC M6 macro installed in %1."

[*]
 fr: "Macro M6 d'EazySmartNC non installée : CNC12 garde son mfunc6.mac."
 en: "EazySmartNC M6 macro not installed: CNC12 keeps its mfunc6.mac."

[*]
 fr: "CNC12 introuvable (%1) : macro M6 non écrite."
 en: "CNC12 not found (%1): M6 macro not written."

[*]
 fr: "Impossible d'écrire %1."
 en: "Cannot write %1."

[*]
 fr: "Changement d'outil M6"
 en: "M6 tool change"

[*]
 fr: "Écrire la macro M6 d'EazySmartNC dans %1 ?\n\nLe mfunc6.mac en place est gardé dans mfunc6_avant_eazync.mac (la première fois). Vérifiez que le palpeur d'outil est réglé dans le Wizard de CNC12, et faites le premier essai avec la main sur l'arrêt d'urgence."
 en: "Write the EazySmartNC M6 macro in %1?\n\nThe current mfunc6.mac is kept in mfunc6_avant_eazync.mac (the first time). Check that the tool probe is set up in the CNC12 Wizard, and do the first test with your hand on the emergency stop."

[*]
 fr: "Remettre le mfunc6.mac d'avant EazySmartNC ?"
 en: "Restore the mfunc6.mac from before EazySmartNC?"

[*]
 fr: "Palpeur d'outil"
 en: "Tool probe"

[*]
 fr: "X du palpeur, machine (G53)"
 en: "Probe X, machine (G53)"

[*]
 fr: "Y du palpeur, machine (G53)"
 en: "Probe Y, machine (G53)"

[*]
 fr: "Z de départ du palpage, machine (G53)"
 en: "Probing start Z, machine (G53)"

[*]
 fr: "Amenez la broche (avec un outil) juste au-dessus du centre du palpeur, un peu plus haut que l'outil le plus long, puis appuyez"
 en: "Bring the spindle (with a tool) just above the center of the probe, a bit higher than the longest tool, then press"

[*]
 fr: "Réglez d'abord la position du palpeur d'outil (X et Y) : macro M6 non écrite."
 en: "Set the tool probe position (X and Y) first: M6 macro not written."

[*]
 fr: "Position de changement"
 en: "Tool change position"

[*]
 fr: "Ligne %1 : F%2 plus grand que la vitesse maxi de la machine (%3)"
 en: "Line %1: F%2 is higher than the machine max rate (%3)"

[*]
 fr: "… et %1 autre(s) ligne(s) trop rapide(s)"
 en: "… and %1 other line(s) too fast"

[*]
 fr: "   (automatique)"
 en: "   (automatic)"

[*]
 fr: "%1 : le PLC EazySmartNC (fait pour Acorn fraisage ou Router) n'est pas proposé."
 en: "%1: the EazySmartNC PLC (made for the Acorn mill or router) is not offered."

[*]
 fr: "%1 trouvé."
 en: "%1 found."

[*]
 fr: "Aucun CNC12 dans ce dossier."
 en: "No CNC12 in this folder."

[*]
 fr: "Aucun programme CNC12 (cncm.exe, cncr.exe ou cnct.exe) dans ce dossier.\n\nLe garder quand même ?"
 en: "No CNC12 program (cncm.exe, cncr.exe or cnct.exe) in this folder.\n\nKeep it anyway?"

[*]
 fr: "Automatique : le CNC12 qui tourne, sinon C:\\cncm (fraisage), C:\\cncr (Router) ou C:\\cnct (tour)."
 en: "Automatic: the running CNC12, otherwise C:\\cncm (mill), C:\\cncr (Router) or C:\\cnct (lathe)."

[*]
 fr: "Automatique"
 en: "Automatic"

[*]
 fr: "CNC12 (Acorn fraisage ou Router) introuvable dans %1."
 en: "CNC12 (Acorn mill or router) not found in %1."

[*]
 fr: "CNC12 (Acorn fraisage ou Router) n'est pas trouvé dans %1 : installation impossible ici."
 en: "CNC12 (Acorn mill or router) is not found in %1: cannot install here."

[*]
 fr: "Dossier de CNC12"
 en: "CNC12 folder"

[*]
 fr: "Parcourir…"
 en: "Browse…"

[*]
 fr: "Prend effet au prochain démarrage d'EazyNC (en cours : %1)."
 en: "Takes effect at the next EazyNC start (current: %1)."

[*]
 fr: "Quitter"
 en: "Quit"

[*]
 fr: "CNC12 introuvable (%1) : park.mac non écrit."
 en: "CNC12 not found (%1): park.mac not written."

[*]
 fr: "inconnue (%1 introuvable)"
 en: "unknown (%1 not found)"

[*]
 fr: "Le PLC EazySmartNC est le PLC d'origine de votre Acorn (fraisage ou Router) avec un bloc EazySmartNC en plus. Votre câblage (Wizard : arrêt d'urgence, fins de course, broche…) est gardé, et votre PLC actuel est sauvegardé avant. Cochez les fonctions que vous voulez : une fonction décochée reste éteinte, CNC12 garde alors son fonctionnement d'origine. Les cases se changent plus tard dans Configuration > CNC12."
 en: "The EazySmartNC PLC is the original PLC of your Acorn (mill or router) with an extra EazySmartNC block. Your wiring (Wizard: E-stop, limit switches, spindle…) is kept, and your current PLC is backed up first. Tick the functions you want: an unticked function stays off and CNC12 keeps its original behaviour. The boxes can be changed later in Configuration > CNC12."

[*]
 fr: "%1 détecté (%2) : le PLC EazySmartNC est fait pour le PLC Acorn fraisage ou Router, il n'est pas proposé ici. Le jog et la manivelle restent ceux de CNC12."
 en: "%1 detected (%2): the EazySmartNC PLC is made for the Acorn mill or router PLC, it is not offered here. Jog and handwheel stay those of CNC12."

[*]
 fr: "PLC EazySmartNC"
 en: "EazySmartNC PLC"

[*]
 fr: "Le PLC EazySmartNC est nécessaire pour piloter la machine"
 en: "The EazySmartNC PLC is required to drive the machine"

[*]
 fr: "PLC EazySmartNC : fonctions et installation"
 en: "EazySmartNC PLC: functions and installation"

[*]
 fr: "Pourquoi : avec le PLC d'origine, un Départ cycle de la manivelle, du pupitre ou du VCP de CNC12 lance le programme chargé dans CNC12, même quand EazySmartNC est sur la page MDI ou Manuel. Le PLC EazySmartNC le bloque. Sans lui, EazySmartNC ne pilote pas la machine : il reste possible de travailler hors ligne (programmation, simulation, G-code)."
 en: "Why: with the original PLC, a Cycle Start from the handwheel, the pendant or the CNC12 VCP runs the program loaded in CNC12, even when EazySmartNC is on the MDI or Manual page. The EazySmartNC PLC blocks this. Without it, EazySmartNC does not drive the machine: you can still work offline (programming, simulation, G-code)."

[*]
 fr: "Jog par le PLC et manivelle en 3D ROT"
 en: "PLC jog and handwheel in 3D ROT"

[*]
 fr: "Trois avances ×1 / ×10 / ×100 prises dans la config CNC12 (tortue = ×1, lièvre = ×100). Avec une rotation de pièce (3D ROT), le jog et la manivelle suivent les axes de la pièce."
 en: "Three rates ×1 / ×10 / ×100 taken from the CNC12 config (turtle = ×1, rabbit = ×100). With a part rotation (3D ROT), jog and handwheel follow the part axes."

[*]
 fr: "Départ cycle protégé"
 en: "Protected Cycle Start"

[*]
 fr: "Le Départ cycle (manivelle, clavier, VCP de CNC12) ne lance le programme que depuis la page Exécution. Ailleurs, il fait ce que ferait le Départ de la page (ligne MDI, message de changement d'outil…). EazySmartNC fermé : CNC12 redevient normal. Toujours en marche."
 en: "Cycle Start (handwheel, keyboard, CNC12 VCP) runs the program only from the Execution page. Elsewhere it does what the page's Start would do (MDI line, tool change message…). With EazySmartNC closed, CNC12 is back to normal. Always on."

[*]
 fr: "Stop de la manivelle pendant un programme : pause et choix"
 en: "Handwheel Stop during a program: pause and choice"

[*]
 fr: "Le Stop de la manivelle, du clavier ou du pupitre fait d'abord une pause ; EazySmartNC propose Stop interne (reprise possible) ou Dégagement manuel. Un 2e Stop = arrêt."
 en: "The Stop of the handwheel, keyboard or pendant first pauses; EazySmartNC offers internal Stop (restart possible) or manual retract. A 2nd Stop = stop."

[*]
 fr: "Broche gardée en route après une ligne MDI"
 en: "Spindle kept running after an MDI line"

[*]
 fr: "Un M3 / M4 en MDI garde la broche en route après la ligne (CNC12 la couperait). Coupée par M5, Arrêt broche, Stop ou arrêt d'urgence."
 en: "An M3 / M4 in MDI keeps the spindle running after the line (CNC12 would stop it). Stopped by M5, Spindle stop, Stop or E-stop."

[*]
 fr: "Dossier « plc » introuvable à côté d'EazySmartNC : installation impossible."
 en: "“plc” folder not found next to EazySmartNC: cannot install."

[*]
 fr: "Le PLC EazySmartNC est déjà installé. Réinstaller seulement après un nouveau Wizard ou une nouvelle version d'EazySmartNC."
 en: "The EazySmartNC PLC is already installed. Reinstall only after a new Wizard or a new EazySmartNC version."

[*]
 fr: "Le PLC d'origine est en place. Pour installer : CNC12 fermé, puis coupure de la carte Acorn 30 s quand l'installeur le demande."
 en: "The original PLC is in place. To install: CNC12 closed, then power the Acorn board off for 30 s when the installer asks."

[*]
 fr: "Réinstaller le PLC"
 en: "Reinstall the PLC"

[*]
 fr: "Installer le PLC"
 en: "Install the PLC"

[*]
 fr: "CNC12 est ouvert. Fermez CNC12, puis cliquez à nouveau sur « Installer le PLC »."
 en: "CNC12 is open. Close CNC12, then click “Install the PLC” again."

[*]
 fr: "CNC12 est ouvert. Fermez CNC12 (EazySmartNC peut rester ouvert), puis revenez ici : Configuration > CNC12 > PLC EazySmartNC. Vos choix sont enregistrés."
 en: "CNC12 is open. Close CNC12 (EazySmartNC can stay open), then come back here: Configuration > CNC12 > EazySmartNC PLC. Your choices are saved."

[*]
 fr: "L'installeur n'a pas pu être lancé :\n%1\nLancez-le à la main (double-clic)."
 en: "The installer could not be started:\n%1\nRun it by hand (double-click)."

[*]
 fr: "L'installeur est lancé dans une fenêtre noire. Suivez-la : quand elle devient verte, coupez la carte Acorn, attendez la fin du compteur (30 s) et remettez la carte.\n\nEazySmartNC va se fermer. Relancez-le ensuite : il lancera CNC12."
 en: "The installer is running in a black window. Follow it: when it turns green, power the Acorn board off, wait for the countdown (30 s) and power it back on.\n\nEazySmartNC will now close. Start it again afterwards: it will start CNC12."

[*]
 fr: "Installé : PLC complet (avec le jog 3D ROT)."
 en: "Installed: full PLC (with 3D ROT jog)."

[*]
 fr: "Installé : PLC sécurité (sans le jog 3D ROT)."
 en: "Installed: safety PLC (without 3D ROT jog)."

[*]
 fr: "Coché : « Installer » met le PLC complet ; décoché : le PLC sécurité seul (Départ protégé, broche MDI, Stop)."
 en: "Ticked: “Install” puts the full PLC; unticked: the safety PLC only (protected Cycle Start, MDI spindle, Stop)."

[*]
 fr: "Le PLC EazySmartNC complet (avec le jog 3D ROT) est installé. Réinstaller seulement après un nouveau Wizard, une nouvelle version d'EazySmartNC, ou pour changer de PLC."
 en: "The full EazySmartNC PLC (with 3D ROT jog) is installed. Reinstall only after a new Wizard, a new EazySmartNC version, or to change PLC."

[*]
 fr: "Le PLC EazySmartNC sécurité est installé (sans le jog 3D ROT). Pour le jog 3D ROT : cocher la case, puis Réinstaller."
 en: "The EazySmartNC safety PLC is installed (without 3D ROT jog). For the 3D ROT jog: tick the box, then Reinstall."

[*]
 fr: "Le fichier ne s'ouvre pas."
 en: "The file cannot be opened."

[*]
 fr: "Ce fichier n'est pas un report CNC12 (zip fait par CNC12 : Utility > Create Report)."
 en: "This file is not a CNC12 report (zip made by CNC12: Utility > Create Report)."

[*]
 fr: "Impossible de créer le dossier %1."
 en: "Cannot create the folder %1."

[*]
 fr: "Impossible de copier le report dans %1."
 en: "Cannot copy the report into %1."

[*]
 fr: "Veuillez fournir le report d'origine de votre machine pour pouvoir utiliser les fonctions machine du logiciel."
 en: "Please provide your machine's original report to use the machine functions of the software."

[*]
 fr: "Avant de toucher à votre machine (PLC EazySmartNC), EazySmartNC garde une sauvegarde de départ : votre report CNC12 et une copie des fichiers de CNC12, dans le dossier « Sauvegarde machine ».\n\nPour faire le report : CNC12 > Utility > Create Report. CNC12 en garde aussi un par semaine dans son dossier « reportbackup ».\n\nSans report, EazySmartNC marche seulement hors ligne (programmation, simulation, G-code)."
 en: "Before touching your machine (EazySmartNC PLC), EazySmartNC keeps a starting backup: your CNC12 report and a copy of the CNC12 files, in the “Sauvegarde machine” folder.\n\nTo make the report: CNC12 > Utility > Create Report. CNC12 also keeps one per week in its “reportbackup” folder.\n\nWithout a report, EazySmartNC works offline only (programming, simulation, G-code)."

[*]
 fr: "Choisir le report…"
 en: "Choose the report…"

[*]
 fr: "Report d'origine de la machine"
 en: "Machine's original report"

[*]
 fr: "Report CNC12 (*.zip)"
 en: "CNC12 report (*.zip)"

[*]
 fr: "Report sauvegardé dans :\n%1"
 en: "Report saved in:\n%1"

[*]
 fr: "Installation du PLC EazySmartNC"
 en: "EazySmartNC PLC installation"

[*]
 fr: "<b>Machine à l'arrêt, arrêt d'urgence enfoncé.</b> La carte Acorn reste allumée pour l'instant. Rien ne bougera pendant l'installation."
 en: "<b>Machine stopped, E-stop pressed.</b> The Acorn board stays powered for now. Nothing will move during the installation."

[*]
 fr: "Ce que l'installation va faire : garder une copie de votre PLC actuel, fabriquer le PLC EazySmartNC avec le câblage de VOTRE Wizard (arrêt d'urgence, fins de course, broche…), le vérifier, puis le mettre en place. Si quelque chose ne va pas, rien n'est changé."
 en: "What the installation will do: keep a copy of your current PLC, build the EazySmartNC PLC with YOUR Wizard wiring (E-stop, limit switches, spindle…), check it, then put it in place. If anything goes wrong, nothing is changed."

[*]
 fr: "✔ PLC d'origine de CNC12 v5.42.10."
 en: "✔ Stock CNC12 v5.42.10 PLC."

[*]
 fr: "⚠ Votre PLC n'est pas celui de CNC12 v5.42.10 d'origine (autre version de CNC12, ou PLC déjà modifié). Votre câblage du Wizard est gardé, mais des modifications faites à la main en dehors du Wizard seraient perdues."
 en: "⚠ Your PLC is not the stock CNC12 v5.42.10 one (another CNC12 version, or PLC already modified). Your Wizard wiring is kept, but changes made by hand outside the Wizard would be lost."

[*]
 fr: "ℹ Un PLC EazySmartNC est déjà en place : il sera remplacé."
 en: "ℹ An EazySmartNC PLC is already in place: it will be replaced."

[*]
 fr: "ℹ La macro M6 (mfunc6.mac) est celle d'EazySmartNC."
 en: "ℹ The M6 macro (mfunc6.mac) is EazySmartNC's."

[*]
 fr: "ℹ park.mac est celui d'EazySmartNC (Position repos)."
 en: "ℹ park.mac is EazySmartNC's (Park position)."

[*]
 fr: "⚠ Pas de report d'origine sauvegardé."
 en: "⚠ No original report saved."

[*]
 fr: "J'ai compris, je continue quand même"
 en: "I understand, continue anyway"

[*]
 fr: "<b>Fermez CNC12.</b> La carte Acorn reste allumée."
 en: "<b>Close CNC12.</b> The Acorn board stays powered."

[*]
 fr: "Le PLC ne peut pas être changé pendant que CNC12 tourne. EazySmartNC peut rester ouvert."
 en: "The PLC cannot be changed while CNC12 is running. EazySmartNC can stay open."

[*]
 fr: "Fermer CNC12"
 en: "Close CNC12"

[*]
 fr: "<b>Installation en cours…</b> Ne touchez pas à la carte."
 en: "<b>Installing…</b> Do not touch the board."

[*]
 fr: "<b>Coupez l'alimentation de la carte Acorn.</b>"
 en: "<b>Power off the Acorn board.</b>"

[*]
 fr: "La carte charge son PLC à la mise sous tension : il faut la couper complètement (pas seulement l'arrêt d'urgence), puis attendre 30 secondes. Appuyez sur le bouton quand la carte est coupée."
 en: "The board loads its PLC at power-up: power it off completely (not just the E-stop), then wait 30 seconds. Press the button when the board is off."

[*]
 fr: "La carte est coupée : démarrer les 30 s"
 en: "The board is off: start the 30 s"

[*]
 fr: "Attendez : %1 s"
 en: "Wait: %1 s"

[*]
 fr: "C'est bon : passez à l'étape suivante."
 en: "Done: go to the next step."

[*]
 fr: "<b>Rallumez la carte Acorn.</b>"
 en: "<b>Power the Acorn board back on.</b>"

[*]
 fr: "Attendez une dizaine de secondes que ses voyants soient fixes, puis appuyez sur Suivant. Ne lancez pas encore CNC12."
 en: "Wait about ten seconds for its LEDs to be steady, then press Next. Do not start CNC12 yet."

[*]
 fr: "<b>Le PLC EazySmartNC complet est installé.</b>"
 en: "<b>The full EazySmartNC PLC is installed.</b>"

[*]
 fr: "<b>Le PLC EazySmartNC sécurité est installé.</b>"
 en: "<b>The EazySmartNC safety PLC is installed.</b>"

[*]
 fr: "Vous pouvez maintenant lancer CNC12 avec EazySmartNC. Au premier essai, gardez la main sur l'arrêt d'urgence.<br><br>Pour revenir au PLC d'avant : REMETTRE_PLC_ORIGINE.bat dans le dossier plc d'EazySmartNC (CNC12 fermé), puis couper la carte 30 s."
 en: "You can now start CNC12 with EazySmartNC. On the first try, keep your hand on the E-stop.<br><br>To go back to the previous PLC: REMETTRE_PLC_ORIGINE.bat in EazySmartNC's plc folder (CNC12 closed), then power the board off for 30 s."

[*]
 fr: "Suivant"
 en: "Next"

[*]
 fr: "<span style='color:#b3261e'>CNC12 est encore ouvert.</span>"
 en: "<span style='color:#b3261e'>CNC12 is still open.</span>"

[*]
 fr: "<span style='color:#2f6b4f'>✔ CNC12 est fermé.</span>"
 en: "<span style='color:#2f6b4f'>✔ CNC12 is closed.</span>"

[*]
 fr: "Terminer"
 en: "Finish"

[*]
 fr: "<span style='color:#b3261e'><b>Échec : rien n'a été changé.</b></span> %1"
 en: "<span style='color:#b3261e'><b>Failed: nothing was changed.</b></span> %1"

[*]
 fr: "%1 introuvable dans %2."
 en: "%1 not found in %2."

[*]
 fr: "Modèle du PLC introuvable : %1"
 en: "PLC template not found: %1"

[*]
 fr: "CNC12 est ouvert."
 en: "CNC12 is open."

[*]
 fr: "PLC en place sauvegardé dans %1"
 en: "Current PLC backed up in %1"

[*]
 fr: "Sauvegarde déjà faite : %1"
 en: "Backup already done: %1"

[*]
 fr: "Le câblage de votre Wizard n'a pas pu être repris."
 en: "Your Wizard wiring could not be taken over."

[*]
 fr: "La compilation du PLC a échoué (journal : %1)."
 en: "PLC compilation failed (log: %1)."

[*]
 fr: "Compilation réussie."
 en: "Compilation successful."

[*]
 fr: "mpu.plc n'a pas pu être remplacé (ancien PLC remis)."
 en: "mpu.plc could not be replaced (previous PLC put back)."

[*]
 fr: "Le PLC EazySmartNC n'est pas reconnu après la compilation."
 en: "The EazySmartNC PLC is not recognised after compilation."

[*]
 fr: "<span style='color:#2f6b4f'><b>✔ PLC installé.</b></span> Passez à l'étape suivante."
 en: "<span style='color:#2f6b4f'><b>✔ PLC installed.</b></span> Go to the next step."

[*]
 fr: "1/6  Préparation"
 en: "1/6  Preparation"

[*]
 fr: "2/6  Fermer CNC12"
 en: "2/6  Close CNC12"

[*]
 fr: "3/6  Installation"
 en: "3/6  Installation"

[*]
 fr: "4/6  Couper la carte"
 en: "4/6  Power the board off"

[*]
 fr: "5/6  Rallumer la carte"
 en: "5/6  Power the board on"

[*]
 fr: "6/6  Terminé"
 en: "6/6  Done"

[*]
 fr: "ℹ Pour information : la macro M6 d'EazySmartNC est en place (installée avant, dans Configuration > Programmes). L'installation du PLC n'y touche pas."
 en: "ℹ For information: the EazySmartNC M6 macro is in place (installed earlier, in Configuration > Programs). The PLC installation does not touch it."

[*]
 fr: "ℹ Pour information : la Position repos d'EazySmartNC (park.mac) est en place. L'installation du PLC n'y touche pas."
 en: "ℹ For information: the EazySmartNC Park position (park.mac) is in place. The PLC installation does not touch it."

[*]
 fr: "Attendez une dizaine de secondes que ses voyants soient fixes, puis appuyez sur Suivant. Ne lancez pas CNC12 vous-même : c'est EazySmartNC qui le lance."
 en: "Wait about ten seconds for its LEDs to be steady, then press Next. Do not start CNC12 yourself: EazySmartNC starts it."

[*]
 fr: "Appuyez sur Terminer : EazySmartNC continue son démarrage et lance CNC12 (ne lancez pas CNC12 vous-même)."
 en: "Press Finish: EazySmartNC carries on starting and starts CNC12 (do not start CNC12 yourself)."

[*]
 fr: "Appuyez sur Terminer : EazySmartNC se ferme. Relancez ensuite EazySmartNC : c'est lui qui lance CNC12 (ne lancez pas CNC12 vous-même)."
 en: "Press Finish: EazySmartNC closes. Then start EazySmartNC again: it starts CNC12 (do not start CNC12 yourself)."

[*]
 fr: "Au premier essai, gardez la main sur l'arrêt d'urgence.<br><br>Pour revenir au PLC d'avant : REMETTRE_PLC_ORIGINE.bat dans le dossier plc d'EazySmartNC (CNC12 fermé), puis couper la carte 30 s."
 en: "On the first try, keep your hand on the E-stop.<br><br>To go back to the previous PLC: REMETTRE_PLC_ORIGINE.bat in EazySmartNC's plc folder (CNC12 closed), then power the board off for 30 s."

[*]
 fr: "Travailler avec la machine (EazySmartNC lance CNC12 lui-même), ou hors ligne (programmation, simulation et G-code seulement) ?"
 en: "Work with the machine (EazySmartNC starts CNC12 itself), or offline (programming, simulation and G-code only)?"

[*]
 fr: "Avec la machine"
 en: "With the machine"

[*]
 fr: "Installer pour la touche PARK de CNC12"
 en: "Install for the CNC12 PARK key"

[*]
 fr: "Remettre le park.mac d'avant"
 en: "Restore the previous park.mac"

[*]
 fr: "Pas de park.mac d'avant EazySmartNC à remettre."
 en: "No park.mac from before EazySmartNC to restore."

[*]
 fr: "Remettre le park.mac d'avant EazySmartNC ?"
 en: "Restore the park.mac from before EazySmartNC?"

[*]
 fr: "Écrire park.mac (touche PARK de CNC12) avec cette Position repos ?\n\nLe park.mac en place est gardé dans park_avant_eazync.mac (la première fois). Pour que la touche PARK l'utilise : paramètre 413 sur 1 dans CNC12."
 en: "Write park.mac (CNC12 PARK key) with this Park position?\n\nThe current park.mac is kept in park_avant_eazync.mac (the first time). For the PARK key to use it: parameter 413 set to 1 in CNC12."

[*]
 fr: "Z remonte toujours en premier, tout en haut (Z0 machine), puis X et Y ensemble, en rapide. La softkey « Position repos » du Mode manuel fait ce mouvement, sans toucher à CNC12.\nTouche PARK de CNC12 : si vous avez déjà votre park.mac, EazySmartNC n'y touche pas. Pour utiliser celui d'EazySmartNC : bouton « Installer pour la touche PARK de CNC12 », puis dans CNC12, paramètres machine, mettez le paramètre 413 sur 1."
 en: "Z always goes up first, to the top (machine Z0), then X and Y together, in rapid. The Manual mode “Park position” softkey makes this move, without touching CNC12.\nCNC12 PARK key: if you already have your own park.mac, EazySmartNC leaves it alone. To use EazySmartNC's: “Install for the CNC12 PARK key” button, then in CNC12, machine parameters, set parameter 413 to 1."

[*]
 fr: "Fraisage (Mill)"
 en: "Mill"

[*]
 fr: "Deux CNC12 sont installés sur ce PC. Lequel pilote votre machine ?"
 en: "Two CNC12 are installed on this PC. Which one drives your machine?"

[*]
 fr: "Le choix se change plus tard dans Configuration > Liaison CNC12 > Dossier de CNC12."
 en: "The choice can be changed later in Configuration > CNC12 link > CNC12 folder."

[*]
 fr: "✔ CNC12 : %1 (%2)."
 en: "✔ CNC12: %1 (%2)."

[*]
 fr: "CNC12 fraisage"
 en: "CNC12 Mill"

[*]
 fr: "Ce report vient de %1, mais EazySmartNC est réglé sur %2 (%3). Donnez le report de %2."
 en: "This report comes from %1, but EazySmartNC is set to %2 (%3). Give the %2 report."

[*]
 fr: "Reprise : aborder la position"
 en: "Restart: approach the position"

[*]
 fr: "Avance d'abordage X Y"
 en: "X Y approach feed"

[*]
 fr: "Après un Dégagement manuel, approchez vous-même l'outil au plus près (jog, manivelle), puis « Aborder la position » finit le trajet lentement : X et Y à cette avance, Z au jog lent de la machine (config CNC12). Si l'outil est plus bas que le point d'arrêt, Z remonte d'abord. Pas de rapide."
 en: "After a Manual retract, bring the tool as close as you can yourself (jog, handwheel), then “Approach the position” finishes the move slowly: X and Y at this feed, Z at the machine's slow jog (CNC12 config). If the tool is lower than the stop point, Z goes up first. No rapid."

# ═══ Reprise par CNC12 (29/12/2026) ═══

[*]
 fr: "▶  CONTINUER\nL'USINAGE"
 en: "▶  CONTINUE\nMACHINING"

[*]
 fr: "⚠  DÉGAGEMENT MANUEL\nTOOL CHECK · Z monte tout droit"
 en: "⚠  MANUAL RETRACT\nTOOL CHECK · Z goes straight up"

[*]
 fr: "■  STOP\nINTERNE"
 en: "■  INTERNAL\nSTOP"

[*]
 fr: "▶  REPRENDRE LE CYCLE%1\n1/2 : chercher la ligne"
 en: "▶  RESTART THE CYCLE%1\n1/2: find the line"

[*]
 fr: "▶  REPRENDRE LE CYCLE%1\n2/2 : revenir et usiner"
 en: "▶  RESTART THE CYCLE%1\n2/2: return and machine"

[*]
 fr: "Programme en pause : les choix (Continuer, Dégagement manuel, Reprendre le cycle, Stop interne) sont dans les softkeys de la page Exécution"
 en: "Program paused: the choices (Continue, Manual retract, Restart the cycle, Internal stop) are in the softkeys of the Execution page"

[*]
 fr: "TOOL CHECK : Z remonte tout droit — attention rainure en T, gorge, filetage. Dégage à la main, puis REPRENDRE LE CYCLE (ou Départ)"
 en: "TOOL CHECK: Z goes straight up — watch out for T-slots, grooves, threads. Move the tool away by hand, then RESTART THE CYCLE (or Cycle Start)"

[*]
 fr: "EazyNC : CNC12 cherche la ligne %1 — REPRENDRE LE CYCLE (ou Départ) encore une fois pour revenir au point et usiner"
 en: "EazyNC: CNC12 is finding line %1 — RESTART THE CYCLE (or Cycle Start) once more to return to the point and machine"

[*]
 fr: "EazyNC : CNC12 revient au début de la ligne %1 et reprend l'usinage"
 en: "EazyNC: CNC12 returns to the start of line %1 and resumes machining"

[*]
 fr: "EazyNC : stop interne — programme arrêté"
 en: "EazyNC: internal stop — program stopped"

[*]
 fr: "EazyNC : stop — programme en pause, broche arrêtée. Continuer l'usinage (ou Départ cycle), Dégagement manuel ou Stop interne"
 en: "EazyNC: stop — program paused, spindle stopped. Continue machining (or Cycle Start), Manual retract or Internal stop"

[*]
 fr: "REPRENDRE LE CYCLE (CNC12)"
 en: "RESTART THE CYCLE (CNC12)"

[*]
 fr: "ABORDER LA POSITION"
 en: "APPROACH THE POSITION"

[*]
 fr: "Retour au début de la ligne %1%2"
 en: "Return to the start of line %1%2"

[*]
 fr: " (position approximative)"
 en: " (approximate position)"

[*]
 fr: "reste"
 en: "to go"

[*]
 fr: "Dégage à la main (jog, manivelle), puis REPRENDRE LE CYCLE ou Départ : CNC12 cherche la ligne"
 en: "Move the tool away by hand (jog, handwheel), then RESTART THE CYCLE or Cycle Start: CNC12 finds the line"

[*]
 fr: "REPRENDRE LE CYCLE ou Départ : CNC12 revient (X et Y ensemble), remet la broche et repart"
 en: "RESTART THE CYCLE or Cycle Start: CNC12 returns (X and Y together), restarts the spindle and carries on"

[*]
 fr: "EazyNC : dégagement manuel (TOOL CHECK) — CNC12 monte Z et passe en reprise. Dégage à la main, puis REPRENDRE LE CYCLE (ou Départ)"
 en: "EazyNC: manual retract (TOOL CHECK) — CNC12 lifts Z and goes into restart. Move the tool away by hand, then RESTART THE CYCLE (or Cycle Start)"

[*]
 fr: "Programme terminé : %1"
 en: "Program finished: %1"

[*]
 fr: "Point atteint : l'usinage reprend"
 en: "Point reached: machining resumes"

[*]
 fr: "CNC12 revient au début de la ligne : X et Y ensemble, puis Z. Main sur l'arrêt avance"
 en: "CNC12 returns to the start of the line: X and Y together, then Z. Hand on feed hold"

[*]
 fr: "EazyNC : broche remise en route — départ quand elle est à vitesse"
 en: "EazyNC: spindle restarted — Cycle Start once it is up to speed"

[*]
 fr: "⌂\nPOM"
 en: "⌂\nHOME"

[*]
 fr: "Acier doux (S235, C35…)"
 en: "Mild steel (S235, C35…)"

[*]
 fr: "Acier allié (42CrMo4…)"
 en: "Alloy steel (4140…)"

[*]
 fr: "Acier à outils recuit"
 en: "Annealed tool steel"

[*]
 fr: "Inox (304, 316…)"
 en: "Stainless steel (304, 316…)"

[*]
 fr: "Fonte (grise, GS)"
 en: "Cast iron (grey, ductile)"

[*]
 fr: "Aluminium (alliages laminés)"
 en: "Aluminium (wrought alloys)"

[*]
 fr: "Aluminium de fonderie (Si)"
 en: "Cast aluminium (Si)"

[*]
 fr: "Laiton, bronze"
 en: "Brass, bronze"

[*]
 fr: "Cuivre"
 en: "Copper"

[*]
 fr: "Titane"
 en: "Titanium"

[*]
 fr: "Superalliage (Inconel…)"
 en: "Superalloy (Inconel…)"

[*]
 fr: "Acier trempé (45-55 HRC)"
 en: "Hardened steel (45-55 HRC)"

[*]
 fr: "Bois tendre (sapin, pin…)"
 en: "Softwood (fir, pine…)"

[*]
 fr: "Bois dur (chêne, hêtre…)"
 en: "Hardwood (oak, beech…)"

[*]
 fr: "MDF, aggloméré"
 en: "MDF, particle board"

[*]
 fr: "Contreplaqué"
 en: "Plywood"

[*]
 fr: "Plastique dur (PMMA, PVC, PC)"
 en: "Hard plastic (acrylic, PVC, PC)"

[*]
 fr: "Plastique souple (POM, PE, PA)"
 en: "Soft plastic (acetal, PE, nylon)"

[*]
 fr: "Composite fibres (verre, carbone)"
 en: "Fibre composite (glass, carbon)"

[*]
 fr: "Panneau alu composite (Dibond)"
 en: "Aluminium composite panel (Dibond)"

[*]
 fr: "Acier rapide (HSS)"
 en: "High-speed steel (HSS)"

[*]
 fr: "Acier rapide cobalt (HSS-Co)"
 en: "Cobalt HSS (HSS-Co)"

[*]
 fr: "Carbure non revêtu"
 en: "Uncoated carbide"

[*]
 fr: "Carbure revêtu"
 en: "Coated carbide"

[*]
 fr: "Cermet"
 en: "Cermet"

[*]
 fr: "Céramique"
 en: "Ceramic"

[*]
 fr: "CBN"
 en: "CBN"

[*]
 fr: "Diamant (PCD)"
 en: "Diamond (PCD)"

[*]
 fr: "P — aciers"
 en: "P — steels"

[*]
 fr: "M — inox"
 en: "M — stainless steels"

[*]
 fr: "K — fontes"
 en: "K — cast irons"

[*]
 fr: "N — alu et non-ferreux"
 en: "N — aluminium and non-ferrous"

[*]
 fr: "S — titane et superalliages"
 en: "S — titanium and superalloys"

[*]
 fr: "H — aciers trempés"
 en: "H — hardened steels"

[*]
 fr: "Bois"
 en: "Wood"

[*]
 fr: "Plastiques et composites"
 en: "Plastics and composites"

[*]
 fr: "Choisir la matière de la pièce."
 en: "Choose the workpiece material."

[*]
 fr: "catalogue de l'outil"
 en: "tool catalogue"

[*]
 fr: "tableau de départ (à ajuster)"
 en: "starting table (to adjust)"

[*]
 fr: "Acier rapide déconseillé pour cette matière : prendre du carbure."
 en: "HSS not recommended for this material: use carbide."

[*]
 fr: "Cermet : fait pour les aciers et les fontes."
 en: "Cermet: made for steels and cast irons."

[*]
 fr: "Céramique : fontes, superalliages et aciers trempés seulement."
 en: "Ceramic: cast irons, superalloys and hardened steels only."

[*]
 fr: "CBN : aciers trempés et fontes seulement."
 en: "CBN: hardened steels and cast irons only."

[*]
 fr: "Diamant (PCD) déconseillé sur les métaux ferreux."
 en: "Diamond (PCD) not recommended on ferrous metals."

[*]
 fr: "Ø de l'outil inconnu : le renseigner dans le tableau d'outils."
 en: "Tool Ø unknown: enter it in the tool table."

[*]
 fr: "Pas du taraud inconnu."
 en: "Tap pitch unknown."

[*]
 fr: "Avance par dent programmée %1 mm (angle d'attaque %2°, copeau aminci)."
 en: "Programmed feed per tooth %1 mm (lead angle %2°, chip thinning)."

[*]
 fr: "Plaquettes rondes : l'avance dépend de la profondeur de passe, à corriger."
 en: "Round inserts: the feed depends on the depth of cut, adjust it."

[*]
 fr: "Données de coupe"
 en: "Cutting data"

[*]
 fr: "PIÈCE ET OUTIL"
 en: "WORKPIECE AND TOOL"

[*]
 fr: "Matière de la pièce"
 en: "Workpiece material"

[*]
 fr: "Matière de l'outil"
 en: "Tool material"

[*]
 fr: ", à plaquettes"
 en: ", indexable"

[*]
 fr: " rondes"
 en: " round"

[*]
 fr: "Matière lue dans le tableau d'outils."
 en: "Material read from the tool table."

[*]
 fr: "T%1 : pas dans le tableau d'outils"
 en: "T%1: not in the tool table"

[*]
 fr: "VITESSE DE COUPE ET AVANCE"
 en: "CUTTING SPEED AND FEED"

[*]
 fr: "Vitesse de coupe Vc"
 en: "Cutting speed Vc"

[*]
 fr: "Avance par dent fz"
 en: "Feed per tooth fz"

[*]
 fr: "Reprendre les valeurs de départ"
 en: "Back to the starting values"

[*]
 fr: "MES VALEURS ENREGISTRÉES"
 en: "MY SAVED VALUES"

[*]
 fr: "même matière de pièce"
 en: "same workpiece material"

[*]
 fr: "même matière d'outil"
 en: "same tool material"

[*]
 fr: "Ø proche (± 30 %)"
 en: "similar Ø (± 30 %)"

[*]
 fr: "Note"
 en: "Note"

[*]
 fr: "Utiliser"
 en: "Use"

[*]
 fr: "note (ex. bon état de surface, à sec…)"
 en: "note (e.g. good finish, dry…)"

[*]
 fr: "Enregistrer dans mes valeurs"
 en: "Save to my values"

[*]
 fr: "Appliquer au bloc (S et F)"
 en: "Apply to the block (S and F)"

[*]
 fr: "Supprimer cette valeur de mes valeurs ?"
 en: "Delete this value from my values?"

[*]
 fr: "Choisir la matière de la pièce et une Vc avant d'enregistrer."
 en: "Choose the workpiece material and a Vc before saving."

[*]
 fr: "Impossible d'écrire %1"
 en: "Cannot write %1"

[*]
 fr: "Pas de vitesse calculée."
 en: "No speed calculated."

[*]
 fr: "Source : %1."
 en: "Source: %1."

[*]
 fr: "S bornée à la broche de la machine (%1 – %2 tr/min)."
 en: "S limited to the machine spindle (%1 – %2 rpm)."

[*]
 fr: "Source : mes valeurs (%1)."
 en: "Source: my values (%1)."

[*]
 fr: "Choisir d'abord l'outil du bloc (T)."
 en: "First choose the block's tool (T)."

[*]
 fr: "Données\nde coupe"
 en: "Cutting\ndata"

[*]
 fr: "COUPE"
 en: "CUTTING"

[*]
 fr: "— non renseignée —"
 en: "— not set —"

[*]
 fr: "Fraise à plaquettes (Z = nombre de plaquettes)"
 en: "Indexable cutter (Z = number of inserts)"

[*]
 fr: "Désignation plaquette"
 en: "Insert designation"

[*]
 fr: "Nuance (fabricant)"
 en: "Grade (manufacturer)"

[*]
 fr: "Angle d'attaque κr (°)"
 en: "Lead angle κr (°)"

[*]
 fr: "Vc catalogue (m/min)"
 en: "Catalogue Vc (m/min)"

[*]
 fr: "fz catalogue (mm/dent)"
 en: "Catalogue fz (mm/tooth)"

[*]
 fr: "vide = tableau de départ"
 en: "empty = starting table"

[*]
 fr: "plaquettes"
 en: "inserts"

[*]
 fr: "Opération"
 en: "Operation"

[*]
 fr: "Ébauche (contournage, poche)"
 en: "Roughing (profile, pocket)"

[*]
 fr: "Rainurage pleine fraise"
 en: "Full slotting"

[*]
 fr: "même opération"
 en: "same operation"

[*]
 fr: "tableau de départ, %1 (à ajuster)"
 en: "starting table, %1 (to adjust)"

 fr: "Rotation active : le jog et la manivelle restent en axes machine."
 en: "Rotation active: jog and handwheel stay in machine axes."

 fr: "Angle de rotation (SPC)"
 en: "Rotation angle (SPC)"

 fr: "L'angle est écrit dans l'origine de CNC12 et s'applique aux programmes. Angle 0 = pas de rotation. Le jog et la manivelle restent en axes machine."
 en: "The angle is written in the CNC12 work offset and applies to programs. Angle 0 = no rotation. Jog and handwheel stay in machine axes."

 fr: "Ligne %1 : F%2 hors capacité de la machine (maxi %3)"
 en: "Line %1: F%2 beyond machine capacity (max %3)"

 fr: "… et %1 autre(s) ligne(s) hors capacité"
 en: "… and %1 more line(s) beyond capacity"

 fr: "▶ Toucher ici : compte rendu et solutions"
 en: "▶ Tap here: report and solutions"

 fr: "Ce qui se passe :"
 en: "What happens:"

 fr: "Conséquence :"
 en: "Consequence:"

 fr: "Solution :"
 en: "Solution:"

 fr: "Lignes du G-code :"
 en: "G-code lines:"

 fr: "Hors des courses de la machine"
 en: "Outside the machine travel"

 fr: "L'outil doit aller plus loin que les fins de course de la machine, avec l'origine pièce actuelle."
 en: "The tool has to go beyond the machine travel limits with the current work offset."

 fr: "CNC12 s'arrête en cours d'usinage (fin de course logicielle) : pièce non terminée."
 en: "CNC12 stops during machining (soft limit): the part is not finished."

 fr: "Déplacez l'origine pièce ou la pièce sur la table, ou réduisez le brut / les déplacements du programme. Vérifiez aussi les courses dans le Wizard de CNC12."
 en: "Move the work offset or the part on the table, or reduce the stock / program moves. Also check the travels in the CNC12 Wizard."

 fr: "Descend sur le palpeur d'outil"
 en: "Goes down onto the tool setter"

 fr: "L'outil (%1) passe sous le dessus du palpeur d'outil, à sa place sur la table."
 en: "The tool (%1) goes below the top of the tool setter, at its place on the table."

 fr: "Collision : outil et palpeur abîmés."
 en: "Collision: tool and tool setter damaged."

 fr: "Éloignez la pièce ou l'origine pièce du palpeur, ou réduisez la zone usinée. Vérifiez la position du palpeur dans Réglages machine."
 en: "Move the part or work offset away from the tool setter, or reduce the machined area. Check the tool setter position in Machine settings."

 fr: "Hors capacité de la machine"
 en: "Beyond machine capacity"

 fr: "Avance demandée jusqu'à %1, la machine est limitée à %2 sur ces axes (config CNC12)."
 en: "Feed requested up to %1, the machine is limited to %2 on these axes (CNC12 config)."

 fr: "CNC12 ramène l'avance à %1 sans prévenir : l'usinage est plus lent que prévu et l'avance par dent réelle plus faible (l'outil peut talonner au lieu de couper)."
 en: "CNC12 silently reduces the feed to %1: machining is slower than planned and the real feed per tooth is lower (the tool may rub instead of cutting)."

 fr: "Baissez l'avance du bloc, ou baissez la vitesse de broche pour garder la bonne avance par dent (Données de coupe). Ou augmentez la vitesse maxi des axes dans le Wizard si la machine le permet."
 en: "Lower the block feed, or lower the spindle speed to keep the right feed per tooth (Cutting data). Or raise the axis max rate in the Wizard if the machine allows it."

 fr: "Aucune alerte : le programme reste dans les capacités de la machine."
 en: "No alert: the program stays within the machine capacity."

 fr: "Compte rendu des alertes machine"
 en: "Machine alerts report"

 fr: "ALERTES\nMACHINE (%1)"
 en: "MACHINE\nALERTS (%1)"

 fr: "Hors capacité de la machine : avance limitée à %1 mm/min, broche baissée à %2 tr/min pour garder l'avance par dent (Vc réelle %3 m/min)."
 en: "Beyond machine capacity: feed limited to %1 mm/min, spindle lowered to %2 rpm to keep the feed per tooth (real Vc %3 m/min)."

 fr: "Jog par le PLC (×1 / ×10 / ×100), Départ cycle protégé, Stop de la manivelle en pause, broche gardée en MDI."
 en: "PLC jog (×1 / ×10 / ×100), protected cycle start, handwheel Stop as a pause, spindle kept on in MDI."

 fr: "Installé : PLC complet (avec le jog par le PLC)."
 en: "Installed: full PLC (with the PLC jog)."

 fr: "Installé : PLC sécurité (sans le jog par le PLC)."
 en: "Installed: safety PLC (without the PLC jog)."

 fr: "Jog par le PLC (×1 / ×10 / ×100)"
 en: "PLC jog (×1 / ×10 / ×100)"

 fr: "Trois avances ×1 / ×10 / ×100 prises dans la config CNC12 (tortue = ×1, lièvre = ×100). Le jog et la manivelle restent en axes machine, même avec une rotation de pièce (3D ROT)."
 en: "Three rates ×1 / ×10 / ×100 taken from the CNC12 config (turtle = ×1, rabbit = ×100). Jog and handwheel stay in machine axes, even with a part rotation (3D ROT)."

 fr: "Le PLC EazySmartNC complet (avec le jog par le PLC) est installé. Réinstaller seulement après un nouveau Wizard, une nouvelle version d'EazySmartNC, ou pour changer de PLC."
 en: "The full EazySmartNC PLC (with the PLC jog) is installed. Reinstall only after a new Wizard, a new EazySmartNC version, or to change PLC."

 fr: "Le PLC EazySmartNC sécurité est installé (sans le jog par le PLC). Pour le jog par le PLC : cocher la case, puis Réinstaller."
 en: "The EazySmartNC safety PLC is installed (without the PLC jog). For the PLC jog: tick the box, then Reinstall."

 fr: "Avance par tour fu"
 en: "Feed per revolution fu"

 fr: "Appliquer au bloc (Vc et fz)"
 en: "Apply to block (Vc and fz)"

 fr: "Appliquer au bloc (Vc et fu)"
 en: "Apply to block (Vc and fu)"

 fr: "F %1 mm/min : hors capacité de la machine (maxi %2 mm/min). Baissez fz (ou Vc)."
 en: "F %1 mm/min: beyond machine capacity (max %2 mm/min). Lower fz (or Vc)."

 fr: "S au-dessus de la broche (maxi %1 tr/min) : baissez Vc."
 en: "S above the spindle range (max %1 rpm): lower Vc."

 fr: "S sous la broche (mini %1 tr/min) : montez Vc."
 en: "S below the spindle range (min %1 rpm): raise Vc."

 fr: "F hors capacité de la machine (maxi %1) : baissez %2 (ou Vc)."
 en: "F beyond machine capacity (max %1): lower %2 (or Vc)."

 fr: "Jog continu (touche tenue)"
 en: "Continuous jog (key held)"

 fr: "Vitesse pour x1, x10 et x100. Le pas du jog pas à pas et de la manivelle reste celui du Wizard de CNC12."
 en: "Speed for x1, x10 and x100. The step of incremental jog and handwheel stays the one from the CNC12 Wizard."

 fr: "CNC12 : %1"
 en: "CNC12: %1"

 fr: "Reprendre les valeurs de CNC12"
 en: "Use the CNC12 values again"

 fr: "Plafonnées à 98 % de la vitesse maxi de l'axe (X/Y %1, config CNC12). Z prend les mêmes vitesses, plafonnées par Z."
 en: "Capped at 98 % of the axis max rate (X/Y %1, CNC12 config). Z uses the same speeds, capped by Z."

 fr: "Plafonnées à 98 % de la vitesse maxi de chaque axe (config CNC12)."
 en: "Capped at 98 % of each axis max rate (CNC12 config)."

 fr: "⚠  Vous devez installer les fonctions PLC (case « Jog par le PLC ») pour utiliser ces trois avances : PLC EazySmartNC, bouton « Fonctions et installation… » plus haut."
 en: "⚠  You must install the PLC functions (\"PLC jog\" box) to use these three speeds: EazySmartNC PLC, \"Functions and installation…\" button above."

[*]
 fr: "  (T%1, Ø%2, %3 dents)"
 en: "  (T%1, Ø%2, %3 teeth)"

[*]
 fr: "Fonctions et installation…"
 en: "Functions and installation…"

[*]
 fr: "Temps pour passer de l'arrêt à la vitesse maxi (pas de codeur : EazyNC attend ce temps)."
 en: "Time to go from stop to full speed (no encoder: EazyNC waits this long)."

[*]
 fr: "Montée en vitesse de la broche :"
 en: "Spindle ramp-up time:"

[*]
 fr: "Sert au Départ cycle après un Stop (la broche repart, puis le mouvement) et à « Aborder la position » (tempo avant de descendre). Mets un peu de marge."
 en: "Used by Cycle start after a Stop (spindle restarts, then the motion) and by \"Approach position\" (delay before going down). Leave some margin."

[*]
 fr: "Une nouvelle version d'EazySmartNC est disponible."
 en: "A new version of EazySmartNC is available."

[*]
 fr: "Version : %1\nVotre version : %2\n\nLes nouveautés et le téléchargement sont sur la page GitHub."
 en: "Version: %1\nYour version: %2\n\nWhat's new and the download are on the GitHub page."

[*]
 fr: "Voir les nouveautés"
 en: "See what's new"

[*]
 fr: "Plus tard"
 en: "Later"

[*]
 fr: "Ne plus me prévenir pour cette version"
 en: "Don't remind me about this version"

[*]
 fr: "Nouvelles versions"
 en: "New versions"

[*]
 fr: "Au démarrage, si le PC a Internet, EazySmartNC regarde sur GitHub s'il existe une version plus récente."
 en: "At startup, if the PC is online, EazySmartNC checks GitHub for a newer version."

[*]
 fr: "Prévenir des nouvelles versions"
 en: "Notify me of new versions"

[*]
 fr: "Votre PLC EazySmartNC complet date d'avant le 30 décembre 2026. Réinstallez-le : Configuration → Liaison CNC12 → Fonctions et installation… Sinon le jog peut être trop lent ou ne pas bouger (pas x1 du Wizard à 0,001)."
 en: "Your full EazySmartNC PLC is older than 30 December 2026. Please reinstall it: Settings → CNC12 link → Functions and installation… Otherwise jogging may be too slow or not move at all (Wizard x1 step at 0.001)."

[*]
 fr: "Ligne %1 : F%2 hors capacité de la machine (axe %4, maxi %3)"
 en: "Line %1: F%2 beyond machine capacity (%4 axis, max %3)"

[*]
 fr: "Simulation 3D"
 en: "3D simulation"

[*]
 fr: "« Couches » montre la matière au-dessus d'un creux : rainure en T, filetage, dessous de chanfrein. Si la simulation est trop lente ou s'affiche mal sur votre PC, prenez « Classique »."
 en: "\"Layers\" shows material above a hollow: T-slot, thread, underside chamfer. If the simulation is too slow or looks wrong on your PC, choose \"Classic\"."

[*]
 fr: "Couches (rainures en T, filetages)"
 en: "Layers (T-slots, threads)"

[*]
 fr: "Classique (une hauteur par point, plus rapide)"
 en: "Classic (one height per point, faster)"

[*]
 fr: "Profondeurs comme programmées"
 en: "Depths as programmed"

[*]
 fr: "Ne pas dépasser le dessous du brut de"
 en: "Do not go below the stock bottom by more than"

[*]
 fr: "Afficher le martyr dans la simulation, épaisseur"
 en: "Show the spoilboard in the simulation, thickness"

[*]
 fr: "Martyr (simulation)"
 en: "Spoilboard (simulation)"

[*]
 fr: "Usinage qui traverse le brut :\n- comme programmées : la profondeur tapée part telle quelle ;\n- ne pas dépasser : la profondeur est ramenée au dessous du\n  brut + cette valeur (0 = pile au dessous du brut)."
 en: "Machining through the stock:\n- as programmed: the typed depth is used as is;\n- do not go below: the depth is brought back to the stock\n  bottom + this value (0 = exactly at the stock bottom)."

[*]
 fr: "Plaque dessinée sous le brut : on voit l'outil entrer dedans.\nAlerte si l'outil la traverse (il irait dans la table)."
 en: "Plate drawn under the stock: you see the tool go into it.\nAlert if the tool goes through it (it would hit the table)."

[*]
 fr: "Ligne %1 : l'outil traverse le martyr (Z%2, dessous du martyr Z%3)"
 en: "Line %1: the tool goes through the spoilboard (Z%2, spoilboard bottom Z%3)"

[*]
 fr: "… et %1 autre(s) ligne(s) dans la table"
 en: "… and %1 more line(s) into the table"

[*]
 fr: "Toute la zone de travail de CNC12"
 en: "Whole CNC12 work area"

[*]
 fr: "Coin avant gauche X"
 en: "Front left corner X"

[*]
 fr: "Place du martyr"
 en: "Spoilboard position"

[*]
 fr: "Coordonnées machine (G53) du coin avant gauche du martyr sur la table,\npuis ses dimensions. Sans la machine (origine pièce inconnue),\nla simulation le centre sous le brut."
 en: "Machine coordinates (G53) of the spoilboard front left corner on the table,\nthen its size. Without the machine (work origin unknown),\nthe simulation centers it under the stock."

[*]
 fr: "Usinage qui traverse le brut"
 en: "Machining through the stock"

[*]
 fr: "Afficher le martyr dans la simulation"
 en: "Show the spoilboard in the simulation"

[*]
 fr: "Coin avant gauche X machine (G53)"
 en: "Front left corner X machine (G53)"

[*]
 fr: "Coin avant gauche Y machine (G53)"
 en: "Front left corner Y machine (G53)"

[*]
 fr: "Limiter les profondeurs au dessous du brut +"
 en: "Limit depths to the stock bottom +"

[*]
 fr: "Décoché : la profondeur tapée part telle quelle.\nCoché : un usinage qui traverse le brut est ramené au dessous\ndu brut + cette valeur (0 = pile au dessous du brut)."
 en: "Unchecked: the typed depth is used as is.\nChecked: machining through the stock is brought back to the stock\nbottom + this value (0 = exactly at the stock bottom)."

[*]
 fr: "Coin arrière gauche X"
 en: "Back left corner X"

[*]
 fr: "Coin arrière gauche X machine (G53)"
 en: "Back left corner X machine (G53)"

[*]
 fr: "Coin arrière gauche Y machine (G53)"
 en: "Back left corner Y machine (G53)"

[*]
 fr: "Depuis l'origine machine (G53) : coin arrière gauche du martyr\n(X−, Y+), comme la table, puis ses dimensions. Exemple : martyr\n600 x 500 posé à X+500 Y-200. Sans la machine (origine pièce\ninconnue), la simulation le centre sous le brut."
 en: "From machine home (G53): back left corner of the spoilboard\n(X−, Y+), like the table, then its size. Example: 600 x 500\nspoilboard placed at X+500 Y-200. Without the machine (work origin\nunknown), the simulation centers it under the stock."

[*]
 fr: "Remplir toute la zone de travail de CNC12"
 en: "Fill the whole CNC12 work area"

[*]
 fr: "Coin du martyr X"
 en: "Spoilboard corner X"

[*]
 fr: "Dimension X (+/−)"
 en: "Size X (+/−)"

[*]
 fr: "Dimension Y (+/−)"
 en: "Size Y (+/−)"

[*]
 fr: "Coin du martyr X machine (G53)"
 en: "Spoilboard corner X machine (G53)"

[*]
 fr: "Coin du martyr Y machine (G53)"
 en: "Spoilboard corner Y machine (G53)"

[*]
 fr: "Dimension en X depuis le coin (+/−)"
 en: "Size in X from the corner (+/−)"

[*]
 fr: "Dimension en Y depuis le coin (+/−)"
 en: "Size in Y from the corner (+/−)"

[*]
 fr: "Un coin du martyr depuis l'origine machine (G53), puis ses\ndimensions avec leur sens : + ou − en X, + ou − en Y depuis ce coin.\nExemple : coin X+500 Y-200, dimensions X+600 Y-500.\nSans la machine (origine pièce inconnue), la simulation le centre sous le brut."
 en: "A spoilboard corner from machine home (G53), then its size\nwith direction: + or − in X, + or − in Y from that corner.\nExample: corner X+500 Y-200, size X+600 Y-500.\nWithout the machine (work origin unknown), the simulation centers it under the stock."
