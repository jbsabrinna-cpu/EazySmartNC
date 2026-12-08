import math,os
exec(open('outils.py').read())
def svg(body):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 120 90" width="240" height="180">
<defs><marker id="fl" viewBox="0 0 10 10" refX="7" refY="5" markerWidth="4.5" markerHeight="4.5" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="{B}"/></marker></defs>
<g stroke-linejoin="round" stroke-linecap="round">{body}</g></svg>'''
def bloc(y=40): return f'<rect x="6" y="{y}" width="108" height="{84-y}" fill="{P}" stroke="{T}" stroke-width="2.5"/>'
def trou(x,w,h,y=40,pointe=0):
    if pointe: return f'<path d="M{x-w/2},{y} L{x-w/2},{y+h} L{x},{y+h+pointe} L{x+w/2},{y+h} L{x+w/2},{y} Z" fill="{V}" stroke="{T}" stroke-width="2.5"/>'
    return f'<rect x="{x-w/2}" y="{y}" width="{w}" height="{h}" fill="{V}" stroke="{T}" stroke-width="2.5"/>'
def tarau_trou(x,d,h,y=40,pas=None):
    r=d/2; prof=min(d*0.13,3.5); pas=pas or d*0.32
    g=dents(x,y,y+h,r,prof,pas,-1); dr=dents(x,y,y+h,r,prof,pas,1)
    pts=g+dr[::-1]
    return '<polygon points="'+' '.join(f'{a:.1f},{b:.1f}' for a,b in pts)+f'" fill="{V}" stroke="{T}" stroke-width="2"/>'
def fb(x,y1,y2): return f'<path d="M{x},{y1} L{x},{y2}" stroke="{B}" stroke-width="2.4" fill="none" marker-end="url(#fl)"/>'
def rot(x,y): return f'<path d="M{x+9},{y} A9,3.5 0 1,1 {x-6},{y-2.5}" fill="none" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)"/>'
I={}
I['famille_percage']=bloc()+trou(36,16,30,pointe=5)+trou(84,16,30,pointe=5)+foret(84,48,16,30,14)+fb(60,10,34)
I['pointage']=bloc()+f'<path d="M48,40 L60,52 L72,40 Z" fill="{V}" stroke="{T}" stroke-width="2.5"/>'+pointeur(60,52,24,10,30)+fb(26,10,34)+rot(60,14)
I['percage']=bloc()+trou(60,18,34,pointe=5)+foret(60,50,18,30,14)+fb(28,8,40)+rot(60,6)
I['alesage_alesoir']=bloc()+trou(60,20,38)+alesoir(60,54,20,30,16)+f'<path d="M92,18 L92,62" stroke="{B}" stroke-width="2.4" marker-end="url(#fl)" marker-start="url(#fl)"/>'
I['alesage_tete']=bloc()+trou(60,36,38)+barre_alesage(56,60,14,42)+fb(96,14,58)+rot(56,4)
I['famille_filetage']=bloc()+tarau_trou(36,20,36)+taraud(36,50,20,26,14)+tarau_trou(86,28,36)+fraise_fileter(86,66,22,10,58,8)
I['taraudage']=bloc()+tarau_trou(60,22,38)+taraud(60,56,22,30,14)+fb(28,8,44)+rot(60,4)
I['fraise_fileter']=bloc()+tarau_trou(60,46,40,pas=8)+fraise_fileter(60,64,34,10,62,9) \
  +f'<path d="M100,30 L100,70" stroke="{B}" stroke-width="2.4" fill="none" marker-end="url(#fl)"/>'+f'<path d="M84,40 A26,5 0 1,1 36,44" fill="none" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)"/>'
# filetage exterieur : tenon filete + fraise a fileter a cote
def tenon_filete(x,d,ytop,ybot):
    r=d/2; prof=d*0.13; pas=d*0.32
    g=dents(x,ytop,ybot,r,prof,pas,-1); dr=dents(x,ytop,ybot,r,prof,pas,1)
    return '<polygon points="'+' '.join(f'{a:.1f},{b:.1f}' for a,b in g+dr[::-1])+f'" fill="{P}" stroke="{T}" stroke-width="2"/>'
I['filetage_ext']=f'<rect x="6" y="64" width="108" height="20" fill="{P}" stroke="{T}" stroke-width="2.5"/>'+f'<rect x="6" y="30" width="108" height="34" fill="{V}"/>'+tenon_filete(44,28,30,64)+fraise_fileter(88,60,22,12,52,9)+f'<path d="M106,40 A18,6 0 1,1 70,46" fill="none" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)"/>'
noms={'famille_percage':'Famille perçage','pointage':'Pointage','percage':'Perçage','alesage_alesoir':'Alésage alésoir','alesage_tete':'Alésage tête',
'famille_filetage':'Famille filetage','taraudage':'Taraudage','fraise_fileter':'Fraise à fileter','filetage_ext':'Filetage extérieur'}
os.makedirs('svg',exist_ok=True)
for k,v in I.items(): open(f'svg/{k}.svg','w').write(svg(v))
# outils seuls
seuls=[('Foret',foret(20,82,14,46,22)),('Foret à pointer',pointeur(48,82,16,10,40)),('Alésoir',alesoir(74,82,14,46,22)),('Taraud',taraud(100,82,16,44,22))]
seuls2=[('Fraise à fileter',fraise_fileter(22,82,22,12,52,9)),('Barre d\'alésage',barre_alesage(60,82,12,50)),('Fraise 2T',fraise2t(98,82,16,30,34))]
open('svg/outils1.svg','w').write(svg(''.join(s for _,s in seuls)))
open('svg/outils2.svg','w').write(svg(''.join(s for _,s in seuls2)))
noms['outils1']='Foret · pointer · alésoir · taraud'; noms['outils2']='Fraise fileter · barre · 2T'
order=list(noms)
cells=''.join(f'<g transform="translate({20+(i%5)*250},{20+(i//5)*240})"><rect width="230" height="210" rx="8" fill="#e9ecef" stroke="#adb5bd"/><image href="svg/{k}.svg" x="25" y="10" width="180" height="135"/><text x="115" y="185" font-family="DejaVu Sans" font-size="15" text-anchor="middle" fill="#333">{noms[k]}</text></g>' for i,k in enumerate(order))
open('planche3.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="1270" height="740"><rect width="100%" height="100%" fill="white"/>{cells}</svg>')
