# Plan de fabrication A3 (3 folios) de la pièce de démo EazySmartNC.
import math, sys
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from geometrie import *

D = '/usr/share/fonts/truetype/dejavu/'
pdfmetrics.registerFont(TTFont('F', D + 'DejaVuSansCondensed.ttf'))
pdfmetrics.registerFont(TTFont('FB', D + 'DejaVuSansCondensed-Bold.ttf'))
PW, PH = 420, 297
EPAIS, FIN = 0.5, 0.25          # traits (mm)
TXT = 3.0                       # hauteur des cotes (mm)

c = canvas.Canvas(sys.argv[1], pagesize=(PW * mm, PH * mm))
c.setTitle('Pièce de démonstration EazySmartNC — plan de fabrication')
c.setAuthor('Jb — EazySmartNC')

def debut_page():
    c.scale(mm, mm)
    c.setLineJoin(1); c.setLineCap(1)

def lw(v): c.setLineWidth(v)

def texte(x, y, s, h=TXT, gras=False, centre=False, droite=False, angle=0):
    c.saveState(); c.translate(x, y); c.rotate(angle)
    c.setFont('FB' if gras else 'F', h * 1.38)       # corps ≈ hauteur des capitales
    if centre: c.drawCentredString(0, 0, s)
    elif droite: c.drawRightString(0, 0, s)
    else: c.drawString(0, 0, s)
    c.restoreState()

def larg(s, h=TXT, gras=False):
    return pdfmetrics.stringWidth(s, 'FB' if gras else 'F', h * 1.38)

class Vue:
    def __init__(s, ox, oy, ech, x0=0, y0=0):
        s.ox, s.oy, s.e, s.x0, s.y0 = ox, oy, ech, x0, y0
    def p(s, x, y):
        return s.ox + (x - s.x0) * s.e, s.oy + (y - s.y0) * s.e
    def ligne(s, x1, y1, x2, y2):
        a, b = s.p(x1, y1), s.p(x2, y2); c.line(*a, *b)
    def arc(s, cx, cy, r, a0, a1):
        if a1 < a0: a1 += 360
        n = max(8, int((a1 - a0) / 4))
        pts = [s.p(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
                   cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
        pa = c.beginPath(); pa.moveTo(*pts[0])
        for q in pts[1:]: pa.lineTo(*q)
        c.drawPath(pa, stroke=1, fill=0)
    def entites(s, liste):
        for e in liste:
            if e[0] == 'L': s.ligne(*e[1:])
            elif e[0] == 'A': s.arc(*e[1:])
            elif e[0] == 'C': s.arc(e[1], e[2], e[3], 0, 360)
    def axe(s, x, y, d):
        c.saveState(); lw(0.18); c.setDash([4, 1, 0.6, 1])
        s.ligne(x - d, y, x + d, y); s.ligne(x, y - d, x, y + d); c.restoreState()

def fleche(x, y, ang):
    a = math.radians(ang); L, W = 2.6, 0.8
    bx, by = x - L * math.cos(a), y - L * math.sin(a)
    nx, ny = -math.sin(a) * W, math.cos(a) * W
    pa = c.beginPath(); pa.moveTo(x, y); pa.lineTo(bx + nx, by + ny); pa.lineTo(bx - nx, by - ny); pa.close()
    c.drawPath(pa, stroke=0, fill=1)

def cote_lin(p1, p2, dist, txt, vert=False):
    """Cote horizontale (ou verticale) entre deux points page, ligne de cote décalée de dist."""
    lw(FIN)
    if not vert:
        y = p1[1] + dist if abs(dist) > 0 else p1[1]
        y = (max(p1[1], p2[1]) if dist > 0 else min(p1[1], p2[1])) + dist
        for p in (p1, p2):
            c.line(p[0], p[1] + (1 if dist > 0 else -1), p[0], y + (1.5 if dist > 0 else -1.5))
        c.line(p1[0], y, p2[0], y); fleche(p1[0], y, 180); fleche(p2[0], y, 0)
        texte((p1[0] + p2[0]) / 2, y + 0.9, txt, centre=True)
    else:
        x = (max(p1[0], p2[0]) if dist > 0 else min(p1[0], p2[0])) + dist
        for p in (p1, p2):
            c.line(p[0] + (1 if dist > 0 else -1), p[1], x + (1.5 if dist > 0 else -1.5), p[1])
        c.line(x, p1[1], x, p2[1]); fleche(x, p1[1], -90 if p1[1] < p2[1] else 90)
        fleche(x, p2[1], 90 if p1[1] < p2[1] else -90)
        texte(x - 0.9, (p1[1] + p2[1]) / 2, txt, centre=True, angle=90)

def ordonnees_x(v, valeurs, yb, ydepart):
    """Cotation en coordonnées le long de X : traits depuis ydepart (monde) jusqu'à la ligne yb (page)."""
    lw(FIN)
    for val in valeurs:
        x, y0 = v.p(val, ydepart)
        c.line(x, y0 - 1, x, yb)
        texte(x + 1.1, yb + 1.0, f'{val:g}', angle=90)
    c.circle(v.p(0, 0)[0], yb, 0.8, stroke=1, fill=0)

def ordonnees_y(v, valeurs, xb, xdepart):
    lw(FIN); prec, dec = None, 0
    for val in valeurs:
        x0, y = v.p(xdepart, val)
        dec = 9 if (prec is not None and y - prec < 4.5 and dec == 0) else 0
        sens = 1 if xb > x0 else -1
        c.line(x0 - sens, y, xb + sens * dec, y)
        if sens > 0: texte(xb + dec + 1.0, y + 0.6, f'{val:g}')
        else: texte(xb - dec - 1.0, y + 0.6, f'{val:g}', droite=True)
        prec = y

def repere(x, y, s, tx, ty):
    """Étiquette avec ligne de rappel : point (x,y) page -> texte en (tx,ty)."""
    lw(FIN); c.line(x, y, tx, ty); c.circle(x, y, 0.45, stroke=0, fill=1)
    w = larg(s)
    if tx >= x:
        c.line(tx, ty, tx + w + 1, ty); texte(tx + 0.5, ty + 0.8, s)
    else:
        c.line(tx, ty, tx - w - 1, ty); texte(tx - 0.5, ty + 0.8, s, droite=True)

def cadre(folio, titre_vue):
    lw(0.7); c.rect(10, 10, PW - 20, PH - 20)
    # cartouche
    x0, y0, W, H = PW - 10 - 180, 10, 180, 42
    lw(0.5); c.rect(x0, y0, W, H)
    lw(FIN)
    for yy in (y0 + 14, y0 + 28): c.line(x0, yy, x0 + W, yy)
    c.line(x0 + 110, y0, x0 + 110, y0 + 28); c.line(x0 + 145, y0, x0 + 145, y0 + 28)
    texte(x0 + 3, y0 + 33, 'PIÈCE DE DÉMONSTRATION EazySmartNC', h=4.2, gras=True)
    texte(x0 + 3, y0 + 18, 'Matière : sapin — brut 400 × 146 × 26, épaisseur finie 22', h=2.6)
    texte(x0 + 3, y0 + 4.5, titre_vue, h=2.6)
    texte(x0 + 113, y0 + 18, 'Cotes en mm', h=2.4); texte(x0 + 113, y0 + 4.5, 'Tol. gén. ± 0,2', h=2.4)
    texte(x0 + 148, y0 + 18, 'Le 05/12/2026', h=2.4); texte(x0 + 148, y0 + 4.5, f'Folio {folio}/3', h=2.6, gras=True)
    # origine (rappel)
    texte(14, 280.5, 'Origine X0 Y0 : coin bas gauche du brut — Z0 : dessus de la pièce finie (épaisseur 22). '
                  'Profondeurs comptées depuis le dessus.', h=2.4)

def coupe(v, ylig, xmin, xmax, lettre, cotes_prof=True):
    """Coupe à Y = ylig, dessinée dans la vue v (axe page Y = Z)."""
    pas = 0.05
    xs = [xmin + i * pas for i in range(int((xmax - xmin) / pas) + 1)]
    zs = [hauteur(x, ylig) for x in xs]
    # segments de matière
    runs, i = [], 0
    while i < len(xs):
        if zs[i] > 0:
            j = i
            while j + 1 < len(xs) and zs[j + 1] > 0: j += 1
            runs.append((i, j)); i = j + 1
        else:
            i += 1
    for (i, j) in runs:
        pts = [(xs[i], 0)]
        for k in range(i, j + 1):
            if k == i or zs[k] != zs[k - 1]:
                pts.append((xs[k], zs[k - 1] if k > i else zs[k]))
                pts.append((xs[k], zs[k]))
        pts.append((xs[j], zs[j])); pts.append((xs[j], 0))
        pp = [v.p(*q) for q in pts]
        pa = c.beginPath(); pa.moveTo(*pp[0])
        for q in pp[1:]: pa.lineTo(*q)
        pa.close()
        c.saveState(); c.clipPath(pa, stroke=0, fill=0)
        lw(0.18)
        bx0, by0 = v.p(xs[i], 0); bx1, by1 = v.p(xs[j], EP)
        k = bx0 - (by1 - by0)
        while k < bx1:
            c.line(k, by0, k + (by1 - by0), by1); k += 2.2
        c.restoreState()
        lw(EPAIS); c.drawPath(pa, stroke=1, fill=0)
    # profondeurs
    if cotes_prof:
        i = 0
        while i < len(xs):
            if 0 < zs[i] < EP:
                j = i
                while j + 1 < len(xs) and zs[j + 1] == zs[i]: j += 1
                if xs[j] - xs[i] > 3.5:
                    xm = (xs[i] + xs[j]) / 2; z = zs[i]
                    a, b = v.p(xm, EP), v.p(xm, z)
                    lw(FIN); c.line(a[0], a[1], b[0], b[1]); fleche(b[0], b[1], -90); fleche(a[0], a[1], 90)
                    texte(a[0] + 0.8, a[1] + 1.2, f'{EP - z:g}', h=2.5)
                i = j + 1
            else:
                i += 1
    texte(v.p(xmin, 0)[0], v.p(xmin, EP)[1] + 7, f'COUPE {lettre}-{lettre}  (Y = {ylig:g})', h=3.2, gras=True)

def trait_coupe(v, y, x1, x2, lettre):
    a, b = v.p(x1, y), v.p(x2, y)
    c.saveState(); lw(0.18); c.setDash([5, 1.5, 0.8, 1.5]); c.line(*a, *b); c.restoreState()
    lw(0.7); c.line(a[0], a[1], a[0] + 5, a[1]); c.line(b[0] - 5, b[1], b[0], b[1])
    for p in (a, b):
        lw(FIN); c.line(p[0], p[1], p[0], p[1] - 5); fleche(p[0], p[1] - 5, -90)
        texte(p[0] + 1.2, p[1] - 6, lettre, h=3.5, gras=True)

def contour_piece(v):
    lw(EPAIS); v.entites(CONTOUR.entites())

def elements(v, reps):
    lw(EPAIS)
    for rep, _, f, _, _ in ELEMENTS:
        if rep not in reps: continue
        if rep == 'R4': v.entites(traits_R4())
        elif rep == 'R5': v.entites(traits_R5())
        else: v.entites(f.entites())
    if 'A' in reps:
        v.entites(I1.entites()); v.entites(I3.entites())

# ════════════════════════════ FOLIO 1 : vue d'ensemble ════════════════════════════
debut_page()
cadre(1, "Vue d'ensemble 1:2 — tableau des éléments — gamme")
v = Vue(32, 186, 0.5)
lw(FIN); c.saveState(); c.setDash([3, 1.5]); a, b = v.p(0, 0), v.p(400, 146); c.rect(a[0], a[1], b[0] - a[0], b[1] - a[1]); c.restoreState()
contour_piece(v); elements(v, [e[0] for e in ELEMENTS])
for rep, _, f, _, _ in ELEMENTS:
    if rep in ('A2', 'A3', 'A4', 'A5'): continue
    if rep == 'A': x, y = 30, 100
    elif rep == 'R4': x, y = 372, 115
    elif rep == 'R5': x, y = 372, 22
    else: x, y = f.cx, f.cy
    px, py = v.p(x, y); texte(px, py - 1.2, rep, h=2.8, gras=True, centre=True)
for rep, x, y in (('A2', 102, 98), ('A3', 70, 68), ('A4', 30, 40), ('A5', 100, 40)):
    px, py = v.p(x, y); texte(px, py - 0.9, rep, h=2.0, centre=True)
# cotes d'encombrement
cote_lin(v.p(0, 146), v.p(400, 146), 8, '400 (brut)')
cote_lin(v.p(10, 136), v.p(390, 136), 4, '380')
cote_lin(v.p(0, 0), v.p(0, 146), -10, '146 (brut)', vert=True)
cote_lin(v.p(10, 10), v.p(10, 136), -4, '126', vert=True)
cote_lin(v.p(0, 0), v.p(10, 0), -6, '10')
cote_lin(v.p(400, 0), v.p(400, 10), 6, '10', vert=True)
repere(*v.p(387.1, 12.9), '4 × R10', *v.p(372, -16))
lw(0.7); o = v.p(0, 0); c.line(o[0], o[1], o[0] + 10, o[1]); c.line(o[0], o[1], o[0], o[1] + 10)
fleche(o[0] + 10, o[1], 0); fleche(o[0], o[1] + 10, 90)
texte(o[0] + 11, o[1] - 1, 'X', h=2.6, gras=True); texte(o[0] - 1, o[1] + 11, 'Y', h=2.6, gras=True)
texte(32, 272, "VUE DE DESSUS — échelle 1:2", h=3.6, gras=True)

# tableau
lignes = [
    ('Rep.', 'Désignation', 'Position X ; Y', 'Dimensions', 'Prof.', 'Outil'),
    ('—', 'Contour extérieur', 'coin 10 ; 10', '380 × 126, 4 × R10', '20 *', 'Ø16'),
    ('A', 'Poche contour à îlots', 'coin 20 ; 23', '100 × 90, R8', '6', 'Ø16 / Ø8'),
    ('—', 'Îlot (plein, dessus Z0)', 'centre 70 ; 68', 'Ø30', '0', ''),
    ('A3', "Poche dans l'îlot Ø30", 'centre 70 ; 68', 'Ø12', '4', 'Ø8'),
    ('A2', 'Îlot arasé', 'coin 90 ; 90', '24 × 16, R4', '2', 'Ø8'),
    ('A4', 'Poche + îlot Ø6 (îlot à 6)', 'centre 40 ; 40', '34 × 24, R5', '10', 'Ø8'),
    ('A5', 'Poche ronde', 'centre 100 ; 40', 'Ø16', '9', 'Ø8'),
    ('B', 'Poche rectangulaire', 'centre 160 ; 105', '50 × 30, R5', '5', 'Ø8'),
    ('C', 'Poche rect. inclinée', 'centre 160 ; 45', '50 × 30, R5, +20°', '5', 'Ø8'),
    ('D', 'Poche ronde', 'centre 225 ; 100', 'Ø40', '8', 'Ø16'),
    ('E', 'Poche ronde', 'centre 225 ; 40', 'Ø24', '6', 'Ø8'),
    ('R1', 'Rainure fermée', 'extr. gauche 265 ; 120', '60 × 10, 0°', '5', 'Ø8'),
    ('R2', 'Rainure fermée', 'centre 300 ; 95', '50 × 10, +15°', '5', 'Ø8'),
    ('R3', 'Rainure fermée', 'centre 290 ; 58', '50 × 10, −30°', '5', 'Ø8'),
    ('R4', 'Rainure ouverte côté X+', 'fond 350 ; 115', 'larg. 10, jusqu\'au bord', '5', 'Ø8'),
    ('R5', 'Rainure traversante', 'axe 316 ; −10 → 414 ; 59', 'larg. 10, +35,15°', '4', 'Ø8'),
    ('R6', 'Rainure large', 'centre 355 ; 80', '40 × 12, 0°', '5', 'Ø8'),
]
cols = [11, 42, 41, 41, 10, 15]
tx, ty, rh = 248, 268, 6.0
lw(FIN)
for i, row in enumerate(lignes):
    y = ty - i * rh
    xx = tx
    for j, cell in enumerate(row):
        c.rect(xx, y - rh, cols[j], rh, stroke=1, fill=0)
        texte(xx + 1.2, y - rh + 1.8, cell, h=2.3, gras=(i == 0))
        xx += cols[j]
texte(tx, ty - len(lignes) * rh - 4, '* Contour : profondeur 20, il reste une peau de 2 mm (pièce tenue jusqu\'à la fin).', h=2.2)
texte(tx, ty - len(lignes) * rh - 8, 'R5 coupe le bord bas en X 335,7 et 353,1 ; le bord droit en Y 36,0 et 48,2.', h=2.2)

# gamme
gx, gy = 20, 168
texte(gx, gy, 'GAMME DE FABRICATION', h=3.4, gras=True)
gamme = [
    ('Ph. 10', 'Face 1 (dessous) — surfaçage Seco Ø32 : nettoyer le voile, environ 2 mm.'),
    ('Ph. 20', 'Retourner. Brider la pièce DE TRAVERS sur la table (test de la rotation).'),
    ('', 'Surfaçage Seco Ø32 à l\'épaisseur 22. Palpage Coin + ROT : origine X0 Y0 au coin du brut.'),
    ('Ph. 30', 'Fraise à plaquettes Ø16 : ébauche de A (avec îlots), poche D.'),
    ('Ph. 40', 'Fraise carbure Ø8 3 dents : finition de A, A2 à A5, poches B, C, E.'),
    ('Ph. 50', 'Fraise Ø8 : rainures R1 à R6 (fermées, inclinées, ouverte, traversante, large).'),
    ('Ph. 60', 'Fraise Ø16 : contour extérieur 380 × 126 R10 à 20 de profondeur (peau 2 mm).'),
    ('', 'Démontage, casser la peau, ébavurer.'),
]
for i, (ph, t) in enumerate(gamme):
    texte(gx, gy - 7 - i * 5.5, ph, h=2.6, gras=True); texte(gx + 16, gy - 7 - i * 5.5, t, h=2.6)
texte(gx, gy - 58, 'Vitesses de départ (broche 18 000 tr/min maxi) : Ø8 carbure 18 000 tr/min F2500 — Ø16 XOMX ≈ 12 000 tr/min F2000 —', h=2.4)
texte(gx, gy - 62, 'Seco Ø32 ≈ 9 000 tr/min F2500. Vérifier la vitesse maxi gravée sur les fraises à plaquettes.', h=2.4)
texte(gx, gy - 72, 'Fichiers : piece_demo_eazysmartnc.dxf (un calque par élément, nommé avec sa profondeur)', h=2.4)
texte(gx, gy - 76, 'et piece_demo_eazysmartnc.step — même origine que ce plan.', h=2.4)
c.showPage()

def tag(v, x, y, t, h=2.8):
    px, py = v.p(x, y); texte(px, py - h / 2, t, h=h, gras=True, centre=True)

def legende(x, y, titre, items, h=2.6):
    texte(x, y, titre, h=3.0, gras=True)
    for k, (r, t) in enumerate(items):
        texte(x, y - 6 - k * 4.6, r, h=h, gras=True); texte(x + 15, y - 6 - k * 4.6, t, h=h)

# ════════════════════════════ FOLIO 2 : détail poche A + coupes ════════════════════════════
debut_page()
cadre(2, 'Détail poche A 1:1 — coupes A-A, B-B, C-C 1:1')
v = Vue(48, 118, 1.0)
lw(FIN); c.saveState(); c.setDash([3, 1.5]); a, b = v.p(0, 0), v.p(135, 146)
c.line(*a, b[0], a[1]); c.line(*a, a[0], b[1]); c.line(a[0], b[1], b[0], b[1]); c.restoreState()
lw(EPAIS); v.ligne(10, 20, 10, 126); v.arc(20, 20, 10, 180, 270); v.arc(20, 126, 10, 90, 180)
v.ligne(20, 10, 135, 10); v.ligne(20, 136, 135, 136)
c.saveState(); lw(0.18); c.setDash([4, 2]); v.ligne(135, 10, 135, 136); c.restoreState()
texte(v.p(126, 4)[0], v.p(126, 4)[1], 'suite folio 3 →', h=2.2)
elements(v, ['A', 'A2', 'A3', 'A4', 'A5'])
for (x, y, d) in ((70, 68, 19), (40, 40, 21), (100, 40, 11), (102, 98, 15)): v.axe(x, y, d)
ordonnees_x(v, [0, 10, 20, 40, 70, 90, 100, 120], v.p(0, 0)[1] - 10, 0)
ordonnees_y(v, [0, 10, 23, 40, 68, 90, 113, 136], v.p(0, 0)[0] - 10, 0)
tag(v, 30, 104, 'A'); tag(v, 97, 101, 'A2', 2.4); tag(v, 70, 68, 'A3', 2.2); tag(v, 54, 66, 'I1', 2.4)
tag(v, 30, 46, 'A4', 2.4); tag(v, 40, 45, 'I3', 2.0); tag(v, 100, 40, 'A5', 2.4)
cote_lin(v.p(20, 113), v.p(120, 113), 9, '100')
cote_lin(v.p(120, 23), v.p(120, 113), 10, '90', vert=True)
cote_lin(v.p(23, 28), v.p(57, 28), -9, '34')
cote_lin(v.p(23, 28), v.p(23, 52), -6, '24', vert=True)
cote_lin(v.p(90, 90), v.p(114, 90), -5, '24')
cote_lin(v.p(114, 90), v.p(114, 106), 3, '16', vert=True)
trait_coupe(v, 40, -4, 139, 'A'); trait_coupe(v, 68, -4, 139, 'B'); trait_coupe(v, 98, -4, 139, 'C')
texte(48, 272, 'DÉTAIL POCHE A — échelle 1:1 (cotes en coordonnées depuis X0 Y0)', h=3.6, gras=True)
for k, (y, l) in enumerate(((40, 'A'), (68, 'B'), (98, 'C'))):
    vc = Vue(262, 222 - k * 56, 1.0)
    coupe(vc, y, 0, 135, l)
    if k == 0:
        cote_lin(vc.p(10, 0), vc.p(10, EP), -5, '22', vert=True)
legende(262, 104, 'DÉTAIL DE LA POCHE A', [
    ('A', 'Poche contour 100 × 90 R8, coin 20 ; 23 — prof. 6'),
    ('I1', 'Îlot Ø30 plein, centre 70 ; 68 — dessus au Z0'),
    ('A3', "Poche Ø12 dans l'îlot I1, centre 70 ; 68 — prof. 4"),
    ('A2', 'Îlot 24 × 16 R4 arasé, coin 90 ; 90 — prof. 2'),
    ('A4', 'Poche 34 × 24 R5, centre 40 ; 40 — prof. 10'),
    ('I3', 'Îlot Ø6 dans A4, centre 40 ; 40 — dessus à prof. 6'),
    ('A5', 'Poche Ø16, centre 100 ; 40 — prof. 9'),
], h=2.5)
c.showPage()

# ════════════════════════════ FOLIO 3 : poches B à E, rainures + coupe D-D ════════════════════════════
debut_page()
cadre(3, 'Détail poches B à E et rainures 1:1 — coupe D-D 1:1')
v = Vue(98, 122, 1.0, x0=125)
lw(EPAIS); v.ligne(125, 10, 380, 10); v.ligne(125, 136, 380, 136); v.ligne(390, 20, 390, 126)
v.arc(380, 20, 10, 270, 360); v.arc(380, 126, 10, 0, 90)
c.saveState(); lw(0.18); c.setDash([4, 2]); v.ligne(125, 10, 125, 136); c.restoreState()
elements(v, ['B', 'C', 'D', 'E', 'R1', 'R2', 'R3', 'R4', 'R5', 'R6'])
for (x, y, d) in ((160, 105, 30), (160, 45, 32), (225, 100, 24), (225, 40, 16), (300, 95, 30), (290, 58, 30), (355, 80, 24)):
    v.axe(x, y, d)
v.axe(270, 120, 8); v.axe(355, 115, 8)
ordonnees_x(v, [160, 225, 265, 290, 300, 350, 390], v.p(0, 0)[1] - 10, 0)
ordonnees_y(v, [40, 45, 58, 80, 95, 100, 105, 115, 120], v.p(390, 0)[0] + 10, 390)
tag(v, 145, 112, 'B'); tag(v, 145, 49, 'C'); tag(v, 225, 112, 'D'); tag(v, 225, 47, 'E')
tag(v, 296, 120, 'R1', 2.4); tag(v, 312, 97.8, 'R2', 2.4); tag(v, 300, 52.5, 'R3', 2.4)
tag(v, 376, 115, 'R4', 2.4); tag(v, 362, 24, 'R5', 2.4); tag(v, 365, 80, 'R6', 2.4)
def angle_txt(x, y, a0, a1, r, s):
    lw(FIN); v.arc(x, y, r, min(a0, a1), max(a0, a1))
    am = math.radians((a0 + a1) / 2); px, py = v.p(x + (r + 2.5) * math.cos(am), y + (r + 2.5) * math.sin(am))
    texte(px, py - 1, s, h=2.6)
angle_txt(160, 45, 0, 20, 30, '20°')
angle_txt(300, 95, 0, 15, 30, '15°')
angle_txt(290, 58, -30, 0, 28, '30°')
cote_lin(v.p(265, 115), v.p(325, 115), -4, '60')
cote_lin(v.p(135, 90), v.p(185, 90), -4, '50')
cote_lin(v.p(185, 90), v.p(185, 120), 4, '30', vert=True)
cote_lin(v.p(335, 74), v.p(375, 74), -4, '40')
cote_lin(v.p(375, 74), v.p(375, 86), 3, '12', vert=True)
lw(FIN); a, b = v.p(335.7, 10), v.p(353.1, 10)
for x in (a[0], b[0]): c.line(x, a[1] - 1, x, a[1] - 6)
texte(a[0] - 1, a[1] - 9, '335,7', h=2.3, droite=True); texte(b[0] + 1, b[1] - 9, '353,1', h=2.3)
trait_coupe(v, 118, 128, 400, 'D')
texte(98, 272, 'DÉTAIL POCHES B à E ET RAINURES — échelle 1:1 (cotes en coordonnées depuis X0 Y0)', h=3.6, gras=True)
vc = Vue(98, 64, 1.0, x0=125)
coupe(vc, 118, 125, 400, 'D')
legende(20, 50, 'ÉLÉMENTS', [
    ('B', 'Poche 50 × 30 R5, centre 160 ; 105 — prof. 5'),
    ('C', 'Poche 50 × 30 R5 inclinée +20°, centre 160 ; 45 — prof. 5'),
    ('D / E', 'Poches Ø40 (225 ; 100, prof. 8) et Ø24 (225 ; 40, prof. 6)'),
    ('R1', 'Rainure 60 × 10, 0°, extrémité gauche 265 ; 120 — prof. 5'),
    ('R2 / R3', 'Rainures 50 × 10 à +15° (centre 300 ; 95) et −30° (centre 290 ; 58) — prof. 5'),
    ('R4', 'Rainure larg. 10 ouverte côté X+, extrémité du fond en 350 ; 115 — prof. 5'),
    ('R5', 'Rainure larg. 10 traversante à +35,15°, axe 316 ; −10 → 414 ; 59 — prof. 4'),
    ('R6', 'Rainure 40 × 12, 0°, centre 355 ; 80 — prof. 5'),
], h=2.3)
c.showPage()
c.save()
print('ok')
