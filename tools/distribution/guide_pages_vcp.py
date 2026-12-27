# Guide « Pages, VCP et Configuration » (FR + EN) — décembre 2026
# Utilisation : python3 guide_pages_vcp.py fr|en  dossier_sortie
import sys
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer,
                                Image, Table, TableStyle, PageBreak, KeepTogether)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from PIL import Image as PImage

LANG = sys.argv[1] if len(sys.argv) > 1 else "fr"
SORTIE = sys.argv[2] if len(sys.argv) > 2 else "."
FR = LANG == "fr"
def T(fr, en): return fr if FR else en

D = "/usr/share/fonts/truetype/dejavu/"
pdfmetrics.registerFont(TTFont("S", D + "DejaVuSans.ttf"))
pdfmetrics.registerFont(TTFont("SB", D + "DejaVuSans-Bold.ttf"))
pdfmetrics.registerFont(TTFont("SI", D + "DejaVuSans-Oblique.ttf"))
pdfmetrics.registerFontFamily("S", normal="S", bold="SB", italic="SI", boldItalic="SB")

IMG = "/home/claude/eazysmartnc/docs/images/guide-vcp/"
VERT = colors.HexColor("#2f6b4f")
GRIS = colors.HexColor("#4a5058")
ORANGE = colors.HexColor("#c8691a")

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


def img(name, legende, largeur=W, hmax=150 * mm):
    w, h = PImage.open(IMG + name).size
    lw = largeur
    hh = lw * h / w
    if hh > hmax:
        hh = hmax; lw = hh * w / h
    return KeepTogether([Spacer(1, 3), Image(IMG + name, lw, hh), P(legende, "cap")])


def imgc(name, legende, largeur, hmax=95 * mm):
    w, h = PImage.open(IMG + name).size
    lw = largeur; hh = lw * h / w
    if hh > hmax: hh = hmax; lw = hh * w / h
    return [Image(IMG + name, lw, hh), P(legende, "cap")]


def encadre(titre, contenu, couleur=VERT, fond=colors.HexColor("#eef6f1")):
    cells = [[P(titre, "boxt")]] + [[c] for c in contenu]
    t = Table(cells, colWidths=[W - 2])
    t.setStyle(TableStyle([
        ("BOX", (0, 0), (-1, -1), 1.4, couleur), ("BACKGROUND", (0, 0), (-1, -1), fond),
        ("LEFTPADDING", (0, 0), (-1, -1), 9), ("RIGHTPADDING", (0, 0), (-1, -1), 9),
        ("TOPPADDING", (0, 0), (-1, -1), 2), ("BOTTOMPADDING", (0, 0), (-1, -1), 2),
        ("TOPPADDING", (0, 0), (-1, 0), 7), ("BOTTOMPADDING", (0, -1), (-1, -1), 8),
    ]))
    return t


def tableau(lignes, larg=(0.32, 0.68)):
    data = [[P("<b>%s</b>" % a), P(b)] for a, b in lignes]
    t = Table(data, colWidths=[W * larg[0], W * larg[1]])
    t.setStyle(TableStyle([
        ("GRID", (0, 0), (-1, -1), 0.4, colors.HexColor("#c9d1cc")),
        ("BACKGROUND", (0, 0), (0, -1), colors.HexColor("#f2f5f3")),
        ("VALIGN", (0, 0), (-1, -1), "TOP"),
        ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 3),
    ]))
    return t


def pied(c, doc):
    c.saveState()
    c.setFont("S", 8); c.setFillColor(GRIS)
    if doc.page > 1:
        c.drawString(20 * mm, 12 * mm, T("EazySmartNC — Pages, VCP et Configuration (version de test, décembre 2026)",
                                          "EazySmartNC — Pages, VCP and Configuration (test version, December 2026)"))
        c.drawRightString(A4[0] - 20 * mm, 12 * mm, str(doc.page))
        c.setStrokeColor(VERT); c.setLineWidth(0.6)
        c.line(20 * mm, A4[1] - 14 * mm, A4[0] - 20 * mm, A4[1] - 14 * mm)
    c.restoreState()


nom = T("EazySmartNC-Guide-Pages-VCP-Configuration.pdf", "EazySmartNC-Guide-Pages-VCP-Configuration-EN.pdf")
doc = BaseDocTemplate(SORTIE + "/" + nom, pagesize=A4,
                      leftMargin=20 * mm, rightMargin=20 * mm, topMargin=19 * mm, bottomMargin=19 * mm,
                      title=T("EazySmartNC — Pages, VCP et Configuration", "EazySmartNC — Pages, VCP and Configuration"),
                      author="Jb")
doc.addPageTemplates([PageTemplate(frames=[Frame(20 * mm, 19 * mm, W, A4[1] - 38 * mm, id="f")], onPage=pied)])

# libellé français de l'écran + traduction (version anglaise)
def B(fr, en=None):
    if FR or not en: return "« %s »" % fr if FR else "<b>%s</b>" % fr
    return "<b>%s</b> (%s)" % (fr, en)

s = []
# ── Couverture ────────────────────────────────────────────────
s += [Spacer(1, 25 * mm),
      Paragraph("EazySmartNC", ParagraphStyle("t", fontName="SB", fontSize=38, leading=44, textColor=VERT)),
      Paragraph(T("Pages, VCP et Configuration", "Pages, VCP and Configuration"),
                ParagraphStyle("t2", fontName="S", fontSize=20, leading=26, textColor=GRIS)),
      Spacer(1, 8),
      P(T("Ce guide explique tout ce qui est nouveau dans la version de décembre 2026 : la page Configuration, "
          "la disposition des pages (chacun place ses écrans comme il veut), l'atelier des VCP avec ses vignettes, "
          "les groupes de boutons, le mode pouces, le PLC EazySmartNC et la page MDI.",
          "This guide explains everything new in the December 2026 version: the Configuration page, "
          "page layout (everyone arranges their screens the way they like), the VCP workshop with its thumbnails, "
          "button groups, inch mode, the EazySmartNC PLC and the MDI page.")),
      Spacer(1, 6),
      img("c01.png", T("La page Mode manuel livrée par défaut : DRO, broche/avance, messages CNC12, vue 3D et le VCP à droite.",
                       "The Manual mode page as shipped: DROs, spindle/feed, CNC12 messages, 3D view and the VCP on the right.")),
      ]
if not FR:
    s += [encadre("About the screenshots", [P(
        "The English translation of the interface is still in progress, so the screenshots show the French screens. "
        "Each button name is given in French as it appears on screen, followed by its English meaning in brackets.")],
        ORANGE, colors.HexColor("#fdf3ea"))]
s += [PageBreak()]

# ── 1. Configuration ──────────────────────────────────────────
s += [P(T("1. La page Configuration", "1. The Configuration page"), "h1"),
      P(T("Le bouton " + B("Configuration") + " en haut de toutes les pages regroupe les réglages. À gauche, les rubriques :",
          "The " + B("Configuration") + " button at the top of every page gathers all settings. The sections on the left:")),
      tableau([
          (B("Machine"), T("Vos machines (une machine = un dossier). Type de machine, courses, table, broche, calage du modèle 3D. "
                           "« Rendre active » choisit la machine utilisée partout.",
                           "Your machines (one machine = one folder). Machine type, travels, table, spindle, 3D model alignment. "
                           "<b>Rendre active</b> (Make active) selects the machine used everywhere.")),
          (B("Langue", "Language"), T("Langue de l'interface (prise en compte au prochain démarrage).",
                                       "Interface language (applied at the next start).")),
          (B("Affichage", "Display"), T("Mode clair / sombre et réglages d'affichage.", "Light / dark mode and display settings.")),
          (B("Liaison CNC12", "CNC12 link"), T("État de la connexion, PLC EazySmartNC, mode hors ligne, journal de diagnostic, "
                                                "montée en vitesse de la broche, manivelle en 3D ROT.",
                                                "Connection status, EazySmartNC PLC, offline mode, diagnostic log, "
                                                "spindle ramp-up time, handwheel in 3D ROT.")),
          (B("Unités", "Units"), T("Millimètres ou pouces (voir chapitre 6).", "Millimetres or inches (see chapter 6).")),
          (B("Dossiers", "Folders"), T("Où EazySmartNC range programmes, machines, table d'outils et langues.",
                                        "Where EazySmartNC stores programs, machines, tool table and languages.")),
          (B("Programmes", "Programs"), T("Réglages par défaut des nouveaux programmes.", "Default settings for new programs.")),
          (B("Disposition", "Layout"), T("La disposition des pages Mode manuel, Exécution et MDI, et l'atelier des VCP (chapitres 2 à 5).",
                                          "Layout of the Manual, Execution and MDI pages, and the VCP workshop (chapters 2 to 5).")),
      ]),
      Spacer(1, 6),
      img("k_liaison.png", T("Configuration → Liaison CNC12.", "Configuration → Liaison CNC12 (CNC12 link).")),
      PageBreak()]

# ── 2. Disposition ────────────────────────────────────────────
s += [P(T("2. La disposition des pages", "2. Page layout"), "h1"),
      P(T("Chaque morceau des pages Mode manuel, Exécution et MDI se déplace, s'étire et change de couleur : cotes, outil, "
          "avance, boutons, liste, vue 3D, VCP… Vous voyez la vraie page pendant que vous la modifiez.",
          "Every piece of the Manual, Execution and MDI pages can be moved, resized and recoloured: DROs, tool, feed, buttons, "
          "list, 3D view, VCP… You see the real page while you edit it.")),
      P(T("Pour commencer", "Getting started"), "h2"),
      *N([T("Configuration → " + B("Disposition") + ", choisissez la page dans la liste " + B("Page") + ".",
            "Configuration → " + B("Disposition", "Layout") + ", pick the page in the " + B("Page") + " list."),
          T("La page est " + B("Verrouillée") + " : rien ne bouge par erreur. Softkey " + B("Déverrouiller") + ".",
            "The page is " + B("Verrouillée", "Locked") + ": nothing moves by mistake. Press the " + B("Déverrouiller", "Unlock") + " softkey."),
          T("Softkey " + B("Modifier la page") + " : la vraie page s'ouvre en mode modification.",
            "Press " + B("Modifier la page", "Edit the page") + ": the real page opens in edit mode."),
          T("Quand c'est fini : " + B("Enregistrer") + " dans le panneau, puis " + B("Verrouiller") + ".",
            "When done: " + B("Enregistrer", "Save") + " in the panel, then " + B("Verrouiller", "Lock") + ".")]),
      img("k_dispo_verrou.png", T("Page verrouillée.", "Locked page.")),
      img("k_dispo_modif.png", T("Page déverrouillée (« Modifiable »).", "Unlocked page (« Modifiable » = editable).")),
      img("k_dispo_softkeys.png", T("Les softkeys de la disposition.", "The layout softkeys.")),
      tableau([
          (B("Modifier la page", "Edit the page"), T("Ouvre la page en modification.", "Opens the page for editing.")),
          (B("Pupitre du VCP CNC12", "CNC12 VCP panel"), T("Remplace notre pupitre de la page par le VCP de CNC12 (la peau active, avec ses boutons à leur place).",
                                                            "Replaces our panel on the page with the CNC12 VCP (the active skin, buttons in place).")),
          (B("Notre pupitre", "Our panel"), T("L'inverse : remet le pupitre EazySmartNC.", "The opposite: puts the EazySmartNC panel back.")),
          (B("Disposition d'origine", "Original layout"), T("Revient à la disposition livrée.", "Goes back to the shipped layout.")),
          (B("Mon VCP (atelier)", "My VCP (workshop)"), T("Ouvre l'atelier des VCP (chapitre 4).", "Opens the VCP workshop (chapter 4).")),
          (B("Verrouiller / Déverrouiller", "Lock / Unlock"), T("Protège la page.", "Protects the page.")),
      ]),
      PageBreak()]

# ── 3. Modifier une page ──────────────────────────────────────
s += [P(T("3. Modifier une page", "3. Editing a page"), "h1"),
      img("c04.png", T("Mode modification : la page reste visible, la grille apparaît, le panneau est à droite (le bouton ◂▸ le passe à gauche).",
                       "Edit mode: the page stays visible, the grid appears, the panel is on the right (the ◂▸ button moves it to the left).")),
      P(T("Les gestes", "Gestures"), "h2"),
      *L([T("<b>Glisser</b> un élément : le déplacer.", "<b>Drag</b> an element: move it."),
          T("<b>Bords / coins</b> : l'étirer. Un cadre entre deux voisins agrandit l'un et réduit l'autre.",
            "<b>Edges / corners</b>: resize it. A border shared by two neighbours grows one and shrinks the other."),
          T("<b>Flèches</b> du clavier : déplacer d'une case. <b>Suppr</b> : retirer.",
            "Keyboard <b>arrows</b>: move by one cell. <b>Delete</b>: remove."),
          T("Les cases X, Y, Larg., Haut. du panneau règlent la position et la taille au chiffre près.",
            "The X, Y, Larg. (width) and Haut. (height) boxes set position and size exactly.")]),
      P(T("La liste des éléments", "The element list"), "h2"),
      P(T("Le champ de recherche en haut du panneau filtre la liste. Elle a trois rubriques :",
          "The search box at the top of the panel filters the list. It has three sections:")),
      *L([T("<b>EazySmartNC</b> : nos éléments (cotes, outil, avance, barres d'override, boutons Feed hold / Stop / Reset, messages CNC12, vue 3D, cadres, étiquettes…). "
            "Une coche ✓ veut dire « déjà sur la page ».",
            "<b>EazySmartNC</b>: our elements (DROs, tool, feed, override bars, Feed hold / Stop / Reset buttons, CNC12 messages, 3D view, frames, labels…). "
            "A ✓ means “already on the page”."),
          T("<b>Mes VCP (atelier)</b> : vos VCP, avec leur vignette (chapitre 4).", "<b>Mes VCP</b> (My VCPs): your VCPs, with their thumbnail (chapter 4)."),
          T("<b>Boutons Centroid</b> : tous les boutons du VCP de CNC12, un par un, avec leur image.",
            "<b>Boutons Centroid</b> (Centroid buttons): every button of the CNC12 VCP, one by one, with its picture.")]),
      P(T("Choisir un élément, " + B("Ajouter") + " : il arrive dans un espace libre, à vous de le placer.",
          "Select an element, " + B("Ajouter", "Add") + ": it lands in a free space, then you place it.")),
      Table([[imgc("k_palette_vcp.png", T("Recherche « VCP » : la rubrique Mes VCP.", "Search “VCP”: the My VCPs section."), W * 0.46),
              imgc("k_palette_cycle.png", T("Recherche « cycle » : Départ cycle seul.", "Search “cycle”: Cycle Start on its own."), W * 0.46)]],
            colWidths=[W / 2, W / 2]),
      P(T("Couleurs", "Colours"), "h2"),
      P(T("Élément sélectionné : " + B("Cadre") + ", " + B("Fond") + " et " + B("Texte") + " choisissent ses couleurs, pour le mode clair ou le mode sombre (liste "
          + B("Couleurs pour") + "). " + B("Couleurs d'origine") + " les remet.",
          "Selected element: " + B("Cadre", "Border") + ", " + B("Fond", "Background") + " and " + B("Texte", "Text") +
          " pick its colours, for light or dark mode (" + B("Couleurs pour", "Colours for") + " list). " +
          B("Couleurs d'origine", "Original colours") + " resets them.")),
      P(T("Boutons de fin", "Finishing"), "h2"),
      *L([T(B("Enregistrer") + " : enregistre la page (elle reste modifiable jusqu'à Verrouiller).",
            B("Enregistrer", "Save") + ": saves the page (it stays editable until you lock it)."),
          T(B("Annuler") + " : abandonne les changements.", B("Annuler", "Cancel") + ": discards the changes."),
          T(B("D'origine") + " : remet la disposition livrée dans l'éditeur (rien n'est enregistré tant que vous n'appuyez pas sur Enregistrer).",
            B("D'origine", "Original") + ": puts the shipped layout back in the editor (nothing is saved until you press Save).")]),
      encadre(T("Sécurité : Stop et Feed hold toujours présents", "Safety: Stop and Feed hold always present"), [P(
          T("Chaque page doit garder un Stop et un Feed hold (les nôtres ou ceux de Centroid, seuls ou dans un VCP). "
            "Si vous essayez de retirer le dernier, la page vous prévient et le garde. Les arrêts d'urgence et les boutons "
            "de validation doivent toujours être câblés en dur sur la machine : l'écran ne les remplace pas.",
            "Every page must keep a Stop and a Feed hold (ours or Centroid's, on their own or inside a VCP). "
            "If you try to remove the last one, the page warns you and keeps it. Emergency stops and enable buttons must always "
            "be hard-wired on the machine: the screen never replaces them."))], ORANGE, colors.HexColor("#fdf3ea")),
      Spacer(1, 8),
      P(T("Poser un bouton seul (exemple : Cycle Start)", "Placing a single button (example: Cycle Start)"), "h2"),
      P(T("Quand il manque de la place dans un VCP, un bouton peut vivre seul sur la page : tapez « cycle » dans la recherche, "
          "prenez " + B("Départ cycle") + " (image Centroid) ou " + B("Bouton Départ cycle") + " (le nôtre), " + B("Ajouter") +
          ", puis glissez-le où il reste de la place et donnez-lui sa taille. Il marche exactement comme dans un VCP.",
          "When a VCP is short of space, a button can live on its own on the page: type “cycle” in the search box, pick "
          + B("Départ cycle", "Cycle Start, Centroid picture") + " or " + B("Bouton Départ cycle", "our Cycle Start button") + ", "
          + B("Ajouter", "Add") + ", then drag it to a free spot and size it. It works exactly as inside a VCP.")),
      PageBreak()]

# ── 4. Groupes ────────────────────────────────────────────────
s += [P(T("4. Les groupes de boutons", "4. Button groups"), "h1"),
      P(T("Deux façons de grouper des boutons :", "Two ways to group buttons:")),
      P(T("Un cadre sur la page", "A frame on the page"), "h2"),
      *N([T("Dans Modifier la page, ajoutez un " + B("Cadre") + " (recherche « cadre »).",
            "In page edit, add a " + B("Cadre", "Frame") + " (search “cadre”)."),
          T("Posez vos boutons dedans (par exemple Départ cycle, Feed hold, Stop).",
            "Put your buttons inside it (for example Cycle Start, Feed hold, Stop)."),
          T("Donnez-lui ses couleurs avec Cadre / Fond.", "Give it colours with Cadre / Fond (Border / Background).")]),
      img("k_groupe.png", T("Un cadre est un groupe : on le déplace (1 → 2), tout ce qui est entièrement dedans suit.",
                            "A frame is a group: move it (1 → 2) and everything fully inside follows."), W * 0.8),
      *L([T("Quand vous <b>déplacez</b> le cadre, tout ce qui est entièrement dedans suit.",
            "When you <b>move</b> the frame, everything fully inside it follows."),
          T("Quand vous l'<b>étirez</b>, les boutons s'étirent avec lui ; il ne peut pas devenir plus petit que ce qu'il contient.",
            "When you <b>resize</b> it, the buttons scale with it; it cannot become smaller than its contents.")]),
      P(T("Un petit VCP réutilisable", "A small reusable VCP"), "h2"),
      P(T("Dans l'atelier (chapitre 5), " + B("+ Nouveau VCP") + " → " + B("D'un VCP vide") + ", mettez-y vos boutons, enregistrez, "
          "puis posez-le depuis la rubrique « Mes VCP » de n'importe quelle page. Le même petit VCP peut être posé sur plusieurs pages : "
          "le modifier une fois change toutes les pages.",
          "In the workshop (chapter 5), " + B("+ Nouveau VCP", "+ New VCP") + " → " + B("D'un VCP vide", "From an empty VCP") +
          ", add your buttons, save, then place it from the “Mes VCP” section of any page. The same small VCP can sit on several pages: "
          "editing it once updates every page.")),
      tableau([(T("Cadre", "Frame"), T("Groupe propre à une page.", "A group for one page only.")),
               (T("Petit VCP", "Small VCP"), T("Groupe qu'on retrouve partout, modifié une seule fois.", "A group you reuse everywhere, edited once."))],
              (0.25, 0.75)),
      PageBreak()]

# ── 5. Atelier VCP ────────────────────────────────────────────
s += [P(T("5. L'atelier des VCP", "5. The VCP workshop"), "h1"),
      P(T("Configuration → Disposition → softkey " + B("Mon VCP (atelier)") + ". Un VCP est un pupitre de boutons (Centroid ou EazySmartNC) "
          "que vous composez une fois et posez sur les pages. Vous pouvez en avoir autant que vous voulez.",
          "Configuration → Disposition → " + B("Mon VCP (atelier)", "My VCP (workshop)") + " softkey. A VCP is a panel of buttons "
          "(Centroid or EazySmartNC) you build once and place on the pages. You can have as many as you like.")),
      img("c08.png", T("L'atelier : la bibliothèque MES VCP à gauche, le VCP choisi en grand au milieu, la liste des boutons à droite.",
                       "The workshop: the MES VCP library (my VCPs) on the left, the selected VCP large in the middle, the button list on the right."), hmax=118 * mm),
      P(T("La colonne MES VCP", "The MES VCP column"), "h2"),
      *L([T("Chaque VCP est une <b>vignette</b> (une vraie image du VCP) avec son nom dessous. Celui en cours est entouré d'orange.",
            "Each VCP is a <b>thumbnail</b> (a real picture of the VCP) with its name underneath. The current one has an orange border."),
          T("<b>Un clic</b> sur une vignette l'ouvre en grand pour le modifier, dans la même fenêtre. S'il reste des modifications non enregistrées, l'atelier demande d'abord.",
            "<b>One click</b> on a thumbnail opens it large for editing, in the same window. If there are unsaved changes, the workshop asks first."),
          T("En haut, le titre donne le nom du VCP et les pages où il est posé.", "At the top, the title shows the VCP name and the pages it is placed on.")]),
      tableau([
          (B("+ Nouveau VCP", "+ New VCP"), T("Part du VCP de CNC12 (tous ses boutons) ou d'un VCP vide, puis demande un nom.",
                                               "Starts from the CNC12 VCP (all its buttons) or from an empty VCP, then asks for a name.")),
          (B("Dupliquer", "Duplicate"), T("Copie le VCP tel qu'il est à l'écran : idéal pour une variante d'une page.",
                                          "Copies the VCP as shown on screen: ideal for a variant for one page.")),
          (B("Renommer", "Rename"), T("Change le nom affiché sous la vignette et dans les pages.", "Changes the name shown under the thumbnail and in the pages.")),
          (B("Supprimer", "Delete"), T("Supprime le VCP ; s'il est posé sur des pages, l'atelier le dit et le retire de ces pages. « Mon VCP » ne se supprime pas.",
                                       "Deletes the VCP; if it is placed on pages, the workshop says so and removes it from those pages. “Mon VCP” cannot be deleted.")),
          (B("Repartir du VCP de CNC12", "Restart from the CNC12 VCP"), T("Remplace le VCP en cours par le VCP complet de CNC12.",
                                                                           "Replaces the current VCP with the full CNC12 VCP.")),
          (B("Poser dans la page…", "Place on page…"), T("Met ce VCP à la place du pupitre d'une page, puis ouvre la page pour le placer.",
                                                          "Puts this VCP in place of a page's panel, then opens the page so you can position it.")),
      ]),
      img("c10.png", T("+ Nouveau VCP : partir du VCP de CNC12 ou d'un VCP vide.", "+ New VCP: start from the CNC12 VCP or from an empty one."), W * 0.55),
      P(T("Le VCP d'origine CNC12", "The original CNC12 VCP"), "h2"),
      P(T("La dernière vignette, " + B("VCP d'origine CNC12") + ", montre le VCP de CNC12 tel qu'il est (peau active), en lecture seule : "
          "on ne peut pas l'abîmer. " + B("Dupliquer") + " en fait un VCP à vous. On peut aussi le poser tel quel sur une page : il suit alors toujours CNC12.",
          "The last thumbnail, " + B("VCP d'origine CNC12", "original CNC12 VCP") + ", shows the CNC12 VCP as it is (active skin), read-only: "
          "you cannot damage it. " + B("Dupliquer", "Duplicate") + " turns it into a VCP of your own. You can also place it as-is on a page: it then always follows CNC12.")),
      img("c09.png", T("Le VCP d'origine CNC12, en lecture seule.", "The original CNC12 VCP, read-only."), hmax=110 * mm),
      P(T("Modifier les boutons d'un VCP", "Editing a VCP's buttons"), "h2"),
      P(T("Dans l'atelier, on modifie le VCP comme une page : glisser, étirer, Ajouter / Retirer depuis la liste de droite, couleurs, puis "
          + B("Enregistrer") + ". Toutes les pages qui ont ce VCP se mettent à jour aussitôt.",
          "In the workshop you edit the VCP just like a page: drag, resize, Add / Remove from the list on the right, colours, then "
          + B("Enregistrer", "Save") + ". Every page that has this VCP updates immediately.")),
      P(T("Depuis une page", "From a page"), "h2"),
      P(T("En modification de page, cliquez sur un VCP posé : le panneau affiche son nom et le bouton " + B("Modifier ce VCP dans l'atelier…") +
          ". La page est enregistrée, puis l'atelier s'ouvre directement sur ce VCP.",
          "In page edit, click a placed VCP: the panel shows its name and the " + B("Modifier ce VCP dans l'atelier…", "Edit this VCP in the workshop") +
          " button. The page is saved, then the workshop opens directly on that VCP.")),
      img("k_panneau_vcp.png", T("VCP sélectionné dans une page.", "A VCP selected on a page."), W * 0.42),
      P(T("Un VCP posé sur une page garde ses proportions : quand vous étirez son cadre, la largeur et la hauteur bougent ensemble, "
          "le cadre reste collé au VCP (pas de marge vide).",
          "A VCP on a page keeps its proportions: when you resize its frame, width and height change together and the frame stays "
          "tight around the VCP (no empty margins).")),
      PageBreak()]

# ── 6. Unités ─────────────────────────────────────────────────
s += [P(T("6. Millimètres ou pouces", "6. Millimetres or inches"), "h1"),
      img("k_unites.png", T("Configuration → Unités.", "Configuration → Unités (Units).")),
      tableau([
          (B("Automatique : comme CNC12", "Automatic: like CNC12"), T("Suit le réglage de CNC12 (cncmcfg.xml). C'est le réglage conseillé.",
                                                                       "Follows the CNC12 setting (cncmcfg.xml). This is the recommended setting.")),
          (B("Millimètres (G21)", "Millimetres"), T("Forcé en mm.", "Forced to mm.")),
          (B("Pouces (G20)", "Inches"), T("Forcé en pouces.", "Forced to inches.")),
      ]),
      P(T("En pouces", "In inches"), "h2"),
      *L([T("Les blocs et le BLK FORM se saisissent en pouces : cotes (4 décimales), avances en in/min, in/rev ou in/tooth, Vc en SFM.",
            "Blocks and BLK FORM are entered in inches: dimensions (4 decimals), feeds in in/min, in/rev or in/tooth, cutting speed in SFM."),
          T("La table d'outils, les contours, les fichiers de points, le convertisseur DXF et l'usinage 3D suivent aussi l'unité. "
            "Un DXF sans unité écrite est lu dans l'unité choisie.",
            "The tool table, contours, point files, DXF converter and 3D machining follow the unit too. A DXF with no unit written in it is read in the chosen unit."),
          T("Le G-code sort avec G20, cotes en pouces et avances en pouces/min.",
            "The G-code comes out with G20, dimensions in inches and feeds in inches/min."),
          T("Les programmes restent enregistrés en mm : on peut changer d'unité à tout moment puis regénérer le G-code.",
            "Programs are always stored in mm: you can switch units at any time and regenerate the G-code."),
          T("Les DRO, l'avance et le MDI affichent l'unité de CNC12 (ce sont ses valeurs).",
            "The DROs, feed and MDI show CNC12's unit (they are CNC12's values)."),
          T("Le pas des tarauds reste en mm (pouce : 25,4 / filets par pouce).",
            "Tap pitch stays in mm (inch taps: 25.4 / threads per inch).")]),
      PageBreak()]

# ── 7. PLC ────────────────────────────────────────────────────
s += [P(T("7. Le PLC EazySmartNC", "7. The EazySmartNC PLC"), "h1"),
      P(T("Au premier lancement, EazySmartNC propose d'installer son PLC. On peut aussi y revenir par Configuration → Liaison CNC12 → "
          + B("Fonctions et installation…") + ". Le PLC EazySmartNC est le PLC d'origine de votre Acorn (fraisage) avec un bloc EazySmartNC en plus : "
          "votre câblage (Wizard : arrêt d'urgence, fins de course, broche…) est gardé, et votre PLC actuel est sauvegardé avant.",
          "On first launch, EazySmartNC offers to install its PLC. You can come back to it from Configuration → Liaison CNC12 → "
          + B("Fonctions et installation…", "Functions and installation…") + ". The EazySmartNC PLC is your Acorn's original (mill) PLC with an extra EazySmartNC block: "
          "your wiring (Wizard: E-stop, limits, spindle…) is kept, and your current PLC is backed up first.")),
      img("c13.png", T("Les fonctions à cocher.", "The functions you can tick."), W * 0.75),
      tableau([
          (T("Jog par le PLC et manivelle en 3D ROT", "PLC jog and handwheel in 3D ROT"),
           T("Trois avances ×1 / ×10 / ×100 prises dans la config CNC12. Avec une rotation de pièce (3D ROT), le jog et la manivelle suivent les axes de la pièce.",
             "Three speeds ×1 / ×10 / ×100 taken from the CNC12 config. With a part rotation (3D ROT), jog and handwheel follow the part axes.")),
          (T("Départ cycle protégé", "Protected cycle start"),
           T("Le Départ cycle (manivelle, clavier, VCP) ne lance le programme que depuis la page Exécution.",
             "Cycle Start (handwheel, keyboard, VCP) only starts the program from the Execution page.")),
          (T("Stop de la manivelle pendant un programme", "Handwheel stop during a program"),
           T("Le Stop de la manivelle fait d'abord une pause ; EazySmartNC propose alors Stop interne (reprise possible) ou Dégagement manuel.",
             "The handwheel Stop first pauses; EazySmartNC then offers an internal Stop (resume possible) or manual retract.")),
          (T("Broche gardée en route après une ligne MDI", "Spindle kept running after an MDI line"),
           T("Un M3 / M4 en MDI garde la broche en route après la ligne. Coupée par M5, Arrêt broche, Stop ou arrêt d'urgence.",
             "An M3 / M4 in MDI keeps the spindle running after the line. Stopped by M5, spindle stop, Stop or E-stop.")),
      ], (0.34, 0.66)),
      encadre(T("Important", "Important"), L([
          T("CNC12 doit être fermé pendant l'installation : EazySmartNC lance l'installeur puis se ferme.",
            "CNC12 must be closed during installation: EazySmartNC starts the installer and then closes."),
          T("Après l'installation, <b>coupez la carte Acorn 30 secondes</b> puis relancez CNC12. Sans cela le nouveau PLC ne tourne pas à la bonne cadence "
            "et le jog en 3D ROT ne bouge pas (EazySmartNC vous prévient).",
            "After installing, <b>power the Acorn board off for 30 seconds</b>, then restart CNC12. Otherwise the new PLC does not run at the right rate "
            "and 3D ROT jog does not move (EazySmartNC warns you)."),
          T("Pour revenir en arrière : REMETTRE_PLC_ORIGINE.bat dans le dossier plc.",
            "To go back: REMETTRE_PLC_ORIGINE.bat in the plc folder.")]), ORANGE, colors.HexColor("#fdf3ea")),
      PageBreak()]

# ── 8. Divers ─────────────────────────────────────────────────
s += [P(T("8. Autres nouveautés", "8. Other changes"), "h1"),
      P(T("Page MDI : texte doublé", "MDI page: text twice as large"), "h2"),
      P(T("Le programme MDI s'écrit maintenant en gros caractères, lisibles de loin à la machine.",
          "The MDI program is now written in large characters, readable from a distance at the machine.")),
      img("k_mdi.png", T("La page MDI.", "The MDI page."), W * 0.7),
      P(T("Disposition livrée par défaut", "Default layout"), "h2"),
      P(T("Une machine qui n'a pas encore sa disposition reçoit celle de l'auteur (pages Mode manuel, Exécution et MDI, et ses VCP). "
          "Au premier " + B("Enregistrer") + ", elle est recopiée dans le dossier de votre machine, puis vous la modifiez à votre goût.",
          "A machine that has no layout yet gets the author's (Manual, Execution and MDI pages, and its VCPs). "
          "At the first " + B("Enregistrer", "Save") + " it is copied into your machine folder, then you adjust it to your liking.")),
      img("c15.png", T("La page Exécution livrée par défaut.", "The Execution page as shipped."), hmax=95 * mm),
      P(T("Capture d'écran", "Screenshot"), "h2"),
      P(T("<b>Ctrl + Maj + F12</b> enregistre une image de la fenêtre active dans Images\\EazySmartNC. Pratique pour envoyer un retour ou un bug.",
          "<b>Ctrl + Shift + F12</b> saves a picture of the active window in Pictures\\EazySmartNC. Handy to send feedback or a bug report.")),
      Spacer(1, 6),
      encadre(T("Version de test", "Test version"), [P(T(
          "EazySmartNC est en phase de test. Testez d'abord en l'air, et envoyez vos remarques avec le rapport (journaux) : "
          "chaque retour aide à l'améliorer. Merci !",
          "EazySmartNC is in its test phase. Always test in the air first, and send your remarks with the report (logs): "
          "every bit of feedback helps improve it. Thank you!"))]),
      ]

doc.build(s)
print("OK", SORTIE + "/" + nom)
