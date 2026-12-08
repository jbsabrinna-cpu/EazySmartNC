import math
T='#2b2f33'; P='#cfd4d9'; V='#a6ce39'; B='#1e88e5'; W='#ffffff'; G='#e3e6e9'
_id=[0]
def nid(): _id[0]+=1; return f'c{_id[0]}'
def stries(x0,y0,x1,y1,pente=0.6,pas=5,ep=1.2,clip=None):
    """goujures helicoidales : bandes inclinees grisees, coupees par le corps"""
    cid=nid(); out=f'<clipPath id="{cid}"><path d="{clip}"/></clipPath><g clip-path="url(#{cid})">'
    dx=x1-x0; y=y0-dx*pente-pas
    while y<y1+pas:
        e=pas*0.45
        out+=f'<path d="M{x0},{y+dx*pente:.1f} L{x1},{y:.1f} L{x1},{y+e:.1f} L{x0},{y+dx*pente+e:.1f} Z" fill="#9aa1a8" stroke="{T}" stroke-width="{ep}"/>'
        y+=pas
    return out+'</g>'
def queue(x,y0,y1,w):
    return f'<rect x="{x-w/2}" y="{y0}" width="{w}" height="{y1-y0}" fill="{G}" stroke="{T}" stroke-width="2"/>'
def foret(x,yb,d,Lc,Lq,angle=118,dq=None):
    """foret helicoidal : pointe (angle), goujures, queue"""
    dq=dq or d; r=d/2; hp=r/math.tan(math.radians(angle/2))
    yt=yb-hp-Lc
    corps=f'M{x-r},{yt} L{x-r},{yb-hp} L{x},{yb} L{x+r},{yb-hp} L{x+r},{yt} Z'
    s=queue(x,yt-Lq,yt,dq)
    s+=f'<path d="{corps}" fill="{W}" stroke="{T}" stroke-width="2"/>'
    s+=stries(x-r,yt,x+r,yb,clip=corps,pas=d*0.55)
    s+=f'<path d="{corps}" fill="none" stroke="{T}" stroke-width="2"/>'
    return s
def alesoir(x,yb,d,Lc,Lq):
    r=d/2; ch=r*0.35; yt=yb-Lc
    corps=f'M{x-r},{yt} L{x-r},{yb-ch} L{x-r+ch},{yb} L{x+r-ch},{yb} L{x+r},{yb-ch} L{x+r},{yt} Z'
    s=queue(x,yt-Lq,yt,d*0.8)+f'<path d="{corps}" fill="{W}" stroke="{T}" stroke-width="2"/>'
    for k in (-0.5,0,0.5): s+=f'<line x1="{x+k*r}" y1="{yt+2}" x2="{x+k*r}" y2="{yb-1}" stroke="{T}" stroke-width="1.4"/>'
    return s
def dents(x,y0,y1,r,prof,pas,cote):
    """profil en dents de scie (filet 60 deg) d'un cote : cote=-1 gauche, +1 droite"""
    pts=[]; y=y0; k=0
    while y<=y1+1e-6:
        pts.append((x+cote*(r if k%2==0 else r-prof), y)); y+=pas/2; k+=1
    return pts
def taraud(x,yb,d,Lc,Lq):
    r=d/2; prof=d*0.13; pas=d*0.32; yt=yb-Lc
    g=dents(x,yt,yb-pas,r,prof,pas,-1); dr=dents(x,yt,yb-pas,r,prof,pas,1)
    pts=[(x-r+prof,yt)]+g+[(x-r+prof*1.6,yb),(x+r-prof*1.6,yb)]+dr[::-1]+[(x+r-prof,yt)]
    corps='M'+' L'.join(f'{a:.1f},{b:.1f}' for a,b in pts)+' Z'
    s=queue(x,yt-Lq,yt,d*0.75)+f'<rect x="{x-d*0.3}" y="{yt-Lq-6}" width="{d*0.6}" height="7" fill="{G}" stroke="{T}" stroke-width="2"/>'
    s+=f'<path d="{corps}" fill="{W}" stroke="{T}" stroke-width="2"/>'
    s+=f'<line x1="{x}" y1="{yt+2}" x2="{x}" y2="{yb-2}" stroke="{T}" stroke-width="1.4"/>'
    return s
def fraise_fileter(x,yb,d,hc,Lq,dq):
    r=d/2; prof=d*0.14; pas=d*0.22; yt=yb-hc
    g=dents(x,yt,yb,r,prof,pas,-1); dr=dents(x,yt,yb,r,prof,pas,1)
    pts=[(x-dq/2,yt)]+g+[(x-r+prof,yb),(x+r-prof,yb)]+dr[::-1]+[(x+dq/2,yt)]
    corps='M'+' L'.join(f'{a:.1f},{b:.1f}' for a,b in pts)+' Z'
    return queue(x,yt-Lq,yt+0.5,dq)+f'<path d="{corps}" fill="{W}" stroke="{T}" stroke-width="2"/>' \
        + f'<line x1="{x}" y1="{yt+2}" x2="{x}" y2="{yb-2}" stroke="{T}" stroke-width="1.4"/>'
def barre_alesage(x,yb,d,L,cote=1):
    r=d/2; yt=yb-L
    s=queue(x,yt-14,yt,d*1.3)
    s+=f'<rect x="{x-r}" y="{yt}" width="{d}" height="{L}" fill="{W}" stroke="{T}" stroke-width="2"/>'
    # plaquette triangulaire en bout, debordant
    xp=x+cote*r
    s+=f'<path d="M{xp-cote*4},{yb-1} L{xp+cote*5},{yb-1} L{xp-cote*4},{yb-9} Z" fill="{T}"/>'
    return s
def fraise2t(x,yb,d,Lc,Lq):
    r=d/2; yt=yb-Lc
    corps=f'M{x-r},{yt} L{x-r},{yb} L{x+r},{yb} L{x+r},{yt} Z'
    return queue(x,yt-Lq,yt,d)+f'<path d="{corps}" fill="{W}" stroke="{T}" stroke-width="2"/>'+stries(x-r,yt,x+r,yb,clip=corps,pas=d*0.5)+f'<path d="{corps}" fill="none" stroke="{T}" stroke-width="2"/>'
def pointeur(x,yb,d,Lc,Lq):
    return foret(x,yb,d,Lc,Lq,angle=90)
