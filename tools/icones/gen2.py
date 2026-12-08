import math, os
exec(open('gen.py').read().split('I={}')[0])
I={}
bloc = f'<rect x="8" y="34" width="104" height="48" fill="{P}" stroke="{T}" stroke-width="2.5"/>'
def trou(x,w,h,fond='plat'):
    if fond=='pointe':
        return f'<path d="M{x-w/2},34 L{x-w/2},{34+h} L{x},{34+h+w/2*0.6} L{x+w/2},{34+h} L{x+w/2},34 Z" fill="{V}" stroke="{T}" stroke-width="2.5"/>'
    return f'<rect x="{x-w/2}" y="34" width="{w}" height="{h}" fill="{V}" stroke="{T}" stroke-width="2.5"/>'
def axe(x,y1=2,y2=88): return f'<line x1="{x}" y1="{y1}" x2="{x}" y2="{y2}" stroke="{T}" stroke-width="1" stroke-dasharray="3,2"/>'
def foret(x,yb,w,L=30):   # foret : corps + pointe 118
    return f'<path d="M{x-w/2},{yb-L} L{x-w/2},{yb-w*0.3} L{x},{yb} L{x+w/2},{yb-w*0.3} L{x+w/2},{yb-L} Z" fill="#ffffff" stroke="{T}" stroke-width="2"/>' \
         + ''.join(f'<line x1="{x-w/2}" y1="{yb-L+6+k*7}" x2="{x+w/2}" y2="{yb-L+2+k*7}" stroke="{T}" stroke-width="1.3"/>' for k in range(int((L-8)/7)))
def fleche_bas(x,y1,y2): return f'<path d="M{x},{y1} L{x},{y2}" stroke="{B}" stroke-width="2.2" fill="none" marker-end="url(#fl)"/>'
# famille percage
I['famille_percage'] = bloc + trou(40,14,30,'pointe') + trou(80,14,30,'pointe') + foret(80,58,14,50) + axe(40) + fleche_bas(26,14,40)
# pointage
I['pointage'] = bloc + f'<path d="M50,34 L60,44 L70,34 Z" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<path d="M50,6 L50,24 L60,34 L70,24 L70,6 Z" fill="#ffffff" stroke="{T}" stroke-width="2"/>' + fleche_bas(36,8,30)
# percage (cycle simple)
I['percage'] = bloc + trou(60,16,36,'pointe') + foret(60,66,16,60) + fleche_bas(36,8,52)
# alesage alesoir : outil droit a goujures droites
def alesoir(x,yb,w,L):
    return f'<rect x="{x-w/2}" y="{yb-L}" width="{w}" height="{L}" fill="#ffffff" stroke="{T}" stroke-width="2"/>' \
        + ''.join(f'<line x1="{x-w/2+w*k/4}" y1="{yb-L+18}" x2="{x-w/2+w*k/4}" y2="{yb}" stroke="{T}" stroke-width="1.3"/>' for k in (1,2,3))
I['alesage_alesoir'] = bloc + trou(60,20,40) + alesoir(60,66,18,62) + f'<path d="M86,22 L86,60" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)" marker-start="url(#fl)"/>'
# alesage tete a aleser : barre + plaquette
I['alesage_tete'] = bloc + trou(60,34,40) + f'<rect x="52" y="4" width="12" height="60" fill="#ffffff" stroke="{T}" stroke-width="2"/>' \
  + f'<path d="M64,56 L76,56 L78,62 L64,64 Z" fill="{T}"/>' + axe(60,2,86) + fleche_bas(94,14,58)
# taraudage : taraud avec filets
def filets(x,y1,y2,w,pas=6):
    pts=[]; y=y1; s=0
    while y<y2: pts.append(f'{x-w/2 if s==0 else x+w/2},{y}'); s=1-s; y+=pas/2
    return pts
def taraud(x,yb,w,L):
    zig=' '.join(f'{x-w/2-2*((k+1)%2)},{yb-L+20+k*3}' for k in range(int((L-22)/3)))
    zig2=' '.join(f'{x+w/2+2*((k+1)%2)},{yb-L+20+k*3}' for k in range(int((L-22)/3)))
    return f'<rect x="{x-w/2}" y="{yb-L}" width="{w}" height="{L-4}" fill="#ffffff" stroke="{T}" stroke-width="2"/>' \
        + f'<polyline points="{zig}" fill="none" stroke="{T}" stroke-width="1.6"/><polyline points="{zig2}" fill="none" stroke="{T}" stroke-width="1.6"/>'
def taraude(x,w,h):  # trou taraude : flancs en dents
    zl=' '.join(f'{x-w/2-2.5*(k%2)},{34+k*3}' for k in range(int(h/3)+1))
    zr=' '.join(f'{x+w/2+2.5*(k%2)},{34+h-k*3}' for k in range(int(h/3)+1))
    return f'<polygon points="{zl} {zr}" fill="{V}" stroke="{T}" stroke-width="2"/>'
I['taraudage'] = bloc + taraude(60,18,38) + taraud(60,66,14,62) + f'<path d="M90,26 A8,4 0 1,1 82,22" fill="none" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)"/>' + fleche_bas(36,10,52)
# fraise a fileter : helice dans trou taraude
I['fraise_fileter'] = bloc + taraude(60,40,42) \
  + f'<path d="M42,72 L78,66 M78,66 L42,60 M42,60 L78,54 M78,54 L42,48 M42,48 L78,42" stroke="{B}" stroke-width="2" fill="none" marker-end="url(#fl)"/>' \
  + f'<rect x="56" y="2" width="8" height="58" fill="#ffffff" stroke="{T}" stroke-width="2"/>' \
  + f'<path d="M46,60 L74,60 L76,63 L74,66 L46,66 L44,63 Z" fill="#ffffff" stroke="{T}" stroke-width="2"/>'
# filetage exterieur : tenon filete
zl=' '.join(f'{48-2.5*(k%2)},{34-k*3}' for k in range(9))
zr=' '.join(f'{72+2.5*(k%2)},{10+k*3}' for k in range(9))
I['filetage_ext'] = f'<rect x="8" y="58" width="104" height="24" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<rect x="8" y="34" width="104" height="24" fill="{V}" stroke="none"/>' \
  + f'<polygon points="48,58 {zl} {zr} 72,58" fill="{P}" stroke="{T}" stroke-width="2"/>' \
  + f'<rect x="88" y="20" width="8" height="30" fill="#ffffff" stroke="{T}" stroke-width="2"/><rect x="82" y="44" width="18" height="7" fill="#ffffff" stroke="{T}" stroke-width="2"/>' \
  + f'<path d="M100,24 A20,6 0 1,1 76,28" fill="none" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)"/>'
# famille filetage
I['famille_filetage'] = bloc + taraude(40,18,36) + taraud(40,64,14,58) + taraude(84,18,36)
# ---- contour ----
forme = 'M22,70 L22,30 Q22,18 34,18 L62,18 L72,34 L98,34 Q104,34 104,40 L104,70 Z'
I['famille_contour'] = brut + f'<path d="{forme}" fill="{V}" stroke="{T}" stroke-width="2.5"/>' + f'<circle cx="84" cy="56" r="7" fill="{P}" stroke="{T}" stroke-width="2.5"/>'
I['contournage'] = f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<path d="M30,64 L30,36 Q30,28 38,28 L60,28 L68,40 L90,40 L90,64 Z" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M21,70 L21,34 Q21,19 36,19 L55,19 L63,31 L99,31 L99,73 L40,73') + outil(21,70)
I['poche_contour'] = brut + f'<path d="{forme}" fill="{V}" stroke="{T}" stroke-width="2.5"/>' + f'<circle cx="84" cy="56" r="7" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<path d="M30,64 L30,31 Q30,26 35,26 L58,26 L67,40 L96,40 L96,64 Z" fill="none" stroke="{B}" stroke-width="2"/>' \
  + f'<path d="M40,56 L40,36 L54,36 L60,48 L68,48" fill="none" stroke="{B}" stroke-width="2" marker-end="url(#fl)"/>' \
  + f'<circle cx="84" cy="56" r="12" fill="none" stroke="{B}" stroke-width="2"/>' + outil(30,64,5)
I['finition_poche_contour'] = brut + f'<path d="{forme}" fill="{V}" stroke="{T}" stroke-width="2.5"/>' + f'<circle cx="84" cy="56" r="7" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<path d="{forme}" fill="none" stroke="{B}" stroke-width="2.2" transform="translate(60,44) scale(0.88) translate(-60,-44)" marker-end="url(#fl)"/>' + outil(27,68,5)
I['finition_coin_contour'] = brut + f'<path d="M22,70 L22,22 L100,22 L100,70 Z" fill="{V}" stroke="{T}" stroke-width="2.5"/>' \
  + f'<path d="M22,40 A18,18 0 0,1 40,22 L22,22 Z" fill="{P}" stroke="none"/><path d="M22,40 A18,18 0 0,1 40,22" fill="none" stroke="{T}" stroke-width="1.2" stroke-dasharray="3,2"/>' \
  + chemin('M27,52 L27,27 L52,27') + outil(27,52,5)
noms = {'famille_percage':'Famille perçage','pointage':'Pointage','percage':'Perçage','alesage_alesoir':'Alésage alésoir','alesage_tete':'Alésage tête',
'famille_filetage':'Famille filetage','taraudage':'Taraudage','fraise_fileter':'Fraise à fileter','filetage_ext':'Filetage extérieur',
'famille_contour':'Famille contour','contournage':'Contournage','poche_contour':'Poche contour','finition_poche_contour':'Finition poche contour','finition_coin_contour':'Reprise de coin'}
for k,v in I.items(): open(f'svg/{k}.svg','w').write(svg(v))
order=list(noms)
cells=''.join(f'<g transform="translate({20+(i%5)*250},{20+(i//5)*240})"><rect width="230" height="210" rx="8" fill="#e9ecef" stroke="#adb5bd"/><image href="svg/{k}.svg" x="25" y="10" width="180" height="135"/><text x="115" y="185" font-family="DejaVu Sans" font-size="17" text-anchor="middle" fill="#333">{noms[k]}</text></g>' for i,k in enumerate(order))
open('planche2.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="1270" height="740"><rect width="100%" height="100%" fill="white"/>{cells}</svg>')
