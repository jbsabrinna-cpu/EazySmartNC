# Pièce de démonstration EazySmartNC — script Fusion 360
# Origine = coin bas gauche du BRUT 400 x 146, Z0 = dessous, dessus à Z = 22.
# Pièce finie 380 x 126 R10 (posée en 10,10), épaisseur 22.
# Crée le corps, les usinages, puis exporte STEP + DXF dans D:\EazyNC\demo
import adsk.core, adsk.fusion, traceback, math, os

EP = 22.0                       # épaisseur finie (mm)
DOSSIER = r'D:\EazyNC\demo'

def cm(v):                      # Fusion travaille en cm
    return v / 10.0

def P(x, y, z=0.0):
    return adsk.core.Point3D.create(cm(x), cm(y), cm(z))

def forme_arrondie(sk, cx, cy, L, H, r, angle=0.0):
    """Rectangle L x H centré en (cx,cy), coins de rayon r, tourné de angle (°).
    r = H/2 donne une rainure (bouts ronds)."""
    a = math.radians(angle)
    ca, sa = math.cos(a), math.sin(a)
    def T(x, y):
        return P(cx + x * ca - y * sa, cy + x * sa + y * ca)
    w, h = L / 2.0, H / 2.0
    eps = 1e-6
    lines, arcs = sk.sketchCurves.sketchLines, sk.sketchCurves.sketchArcs
    k = math.sqrt(0.5) * r
    # suite de segments : ('L', fin) ou ('A', milieu, fin)
    seq = [
        ('L', (w - r, -h)),
        ('A', (w - r + k, -h + r - k), (w, -h + r)),
        ('L', (w, h - r)),
        ('A', (w - r + k, h - r + k), (w - r, h)),
        ('L', (-w + r, h)),
        ('A', (-w + r - k, h - r + k), (-w, h - r)),
        ('L', (-w, -h + r)),
        ('A', (-w + r - k, -h + r - k), (-w + r, -h)),
    ]
    depart = sk.sketchPoints.add(T(-w + r, -h))
    cur, cur_xy = depart, (-w + r, -h)
    for i, s in enumerate(seq):
        dernier = (i == len(seq) - 1)
        fin_xy = s[-1]
        if s[0] == 'L' and abs(fin_xy[0] - cur_xy[0]) < eps and abs(fin_xy[1] - cur_xy[1]) < eps:
            continue                                     # côté de longueur nulle (rainure)
        fin = depart if dernier else T(*fin_xy)
        if s[0] == 'L':
            c = lines.addByTwoPoints(cur, fin)
        else:
            c = arcs.addByThreePoints(cur, T(*s[1]), fin)
        cur, cur_xy = c.endSketchPoint, fin_xy

def rainure(sk, x1, y1, x2, y2, W):
    """Rainure de largeur W entre les centres des bouts (x1,y1) et (x2,y2)."""
    L = math.hypot(x2 - x1, y2 - y1) + W
    ang = math.degrees(math.atan2(y2 - y1, x2 - x1))
    forme_arrondie(sk, (x1 + x2) / 2.0, (y1 + y2) / 2.0, L, W, W / 2.0, ang)

def run(context):
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        doc = app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
        design = adsk.fusion.Design.cast(app.activeProduct)
        design.designType = adsk.fusion.DesignTypes.ParametricDesignType
        root = design.rootComponent
        ext = root.features.extrudeFeatures

        # ── corps : 380 x 126 R10, en 10,10, épaisseur 22
        sk = root.sketches.add(root.xYConstructionPlane)
        sk.name = 'Contour piece'
        forme_arrondie(sk, 200, 73, 380, 126, 10)
        inp = ext.createInput(sk.profiles.item(0), adsk.fusion.FeatureOperations.NewBodyFeatureOperation)
        inp.setDistanceExtent(False, adsk.core.ValueInput.createByReal(cm(EP)))
        corps = ext.add(inp)
        corps.name = 'Piece'
        corps.bodies.item(0).name = 'Sapin 380x126x22'

        # plan du dessus
        pi = root.constructionPlanes.createInput()
        pi.setByOffset(root.xYConstructionPlane, adsk.core.ValueInput.createByReal(cm(EP)))
        dessus = root.constructionPlanes.add(pi)
        dessus.name = 'Dessus (Z0 piece)'

        def usinage(nom, prof, dessin, choisir=None):
            s = root.sketches.add(dessus)
            s.name = nom
            dessin(s)
            prof_sel = None
            if choisir:
                prof_sel = choisir(s)
            else:
                prof_sel = s.profiles.item(0)
            i = ext.createInput(prof_sel, adsk.fusion.FeatureOperations.CutFeatureOperation)
            i.setDistanceExtent(False, adsk.core.ValueInput.createByReal(-cm(prof)))
            f = ext.add(i)
            f.name = nom

        def profil_le_plus_grand(s):
            best, aire = None, -1.0
            for j in range(s.profiles.count):
                a = s.profiles.item(j).areaProperties().area
                if a > aire:
                    best, aire = s.profiles.item(j), a
            return best

        # A : poche contour 100 x 90 R8 (coin 20,23) — fond Z-6
        #     îlot 1 Ø30 en 70,68 (dessus Z0) et îlot 2 24 x 16 R4 en 102,98
        def dessinA(s):
            forme_arrondie(s, 70, 68, 100, 90, 8)
            s.sketchCurves.sketchCircles.addByCenterRadius(P(70, 68), cm(15))
            forme_arrondie(s, 102, 98, 24, 16, 4)
        usinage('A poche ilots P6', 6, dessinA, profil_le_plus_grand)
        # A2 : îlot 2 arasé à Z-2
        usinage('A2 ilot 24x16 arase P2', 2, lambda s: forme_arrondie(s, 102, 98, 24, 16, 4))
        # A3 : poche Ø12 dans l'îlot 1 — Z-4
        usinage('A3 poche D12 dans ilot P4', 4, lambda s: s.sketchCurves.sketchCircles.addByCenterRadius(P(70, 68), cm(6)))
        # A4 : poche 34 x 24 R5 centre 40,40 dans le fond de A — Z-10, avec îlot 3 Ø6 (dessus Z-6)
        def dessinA4(s):
            forme_arrondie(s, 40, 40, 34, 24, 5)
            s.sketchCurves.sketchCircles.addByCenterRadius(P(40, 40), cm(3))
        usinage('A4 poche 34x24 ilot D6 P10', 10, dessinA4, profil_le_plus_grand)
        # A5 : poche Ø16 centre 100,40 dans le fond de A — Z-9
        usinage('A5 poche D16 P9', 9, lambda s: s.sketchCurves.sketchCircles.addByCenterRadius(P(100, 40), cm(8)))
        # B : poche rect. 50 x 30 R5 centre 160,105 — prof 5
        usinage('B poche rect P5', 5, lambda s: forme_arrondie(s, 160, 105, 50, 30, 5))
        # C : poche rect. inclinée +20° centre 160,45 — prof 5
        usinage('C poche rect 20deg P5', 5, lambda s: forme_arrondie(s, 160, 45, 50, 30, 5, 20))
        # D : poche ronde Ø40 centre 225,100 — prof 8
        usinage('D poche ronde D40 P8', 8, lambda s: s.sketchCurves.sketchCircles.addByCenterRadius(P(225, 100), cm(20)))
        # E : poche ronde Ø24 centre 225,40 — prof 6
        usinage('E poche ronde D24 P6', 6, lambda s: s.sketchCurves.sketchCircles.addByCenterRadius(P(225, 40), cm(12)))
        # R1 : fermée 0°, 60 x 10, de 265 à 325 en Y120 — prof 5
        usinage('R1 rainure 0deg P5', 5, lambda s: rainure(s, 270, 120, 320, 120, 10))
        # R2 : fermée +15°, 50 x 10, centre 300,95 — prof 5
        usinage('R2 rainure 15deg P5', 5, lambda s: forme_arrondie(s, 300, 95, 50, 10, 5, 15))
        # R3 : fermée -30°, 50 x 10, centre 290,58 — prof 5
        usinage('R3 rainure -30deg P5', 5, lambda s: forme_arrondie(s, 290, 58, 50, 10, 5, -30))
        # R4 : ouverte côté X+, fond rond en 350, Y115 — prof 5
        usinage('R4 rainure ouverte X+ P5', 5, lambda s: rainure(s, 355, 115, 405, 115, 10))
        # R5 : ouverte des deux côtés, traverse le coin à ~35° — prof 4
        usinage('R5 rainure traversante P4', 4, lambda s: rainure(s, 316, -10, 414, 59, 10))
        # R6 : fermée large 40 x 12, centre 355,80 — prof 5
        usinage('R6 rainure large 12 P5', 5, lambda s: forme_arrondie(s, 355, 80, 40, 12, 6))

        # ── exports
        os.makedirs(DOSSIER, exist_ok=True)
        em = design.exportManager
        em.execute(em.createSTEPExportOptions(os.path.join(DOSSIER, 'piece_demo_eazysmartnc.step')))

        # DXF : un croquis de plan avec tous les contours (vue de dessus)
        plan = root.sketches.add(dessus)
        plan.name = 'Plan DXF'
        forme_arrondie(plan, 200, 73, 380, 126, 10)
        forme_arrondie(plan, 70, 68, 100, 90, 8)
        c = plan.sketchCurves.sketchCircles
        c.addByCenterRadius(P(70, 68), cm(15))
        c.addByCenterRadius(P(70, 68), cm(6))
        forme_arrondie(plan, 102, 98, 24, 16, 4)
        forme_arrondie(plan, 40, 40, 34, 24, 5)
        c.addByCenterRadius(P(40, 40), cm(3))
        c.addByCenterRadius(P(100, 40), cm(8))
        forme_arrondie(plan, 160, 105, 50, 30, 5)
        forme_arrondie(plan, 160, 45, 50, 30, 5, 20)
        c.addByCenterRadius(P(225, 100), cm(20))
        c.addByCenterRadius(P(225, 40), cm(12))
        rainure(plan, 270, 120, 320, 120, 10)
        forme_arrondie(plan, 300, 95, 50, 10, 5, 15)
        forme_arrondie(plan, 290, 58, 50, 10, 5, -30)
        forme_arrondie(plan, 355, 80, 40, 12, 6)
        plan.saveAsDXF(os.path.join(DOSSIER, 'piece_demo_esquisse_fusion.dxf'))
        plan.isVisible = False

        app.activeViewport.fit()
        ui.messageBox('Pièce de démo créée.\nSTEP et DXF enregistrés dans ' + DOSSIER)
    except:
        if ui:
            ui.messageBox('Erreur :\n{}'.format(traceback.format_exc()))
