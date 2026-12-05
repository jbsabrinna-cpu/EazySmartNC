# Géométrie de la pièce de démo EazySmartNC — source unique pour le DXF et le plan.
# Repère : origine au coin bas gauche du BRUT 400 x 146, X vers la droite, Y vers le haut.
# z = hauteur de matière depuis le dessous (épaisseur finie 22) ; profondeur = 22 - z.
import math

EP = 22.0
BRUT = (400.0, 146.0)

class RR:            # rectangle arrondi (r = h/2 -> rainure), centre, angle en degrés
    def __init__(s, cx, cy, L, H, r, ang=0.0):
        s.cx, s.cy, s.L, s.H, s.r, s.ang = cx, cy, L, H, r, ang
    def sdf(s, x, y):
        a = math.radians(-s.ang)
        dx, dy = x - s.cx, y - s.cy
        lx = dx * math.cos(a) - dy * math.sin(a)
        ly = dx * math.sin(a) + dy * math.cos(a)
        qx = abs(lx) - (s.L / 2 - s.r); qy = abs(ly) - (s.H / 2 - s.r)
        return math.hypot(max(qx, 0), max(qy, 0)) + min(max(qx, qy), 0) - s.r
    def entites(s):
        """Lignes et arcs (repère pièce). ('L',x1,y1,x2,y2) / ('A',cx,cy,r,a0,a1) a en degrés, sens trigo."""
        w, h, r = s.L / 2, s.H / 2, s.r
        a = math.radians(s.ang); ca, sa = math.cos(a), math.sin(a)
        T = lambda x, y: (s.cx + x * ca - y * sa, s.cy + x * sa + y * ca)
        out = []
        def L(p, q):
            if math.dist(p, q) > 1e-6:
                out.append(('L', *T(*p), *T(*q)))
        def A(cx, cy, a0, a1):
            c = T(cx, cy); out.append(('A', c[0], c[1], r, a0 + s.ang, a1 + s.ang))
        L((-w + r, -h), (w - r, -h)); A(w - r, -h + r, -90, 0)
        L((w, -h + r), (w, h - r));   A(w - r, h - r, 0, 90)
        L((w - r, h), (-w + r, h));   A(-w + r, h - r, 90, 180)
        L((-w, h - r), (-w, -h + r)); A(-w + r, -h + r, 180, 270)
        return out

class C:             # cercle
    def __init__(s, cx, cy, r):
        s.cx, s.cy, s.r = cx, cy, r
    def sdf(s, x, y):
        return math.hypot(x - s.cx, y - s.cy) - s.r
    def entites(s):
        return [('C', s.cx, s.cy, s.r)]

def rainure(x1, y1, x2, y2, W):
    return RR((x1 + x2) / 2, (y1 + y2) / 2, math.hypot(x2 - x1, y2 - y1) + W, W, W / 2,
              math.degrees(math.atan2(y2 - y1, x2 - x1)))

CONTOUR = RR(200, 73, 380, 126, 10)

# (repère, nom, forme, profondeur depuis le dessus, exclusions, calque DXF)
I1 = C(70, 68, 15); I2 = RR(102, 98, 24, 16, 4); I3 = C(40, 40, 3)
R4 = rainure(355, 115, 405, 115, 10)
R5 = rainure(316, -10, 414, 59, 10)
ELEMENTS = [
    ('A',  'Poche contour à îlots',      RR(70, 68, 100, 90, 8),        6,  [I1, I2]),
    ('A2', 'Îlot arasé',                  I2,                            2,  []),
    ('A3', 'Poche dans l\'îlot Ø30',      C(70, 68, 6),                  4,  []),
    ('A4', 'Poche avec îlot Ø6',          RR(40, 40, 34, 24, 5),         10, [I3]),
    ('A5', 'Poche ronde',                 C(100, 40, 8),                 9,  []),
    ('B',  'Poche rectangulaire',         RR(160, 105, 50, 30, 5),       5,  []),
    ('C',  'Poche rect. inclinée 20°',    RR(160, 45, 50, 30, 5, 20),    5,  []),
    ('D',  'Poche ronde',                 C(225, 100, 20),               8,  []),
    ('E',  'Poche ronde',                 C(225, 40, 12),                6,  []),
    ('R1', 'Rainure fermée 0°',           rainure(270, 120, 320, 120, 10), 5, []),
    ('R2', 'Rainure fermée +15°',         RR(300, 95, 50, 10, 5, 15),    5,  []),
    ('R3', 'Rainure fermée -30°',         RR(290, 58, 50, 10, 5, -30),   5,  []),
    ('R4', 'Rainure ouverte côté X+',     R4,                            5,  []),
    ('R5', 'Rainure traversante (coin)',  R5,                            4,  []),
    ('R6', 'Rainure large 12',            RR(355, 80, 40, 12, 6),        5,  []),
]

def hauteur(x, y):
    """Hauteur de matière en (x, y) : 0 hors pièce, sinon 22 moins la profondeur la plus forte."""
    if CONTOUR.sdf(x, y) > 1e-9:
        return 0.0
    z = EP
    for _, _, f, p, excl in ELEMENTS:
        if f.sdf(x, y) < -1e-9 and not any(e.sdf(x, y) < 1e-9 for e in excl):
            z = min(z, EP - p)
    return z

# Rainures coupées par le contour : traits utiles pour le DXF
def _inter_bord(p0, d):
    """Intersections d'une droite p0 + t.d avec les bords bas (y=10) et droit (x=390)."""
    t1 = (10 - p0[1]) / d[1]; t2 = (390 - p0[0]) / d[0]
    return (p0[0] + t1 * d[0], 10.0), (390.0, p0[1] + t2 * d[1])

def traits_R5():
    a = math.radians(R5.ang); d = (math.cos(a), math.sin(a)); n = (-d[1], d[0])
    p = (R5.cx, R5.cy); out = []
    for k in (+5, -5):
        p0 = (p[0] + k * n[0], p[1] + k * n[1])
        q1, q2 = _inter_bord(p0, d)
        out.append(('L', *q1, *q2))
    return out

def traits_R4():
    return [('A', 355, 115, 5, 90, 270), ('L', 355, 120, 390, 120), ('L', 355, 110, 390, 110)]
