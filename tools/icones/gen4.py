import os
T='#2b2f33'; P='#cfd4d9'; V='#a6ce39'; B='#1e88e5'; W='#ffffff'; G='#e3e6e9'
def svg(body, vb="0 0 48 48"):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="{vb}" width="192" height="192">
<defs><marker id="fl" viewBox="0 0 10 10" refX="6" refY="5" markerWidth="3.2" markerHeight="3.2" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="{B}"/></marker></defs>
<g stroke-linejoin="round" stroke-linecap="round">{body}</g></svg>'''
def fraise(x,yb,w=10,L=16,q=8):
    r=w/2; yt=yb-L
    return f'<rect x="{x-r*0.8}" y="{yt-q}" width="{w*0.8}" height="{q}" fill="{G}" stroke="{T}" stroke-width="2"/>' \
         + f'<rect x="{x-r}" y="{yt}" width="{w}" height="{L}" fill="{W}" stroke="{T}" stroke-width="2"/>' \
         + f'<line x1="{x-r}" y1="{yt+L*0.55}" x2="{x+r}" y2="{yt+L*0.25}" stroke="{T}" stroke-width="1.5"/>' \
         + f'<line x1="{x-r}" y1="{yt+L*0.95}" x2="{x+r}" y2="{yt+L*0.65}" stroke="{T}" stroke-width="1.5"/>'
I={}
# travail : fraise dans la matiere, deplacement lateral
I['avance_travail'] = f'<rect x="2" y="26" width="44" height="20" fill="{P}" stroke="{T}" stroke-width="2"/><rect x="2" y="26" width="18" height="9" fill="{V}" stroke="{T}" stroke-width="2"/>' \
    + fraise(15,35,10,14,8) + f'<path d="M24,18 L42,18" stroke="{B}" stroke-width="3" fill="none" marker-end="url(#fl)"/>'
# descente : plongee verticale
I['avance_descente'] = f'<rect x="2" y="26" width="44" height="20" fill="{P}" stroke="{T}" stroke-width="2"/><rect x="11" y="26" width="16" height="12" fill="{V}" stroke="{T}" stroke-width="2"/>' \
    + fraise(19,30,13,14,8) + f'<path d="M38,4 L38,34" stroke="{B}" stroke-width="3" fill="none" marker-end="url(#fl)"/>'
# pendulaire / rampe : va-et-vient en descendant dans la matiere
I['avance_pendulaire'] = f'<rect x="2" y="22" width="44" height="24" fill="{P}" stroke="{T}" stroke-width="2"/><path d="M4,22 L44,22 L44,38 L4,38 Z" fill="{V}" stroke="{T}" stroke-width="2"/>' \
    + f'<path d="M6,16 L42,24 L6,30 L36,36" stroke="{B}" stroke-width="2.6" fill="none" marker-end="url(#fl)"/>' + fraise(9,16,8,10,6)
# finition : passe fine le long de la paroi (vue de dessus)
I['avance_finition'] = f'<rect x="2" y="2" width="44" height="44" fill="{V}" stroke="{T}" stroke-width="2"/><path d="M2,2 L46,2 L46,14 L2,14 Z" fill="{P}" stroke="{T}" stroke-width="2"/>' \
    + f'<circle cx="14" cy="20" r="6" fill="{W}" stroke="{T}" stroke-width="2"/><circle cx="14" cy="20" r="1.3" fill="{T}"/>' \
    + f'<path d="M24,20 L42,20" stroke="{B}" stroke-width="3" fill="none" marker-end="url(#fl)"/>' \
    + f'<line x1="2" y1="16" x2="46" y2="16" stroke="{W}" stroke-width="1.5" stroke-dasharray="2,2"/>'
noms={'avance_travail':'Avance de travail','avance_descente':'Avance de descente','avance_pendulaire':'Avance pendulaire / rampe','avance_finition':'Avance de finition'}
for k,v in I.items(): open(f'svg/{k}.svg','w').write(svg(v))
cells=''
for i,k in enumerate(noms):
    x=20+i*250
    cells+=f'<g transform="translate({x},20)"><rect width="230" height="250" rx="8" fill="#e9ecef" stroke="#adb5bd"/><image href="svg/{k}.svg" x="55" y="15" width="120" height="120"/>' \
          +f'<image href="svg/{k}.svg" x="20" y="160" width="28" height="28"/><rect x="54" y="160" width="150" height="28" fill="white" stroke="#888"/><text x="62" y="180" font-family="DejaVu Sans" font-size="14" fill="#1a3fa0">0.1</text>' \
          +f'<text x="115" y="228" font-family="DejaVu Sans" font-size="15" text-anchor="middle" fill="#333">{noms[k]}</text></g>'
open('planche4.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="1020" height="290"><rect width="100%" height="100%" fill="white"/>{cells}</svg>')
