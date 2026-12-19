from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer,
                                Image, Table, TableStyle, PageBreak, KeepTogether)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from PIL import Image as PImage

D = "/usr/share/fonts/truetype/dejavu/"
pdfmetrics.registerFont(TTFont("S", D + "DejaVuSans.ttf"))
pdfmetrics.registerFont(TTFont("SB", D + "DejaVuSans-Bold.ttf"))
pdfmetrics.registerFont(TTFont("SI", D + "DejaVuSans-Oblique.ttf"))
pdfmetrics.registerFontFamily("S", normal="S", bold="SB", italic="SI", boldItalic="SB")

IMG = "/home/claude/eazysmartnc/docs/images/"
VERT = colors.HexColor("#2f6b4f")
GRIS = colors.HexColor("#4a5058")
ROUGE = colors.HexColor("#b3261e")

st = {
    "h1": ParagraphStyle("h1", fontName="SB", fontSize=17, leading=21, textColor=VERT, spaceBefore=4, spaceAfter=8),
    "h2": ParagraphStyle("h2", fontName="SB", fontSize=12.5, leading=16, textColor=GRIS, spaceBefore=10, spaceAfter=4),
    "p": ParagraphStyle("p", fontName="S", fontSize=10, leading=14.2, spaceAfter=5),
    "li": ParagraphStyle("li", fontName="S", fontSize=10, leading=14, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cap": ParagraphStyle("cap", fontName="SI", fontSize=8.5, leading=11, textColor=GRIS, alignment=1, spaceAfter=8),
    "box": ParagraphStyle("box", fontName="S", fontSize=10, leading=14),
    "boxt": ParagraphStyle("boxt", fontName="SB", fontSize=11, leading=15, spaceAfter=3),
}
W = A4[0] - 40 * mm


def P(t, s="p"): return Paragraph(t, st[s])
def L(items): return [Paragraph(i, st["li"], bulletText="•") for i in items]
def N(items, d=1): return [Paragraph(i, st["li"], bulletText=f"{k}.") for k, i in enumerate(items, d)]


def img(name, legende, largeur=W):
    w, h = PImage.open(IMG + name).size
    hh = largeur * h / w
    return KeepTogether([Spacer(1, 3), Image(IMG + name, largeur, hh), P(legende, "cap")])


def encadre(titre, contenu, couleur, fond):
    cells = [[P(titre, "boxt")]] + [[c] for c in contenu]
    t = Table(cells, colWidths=[W - 2])
    t.setStyle(TableStyle([
        ("BOX", (0, 0), (-1, -1), 1.4, couleur),
        ("BACKGROUND", (0, 0), (-1, -1), fond),
        ("LEFTPADDING", (0, 0), (-1, -1), 9), ("RIGHTPADDING", (0, 0), (-1, -1), 9),
        ("TOPPADDING", (0, 0), (-1, -1), 2), ("BOTTOMPADDING", (0, 0), (-1, -1), 2),
        ("TOPPADDING", (0, 0), (-1, 0), 7), ("BOTTOMPADDING", (0, -1), (-1, -1), 8),
    ]))
    return t


def pied(c, doc):
    c.saveState()
    c.setFont("S", 8); c.setFillColor(GRIS)
    if doc.page > 1:
        c.drawString(20 * mm, 12 * mm, "EazyNC — guide de démarrage (version de test, décembre 2026)")
        c.drawRightString(A4[0] - 20 * mm, 12 * mm, str(doc.page))
        c.setStrokeColor(VERT); c.setLineWidth(0.6)
        c.line(20 * mm, A4[1] - 14 * mm, A4[0] - 20 * mm, A4[1] - 14 * mm)
    c.restoreState()


doc = BaseDocTemplate("/home/claude/guide/EazyNC-Guide-de-demarrage.pdf", pagesize=A4,
                      leftMargin=20 * mm, rightMargin=20 * mm, topMargin=19 * mm, bottomMargin=19 * mm,
                      title="EazyNC — Guide de démarrage", author="Jb")
doc.addPageTemplates([PageTemplate(frames=[Frame(20 * mm, 19 * mm, W, A4[1] - 38 * mm, id="f")], onPage=pied)])

s = []
# ── Couverture ────────────────────────────────────────────────
s += [Spacer(1, 30 * mm),
      Paragraph("EazyNC", ParagraphStyle("t", fontName="SB", fontSize=40, leading=46, textColor=VERT)),
      Paragraph("Guide de démarrage", ParagraphStyle("t2", fontName="S", fontSize=20, leading=26, textColor=GRIS)),
      Spacer(1, 6),
      P("FAO conversationnelle pour Centroid CNC12, dans l'esprit du SmartNC Heidenhain. "
        "Version de test — décembre 2026."),
      Spacer(1, 8),
      img("simulation-machine.jpg", "Simulation d'un programme EazyNC avec le modèle 3D de la machine"),
      Spacer(1, 6),
      encadre("Avant tout", [
          P("C'est une <b>version de test</b>. Vérifiez toujours le programme en simulation avant d'usiner, "
            "et faites le premier passage avec prudence : avance réduite, Z de sécurité, main près de l'arrêt d'urgence.", "box"),
          P("Si EazyNC est relié à CNC12, il <b>peut modifier la table d'outils de CNC12</b> : "
            "lisez la page « Les outils et CNC12 » avant de le brancher sur votre machine.", "box"),
      ], ROUGE, colors.HexColor("#fdf1f0")),
      PageBreak()]

# ── 1. Installation ───────────────────────────────────────────
s += [P("1. Installer et lancer", "h1"),
      P("Rien à installer : tout est dans le dossier du zip (Qt, runtime Visual C++, OpenCASCADE pour le STEP)."),
      *N(["Décompressez le zip où vous voulez (par exemple sur le bureau).",
          "Lancez <b>Start EazyNC.bat</b> (pas directement EazyNC.exe : le lanceur prépare la liaison avec CNC12).",
          "Au premier lancement, Windows peut afficher « Windows a protégé votre ordinateur » : "
          "cliquez sur <b>Informations complémentaires</b> puis <b>Exécuter quand même</b>."]),
      P("Configuration nécessaire", "h2"),
      *L(["Windows 10 ou 11, 64 bits.",
          "Un pilote graphique à jour (OpenGL) pour la simulation 3D. Sur les petits PC à carte graphique intégrée, "
          "la simulation et les calculs 3D peuvent être lents : c'est justement ce que je veux savoir.",
          "<b>CNC12 n'est pas obligatoire.</b> Sans CNC12, EazyNC sert à programmer, simuler et générer le G-code "
          "(fichier .nc) que vous chargerez ensuite dans CNC12 sur la machine.",
          "Avec CNC12 installé dans C:\\cncm, EazyNC le lance tout seul au démarrage et s'y connecte "
          "(positions en direct, chargement du programme, table d'outils)."]),
      P("Langue", "h2"),
      P("EazyNC démarre en français si Windows est en français, sinon en anglais. "
        "Pour changer : <b>Configuration &gt; Langue</b>, puis relancez EazyNC."),
      P("Où vont les fichiers", "h2"),
      *L(["Les programmes EazyNC (<b>.enc</b>) et le G-code (<b>.nc</b>, enregistré à côté du .enc) : "
          "par défaut dans C:\\cncm\\ncfiles, ou dans Documents\\EazyNC si CNC12 n'est pas installé.",
          "La table d'outils d'EazyNC : le fichier <b>tools.json</b>, à côté d'EazyNC.exe. Sur un PC sans CNC12, elle part d'une table d'exemple (8 outils : fraises, forets, taraud, boule, torique) à modifier.",
          "Les modèles de machine pour la 3D : le dossier <b>machines</b> (Configuration &gt; Machine)."]),
      img("configuration-machine.jpg", "Configuration : une rubrique par réglage (Machine, Langue, Affichage, Liaison CNC12, Unités, Dossiers)", W * 0.85),
      PageBreak()]

# ── 2. Outils et CNC12 ────────────────────────────────────────
s += [P("2. Les outils et CNC12 — à lire avant de brancher", "h1"),
      P("EazyNC a besoin de connaître vos outils (diamètre, nombre de dents, type…) pour calculer les trajectoires. "
        "Quand il est relié à CNC12, il <b>partage la table d'outils avec CNC12</b>. "
        "Voici exactement ce qu'il lit et ce qu'il écrit."),
      encadre("⚠  EazyNC peut modifier la table d'outils de CNC12", [
          P("<b>Au démarrage</b>, EazyNC lit toute la table de CNC12. Si un outil a un nom mais un numéro de hauteur H "
            "ou de diamètre D à zéro, EazyNC le remet automatiquement égal au numéro d'outil (H = D = T) "
            "et enregistre la table de CNC12.", "box"),
          P("<b>Quand vous enregistrez un outil</b> dans la table d'EazyNC, son <b>nom</b> (20 caractères maximum) "
            "et son <b>diamètre</b> sont recopiés dans CNC12, à la place de ce qui s'y trouvait.", "box"),
          P("<b>Le bouton « Envoyer tout à CNC12 »</b> recopie le nom et le diamètre de <b>tous</b> les outils d'EazyNC "
            "dans CNC12 (EazyNC demande confirmation avant).", "box"),
          P("<b>La hauteur d'outil H n'est jamais écrite</b> : elle reste celle mesurée par CNC12 (macro M6 / palpeur).", "box"),
      ], ROUGE, colors.HexColor("#fdf1f0")),
      Spacer(1, 8),
      P("Avant le premier lancement avec CNC12", "h2"),
      *N(["<b>Faites une copie de sauvegarde du dossier C:\\cncm</b> entier (copier-coller sur une clé ou un autre disque). "
          "En cas de souci, vous retrouvez votre table d'outils et votre configuration telles qu'avant.",
          "Lancez EazyNC, ouvrez la table d'outils et vérifiez que vos outils CNC12 y apparaissent avec les bons noms et diamètres.",
          "Si un diamètre est faux dans EazyNC, corrigez-le <b>avant</b> d'enregistrer ou d'utiliser « Envoyer tout à CNC12 »."]),
      P("Sans CNC12", "h2"),
      P("La table d'outils d'EazyNC est simplement enregistrée dans <b>tools.json</b>, rien n'est envoyé nulle part. "
        "Pensez juste à utiliser les mêmes numéros d'outils que sur votre machine, puisque le programme appellera T1, T2…"),
      PageBreak()]

# ── 3. Créer les outils ───────────────────────────────────────
s += [P("3. Créer ses outils", "h1"),
      P("<b>Il faut créer vos outils avant de programmer</b> : chaque opération (poche, perçage, contournage…) "
        "demande un outil, et EazyNC calcule les trajectoires avec son diamètre."),
      P("Ouvrir la table", "h2"),
      P("Softkey <b>Tableau Outil</b> : elle existe en Programmation, en mode Manuel et en Exécution. "
        "À gauche, la liste des outils (« Magasin outils »), à droite la fiche de l'outil sélectionné."),
      P("Ajouter ou modifier un outil", "h2"),
      *N(["Cliquez sur <b>Éditer</b> pour déverrouiller la table.",
          "Ajoutez un outil, ou sélectionnez celui à modifier.",
          "Remplissez la fiche (détails ci-dessous), puis <b>Valider</b>. L'outil est enregistré dans tools.json "
          "et, si CNC12 est connecté, son nom et son diamètre partent dans CNC12 (voir page précédente).",
          "Cliquez sur <b>Verrouiller</b> quand vous avez fini."]),
      P("Les champs importants", "h2"),
      Table([
          [P("<b>Champ</b>"), P("<b>À quoi il sert</b>")],
          [P("N° (T)"), P("Numéro de l'outil, le même que dans CNC12 et sur la machine.")],
          [P("Nom de l'outil"), P("Libre (20 caractères dans CNC12). Ex. : « FR D8 3D CARBURE ».")],
          [P("Type"), P("Fraise 2 ou 4 dents, foret, torique, boule, conique, alésoir… Sert à la simulation et aux cycles 3D.")],
          [P("Rayon (R)"), P("<b>Le plus important</b> : toutes les trajectoires en dépendent. Le diamètre est calculé (Ø = 2 × R).")],
          [P("Longueur utile, longueur de coupe"), P("Pour vérifier que l'outil est assez long pour la profondeur demandée et pour le dessin 3D.")],
          [P("Rayon de bec (R2)"), P("Fraises toriques.")],
          [P("Angle de pointe"), P("Forets et fraises coniques (profondeur de la pointe).")],
          [P("Angle de rampe"), P("Angle de descente en rampe ou en hélice pour cet outil.")],
          [P("Nombre de dents (Z)"), P("Pour calculer l'avance à partir de l'avance par dent.")],
          [P("Longueur totale (L)"), P("Lue dans CNC12 (hauteur H mesurée) : on ne la saisit pas dans EazyNC.")],
          [P("DL / DR"), P("Corrections d'usure (longueur / rayon).")],
      ], colWidths=[42 * mm, W - 42 * mm], style=TableStyle([
          ("GRID", (0, 0), (-1, -1), 0.4, colors.HexColor("#c2c6cc")),
          ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#e4efe9")),
          ("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("TOPPADDING", (0, 0), (-1, -1), 3), ("BOTTOMPADDING", (0, 0), (-1, -1), 1)])),
      Spacer(1, 6),
      P("Chaque champ affiche une aide visuelle quand on clique dedans. Les avances et la vitesse de broche "
        "ne sont pas dans la table : on les donne dans chaque opération (en mm/min, mm/tr, mm/dent ou à partir de Vc)."),
      PageBreak()]

# ── 4. Programmer ─────────────────────────────────────────────
s += [P("4. Programmer", "h1"),
      P("On ne tape pas de G-code : un programme EazyNC est une <b>liste de blocs</b>, comme les Units du SmartNC sur TNC. "
        "Chaque bloc est une opération que l'on remplit champ par champ. EazyNC calcule les trajectoires."),
      P("Le principe", "h2"),
      *N(["<b>Le premier bloc est toujours le brut (BLK FORM)</b> : dimensions de la pièce brute, point d'origine utilisé "
          "(G54…), et les réglages communs à tout le programme (Z d'approche, garde au-dessus des brides, Z de liaison). "
          "Les blocs suivants en héritent.",
          "Ajoutez les opérations avec les <b>softkeys</b>, rangées par famille :"]),
      *[Paragraph(t, ParagraphStyle("l2", parent=st["li"], leftIndent=30, bulletIndent=18), bulletText="–") for t in [
          "<b>Poche / Tenon</b> : poche rectangulaire, poche circulaire, fraisage de trou (hélice), surfaçage, rainure ;",
          "<b>Perçage</b> : perçage, débourrage, pointage, alésage ;",
          "<b>Contour</b> : contournage, poche contour avec îlots (contours dessinés ou importés d'un DXF) ;",
          "<b>Usinage 3D</b> : à partir d'un fichier STEP (ébauche, contournage, finitions)."]],
      *N(["Pour chaque bloc, remplissez les champs. Dans le panneau <b>AIDE</b>, une petite animation 3D montre "
          "à quoi correspond le champ sélectionné (mode de plongée, prise de passe, surépaisseurs, avalant / opposition…).",
          "<b>Choisissez l'outil</b> dans le bloc : la table s'ouvre, double-clic sur l'outil (ou « Utiliser cet outil »). "
          "Pour modifier un outil, passez par la softkey Tableau Outil.",
          "Enregistrez le programme (.enc)."], 3),
      img("saisie-poche-contour.png", "Saisie d'une poche contour : une ligne par contour (poche ou îlot), avec Z de départ et profondeur", W * 0.6),
      P("Bon à savoir", "h2"),
      *L(["On peut sélectionner plusieurs blocs, les copier, les couper et les insérer ailleurs.",
          "Le <b>convertisseur DXF</b> permet de prendre un contour en un clic (enchaînement automatique) "
          "et de choisir des positions de perçage avec une fenêtre et un filtre de diamètre.",
          "Les corrections de rayon sont calculées par EazyNC : le G-code reste en G40."]),
      PageBreak()]

# ── 5. Simuler, générer, usiner ──────────────────────────────
s += [P("5. Simuler, générer, usiner", "h1"),
      P("Simuler", "h2"),
      P("La <b>simulation</b> enlève la matière en temps réel, avec une couleur par outil, et peut rejouer le G-code ligne par ligne. "
        "Vitesse réglable avec les boutons − / +. <b>Regardez toujours la simulation avant d'usiner.</b>"),
      img("simulation-telecaster.png", "Simulation : enlèvement de matière, une couleur par outil", W * 0.68),
      P("Générer le G-code", "h2"),
      P("Softkey <b>Générer G-code</b> : EazyNC écrit le fichier .nc pour CNC12, à côté du .enc. "
        "Si le programme a changé depuis, EazyNC le signale et propose de régénérer."),
      P("Usiner", "h2"),
      *L(["<b>Sans liaison</b> : copiez le .nc sur le PC de la machine et chargez-le dans CNC12 comme d'habitude.",
          "<b>Avec CNC12 relié</b> : la page <b>Exécution</b> charge le programme dans CNC12 et montre une vue 3D qui suit "
          "la vraie machine. Le départ se fait avec le <b>Cycle Start</b> de la machine.",
          "Le mode <b>Manuel</b> affiche les cotes, permet de prendre les origines, de lancer des commandes M, S, F "
          "et de palper (rotation de pièce, coin)."]),
      img("execution-3d-direct.jpg", "Page Exécution : le programme et la vue 3D qui suit la machine", W * 0.68),
      PageBreak()]

# ── 6. Retours ───────────────────────────────────────────────
s += [P("6. Vos retours", "h1"),
      P("Tout m'intéresse : ce qui marche, ce qui plante, ce qui n'est pas pratique ou pas clair."),
      P("Ce que j'aimerais surtout savoir", "h2"),
      *L(["Est-ce que EazyNC démarre sur votre PC ? Avec quel processeur, quelle mémoire, quelle carte graphique ?",
          "La simulation 3D est-elle fluide ? Combien de temps prennent les calculs (poche contour, usinage 3D) ?",
          "Avec CNC12 : version de CNC12, carte (Acorn, AcornSix, Oak…), est-ce que la liaison fonctionne ?",
          "Les champs et les aides sont-ils compréhensibles pour vous ?"]),
      P("En cas de problème", "h2"),
      *L(["Le fichier <b>crash_log.txt</b>, dans le dossier d'EazyNC, raconte ce qui s'est passé. "
          "Envoyez-le-moi avec une description de ce que vous faisiez.",
          "Si la liaison avec CNC12 pose problème, joignez aussi <b>journal_cnc12.txt</b>.",
          "Une capture d'écran aide toujours."]),
      Spacer(1, 10),
      encadre("Rappel sécurité", [
          P("EazyNC est en test. Vérifiez le G-code en simulation, faites le premier passage en avance réduite "
            "et au-dessus de la pièce, gardez la main près de l'arrêt d'urgence. "
            "Sauvegardez C:\\cncm avant de relier EazyNC à CNC12.", "box")
      ], VERT, colors.HexColor("#eef6f1")),
      Spacer(1, 14),
      P("Merci de tester ! — Jb, fraiseur (Heidenhain TNC 530 / 620 / 640)")]

doc.build(s)
print("ok")
