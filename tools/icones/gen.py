import math, os
T='#2b2f33'; P='#cfd4d9'; V='#a6ce39'; B='#1e88e5'
def svg(body):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 90" width="240" height="180">
<defs><marker id="fl" viewBox="0 0 10 10" refX="7" refY="5" markerWidth="4.5" markerHeight="4.5" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="{B}"/></marker></defs>
<g stroke-linejoin="round" stroke-linecap="round">{body}</g></svg>'''
brut = f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{P}" stroke="{T}" stroke-width="2.5"/>'
def outil(x,y,r=7): return f'<circle cx="{x}" cy="{y}" r="{r}" fill="#ffffff" stroke="{T}" stroke-width="2"/><circle cx="{x}" cy="{y}" r="1.4" fill="{T}"/>'
def chemin(d, w=2.2): return f'<path d="{d}" fill="none" stroke="{B}" stroke-width="{w}" marker-end="url(#fl)"/>'
I={}
# 1 poche rectangulaire
I['poche_rect'] = brut + f'<rect x="24" y="20" width="72" height="50" rx="7" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M40,55 L40,35 L80,35 L80,55 L48,55') + outil(40,55)
# 2 poche circulaire
I['poche_circ'] = brut + f'<circle cx="60" cy="45" r="28" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M60,45 m0,-16 a16,16 0 1,1 -15.5,4') + outil(60,29)
# 3 fraisage de trou (vue de cote : helice)
I['fraisage_trou'] = f'<rect x="8" y="24" width="104" height="58" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<rect x="38" y="22" width="44" height="47" fill="{V}" stroke="{T}" stroke-width="2.5"/><line x1="36" y1="24" x2="84" y2="24" stroke="{V}" stroke-width="3.5"/>' \
  + chemin('M44,30 L76,36 M76,36 L44,42 M44,42 L76,48 M76,48 L44,54 M44,54 L76,60',2) \
  + f'<rect x="51" y="4" width="18" height="16" fill="#ffffff" stroke="{T}" stroke-width="2"/><line x1="60" y1="4" x2="60" y2="20" stroke="{T}" stroke-width="1" stroke-dasharray="2,2"/>'
# 4 surfacage (vue de dessus, aller-retour)
I['surfacage'] = brut + f'<rect x="8" y="8" width="62" height="74" rx="3" fill="{V}" stroke="none"/><rect x="8" y="8" width="104" height="74" rx="3" fill="none" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M16,20 L100,20 M100,20 A9,9 0 0,1 100,38 L16,38 M16,38 A9,9 0 0,0 16,56 L100,56 M100,56 A9,9 0 0,1 100,74 L80,74') \
  + outil(70,74)
# 5 rainure droite
I['rainure'] = brut + f'<rect x="18" y="33" width="84" height="24" rx="12" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M30,45 L92,45') + outil(30,45,9)
# 6 rainure circulaire
I['rainure_circ'] = brut + f'<path d="M28,78 A32,32 0 0,1 92,78 L78,78 A18,18 0 0,0 42,78 Z" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M35,78 A25,25 0 0,1 81.65,65.5') + outil(35,78,6)
# 7 tenon rectangulaire
I['tenon_rect'] = brut + f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<rect x="36" y="28" width="48" height="34" rx="3" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M26,72 L26,18 L94,18 L94,72 L40,72') + outil(26,72)
# 8 tenon circulaire
I['tenon_circ'] = brut + f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<circle cx="60" cy="45" r="18" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M60,17 A28,28 0 1,0 86,37') + outil(60,17)
# 9 polygone
def hexa(cx,cy,r): return ' '.join(f'{cx+r*math.cos(math.radians(30+60*k)):.1f},{cy+r*math.sin(math.radians(30+60*k)):.1f}' for k in range(6))
I['polygone'] = brut + f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<polygon points="{hexa(60,45,22)}" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M'+' L'.join(hexa(60,45,31).split()[k] for k in [0,1,2,3,4,5])) + outil(*[float(v) for v in hexa(60,45,31).split()[0].split(',')])
# 10 famille poches / tenons
I['famille_poches_tenons'] = brut + f'<rect x="16" y="20" width="40" height="50" rx="6" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<circle cx="86" cy="45" r="22" fill="{V}" stroke="{T}" stroke-width="2.5"/><circle cx="86" cy="45" r="11" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M27,58 L27,32 L45,32 L45,58 L32,58',2) + outil(27,58,6)
noms = {'famille_poches_tenons':'Famille poches / tenons','poche_rect':'Poche rect.','poche_circ':'Poche circ.','fraisage_trou':'Fraisage de trou',
'surfacage':'Surfaçage','rainure':'Rainure','rainure_circ':'Rainure circ.','tenon_rect':'Tenon rect.','tenon_circ':'Tenon circ.','polygone':'Polygone'}
os.makedirs('svg',exist_ok=True)
for k,v in I.items(): open(f'svg/{k}.svg','w').write(svg(v))
# planche
order=list(noms)
cells=''.join(f'<g transform="translate({20+(i%5)*250},{20+(i//5)*240})"><rect width="230" height="210" rx="8" fill="#e9ecef" stroke="#adb5bd"/><image href="svg/{k}.svg" x="25" y="10" width="180" height="135"/><text x="115" y="185" font-family="DejaVu Sans" font-size="17" text-anchor="middle" fill="#333">{noms[k]}</text></g>' for i,k in enumerate(order))
open('planche.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="1270" height="500"><rect width="100%" height="100%" fill="white"/>{cells}</svg>')
