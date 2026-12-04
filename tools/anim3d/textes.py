"""Textes des animations d'aide dans la langue choisie (LANGUE=en python3 scenes.py ...)."""
import os

LANGUE = os.environ.get("LANGUE", "fr")

EN = {
    "Plongée hélicoïdale": "Helical plunge",
    "Descente en hélice autour du centre": "Helical plunge around the centre",
    "Plongée en rampe": "Ramp plunge",
    "Descente en aller-retour sur une ligne": "Back-and-forth plunge along a line",
    "Plongée directe": "Straight plunge",
    "Descente verticale, avance de plongée réduite": "Vertical plunge, reduced plunging feed",
    "Passe": "Pass",
    "Profondeur": "Depth",
    "Profondeur de passe": "Plunging depth",
    "Profondeur totale": "Total depth",
    "La poche est vidée passe par passe": "The pocket is cleared pass by pass",
    "Saut de bride": "Clearance height",
    "Z approche": "Z approach",
    "approche": "approach",
    "Rapide jusqu'au Z approche": "Rapid down to Z approach",
    "Avance travail sous le Z approche": "Machining feed below Z approach",
    "Retour en rapide au saut de bride": "Rapid return to clearance height",
    "Z approche et saut de bride": "Z approach and clearance height",
    "recouvrement": "overlap",
    "Recouvrement entre passes": "Stepover between passes",
    "Zone balayée deux fois (en bleu)": "Area cut twice (in blue)",
    "surép.": "allow.",
    "Après ébauche : matière laissée sur la paroi": "After roughing: material left on the wall",
    "Finition : l'outil enlève la surépaisseur": "Finishing: the tool removes the allowance",
    "Surépaisseur latérale": "Side allowance",
    "surép. fond": "floor allow.",
    "Après ébauche : matière laissée au fond": "After roughing: material left on the floor",
    "Finition du fond à la cote": "Floor finished to size",
    "Surépaisseur de fond": "Floor allowance",
    "Fraisage en avalant (M3)": "Climb milling (M3)",
    "Fraisage en opposition (M3)": "Conventional milling (M3)",
    "Matière à droite du sens d'avance : copeau épais vers mince": "Material on the right of the feed: thick to thin chip",
    "Matière à gauche du sens d'avance : copeau mince vers épais": "Material on the left of the feed: thin to thick chip",
    "Rayon d'angle de la poche": "Pocket corner radius",
    "0 = angle vif (le rayon de l'outil reste)": "0 = sharp corner (the tool radius remains)",
    "Longueur": "Length",
    "Largeur": "Width",
    "Longueur x largeur": "Length x width",
    "Diamètre": "Diameter",
    "Diamètre de la poche": "Pocket diameter",
    "Vidage en spirale du centre vers la paroi": "Spiral clearing from the centre to the wall",
    "Ø fini": "Finished Ø",
    "Ø avant-trou": "Pilot hole Ø",
    "Pas": "Pitch",
    "Diamètre fini": "Finished diameter",
    "Diamètre de l'avant-trou": "Pilot hole diameter",
    "Profondeur du trou": "Hole depth",
    "Pas hélicoïdal": "Helical pitch",
    "L'outil tourne en hélice jusqu'au diamètre fini": "The tool spirals out to the finished diameter",
    "Avant-trou percé avant le fraisage": "Pilot hole drilled before milling",
    "Profondeur depuis le dessus de la pièce": "Depth from the top of the workpiece",
    "Descente par tour d'hélice": "Infeed per helix turn",
    "passe finition": "finishing pass",
    "Passe de finition": "Finishing pass",
    "Descente finition hélicoïdale": "Helical finishing plunge",
    "Descente finition directe": "Straight finishing plunge",
    "Finition en hélice : convient aux fraises courtes": "Helical finishing: suits short cutters",
    "Descente au centre puis un tour à la cote (LU suffisante)": "Plunge at the centre, then one turn to size (enough LU)",
    "F avance": "F feed",
    "Avance de travail": "Machining feed",
    "Vitesse de coupe dans la matière (mm/min ou mm/dent)": "Feed in the material (mm/min or mm/tooth)",
    "F plongée": "F plunge",
    "Avance de plongée": "Plunging feed",
    "Vitesse de descente dans la matière (souvent réduite)": "Plunging speed into the material (often reduced)",
    "F rampe": "F ramp",
    "Avance en rampe": "Ramp feed",
    "Vitesse de l'aller-retour en descente": "Speed of the back-and-forth plunge",
    "Rayon d'entrée / sortie": "Approach / departure radius",
    "L'outil arrive et repart en arc tangent à la paroi": "The tool arrives and leaves on an arc tangent to the wall",
    "angle": "angle",
    "avance": "feed",
    "Position angulaire": "Angular position",
    "La poche est tournée autour de son centre (axe X = 0°)": "The pocket is rotated around its centre (X axis = 0°)",
    "Correction de finition": "Finishing correction",
    "+ laisse de la matière   /   − enlève plus": "+ leaves material   /   − removes more",
    "Profondeur du contour": "Contour depth",
    "Contournage extérieur, passe par passe": "Outside contouring, pass by pass",
    "Après ébauche : matière laissée sur le contour": "After roughing: material left on the contour",
}


def T(txt):
    """Texte traduit (français si pas de traduction)."""
    if LANGUE == "fr" or not txt:
        return txt
    table = {"en": EN}.get(LANGUE, {})
    if txt not in table and any(ch.isalpha() for ch in txt) and txt not in MANQUANTS:
        MANQUANTS.add(txt)
        print("  [texte non traduit]", repr(txt), flush=True)
    return table.get(txt, txt)


MANQUANTS = set()
