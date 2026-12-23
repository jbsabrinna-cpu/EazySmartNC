#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  contourelement.h — Élément de contour EazyNC
//
//  7 types d'éléments, identiques au dialogue Heidenhain :
//    L   Droite               X2 Y2
//    CHF Chanfrein            longueur
//    RND Arrondi d'angle      R
//    CC  Centre de cercle     CX CY
//    C   Arc (centre CC)      X2 Y2  DR+/-
//    CR  Arc (rayon)          X2 Y2  R  DR+/-
//    CT  Arc tangentiel       X2 Y2
//  (géométrie seule : avance, RL/RR/R0, M… se règlent dans le bloc)
// ═══════════════════════════════════════════════════════════════
#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>
#include <QPointF>
#include "unites.h"

// ───────────────────────────────────────────────────────────────
//  ContourElement
// ───────────────────────────────────────────────────────────────
struct ContourElement
{
    enum Type { L=0, CHF, RND, CC, C, CR, CT };
    enum Comp { R0=0, RL, RR };

    Type    type   = L;

    // Point final (L, C, CR, CT)
    double  x2     = 0.0;
    double  y2     = 0.0;

    // Centre de cercle (CC, C)
    double  cx     = 0.0;
    double  cy     = 0.0;

    // Rayon (CR, RND)
    double  r      = 0.0;

    // Sens rotation (C, CR) : true = DR+ (CCW), false = DR- (CW)
    bool    drPlus = true;

    // Correction rayon (L, C, CR, CT)
    Comp    comp   = R0;

    // Avance (L, CHF, RND, C, CR, CT)
    double  f      = 0.0;    // 0 = FMAX

    // Longueur chanfrein (CHF)
    double  longueur = 0.0;

    // Fonction auxiliaire M optionnelle (L, C, CR, CT)
    int     mFunc  = -1;    // -1 = aucune

    // Résumé lisible pour la liste
    QString summary() const;

    // JSON
    QJsonObject toJson()                  const;
    static ContourElement fromJson(const QJsonObject &o);
};

// ───────────────────────────────────────────────────────────────
//  ContourFile — fichier .cnt complet
// ───────────────────────────────────────────────────────────────
struct ContourFile
{
    QString                 name;       // ex: "Profil_bride"
    QString                 filePath;   // chemin .cnt sur disque
    QVector<ContourElement> elements;

    bool    save(const QString &path = {});
    bool    load(const QString &path);

    QJsonObject toJson()                  const;
    static ContourFile fromJson(const QJsonObject &o);

    // Calcule les points du tracé pour le rendu graphique
    // Retourne une liste de polylignes (chaque polyligne = un arc ou une droite)
    struct Segment { QVector<QPointF> pts; bool isArc = false; int elem = -1; };
    QVector<Segment> toSegments(int arcSteps = 48) const;

    // Géométrie résolue : droites et arcs exacts (CT tangent, CR, C,
    // RND/CHF entre droites et arcs), avec un message d'erreur par élément.
    struct Prim {
        bool    arc = false;
        QPointF p0, p1;              // départ / arrivée
        QPointF c;  double r = 0;    // arc : centre, rayon
        double  a0 = 0, sw = 0;      // arc : angle de départ, balayage signé (+ = DR+)
        int     elem = -1;           // élément qui a produit ce tronçon
    };
    struct Resolved {
        QVector<Prim>    prims;
        QVector<QString> err;        // par élément ("" = OK)
        QVector<QPointF> endPt;      // point courant après chaque élément
        QVector<bool>    hasPt;      // un point courant existe après l'élément
        QPointF start;  bool hasStart = false;
        QPointF cur;    bool hasCur   = false;
        bool closed() const;
        int  nbErr() const;
    };
    Resolved resolve() const;

    // Dernier point du contour (pour pré-remplir la prochaine saisie)
    QPointF lastPoint() const;
};

// ───────────────────────────────────────────────────────────────
//  Implémentation inline
// ───────────────────────────────────────────────────────────────
#include <QFile>
#include <QJsonDocument>
#include <QtMath>
#include <cmath>

inline QString ContourElement::summary() const
{
    // Le contour = la géométrie de la pièce seulement (comme les cotes du
    // plan). Avance, correction RL/RR/R0, surépaisseurs, approche/sortie et
    // profondeurs se règlent dans le bloc, jamais dans le .cnt.
    auto fc = [](double v){ return Unites::nb(v); };            // mm ou pouces (Configuration → Unités)
    switch(type){
    case L:   return QString("L  X%1  Y%2").arg(fc(x2)).arg(fc(y2));
    case CHF: return QString("CHF  %1").arg(fc(longueur));
    case RND: return QString("RND  R%1").arg(fc(r));
    case CC:  return QString("CC  X%1  Y%2").arg(fc(cx)).arg(fc(cy));
    case C:   return QString("C  X%1  Y%2  %3")
                  .arg(fc(x2)).arg(fc(y2)).arg(drPlus?"DR+":"DR-");
    case CR:  return QString("CR  X%1  Y%2  R%3  %4")
                  .arg(fc(x2)).arg(fc(y2)).arg(fc(r)).arg(drPlus?"DR+":"DR-");
    case CT:  return QString("CT  X%1  Y%2").arg(fc(x2)).arg(fc(y2));
    }
    return "?";
}

inline QJsonObject ContourElement::toJson() const
{
    // Géométrie seule : plus de "comp", "f" ni "mFunc" dans les .cnt
    QJsonObject o;
    o["type"]     = (int)type;
    switch (type) {
    case L: case CT:
        o["x2"] = x2;  o["y2"] = y2; break;
    case CHF:
        o["longueur"] = longueur; break;
    case RND:
        o["r"] = r; break;
    case CC:
        o["cx"] = cx;  o["cy"] = cy; break;
    case C:
        o["x2"] = x2;  o["y2"] = y2; o["drPlus"] = drPlus; break;
    case CR:
        o["x2"] = x2;  o["y2"] = y2; o["r"] = r; o["drPlus"] = drPlus; break;
    }
    return o;
}

inline ContourElement ContourElement::fromJson(const QJsonObject &o)
{
    ContourElement e;
    e.type     = (Type)o["type"].toInt();
    e.x2       = o["x2"].toDouble();   e.y2 = o["y2"].toDouble();
    e.cx       = o["cx"].toDouble();   e.cy = o["cy"].toDouble();
    e.r        = o["r"].toDouble();
    e.drPlus   = o["drPlus"].toBool(true);
    e.longueur = o["longueur"].toDouble();
    // Anciens .cnt : "comp", "f" et "mFunc" sont ignorés (réglés dans le bloc)
    return e;
}

inline QJsonObject ContourFile::toJson() const
{
    QJsonObject o;
    o["name"] = name;
    QJsonArray arr;
    for(const ContourElement &e : elements) arr << e.toJson();
    o["elements"] = arr;
    return o;
}

inline ContourFile ContourFile::fromJson(const QJsonObject &o)
{
    ContourFile f;
    f.name = o["name"].toString();
    for(const auto &v : o["elements"].toArray())
        f.elements << ContourElement::fromJson(v.toObject());
    return f;
}

inline bool ContourFile::save(const QString &path)
{
    QString p = path.isEmpty() ? filePath : path;
    if(p.isEmpty()) return false;
    filePath = p;
    QFile f(p);
    if(!f.open(QIODevice::WriteOnly)) return false;
    f.write(QJsonDocument(toJson()).toJson());
    return true;
}

inline bool ContourFile::load(const QString &path)
{
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly)) return false;
    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(f.readAll(), &err);
    if(err.error != QJsonParseError::NoError) return false;
    *this = fromJson(doc.object());
    filePath = path;
    return true;
}

inline QPointF ContourFile::lastPoint() const
{
    for(int i = elements.size()-1; i >= 0; --i){
        const ContourElement &e = elements[i];
        switch(e.type){
        case ContourElement::L:
        case ContourElement::C:
        case ContourElement::CR:
        case ContourElement::CT:
            return QPointF(e.x2, e.y2);
        default: break;
        }
    }
    return QPointF(0,0);
}

// ═══════════════════════════════════════════════════════════════
//  Résolution géométrique du contour
// ═══════════════════════════════════════════════════════════════
namespace cntgeo {
constexpr double kTol = 0.01;     // tolérance de cotes (mm)

inline double ang(const QPointF &c, const QPointF &p){ return std::atan2(p.y()-c.y(), p.x()-c.x()); }
inline double dist(const QPointF &a, const QPointF &b){ return std::hypot(a.x()-b.x(), a.y()-b.y()); }

// Balayage de a0 vers a1 dans le sens voulu, dans ]0, 2π] (signé)
inline double sweep(double a0, double a1, bool ccw)
{
    double d = a1 - a0;
    if (ccw) { while (d <= 1e-12) d += 2*M_PI; while (d > 2*M_PI + 1e-12) d -= 2*M_PI; }
    else     { while (d >= -1e-12) d -= 2*M_PI; while (d < -2*M_PI - 1e-12) d += 2*M_PI; }
    return d;
}
inline ContourFile::Prim mkLine(QPointF a, QPointF b, int e)
{ ContourFile::Prim p; p.arc=false; p.p0=a; p.p1=b; p.elem=e; return p; }
inline ContourFile::Prim mkArc(QPointF a, QPointF b, QPointF c, double r, double sw, int e)
{ ContourFile::Prim p; p.arc=true; p.p0=a; p.p1=b; p.c=c; p.r=r; p.a0=ang(c,a); p.sw=sw; p.elem=e; return p; }

inline double length(const ContourFile::Prim &p)
{ return p.arc ? std::abs(p.sw)*p.r : dist(p.p0,p.p1); }

// Tangente unitaire au départ / à l'arrivée
inline QPointF tanAt(const ContourFile::Prim &p, bool atEnd)
{
    if (!p.arc) {
        double d = dist(p.p0,p.p1); if (d < 1e-12) return QPointF(1,0);
        return QPointF((p.p1.x()-p.p0.x())/d, (p.p1.y()-p.p0.y())/d);
    }
    QPointF q = atEnd ? p.p1 : p.p0;
    double s = p.sw > 0 ? 1.0 : -1.0;
    return QPointF(-s*(q.y()-p.c.y())/p.r, s*(q.x()-p.c.x())/p.r);
}
// Point à la distance L depuis le départ (fromEnd=false) ou depuis l'arrivée
inline QPointF pointAt(const ContourFile::Prim &p, double L, bool fromEnd)
{
    if (!p.arc) {
        double d = dist(p.p0,p.p1); double t = fromEnd ? (d-L)/d : L/d;
        return QPointF(p.p0.x()+t*(p.p1.x()-p.p0.x()), p.p0.y()+t*(p.p1.y()-p.p0.y()));
    }
    double s = p.sw > 0 ? 1.0 : -1.0;
    double a = fromEnd ? p.a0 + p.sw - s*L/p.r : p.a0 + s*L/p.r;
    return QPointF(p.c.x()+p.r*std::cos(a), p.c.y()+p.r*std::sin(a));
}
// Le point q (sur le support) est-il à l'intérieur du tronçon ?
inline bool contient(const ContourFile::Prim &p, const QPointF &q)
{
    if (!p.arc) {
        double dx=p.p1.x()-p.p0.x(), dy=p.p1.y()-p.p0.y(), L2=dx*dx+dy*dy;
        if (L2 < 1e-12) return false;
        double t=((q.x()-p.p0.x())*dx+(q.y()-p.p0.y())*dy)/L2;
        return t > 1e-9 && t < 1-1e-9;
    }
    double s = sweep(p.a0, ang(p.c,q), p.sw > 0);
    return std::abs(s) < std::abs(p.sw) - 1e-9;
}
inline void trimEnd(ContourFile::Prim &p, const QPointF &q)
{ p.p1 = q; if (p.arc) p.sw = sweep(p.a0, ang(p.c,q), p.sw > 0); }
inline void trimStart(ContourFile::Prim &p, const QPointF &q)
{
    if (p.arc) { double a1 = ang(p.c,p.p1); p.a0 = ang(p.c,q); p.sw = sweep(p.a0, a1, p.sw > 0); }
    p.p0 = q;
}
// Projection d'un point sur le support (droite infinie / cercle)
inline QPointF projete(const ContourFile::Prim &p, const QPointF &f)
{
    if (!p.arc) {
        double dx=p.p1.x()-p.p0.x(), dy=p.p1.y()-p.p0.y(), L2=dx*dx+dy*dy;
        double t=((f.x()-p.p0.x())*dx+(f.y()-p.p0.y())*dy)/L2;
        return QPointF(p.p0.x()+t*dx, p.p0.y()+t*dy);
    }
    double d = dist(p.c,f); if (d < 1e-12) return p.p0;
    return QPointF(p.c.x()+(f.x()-p.c.x())/d*p.r, p.c.y()+(f.y()-p.c.y())/d*p.r);
}
// Support décalé de R vers la gauche (gauche=true) ou la droite du sens de parcours.
// Droite : point + direction ; arc : centre + rayon décalé.
struct Support { bool circ; QPointF a; QPointF d; QPointF c; double r; };
inline bool decale(const ContourFile::Prim &p, double R, bool gauche, Support &s)
{
    if (!p.arc) {
        QPointF t = tanAt(p,false); QPointF n(-t.y(), t.x()); if (!gauche) n = -n;
        s.circ=false; s.a=QPointF(p.p0.x()+n.x()*R, p.p0.y()+n.y()*R); s.d=t; return true;
    }
    bool ccw = p.sw > 0;
    double rr = p.r + ((gauche == ccw) ? -R : R);
    if (rr <= 1e-9) return false;
    s.circ=true; s.c=p.c; s.r=rr; return true;
}
inline QVector<QPointF> inter(const Support &A, const Support &B)
{
    QVector<QPointF> out;
    if (!A.circ && !B.circ) {
        double den = A.d.x()*B.d.y() - A.d.y()*B.d.x();
        if (std::abs(den) < 1e-12) return out;
        double t = ((B.a.x()-A.a.x())*B.d.y() - (B.a.y()-A.a.y())*B.d.x())/den;
        out << QPointF(A.a.x()+t*A.d.x(), A.a.y()+t*A.d.y()); return out;
    }
    if (A.circ != B.circ) {
        const Support &L = A.circ ? B : A, &C = A.circ ? A : B;
        double fx=L.a.x()-C.c.x(), fy=L.a.y()-C.c.y();
        double b = fx*L.d.x()+fy*L.d.y(), cc = fx*fx+fy*fy-C.r*C.r, disc=b*b-cc;
        if (disc < -1e-9) return out;
        disc = std::sqrt(std::max(0.0,disc));
        for (double t : {-b-disc, -b+disc}) out << QPointF(L.a.x()+t*L.d.x(), L.a.y()+t*L.d.y());
        return out;
    }
    double d = dist(A.c,B.c);
    if (d < 1e-12 || d > A.r+B.r+1e-9 || d < std::abs(A.r-B.r)-1e-9) return out;
    double a = (A.r*A.r - B.r*B.r + d*d)/(2*d), h = std::sqrt(std::max(0.0, A.r*A.r-a*a));
    double ux=(B.c.x()-A.c.x())/d, uy=(B.c.y()-A.c.y())/d;
    QPointF m(A.c.x()+a*ux, A.c.y()+a*uy);
    out << QPointF(m.x()-h*uy, m.y()+h*ux) << QPointF(m.x()+h*uy, m.y()-h*ux);
    return out;
}

// Arrondi / chanfrein entre prims[k] et prims[k+1]. Retourne "" si OK.
inline QString coin(QVector<ContourFile::Prim> &pr, int k, const ContourElement &m, int elem)
{
    ContourFile::Prim &P = pr[k], &Q = pr[k+1];
    QPointF ti = tanAt(P,true), to = tanAt(Q,false);
    double cross = ti.x()*to.y()-ti.y()*to.x();
    double dot   = ti.x()*to.x()+ti.y()*to.y();
    if (std::abs(cross) < 1e-6 && dot > 0)
        return QString::fromUtf8("pas d'angle ici (raccord tangent)");
    if (m.type == ContourElement::CHF) {
        double L = m.longueur;
        if (L <= 0) return QString::fromUtf8("longueur de chanfrein nulle");
        if (L >= length(P)-1e-6 || L >= length(Q)-1e-6)
            return QString::fromUtf8("chanfrein trop grand pour les éléments voisins");
        QPointF t1 = pointAt(P,L,true), t2 = pointAt(Q,L,false);
        trimEnd(P,t1); trimStart(Q,t2);
        pr.insert(k+1, mkLine(t1,t2,elem));
        return {};
    }
    double R = m.r;
    if (R <= 0) return QString::fromUtf8("rayon d'arrondi nul");
    bool gauche = cross > 0;
    Support A, B;
    if (!decale(P,R,gauche,A) || !decale(Q,R,gauche,B))
        return QString::fromUtf8("arrondi plus grand que le rayon de l'arc voisin");
    auto cand = inter(A,B);
    QPointF X = P.p1; bool ok=false; QPointF F; double best=1e30;
    for (const QPointF &f : cand) {
        QPointF a = projete(P,f), b = projete(Q,f);
        if (!contient(P,a) || !contient(Q,b)) continue;
        double d = dist(f,X); if (d < best) { best=d; F=f; ok=true; }
    }
    if (!ok) return QString::fromUtf8("arrondi trop grand pour les éléments voisins");
    QPointF t1 = projete(P,F), t2 = projete(Q,F);
    trimEnd(P,t1); trimStart(Q,t2);
    pr.insert(k+1, mkArc(t1,t2,F,R, sweep(ang(F,t1),ang(F,t2),gauche), elem));
    return {};
}
} // namespace cntgeo

inline bool ContourFile::Resolved::closed() const
{ return hasStart && hasCur && !prims.isEmpty() && cntgeo::dist(start,cur) < cntgeo::kTol; }
inline int ContourFile::Resolved::nbErr() const
{ int n=0; for (const QString &e : err) if (!e.isEmpty()) ++n; return n; }

inline ContourFile::Resolved ContourFile::resolve() const
{
    using namespace cntgeo;
    Resolved R;
    const int n = elements.size();
    R.err.resize(n); R.endPt.resize(n); R.hasPt.resize(n);
    QPointF pole; bool hasPole = false;
    int modElem = -1, modPrim = -1;   // CHF/RND en attente de l'élément suivant

    auto ajoute = [&](const Prim &p){
        R.prims << p;
        if (modElem >= 0) {
            if (modPrim == R.prims.size()-2) {
                QString e = coin(R.prims, modPrim, elements[modElem], modElem);
                if (!e.isEmpty()) R.err[modElem] = e;
            }
            modElem = -1;
        }
    };

    for (int i = 0; i < n; ++i) {
        const ContourElement &el = elements[i];
        const QPointF dst(el.x2, el.y2);
        switch (el.type) {
        case ContourElement::CC:
            pole = QPointF(el.cx, el.cy); hasPole = true;
            break;
        case ContourElement::L:
            if (!R.hasCur) { R.cur = dst; R.hasCur = true; R.start = dst; R.hasStart = true; break; }
            if (dist(R.cur,dst) < 1e-6) { R.err[i] = QString::fromUtf8("droite de longueur nulle"); break; }
            ajoute(mkLine(R.cur,dst,i)); R.cur = dst;
            break;
        case ContourElement::CT: {
            if (!R.hasCur) { R.err[i] = QString::fromUtf8("pas de point de départ"); break; }
            if (R.prims.isEmpty()) {
                R.err[i] = QString::fromUtf8("CT : il faut un élément avant (pour la tangente)");
                ajoute(mkLine(R.cur,dst,i)); R.cur = dst; break;
            }
            QPointF t = tanAt(R.prims.last(), true), nL(-t.y(), t.x());
            double vx = dst.x()-R.cur.x(), vy = dst.y()-R.cur.y();
            double den = 2*(vx*nL.x()+vy*nL.y());
            if (std::abs(den) < 1e-9) {
                if (vx*t.x()+vy*t.y() > 0) ajoute(mkLine(R.cur,dst,i));    // aligné : droite
                else { R.err[i] = QString::fromUtf8("CT : point final derrière le point de départ");
                       ajoute(mkLine(R.cur,dst,i)); }
            } else {
                double s = (vx*vx+vy*vy)/den;
                QPointF c(R.cur.x()+s*nL.x(), R.cur.y()+s*nL.y());
                ajoute(mkArc(R.cur,dst,c,std::abs(s), sweep(ang(c,R.cur),ang(c,dst),s>0), i));
            }
            R.cur = dst;
            break;
        }
        case ContourElement::C: {
            if (!R.hasCur) { R.err[i] = QString::fromUtf8("pas de point de départ"); break; }
            if (!hasPole)  { R.err[i] = QString::fromUtf8("C : il faut un CC avant"); ajoute(mkLine(R.cur,dst,i)); R.cur=dst; break; }
            double r0 = dist(pole,R.cur), r1 = dist(pole,dst);
            if (r0 < 1e-6) { R.err[i] = QString::fromUtf8("C : le départ est sur le centre CC"); break; }
            if (std::abs(r0-r1) > kTol)
                R.err[i] = QString::fromUtf8("C : point final pas sur le cercle (R départ %1, R fin %2)")
                               .arg(r0,0,'f',3).arg(r1,0,'f',3);
            ajoute(mkArc(R.cur,dst,pole,r0, sweep(ang(pole,R.cur),ang(pole,dst),el.drPlus), i));
            R.cur = dst;
            break;
        }
        case ContourElement::CR: {
            if (!R.hasCur) { R.err[i] = QString::fromUtf8("pas de point de départ"); break; }
            double r = std::abs(el.r), d = dist(R.cur,dst);
            if (r < 1e-9) { R.err[i] = QString::fromUtf8("CR : rayon nul"); ajoute(mkLine(R.cur,dst,i)); R.cur=dst; break; }
            // CC juste avant et équidistant (export DXF) : centre exact
            bool ccExact = i > 0 && elements[i-1].type == ContourElement::CC && hasPole
                && std::abs(dist(pole,R.cur)-r) < kTol && std::abs(dist(pole,dst)-r) < kTol;
            QPointF c;
            if (ccExact) c = pole;
            else if (d < 1e-6) { R.err[i] = QString::fromUtf8("CR : point final = point de départ"); break; }
            else {
                if (r < d/2 - 1e-4) {
                    R.err[i] = QString::fromUtf8("CR : rayon trop petit (mini %1)").arg(d/2,0,'f',3);
                    ajoute(mkLine(R.cur,dst,i)); R.cur = dst; break;
                }
                double h = std::sqrt(std::max(0.0, r*r-d*d/4));
                double mx=(R.cur.x()+dst.x())/2, my=(R.cur.y()+dst.y())/2;
                double px=-(dst.y()-R.cur.y())/d, py=(dst.x()-R.cur.x())/d;
                double sg = el.drPlus ? 1.0 : -1.0;
                if (el.r < 0) sg = -sg;                    // R négatif = arc > 180°
                c = QPointF(mx+sg*h*px, my+sg*h*py);
            }
            ajoute(mkArc(R.cur,dst,c,r, sweep(ang(c,R.cur),ang(c,dst),el.drPlus), i));
            R.cur = dst;
            break;
        }
        case ContourElement::CHF:
        case ContourElement::RND:
            if (R.prims.isEmpty()) { R.err[i] = QString::fromUtf8("doit être entre deux éléments"); break; }
            if (modElem >= 0) R.err[modElem] = QString::fromUtf8("deux arrondis/chanfreins de suite");
            modElem = i; modPrim = R.prims.size()-1;
            break;
        }
        R.endPt[i] = R.cur; R.hasPt[i] = R.hasCur;
    }
    // Arrondi / chanfrein en fin de contour fermé : coin avec le premier élément
    if (modElem >= 0) {
        if (R.closed() && R.prims.size() >= 2 && modPrim == R.prims.size()-1) {
            Prim first = R.prims.first();
            R.prims << first;
            QString e = coin(R.prims, R.prims.size()-2, elements[modElem], modElem);
            if (e.isEmpty()) {
                R.prims.first() = R.prims.last(); R.prims.removeLast();
                R.start = R.prims.first().p0;
                R.cur   = R.prims.last().p1;
                // le premier tronçon est raccourci : le contour se referme sur l'arrondi
            } else { R.prims.removeLast(); R.err[modElem] = e; }
        } else R.err[modElem] = QString::fromUtf8("pas d'élément après l'arrondi/chanfrein");
    }
    return R;
}

inline QVector<ContourFile::Segment> ContourFile::toSegments(int arcSteps) const
{
    QVector<Segment> segs;
    const Resolved R = resolve();
    // Contour fermé avec coin final : repartir du point de départ raccourci
    for (const Prim &p : R.prims) {
        Segment s; s.isArc = p.arc; s.elem = p.elem;
        if (!p.arc) { s.pts << p.p0 << p.p1; }
        else {
            // pas angulaire : flèche ≤ 0,005 mm (et au moins arcSteps par tour)
            double tol = 0.005, st = 2*std::acos(std::max(-1.0, 1.0 - tol/std::max(p.r,tol)));
            int nTol = int(std::ceil(std::abs(p.sw)/std::max(st,1e-4)));
            int nMin = int(std::ceil(arcSteps*std::abs(p.sw)/(2*M_PI)));
            int k = qBound(2, qMax(nTol,nMin), 4000);
            s.pts << p.p0;
            for (int j = 1; j < k; ++j) {
                double a = p.a0 + p.sw*j/k;
                s.pts << QPointF(p.c.x()+p.r*std::cos(a), p.c.y()+p.r*std::sin(a));
            }
            s.pts << p.p1;
        }
        segs << s;
    }
    return segs;
}
