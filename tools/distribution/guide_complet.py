# Guide complet EazySmartNC (FR + EN) — 28/12/2026
# python3 guide_complet.py fr|en sortie.pdf
import sys, os
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Image, Table,
                                TableStyle, PageBreak, KeepTogether, CondPageBreak)
from reportlab.platypus.tableofcontents import TableOfContents
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from PIL import Image as PImage

LANG = sys.argv[1] if len(sys.argv) > 1 else "fr"
SORTIE = sys.argv[2] if len(sys.argv) > 2 else f"guide_{LANG}.pdf"
FR = LANG == "fr"
def T(fr, en): return fr if FR else en

D = "/usr/share/fonts/truetype/dejavu/"
pdfmetrics.registerFont(TTFont("S", D + "DejaVuSans.ttf"))
pdfmetrics.registerFont(TTFont("SB", D + "DejaVuSans-Bold.ttf"))
pdfmetrics.registerFont(TTFont("SI", D + "DejaVuSans-Oblique.ttf"))
pdfmetrics.registerFontFamily("S", normal="S", bold="SB", italic="SI", boldItalic="SB")

CROP = "/home/claude/guide/crop/"
VCP = "/home/claude/eazysmartnc/docs/images/guide-vcp/"
LOGO = "/home/claude/eazysmartnc/icons/logo/eazysmartnc-logo-clair.png"
VERT = colors.HexColor("#2f6b4f"); GRIS = colors.HexColor("#4a5058")
ROUGE = colors.HexColor("#b3261e"); ORANGE = colors.HexColor("#c8691a")
FOND = colors.HexColor("#eef3ef")

st = {
    "h1": ParagraphStyle("h1", fontName="SB", fontSize=18, leading=22, textColor=VERT, spaceBefore=2, spaceAfter=9),
    "h2": ParagraphStyle("h2", fontName="SB", fontSize=13, leading=16, textColor=GRIS, spaceBefore=10, spaceAfter=4),
    "h3": ParagraphStyle("h3", fontName="SB", fontSize=10.8, leading=14, textColor=VERT, spaceBefore=7, spaceAfter=3),
    "p": ParagraphStyle("p", fontName="S", fontSize=10, leading=14, spaceAfter=5),
    "li": ParagraphStyle("li", fontName="S", fontSize=10, leading=13.6, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cap": ParagraphStyle("cap", fontName="SI", fontSize=8.5, leading=11, textColor=GRIS, alignment=1, spaceAfter=8),
    "td": ParagraphStyle("td", fontName="S", fontSize=9, leading=11.8),
    "tdb": ParagraphStyle("tdb", fontName="SB", fontSize=9, leading=11.8),
    "box": ParagraphStyle("box", fontName="S", fontSize=9.6, leading=13.2),
    "toc1": ParagraphStyle("toc1", fontName="S", fontSize=10.5, leading=15, leftIndent=8),
    "toc2": ParagraphStyle("toc2", fontName="S", fontSize=9, leading=12, leftIndent=24, textColor=GRIS),
    "titre": ParagraphStyle("titre", fontName="SB", fontSize=26, leading=32, textColor=VERT, alignment=1),
    "stitre": ParagraphStyle("stitre", fontName="S", fontSize=13, leading=18, textColor=GRIS, alignment=1),
}
W = A4[0] - 36 * mm


def P(t, s="p"): return Paragraph(t, st[s])
def L(items): return [Paragraph(i, st["li"], bulletText="•") for i in items]
def N(items): return [Paragraph(i, st["li"], bulletText=f"{k}.") for k, i in enumerate(items, 1)]


class H(Paragraph):
    """Titre repris dans le sommaire."""
    def __init__(self, txt, niveau):
        super().__init__(txt, st["h1" if niveau == 0 else "h2"]); self.niveau = niveau


def h1(t): return [PageBreak(), H(t, 0)]
def h2(t): return [CondPageBreak(40 * mm), H(t, 1)]
def h3(t): return P(t, "h3")


def img(name, legende="", largeur=W, hmax=150 * mm):
    p = CROP + name if os.path.exists(CROP + name) else name
    w, h = PImage.open(p).size
    lw = largeur; hh = lw * h / w
    if hh > hmax: hh = hmax; lw = hh * w / h
    out = [Spacer(1, 2), Image(p, lw, hh)]
    if legende: out.append(P(legende, "cap"))
    else: out.append(Spacer(1, 6))
    return KeepTogether(out)


def I(base, legende="", **kw):
    """Capture dans la langue du guide (fr_xxx.png / en_xxx.png), sinon la française."""
    n = f"{LANG}_{base}.png"
    if not os.path.exists(CROP + n): n = f"fr_{base}.png"
    return img(n, legende, **kw)


def tab(rows, col1=48 * mm, entete=None):
    data = []
    if entete: data.append([P(entete[0], "tdb"), P(entete[1], "tdb")])
    for a, b in rows: data.append([P(a, "tdb"), P(b, "td")])
    t = Table(data, colWidths=[col1, W - col1], repeatRows=1 if entete else 0)
    sty = [("VALIGN", (0, 0), (-1, -1), "TOP"), ("GRID", (0, 0), (-1, -1), 0.4, colors.HexColor("#c9d1cc")),
           ("LEFTPADDING", (0, 0), (-1, -1), 4), ("RIGHTPADDING", (0, 0), (-1, -1), 4),
           ("TOPPADDING", (0, 0), (-1, -1), 2.5), ("BOTTOMPADDING", (0, 0), (-1, -1), 2.5)]
    if entete: sty.append(("BACKGROUND", (0, 0), (-1, 0), FOND))
    t.setStyle(TableStyle(sty))
    return t


def boite(titre, texte, couleur=VERT):
    c = [P(f"<b>{titre}</b>", "box"), Spacer(1, 2)] + ([P(texte, "box")] if isinstance(texte, str) else texte)
    t = Table([[c]], colWidths=[W])
    t.setStyle(TableStyle([("BOX", (0, 0), (-1, -1), 1.2, couleur), ("BACKGROUND", (0, 0), (-1, -1), colors.HexColor("#f7f9f7")),
                           ("LEFTPADDING", (0, 0), (-1, -1), 8), ("RIGHTPADDING", (0, 0), (-1, -1), 8),
                           ("TOPPADDING", (0, 0), (-1, -1), 6), ("BOTTOMPADDING", (0, 0), (-1, -1), 6)]))
    return KeepTogether([Spacer(1, 3), t, Spacer(1, 6)])


def attention(t): return boite(T("Attention", "Caution"), t, ROUGE)
def astuce(t): return boite(T("Astuce", "Tip"), t, VERT)


class Doc(BaseDocTemplate):
    def __init__(self, f):
        super().__init__(f, pagesize=A4, leftMargin=18 * mm, rightMargin=18 * mm, topMargin=17 * mm, bottomMargin=16 * mm,
                         title=T("EazySmartNC — Guide complet", "EazySmartNC — Complete guide"), author="EazySmartNC")
        fr = Frame(self.leftMargin, self.bottomMargin, self.width, self.height, id="f")
        self.addPageTemplates([PageTemplate("p", [fr], onPage=self.deco)])

    def deco(self, c, d):
        if d.page == 1: return
        c.saveState(); c.setFont("S", 8); c.setFillColor(GRIS)
        c.drawString(18 * mm, 9 * mm, T("EazySmartNC — Guide complet — version de test, décembre 2026",
                                        "EazySmartNC — Complete guide — test version, December 2026"))
        c.drawRightString(A4[0] - 18 * mm, 9 * mm, str(d.page))
        c.setStrokeColor(VERT); c.setLineWidth(0.6); c.line(18 * mm, A4[1] - 12 * mm, A4[0] - 18 * mm, A4[1] - 12 * mm)
        c.restoreState()

    def afterFlowable(self, f):
        if isinstance(f, H):
            txt = f.getPlainText(); key = "h%d" % id(f)
            self.canv.bookmarkPage(key)
            self.canv.addOutlineEntry(txt, key, level=f.niveau, closed=f.niveau == 0)
            self.notify("TOCEntry", (f.niveau, txt, self.page, key))


S = []
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "guide_contenu.py"), encoding="utf-8").read())

def aplatir(l):
    for x in l:
        if isinstance(x, list): yield from aplatir(x)
        else: yield x
S = list(aplatir(S))
doc = Doc(SORTIE)
doc.multiBuild(S)
print("OK", SORTIE)
