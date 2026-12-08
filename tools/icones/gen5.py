import os, math
exec(open('outils.py').read())
def svg(body, vb="0 0 120 90", w=240, h=180):
    return f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="{vb}" width="{w}" height="{h}">
<defs><marker id="fl" viewBox="0 0 10 10" refX="7" refY="5" markerWidth="4.5" markerHeight="4.5" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="{B}"/></marker></defs>
<g stroke-linejoin="round" stroke-linecap="round">{body}</g></svg>'''
I={}
# ---- modes d'usinage (vue de cote d'une poche)
def bloc_poche(sur=True):
    s=f'<rect x="6" y="30" width="108" height="54" fill="{P}" stroke="{T}" stroke-width="2.5"/>'
    if sur:
        s+=f'<rect x="26" y="30" width="68" height="40" fill="#9fb07a" stroke="none"/>'   # surepaisseur (zone grisee-verte)
        s+=f'<rect x="31" y="30" width="58" height="35" fill="{V}" stroke="none"/>'
        s+=f'<path d="M26,30 L26,70 L94,70 L94,30" fill="none" stroke="{T}" stroke-width="2.5"/>'
        s+=f'<path d="M31,30 L31,65 L89,65 L89,30" fill="none" stroke="{T}" stroke-width="1.2" stroke-dasharray="3,2"/>'
    else:
        s+=f'<path d="M26,30 L26,70 L94,70 L94,30 Z" fill="{V}" stroke="{T}" stroke-width="2.5"/>'
    return s
passes=''.join(f'<line x1="33" y1="{y}" x2="87" y2="{y}" stroke="{B}" stroke-width="2"/>' for y in (40,50,60))
I['ebauche'] = bloc_poche(True) + passes + fraise2t(60,40,14,12,26)
I['finition'] = bloc_poche(False) + f'<path d="M36,22 L36,62 Q36,66 40,66 L78,66" fill="none" stroke="{B}" stroke-width="2.4" marker-end="url(#fl)"/>' + fraise2t(36,42,8,10,30).replace('','')
I['ebauche_finition'] = bloc_poche(False) + passes + f'<path d="M30,30 L30,66 L86,66" fill="none" stroke="{B}" stroke-width="2.4" stroke-dasharray="1,0" marker-end="url(#fl)"/>' + fraise2t(60,40,14,12,26)
# ---- modeles de points (vue de dessus)
def pt(x,y,r=4.2):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{V}" stroke="{T}" stroke-width="2"/><path d="M{x-r-3},{y} L{x+r+3},{y} M{x},{y-r-3} L{x},{y+r+3}" stroke="{T}" stroke-width="1.2"/>'
fond=f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{P}" stroke="{T}" stroke-width="2.5"/>'
I['point'] = fond + pt(60,45,7)
I['ligne'] = fond + f'<line x1="22" y1="70" x2="98" y2="22" stroke="{B}" stroke-width="1.5" stroke-dasharray="4,3"/>' + ''.join(pt(22+k*19,70-k*12) for k in range(5))
I['grille'] = fond + ''.join(pt(30+i*20,25+j*20) for i in range(4) for j in range(3))
I['cercle'] = fond + f'<circle cx="60" cy="45" r="26" fill="none" stroke="{B}" stroke-width="1.5" stroke-dasharray="4,3"/>' + ''.join(pt(60+26*math.cos(math.radians(a)),45+26*math.sin(math.radians(a))) for a in range(0,360,60))
I['cadre'] = fond + f'<rect x="26" y="22" width="68" height="46" fill="none" stroke="{B}" stroke-width="1.5" stroke-dasharray="4,3"/>' + ''.join(pt(x,y) for x,y in [(26,22),(60,22),(94,22),(94,45),(94,68),(60,68),(26,68),(26,45)])
# ---- tableau de points : un tableau, chaque ligne = un point
def tab():
    x0,y0,w,h,nl=14,10,92,70,5
    o=f'<rect x="{x0}" y="{y0}" width="{w}" height="{h}" rx="2" fill="#ffffff" stroke="{T}" stroke-width="2.5"/>'
    o+=f'<rect x="{x0}" y="{y0}" width="{w}" height="{h/nl}" fill="{P}" stroke="{T}" stroke-width="2.5"/>'
    for k in range(2,nl): o+=f'<line x1="{x0}" y1="{y0+k*h/nl}" x2="{x0+w}" y2="{y0+k*h/nl}" stroke="{T}" stroke-width="1.3"/>'
    for c in (0.28,0.52,0.76): o+=f'<line x1="{x0+c*w}" y1="{y0}" x2="{x0+c*w}" y2="{y0+h}" stroke="{T}" stroke-width="1.3"/>'
    for k in range(1,nl): o+=pt(x0+0.14*w, y0+(k+0.5)*h/nl, 3.2)
    for k in range(1,nl):
        for c in (0.31,0.55,0.79): o+=f'<line x1="{x0+c*w}" y1="{y0+(k+0.5)*h/nl}" x2="{x0+(c+0.16)*w}" y2="{y0+(k+0.5)*h/nl}" stroke="#8a9096" stroke-width="2.2"/>'
    return o
I['tableau_points'] = tab()
# ---- BLK FORM : brut en perspective + origine
I['blk_form'] = f'<path d="M20,40 L68,28 L104,40 L56,54 Z" fill="#e3e6e9" stroke="{T}" stroke-width="2.5"/><path d="M20,40 L20,64 L56,78 L56,54 Z" fill="{P}" stroke="{T}" stroke-width="2.5"/><path d="M56,54 L56,78 L104,64 L104,40 Z" fill="#b9bfc6" stroke="{T}" stroke-width="2.5"/>' \
  + f'<circle cx="20" cy="40" r="3.5" fill="{B}"/><path d="M20,40 L20,14" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)"/><path d="M20,40 L44,34" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)"/><path d="M20,40 L38,46" stroke="{B}" stroke-width="2.2" marker-end="url(#fl)" opacity="0"/>'
# ---- famille de tous les usinages : 4 mini vignettes
def mini(dx,dy,corps): return f'<g transform="translate({dx},{dy}) scale(0.46)">{corps}</g>'
pr=f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{P}" stroke="{T}" stroke-width="4"/><rect x="26" y="22" width="68" height="46" rx="7" fill="{V}" stroke="{T}" stroke-width="4"/>'
tr=f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{P}" stroke="{T}" stroke-width="4"/>'+''.join(f'<circle cx="{x}" cy="{y}" r="9" fill="{V}" stroke="{T}" stroke-width="4"/>' for x,y in [(35,30),(85,30),(35,62),(85,62)])
ct=f'<rect x="8" y="8" width="104" height="74" rx="3" fill="{V}" stroke="{T}" stroke-width="4"/><path d="M30,66 L30,30 L62,24 L90,40 L90,66 Z" fill="{P}" stroke="{T}" stroke-width="4"/>'
fo=f'<rect x="8" y="40" width="104" height="42" fill="{P}" stroke="{T}" stroke-width="4"/><path d="M50,40 L50,70 L60,78 L70,70 L70,40 Z" fill="{V}" stroke="{T}" stroke-width="4"/>'
I['famille_usinages'] = mini(2,2,pr)+mini(62,2,tr)+mini(2,46,ct)+mini(62,46,fo)
# ---- fichier de points (gestionnaire de fichiers)
I['fichier_points'] = f'<path d="M34,6 L76,6 L92,22 L92,84 L34,84 Z" fill="#ffffff" stroke="{T}" stroke-width="2.5"/><path d="M76,6 L76,22 L92,22" fill="none" stroke="{T}" stroke-width="2.5"/>' \
  + ''.join(pt(46+i*16,38+j*16,3.5) for i in range(3) for j in range(3))
noms={'ebauche':'Ébauche','finition':'Finition','ebauche_finition':'Ébauche + finition','point':'Point','ligne':'Ligne','grille':'Grille','cercle':'Cercle','cadre':'Cadre',
'tableau_points':'Tableau de points','blk_form':'BLK FORM (brut)','famille_usinages':'Tous les usinages','fichier_points':'Fichier de points'}
for k,v in I.items(): open(f'svg/{k}.svg','w').write(svg(v))
cells=''.join(f'<g transform="translate({20+(i%4)*250},{20+(i//4)*240})"><rect width="230" height="210" rx="8" fill="#e9ecef" stroke="#adb5bd"/><image href="svg/{k}.svg" x="25" y="10" width="180" height="135"/><text x="115" y="185" font-family="DejaVu Sans" font-size="16" text-anchor="middle" fill="#333">{noms[k]}</text></g>' for i,k in enumerate(noms))
open('planche5.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="1020" height="740"><rect width="100%" height="100%" fill="white"/>{cells}</svg>')
