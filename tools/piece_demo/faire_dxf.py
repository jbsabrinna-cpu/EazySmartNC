# DXF (R12, en mm) de la pièce de démo : un calque par élément, nommé avec sa profondeur.
import sys
from geometrie import *

calques = []      # (nom, couleur ACI)
ents = []         # (calque, entité)

def ajoute(calque, couleur, liste):
    if calque not in [c for c, _ in calques]:
        calques.append((calque, couleur))
    for e in liste:
        ents.append((calque, e))

ajoute('BRUT_400x146', 8, [('L', 0, 0, 400, 0), ('L', 400, 0, 400, 146), ('L', 400, 146, 0, 146), ('L', 0, 146, 0, 0)])
ajoute('CONTOUR_P22', 7, CONTOUR.entites())
coul = {'A': 1, 'A2': 30, 'A3': 2, 'A4': 3, 'A5': 4, 'B': 5, 'C': 6, 'D': 140, 'E': 150,
        'R1': 10, 'R2': 40, 'R3': 90, 'R4': 170, 'R5': 210, 'R6': 230}
for rep, nom, f, p, excl in ELEMENTS:
    if rep == 'R4':
        liste = traits_R4()
    elif rep == 'R5':
        liste = traits_R5()
    elif rep == 'A2':
        continue                     # l'îlot arasé est dessiné sur son calque d'îlot
    else:
        liste = f.entites()
    ajoute(f'{rep}_P{p:g}', coul[rep], liste)
ajoute('A_ILOT1_D30_Z0', 1, I1.entites())
ajoute('A_ILOT2_24x16_Z-2', 30, I2.entites())
ajoute('A4_ILOT3_D6_Z-6', 3, I3.entites())
ajoute('ORIGINE', 7, [('L', -5, 0, 5, 0), ('L', 0, -5, 0, 5)])

def g(code, val):
    return f'{code}\n{val}\n'

def num(v):
    return f'{v:.4f}'

out = []
out.append(g(0, 'SECTION') + g(2, 'HEADER') + g(9, '$ACADVER') + g(1, 'AC1009') +
           g(9, '$INSBASE') + g(10, '0.0') + g(20, '0.0') + g(30, '0.0') +
           g(9, '$EXTMIN') + g(10, '-10.0') + g(20, '-10.0') + g(30, '0.0') +
           g(9, '$EXTMAX') + g(10, '410.0') + g(20, '156.0') + g(30, '0.0') +
           g(9, '$MEASUREMENT') + g(70, '1') + g(0, 'ENDSEC'))
out.append(g(0, 'SECTION') + g(2, 'TABLES') + g(0, 'TABLE') + g(2, 'LTYPE') + g(70, '1') +
           g(0, 'LTYPE') + g(2, 'CONTINUOUS') + g(70, '0') + g(3, 'Solid line') + g(72, '65') +
           g(73, '0') + g(40, '0.0') + g(0, 'ENDTAB'))
t = g(0, 'TABLE') + g(2, 'LAYER') + g(70, str(len(calques) + 1))
t += g(0, 'LAYER') + g(2, '0') + g(70, '0') + g(62, '7') + g(6, 'CONTINUOUS')
for nom, c in calques:
    t += g(0, 'LAYER') + g(2, nom) + g(70, '0') + g(62, str(c)) + g(6, 'CONTINUOUS')
out.append(t + g(0, 'ENDTAB') + g(0, 'ENDSEC'))
e = g(0, 'SECTION') + g(2, 'ENTITIES')
for cal, en in ents:
    if en[0] == 'L':
        e += g(0, 'LINE') + g(8, cal) + g(10, num(en[1])) + g(20, num(en[2])) + g(30, '0.0') + \
             g(11, num(en[3])) + g(21, num(en[4])) + g(31, '0.0')
    elif en[0] == 'A':
        e += g(0, 'ARC') + g(8, cal) + g(10, num(en[1])) + g(20, num(en[2])) + g(30, '0.0') + \
             g(40, num(en[3])) + g(50, num(en[4] % 360)) + g(51, num(en[5] % 360))
    elif en[0] == 'C':
        e += g(0, 'CIRCLE') + g(8, cal) + g(10, num(en[1])) + g(20, num(en[2])) + g(30, '0.0') + g(40, num(en[3]))
out.append(e + g(0, 'ENDSEC') + g(0, 'EOF'))
open(sys.argv[1], 'w', encoding='ascii', newline='\r\n').write(''.join(out).replace('\n', '\r\n') if False else ''.join(out))
print(len(ents), 'entités,', len(calques), 'calques')
