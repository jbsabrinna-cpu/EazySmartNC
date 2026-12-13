#pragma execution_character_set("utf-8")
#include <functional>
#include <QMap>
// ═══════════════════════════════════════════════════════════════
//  contourgenerator.cpp
//
//  Cycle CONTOURNAGE (usinage exterieur). Code repris a
//  l'identique de l'ancien GCodeEngine::generateContour, adapte
//  a l'architecture Strategy (heritage de BlockGenerator).
//
//  Seules les signatures et l'acces aux donnees (m_d) ont
//  change. La logique d'usinage et la gestion du sens
//  (modeFraisage) sont INCHANGEES, y compris les portions
//  marquees "TEST" : la stabilisation du sens se fera dans une
//  etape ulterieure, sur ce fichier isole.
// ═══════════════════════════════════════════════════════════════
#include "contourgenerator.h"
#include "../contourelement.h"
#include "../tooldatabase.h"
#include "../clipper2utils.h"
#include "../pointfile.h"

#include <QtMath>
#include <QDebug>
#include <algorithm>   // std::reverse

static QVector<QPointF> offsetPolyline(const QVector<QPointF> &pts,
                                       double delta, bool closed)
{
    if (pts.size() < 3 || qAbs(delta) < 1e-6) return pts;

    // Préparer le path Clipper : enlever doublon final si fermé
    Path2D profil;
    profil.reserve(pts.size());
    for (const QPointF &p : pts) profil.append(p);
    if (closed && profil.size() >= 2 &&
        std::hypot(profil.last().x()-profil.first().x(),
                   profil.last().y()-profil.first().y()) < 1e-3) {
        profil.removeLast();
    }
    if (profil.size() < 3) return pts;

    auto signedAreaMath = [](const Path2D &p) -> double {
        double a = 0.0;
        int n = p.size();
        for (int i = 0; i < n; ++i) {
            int j = (i + 1) % n;
            a += p[i].x() * p[j].y() - p[j].x() * p[i].y();
        }
        return a * 0.5;
    };

    auto extractBest = [&](const Paths2D &res) -> Path2D {
        if (res.isEmpty()) return Path2D();
        Path2D best = res.first();
        double bestArea = qAbs(signedAreaMath(best));
        for (int i = 1; i < res.size(); ++i) {
            double a = qAbs(signedAreaMath(res[i]));
            if (a > bestArea) { best = res[i]; bestArea = a; }
        }
        return best;
    };

    // Stratégie robuste : on essaie les deux orientations (CCW et CW)
    // et on garde celle qui produit un offset VERS L'EXTERIEUR (= aire plus grande
    // que le contour original) pour delta > 0. Independant de la convention interne
    // de Clipper2 (qui peut varier selon version Y up/down).
    const double aireOriginale = qAbs(signedAreaMath(profil));

    Path2D ccw = profil;
    if (signedAreaMath(ccw) < 0) std::reverse(ccw.begin(), ccw.end());
    Path2D cw = ccw;
    std::reverse(cw.begin(), cw.end());

    // joinType = 1 (Miter) : les coins exterieurs restent VIFS.
    //  Choix : avec Round, Clipper arrondit chaque coin, et au
    //  point d'attaque le raccordement entree/contour passe par
    //  cet arrondi -> changement de direction brutal (a-coup).
    //  En Miter, les segments droits restent droits jusqu'au
    //  coin : l'entree/sortie tangente se raccorde proprement.
    Paths2D res1 = Clipper2Utils::offset(ccw, delta, 1);
    Paths2D res2 = Clipper2Utils::offset(cw,  delta, 1);

    Path2D best1 = extractBest(res1);
    Path2D best2 = extractBest(res2);
    double a1 = best1.isEmpty() ? -1.0 : qAbs(signedAreaMath(best1));
    double a2 = best2.isEmpty() ? -1.0 : qAbs(signedAreaMath(best2));

    // Pour delta > 0 (expansion) : on veut l'aire plus grande que l'original
    // Pour delta < 0 (rétrécissement) : on veut l'aire plus petite
    Path2D best;
    if (delta > 0) {
        bool ok1 = a1 > aireOriginale * 1.001;
        bool ok2 = a2 > aireOriginale * 1.001;
        if (ok1 && ok2)      best = (a1 > a2) ? best1 : best2;
        else if (ok1)        best = best1;
        else if (ok2)        best = best2;
        else                 best = (a1 > a2) ? best1 : best2; // fallback
    } else {
        bool ok1 = (a1 >= 0) && (a1 < aireOriginale * 0.999);
        bool ok2 = (a2 >= 0) && (a2 < aireOriginale * 0.999);
        if (ok1 && ok2)      best = (a1 < a2) ? best1 : best2;
        else if (ok1)        best = best1;
        else if (ok2)        best = best2;
        else                 best = (a1 < a2) ? best1 : best2;
    }

    if (best.size() < 3) return QVector<QPointF>();

    // Forcer le sens de sortie a etre coherent avec le profil d'entree
    bool origCCW = signedAreaMath(profil) > 0;
    bool bestCCW = signedAreaMath(best) > 0;
    if (origCCW != bestCCW) std::reverse(best.begin(), best.end());

    // Refermer (Clipper2 ne duplique pas le 1er point en fin)
    if (closed && !best.isEmpty()) best.append(best.first());

    return best;
}

// ─────────────────────────────────────────────────────────────────────
//  alignClosedPathStart — réordonne une polyligne fermée pour qu'elle
//  commence au point le plus proche de "anchor".
// ─────────────────────────────────────────────────────────────────────
static QVector<QPointF> alignClosedPathStart(const QVector<QPointF> &pts,
                                             QPointF anchor)
{
    if (pts.size() < 3) return pts;
    QVector<QPointF> work = pts;
    bool wasClosed = false;
    if (work.size() >= 2 &&
        std::hypot(work.last().x()-work.first().x(),
                   work.last().y()-work.first().y()) < 1e-3) {
        work.removeLast();
        wasClosed = true;
    }
    int    bestIdx  = 0;
    double bestDist = std::numeric_limits<double>::max();
    for (int i = 0; i < work.size(); ++i) {
        double d = std::hypot(work[i].x()-anchor.x(), work[i].y()-anchor.y());
        if (d < bestDist) { bestDist = d; bestIdx = i; }
    }
    if (bestIdx > 0) std::rotate(work.begin(), work.begin()+bestIdx, work.end());
    if (wasClosed) work.append(work.first());
    return work;
}

// ─────────────────────────────────────────────────────────────────────
//  computeContourPath — discrétise + nettoie le contour brut depuis .cnt
//  Retourne (path, closed)
// ─────────────────────────────────────────────────────────────────────
// Distance d'un point a une polyligne (fermee si closed)
static double distToPolyline(const QVector<QPointF> &pl, const QPointF &q, bool closed = true)
{
    const int n = pl.size();
    if (n < 2) return 1e30;
    double best = 1e30;
    const int m = closed ? n : n - 1;
    for (int i = 0; i < m; ++i) {
        const QPointF &a = pl[i], &b = pl[(i + 1) % n];
        const double dx = b.x()-a.x(), dy = b.y()-a.y();
        const double L2 = dx*dx + dy*dy;
        double t = L2 > 1e-12 ? ((q.x()-a.x())*dx + (q.y()-a.y())*dy) / L2 : 0.0;
        t = qBound(0.0, t, 1.0);
        best = qMin(best, std::hypot(q.x()-(a.x()+t*dx), q.y()-(a.y()+t*dy)));
    }
    return best;
}

static QVector<QPointF> computeContourPath(const ContourFile &cf, bool &closed)
{
    QVector<QPointF> path;
    auto segs = cf.toSegments(64);
    for (const auto &s : segs) {
        if (s.pts.isEmpty()) continue;
        int start = path.isEmpty() ? 0 : 1;
        for (int k = start; k < s.pts.size(); ++k) path << s.pts[k];
    }
    QVector<QPointF> cleaned;
    for (const auto &p : path) {
        if (cleaned.isEmpty() ||
            std::hypot(p.x()-cleaned.last().x(), p.y()-cleaned.last().y()) > 1e-3)
            cleaned << p;
    }
    path = cleaned;
    closed = (path.size() >= 2 &&
              std::hypot(path.last().x()-path.first().x(),
                         path.last().y()-path.first().y()) < 1e-3);
    return path;
}


// ─────────────────────────────────────────────────────────────
//  generate — point d'entree du cycle contournage.
//  Ici l'appel outil et le retrait sont integres DANS
//  contourBody() (comme dans l'ancien generateContour), donc
//  generate() ne fait que deleguer.
// ─────────────────────────────────────────────────────────────
QVector<GCodeLine> ContourGenerator::generate(int blkId)
{
    return contourBody(blkId);
}

// ─────────────────────────────────────────────────────────────────────
//  Contour OUVERT avec un cote de fraise : on le referme par un grand
//  cadre qui passe du cote de la matiere a garder. Le polygone obtenu
//  se traite ensuite comme un contour exterieur ferme (fraise dehors) :
//  l'ebauche zone par zone vide la matiere entre le contour et le brut,
//  la finition paroi est ensuite rognee a la partie utile.
// ─────────────────────────────────────────────────────────────────────
static double aireSigneePoly(const QVector<QPointF> &p)
{
    double a = 0.0;
    const int n = p.size();
    for (int i = 0; i < n; ++i) {
        const int j = (i + 1) % n;
        a += p[i].x()*p[j].y() - p[j].x()*p[i].y();
    }
    return a * 0.5;
}

// Le segment [a,b] traverse-t-il l'interieur du rectangle ?
static bool segmentDansRect(QPointF a, QPointF b, double x0, double y0, double x1, double y1)
{
    double t0 = 0.0, t1 = 1.0;
    const double dx = b.x()-a.x(), dy = b.y()-a.y();
    const double p[4] = { -dx, dx, -dy, dy };
    const double q[4] = { a.x()-x0, x1-a.x(), a.y()-y0, y1-a.y() };
    for (int i = 0; i < 4; ++i) {
        if (std::abs(p[i]) < 1e-12) { if (q[i] < 0) return false; continue; }
        const double r = q[i] / p[i];
        if (p[i] < 0) { if (r > t1) return false; if (r > t0) t0 = r; }
        else          { if (r < t0) return false; if (r < t1) t1 = r; }
    }
    return (t1 - t0) > 1e-6;
}

// Point de sortie d'un rayon (depuis l'interieur) sur le bord d'un rectangle
static QPointF sortieRect(QPointF o, QPointF d, double x0, double y0, double x1, double y1)
{
    double t = 1e30;
    if (d.x() >  1e-12) t = qMin(t, (x1 - o.x())/d.x());
    if (d.x() < -1e-12) t = qMin(t, (x0 - o.x())/d.x());
    if (d.y() >  1e-12) t = qMin(t, (y1 - o.y())/d.y());
    if (d.y() < -1e-12) t = qMin(t, (y0 - o.y())/d.y());
    if (t > 1e29) t = 0;
    return QPointF(o.x() + t*d.x(), o.y() + t*d.y());
}

// Position d'un point sur le perimetre du rectangle (abscisse curviligne
// en partant du coin bas-gauche, sens trigo)
static double abscisseRect(QPointF p, double x0, double y0, double x1, double y1)
{
    const double w = x1-x0, h = y1-y0, e = 1e-6;
    if (std::abs(p.y()-y0) < e) return p.x()-x0;
    if (std::abs(p.x()-x1) < e) return w + (p.y()-y0);
    if (std::abs(p.y()-y1) < e) return w + h + (x1-p.x());
    return 2*w + h + (y1-p.y());
}

// Chemin le long du rectangle, de a vers b, en sens trigo (ccw) ou horaire
static QVector<QPointF> longerRect(QPointF a, QPointF b, bool ccw,
                                   double x0, double y0, double x1, double y1)
{
    const QPointF coins[4] = { {x0,y0}, {x1,y0}, {x1,y1}, {x0,y1} };
    const double w = x1-x0, h = y1-y0, per = 2*(w+h);
    const double sc[4] = { 0, w, w+h, 2*w+h };
    double sa = abscisseRect(a,x0,y0,x1,y1), sb = abscisseRect(b,x0,y0,x1,y1);
    QVector<QPointF> out; out << a;
    if (ccw) {
        double fin = sb; if (fin <= sa) fin += per;
        for (int tour = 0; tour < 2; ++tour)
            for (int k = 0; k < 4; ++k) {
                const double s = sc[k] + tour*per;
                if (s > sa + 1e-9 && s < fin - 1e-9) out << coins[k];
            }
    } else {
        double fin = sb; if (fin >= sa) fin -= per;
        for (int tour = 0; tour > -2; --tour)
            for (int k = 3; k >= 0; --k) {
                const double s = sc[k] + tour*per;
                if (s < sa - 1e-9 && s > fin + 1e-9) out << coins[k];
            }
    }
    out << b;
    return out;
}

// Rogne une polyligne au rectangle : garde le plus long morceau interieur
static QVector<QPointF> rognerRect(const QVector<QPointF> &pl,
                                   double x0, double y0, double x1, double y1)
{
    auto dedans = [&](QPointF p){ return p.x()>=x0 && p.x()<=x1 && p.y()>=y0 && p.y()<=y1; };
    auto coupe = [&](QPointF a, QPointF b) -> QPointF {   // a dedans, b dehors
        double lo = 0, hi = 1;
        for (int it = 0; it < 60; ++it) {
            const double m = (lo+hi)/2;
            QPointF q(a.x()+m*(b.x()-a.x()), a.y()+m*(b.y()-a.y()));
            if (dedans(q)) lo = m; else hi = m;
        }
        return QPointF(a.x()+lo*(b.x()-a.x()), a.y()+lo*(b.y()-a.y()));
    };
    QVector<QPointF> best, cur;
    double lBest = -1, lCur = 0;
    auto finir = [&]{ if (cur.size() >= 2 && lCur > lBest) { best = cur; lBest = lCur; } cur.clear(); lCur = 0; };
    for (int i = 0; i < pl.size(); ++i) {
        const bool in = dedans(pl[i]);
        if (i > 0) {
            const bool inPrev = dedans(pl[i-1]);
            if (inPrev && !in) {
                const QPointF q = coupe(pl[i-1], pl[i]);
                lCur += std::hypot(q.x()-cur.last().x(), q.y()-cur.last().y());
                cur << q; finir();
            }
            else if (!inPrev && in) cur << coupe(pl[i], pl[i-1]);
            else if (!inPrev && !in && segmentDansRect(pl[i-1], pl[i], x0, y0, x1, y1)) {
                // traverse sans point dedans
                QPointF e1 = coupe(QPointF((pl[i-1].x()+pl[i].x())/2,(pl[i-1].y()+pl[i].y())/2), pl[i-1]);
                QPointF e2 = coupe(QPointF((pl[i-1].x()+pl[i].x())/2,(pl[i-1].y()+pl[i].y())/2), pl[i]);
                cur << e1 << e2; lCur += std::hypot(e2.x()-e1.x(), e2.y()-e1.y()); finir();
            }
        }
        if (in) {
            if (!cur.isEmpty()) lCur += std::hypot(pl[i].x()-cur.last().x(), pl[i].y()-cur.last().y());
            cur << pl[i];
        }
    }
    finir();
    return best;
}

QVector<GCodeLine> ContourGenerator::contourBody(int blkId) const

{
    const ContourData &d = m_d;
    QVector<GCodeLine> out;

    // ── 0. Validation ─────────────────────────────────────────
    if (d.contourFile.isEmpty()) {
        out << comment("CONTOUR SKIP : aucun fichier .cnt defini", blkId);
        return out;
    }
    if (d.profondeur <= 0 || d.profPasse <= 0) {
        out << comment("CONTOUR SKIP : profondeur/passe invalide", blkId);
        return out;
    }

    // ── 1. Charger le contour ────────────────────────────────
    ContourFile cf;
    if (!cf.load(d.contourFile)) {
        out << comment(QString("CONTOUR SKIP : lecture %1 echouee")
                           .arg(d.contourFile), blkId);
        return out;
    }
    if (cf.elements.isEmpty()) {
        out << comment("CONTOUR SKIP : contour vide", blkId);
        return out;
    }

    // ── 2. Rayon outil et numéro T ───────────────────────────
    double rOutil = 0.0;
    int    tNum   = 0;
    int    nbDentsOutil = 1;   // pour les avances en Fz (mm/dent)
    {
        QString t = d.toolRef.trimmed();
        if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
        bool ok = false; int ti = t.toInt(&ok);
        if (ok && ti > 0) {
            tNum = ti;
            const ToolData *td = ToolDatabase::instance().toolByT(ti);
            if (td && td->Routil > 0) rOutil = td->Routil;
            if (td && td->nbDents > 0) nbDentsOutil = td->nbDents;
        }
    }
    if (rOutil < 0.1 || tNum <= 0) {
        out << comment(QString("ERREUR : outil T%1 absent de la table")
                           .arg(d.toolRef), blkId);
        return out;
    }

    // ── 3. Discrétiser et calculer trajectoires offset ───────
    bool closed = false;
    QVector<QPointF> path = computeContourPath(cf, closed);
    if (path.size() < 2) {
        out << comment("CONTOUR SKIP : contour invalide", blkId);
        return out;
    }

    // ── Cote de la fraise et sens d'usinage (logique TNC) ─────
    //  REGLE : on dessine dans le SENS DE L'USINAGE.
    //   positionOutil :
    //    0 = Auto : la fraise suit le sens du dessin ; son cote vient
    //        d'Avalant / Opposition (broche M3 : avalant = fraise a
    //        GAUCHE du trait = RL ; opposition = a DROITE = RR ; M4 :
    //        l'inverse).
    //    1 = R0 : centre fraise SUR le trait (rainure, gravure), sens
    //        du dessin (inverse en opposition, comme avant).
    //    2 = RL force / 3 = RR force : le cote est impose par rapport
    //        au trait dessine ; si ce cote ne donne pas le mode demande
    //        (avalant / opposition), le parcours est retourne en gardant
    //        la fraise du meme cote de la matiere (comme cycles 270 + 25
    //        de la TNC).
    //  Contour FERME : fraise dehors -> profil exterieur + ebauche du
    //  brut ; fraise dedans -> on suit le bord interieur (la poche se
    //  vide avec le cycle Poche contour).
    //  Contour OUVERT : on le referme par un grand cadre du cote de la
    //  matiere a garder, puis meme traitement que le profil exterieur
    //  (ebauche jusqu'au bord du brut), finition rognee au trait utile.
    //  sideSign > 0 : outil dehors (matiere a usiner = piece a l'interieur)
    //  sideSign < 0 : outil dedans (matiere = a l'exterieur, cas poche)
    const int posChoisi = qBound(0, d.positionOutil, 3);
    const int  modeBase  = (d.modeFraisage == 2) ? 0 : d.modeFraisage;   // pendulaire : 1re passe avalant
    const bool pendulaire = (d.modeFraisage == 2);
    const bool avalantM3 = ((modeBase == 0) == d.brocheCW);
    int    posOutil = 0;          // 0 = ebauche zone par zone (fraise dehors d'un ferme)
    double sideSign = 1.0;
    bool   ouvertReferme = false; // contour ouvert referme par un cadre
    QVector<QPointF> traitOuvert;  // trait ouvert prolonge (pour rogner la finition)
    auto inverserPath = [&]() {
        if (closed) {
            QPointF firstPt = path.first();
            bool hadClose = (path.size() >= 2 &&
                             std::hypot(path.last().x()-firstPt.x(),
                                        path.last().y()-firstPt.y()) < 1e-3);
            if (hadClose) path.removeLast();
            std::reverse(path.begin(), path.end());
            int newFirst = path.indexOf(firstPt);
            if (newFirst > 0)
                std::rotate(path.begin(), path.begin()+newFirst, path.end());
            if (hadClose) path.append(path.first());
        } else {
            std::reverse(path.begin(), path.end());
        }
    };

    if (posChoisi == 1) {
        // R0 : sens du dessin, inverse en opposition (comportement historique)
        posOutil = 1; sideSign = 0.0;
        if (d.modeFraisage == 1) inverserPath();
    } else {
        // Fraise a gauche du trait (dans le sens final) ?
        bool gauche = avalantM3;                     // Auto
        if (posChoisi >= 2) {
            const bool gaucheDessin = (posChoisi == 2);
            if (gaucheDessin != avalantM3) {
                inverserPath();                      // meme cote de matiere, sens retourne
                out << comment(QString("%1 force + %2 : parcours retourne par rapport au dessin")
                                   .arg(posChoisi == 2 ? "RL" : "RR")
                                   .arg(modeBase == 0 ? "avalant" : "opposition"), blkId);
            }
            gauche = avalantM3;
        }
        out << comment(QString("Sens = %1, fraise a %2 du trait (%3)")
                           .arg(posChoisi >= 2 ? "dessin corrige" : "dessin")
                           .arg(gauche ? "GAUCHE" : "DROITE")
                           .arg(pendulaire ? "aller-retour" : modeBase == 0 ? "avalant" : "opposition"), blkId);

        if (closed) {
            QVector<QPointF> pp = path;
            const bool ccw = aireSigneePoly(pp) > 0;
            const bool dehors = (gauche != ccw);     // gauche d'un horaire = dehors
            if (dehors) { posOutil = 0; sideSign = 1.0; }
            else {
                posOutil = 2; sideSign = -1.0;
                if (!d.traceSimple)
                    out << comment("!! FRAISE A L'INTERIEUR DU CONTOUR FERME : seul le bord est usine. "
                                   "Pour vider : cycle Poche contour, ou dessiner dans l'autre sens !!", blkId);
            }
        } else {
            // ── Contour ouvert : refermer du cote de la matiere ──
            if (!d.blkValid) {
                out << comment("ERREUR : contour ouvert sans BLK FORM valide", blkId);
                return out;
            }
            const double bx0 = d.blkXmin, by0 = d.blkYmin, bx1 = d.blkXmax, by1 = d.blkYmax;
            const double diag = std::hypot(bx1-bx0, by1-by0);
            auto horsBrut = [&](QPointF p){ return p.x() <= bx0+0.01 || p.x() >= bx1-0.01
                                                 || p.y() <= by0+0.01 || p.y() >= by1-0.01; };
            const QPointF s = path.first(), e = path.last();
            if (!horsBrut(s) || !horsBrut(e)) {
                out << comment("!! CONTOUR OUVERT : les deux extremites doivent etre au bord "
                               "ou hors du brut (sinon la fraise plongerait dans la matiere) !!", blkId);
                return out;
            }
            auto dirFin = [&](bool debut) -> QPointF {   // tangente au bout
                const int n = path.size();
                for (int k = 1; k < n; ++k) {
                    const QPointF a = debut ? path[0] : path[n-1];
                    const QPointF b = debut ? path[k] : path[n-1-k];
                    const double l = std::hypot(b.x()-a.x(), b.y()-a.y());
                    if (l > 1e-6) return debut ? QPointF((b.x()-a.x())/l, (b.y()-a.y())/l)
                                               : QPointF((a.x()-b.x())/l, (a.y()-b.y())/l);
                }
                return QPointF(1, 0);
            };
            const QPointF t0 = dirFin(true), t1 = dirFin(false);
            const double K = 2*diag + 50.0;
            const QPointF sFar(s.x() - t0.x()*K, s.y() - t0.y()*K);
            const QPointF eFar(e.x() + t1.x()*K, e.y() + t1.y()*K);
            if (segmentDansRect(sFar, s, bx0, by0, bx1, by1) || segmentDansRect(e, eFar, bx0, by0, bx1, by1)) {
                out << comment("!! CONTOUR OUVERT : le prolongement d'une extremite rentre dans le brut. "
                               "Dessiner les extremites en sortant du brut !!", blkId);
                return out;
            }
            // Grand cadre H contenant tout
            const double m = 4*diag + 100.0;
            const double hx0 = bx0 - m, hy0 = by0 - m, hx1 = bx1 + m, hy1 = by1 + m;
            const QPointF cB((bx0+bx1)/2, (by0+by1)/2);
            auto versCadre = [&](QPointF p) {
                QPointF dd(p.x()-cB.x(), p.y()-cB.y());
                const double l = std::hypot(dd.x(), dd.y());
                if (l > 1e-9) dd = QPointF(dd.x()/l, dd.y()/l); else dd = QPointF(1, 0);
                return sortieRect(p, dd, hx0, hy0, hx1, hy1);
            };
            const QPointF sH = versCadre(sFar), eH = versCadre(eFar);
            traitOuvert.clear();
            traitOuvert << sFar;
            for (const QPointF &q : path) traitOuvert << q;
            traitOuvert << eFar;
            // Matiere a garder a DROITE du trait si fraise a gauche :
            // polygone (trait + cadre) en sens HORAIRE ; sinon TRIGO.
            QVector<QPointF> best;
            for (bool ccwCadre : {true, false}) {
                QVector<QPointF> poly;
                poly << sH;
                for (const QPointF &q : traitOuvert) poly << q;
                const QVector<QPointF> tour = longerRect(eH, sH, ccwCadre, hx0, hy0, hx1, hy1);
                for (int k = 0; k < tour.size(); ++k) poly << tour[k];   // finit sur sH
                const bool polyCCW = aireSigneePoly(poly) > 0;
                if (polyCCW != gauche) { best = poly; break; }
            }
            if (best.isEmpty()) {
                out << comment("ERREUR : impossible de refermer le contour ouvert", blkId);
                return out;
            }
            path = best;          // dernier point = premier (sH)
            closed = true;
            ouvertReferme = true;
            posOutil = 0; sideSign = 1.0;
            out << comment("Contour ouvert : matiere enlevee jusqu'au bord du brut", blkId);
        }
    }

    if (pendulaire && posOutil == 0)
        out << comment("Aller-retour : l'ebauche zone par zone reste en avalant (anneaux autour de la piece)", blkId);

    double offsetEb = sideSign * (rOutil + d.DR + d.surepLat);

    // Trajectoire finition (sans surepLat) - utilisée seulement si doFinition
    double offsetFin = sideSign * (rOutil + d.DR);

    QVector<QPointF> trajEb = (qAbs(offsetEb) < 1e-6)
                                  ? path
                                  : offsetPolyline(path, offsetEb, closed);
    QVector<QPointF> trajFin = (qAbs(offsetFin) < 1e-6)
                                   ? path
                                   : offsetPolyline(path, offsetFin, closed);

    if (trajEb.isEmpty() || trajFin.isEmpty()) {
        out << comment("ERREUR : offset impossible (surepaisseur trop grande)", blkId);
        return out;
    }
    if (closed) {
        if (qAbs(offsetEb)  > 1e-6) trajEb  = alignClosedPathStart(trajEb,  path.first());
        if (qAbs(offsetFin) > 1e-6) trajFin = alignClosedPathStart(trajFin, path.first());
    }

    // ── 4. Lambda computeEntreeSortie sur trajectoire offset ──
    //  IMPORTANT : la tangente d'entree/sortie ne doit PAS etre
    //  calculee sur le point immediatement voisin (p[1] / p[n-2]).
    //  Pres d'un coin, Clipper2 (offset Round) insere des micro-
    //  facettes d'arrondi : le voisin immediat est sur l'arrondi,
    //  pas sur le vrai segment droit -> tangente faussee.
    //  Solution : on prend un point situe un peu plus loin sur le
    //  path, au-dela de la zone d'arrondi (distance ~ rayon
    //  d'arrondi = offset outil). On obtient ainsi la tangente du
    //  VRAI segment du contour.
    auto computeEntreeSortie = [&](const QVector<QPointF> &p,
                                   QPointF &approchePt, QString &entreeCode, bool &entIsArc,
                                   QPointF &sortiePt,   QString &sortieCode, bool &sorIsArc) {
        QPointF startPt = p.first();
        QPointF endPt   = closed ? startPt : p.last();

        // ── tangenteDepuis ───────────────────────────────────
        //  IDEE CLE : on calcule la direction tangente sur le
        //  CONTOUR DESSINE (path), PAS sur la trajectoire offset.
        //  Sur le contour dessine, les coins sont nets : pas
        //  d'arrondi Clipper, donc la direction des cotes est
        //  exacte. On reporte ensuite cette direction sur le
        //  point d'accroche offset.
        //
        //  parametres :
        //   refPt : point (sur l'offset) dont on cherche la
        //           tangente -> on localise le point le plus
        //           proche sur 'path'
        //   sens  : +1 cote qui PART de ce point (entree)
        //           -1 cote qui ARRIVE a ce point (sortie)
        //  retour : direction unitaire du segment droit, orientee
        //           dans le sens 'sens'.
        auto tangenteDepuis = [&](const QPointF &refPt, int sens) -> QPointF {
            const QVector<QPointF> &src = path;   // contour dessine
            int n = src.size();
            if (n < 2) return QPointF(1, 0);

            // path ferme : dernier point = premier (doublon).
            int nEff = n;
            if (closed && n >= 2 &&
                std::hypot(src.last().x()-src.first().x(),
                           src.last().y()-src.first().y()) < 1e-6)
                nEff = n - 1;

            auto at = [&](int i) -> QPointF {
                if (closed) return src[(i % nEff + nEff) % nEff];
                return src[qBound(0, i, n-1)];
            };

            // 1) Trouver l'indice du point de 'path' le plus proche
            //    de refPt.
            int idxStart = 0; double dMin = 1e18;
            for (int i = 0; i < nEff; ++i) {
                double dd = std::hypot(at(i).x()-refPt.x(),
                                       at(i).y()-refPt.y());
                if (dd < dMin) { dMin = dd; idxStart = i; }
            }

            auto pas = [&](int ia, int ib) -> QPointF {
                return QPointF(at(ib).x()-at(ia).x(),
                               at(ib).y()-at(ia).y());
            };

            // 2) Sur le contour dessine, on suit le segment droit.
            //    Les arcs sont discretises (micro-segments), les
            //    lignes droites sont de vrais longs segments. On
            //    cumule tant que la direction est stable ; on
            //    retient le 1er groupe dont la longueur depasse le
            //    seuil (= vrai cote, pas un bout d'arc discretise).
            const double seuilLong = qMax(2.0 * rOutil, 2.0);
            const double cosSeuil  = 0.985;   // ~10 deg

            int idx = idxStart;
            int guard = 0;
            while (guard++ < 2*nEff) {
                QPointF d0 = pas(idx, idx+sens);
                double l0 = std::hypot(d0.x(), d0.y());
                if (l0 < 1e-9) { idx += sens; continue; }
                QPointF refDir(d0.x()/l0, d0.y()/l0);

                double longCumul = l0;
                int idxNext = idx + sens;
                int steps = 0;
                while (steps++ < 2*nEff) {
                    QPointF dd = pas(idxNext, idxNext+sens);
                    double ll = std::hypot(dd.x(), dd.y());
                    if (ll < 1e-9) { idxNext += sens; continue; }
                    double dot = (dd.x()*refDir.x()+dd.y()*refDir.y())/ll;
                    if (dot < cosSeuil) break;
                    longCumul += ll;
                    idxNext += sens;
                }
                if (longCumul >= seuilLong)
                    return refDir;          // vrai cote trouve
                idx = idxNext;              // groupe court -> on saute
            }
            // Repli : direction du 1er pas non nul.
            QPointF d0 = pas(idxStart, idxStart+sens);
            double l0 = std::hypot(d0.x(), d0.y());
            if (l0 < 1e-9) return QPointF(1, 0);
            return QPointF(d0.x()/l0, d0.y()/l0);
        };

        // tangIn / tangOut : direction de la TRAJECTOIRE OUTIL elle-meme au
        // depart et a l'arrivee (avant : direction du contour dessine pres du
        // point, fausse quand le depart tombe juste avant un coin -> l'arc
        // d'entree arrivait en biais sur la trajectoire). Les coins de
        // l'offset sont vifs (Miter) : le 1er segment non nul est exact.
        auto dirTraj = [&](bool debut) -> QPointF {
            const int n = p.size();
            for (int k = 1; k < n; ++k) {
                const QPointF a = debut ? p[0] : p[n-1];
                const QPointF b = debut ? p[k] : p[n-1-k];
                const double l = std::hypot(b.x()-a.x(), b.y()-a.y());
                if (l > 0.01) return debut ? QPointF((b.x()-a.x())/l, (b.y()-a.y())/l)
                                           : QPointF((a.x()-b.x())/l, (a.y()-b.y())/l);
            }
            return QPointF(1, 0);
        };
        Q_UNUSED(tangenteDepuis);
        QPointF tangIn  = dirTraj(true);
        QPointF tangOut = dirTraj(false);

        // perpOut = perpendiculaire vers HORS matière.
        // Plus de G41/G42 : on detecte le sens de la trajectoire pour savoir
        // de quel cote est l'exterieur (= hors matiere).
        // Convention : matière = intérieur du contour dessiné.
        //   - Trajectoire CCW (sens trigo) : extérieur = à GAUCHE du parcours
        //   - Trajectoire CW (sens horaire) : extérieur = à DROITE du parcours
        // Calcul du sens du contour offsete (somme algebrique des cross products).
        auto computeIsCCW = [&]() -> bool {
            if (p.size() < 3) return true;
            double sum = 0.0;
            int n = p.size();
            for (int i = 0; i < n; ++i) {
                int j = (i + 1) % n;
                sum += (p[j].x() - p[i].x()) * (p[j].y() + p[i].y());
            }
            // sum < 0 => CCW (en convention Y vers le haut)
            return sum < 0;
        };
        const bool trajIsCCW = computeIsCCW();

        auto perpOut = [&](QPointF tang) -> QPointF {
            // CCW (contour anti-horaire) : matiere a gauche, exterieur a DROITE
            //    -> perp =  (y, -x)
            // CW  (contour horaire) : matiere a droite, exterieur a GAUCHE
            //    -> perp = (-y, x)
            const QPointF n = trajIsCCW ? QPointF( tang.y(), -tang.x())
                                        : QPointF(-tang.y(),  tang.x());
            return (sideSign < 0) ? -n : n;
        };
        QPointF perpEnt = perpOut(tangIn);
        QPointF perpExt = perpOut(tangOut);

        // Sens d'arc d'approche/sortie tangent (TEST - inverse) :
        //   - Trajectoire CCW (extérieur à gauche) : arc d'entrée CW = G2
        //   - Trajectoire CW  (extérieur à droite) : arc d'entrée CCW = G3
        const QString gArc = trajIsCCW ? "G2" : "G3";

        // Helper local : direction "hors matiere" en un point du contour
        //  offset, en tenant compte du COIN local (bissectrice exterieure
        //  pour les saillants, normale moyenne sinon).
        //  tIn, tOut = tangentes entrante et sortante en ce point.
        //  Retourne un vecteur unitaire pointant VERS LE BRUT (= hors matiere).
        auto outDirContourCoin = [&](QPointF tIn, QPointF tOut) -> QPointF {
            // Normale "vers le brut" (= cote matiere a enlever).
            // Matiere a enlever = exterieur du contour ferme dessine.
            //  CW (avalant)   : matiere a GAUCHE de la traj -> (-ty, tx)
            //  CCW (oppos.)   : matiere a DROITE de la traj -> ( ty,-tx)
            // (Convention coherente avec emitContour ouvert)
            auto normOut = [&](QPointF t) -> QPointF {
                const QPointF n = trajIsCCW ? QPointF( t.y(), -t.x())
                                            : QPointF(-t.y(),  t.x());
                return (sideSign < 0) ? -n : n;     // outil dedans : la matiere est dedans
            };
            QPointF nIn  = normOut(tIn);
            QPointF nOut = normOut(tOut);
            QPointF biss(nIn.x() + nOut.x(), nIn.y() + nOut.y());
            double l = std::hypot(biss.x(), biss.y());
            if (l < 1e-6) return nIn;
            biss = QPointF(biss.x()/l, biss.y()/l);
            // Si rentrant (creux), biss peut pointer mauvais cote
            double dotN = biss.x()*nIn.x() + biss.y()*nIn.y();
            if (dotN < 0) return nIn;
            return biss;
        };
        const QPointF inDir  = outDirContourCoin(tangIn,  tangIn);    // sur startPt
        const QPointF outDir = outDirContourCoin(tangOut, tangOut);   // sur endPt

        // Entrée
        const int t = qBound(0, d.typeEntree, 2);
        const double pp = (t == 1) ? qMax(0.0, d.paramEntree) : qMax(0.0, d.distAux);
        const double angApp = qDegreesToRadians(qBound(1.0, d.angleApproche, 180.0));
        if (t == 1 && pp > 1e-3) {
            // Arc tangent rayon paramEntree, depuis le brut
            double R = pp;
            QPointF perp1(-tangIn.y(),  tangIn.x());
            QPointF perp2( tangIn.y(), -tangIn.x());
            double dot1 = perp1.x()*inDir.x() + perp1.y()*inDir.y();
            double dot2 = perp2.x()*inDir.x() + perp2.y()*inDir.y();
            bool useP1 = dot1 >= dot2;
            QPointF perp = useP1 ? perp1 : perp2;
            QString gArcIn = useP1 ? "G3" : "G2";
            QPointF cen(startPt.x() + perp.x()*R, startPt.y() + perp.y()*R);
            // Point de depart de l'arc : on remonte l'arc de l'angle au
            // centre (90 deg = quart de cercle) depuis le point de contour
            {
                const double vx = startPt.x()-cen.x(), vy = startPt.y()-cen.y();
                const double a  = useP1 ? -angApp : angApp;     // G3 (trigo) : on recule en horaire
                approchePt = QPointF(cen.x() + vx*std::cos(a) - vy*std::sin(a),
                                     cen.y() + vx*std::sin(a) + vy*std::cos(a));
            }
            double iVal = cen.x() - approchePt.x();
            double jVal = cen.y() - approchePt.y();
            entreeCode = QString("%1 X%2 Y%3 I%4 J%5")
                             .arg(gArcIn, fc(startPt.x()), fc(startPt.y()),
                                  fc(iVal), fc(jVal));
            entIsArc = true;
        } else if (t == 2) {
            // Ligne tangente vers le brut
            double dt1 =  tangIn.x()*inDir.x() + tangIn.y()*inDir.y();
            // approche = recul depuis startPt en sens contraire (donc tang projete sur outDir<0)
            QPointF dir = (dt1 >= 0) ? QPointF(-tangIn.x(),-tangIn.y()) : tangIn;
            approchePt = QPointF(startPt.x() + dir.x()*pp,
                                 startPt.y() + dir.y()*pp);
            entreeCode = QString("G1 X%1 Y%2").arg(fc(startPt.x()), fc(startPt.y()));
            entIsArc = false;
        } else {
            // Perpendiculaire au cote du brut
            double pSeg = (pp > 1e-3) ? pp : qMax(2.0, rOutil);
            approchePt = QPointF(startPt.x() + inDir.x()*pSeg,
                                 startPt.y() + inDir.y()*pSeg);
            // La plongee ne doit jamais entamer une paroi : on recule le point
            // tant qu'il est a moins d'un rayon outil du contour dessine.
            const double rMin = qAbs(rOutil + d.DR) - 0.01;
            for (int k = 0; k < 12 && pSeg > 0.05
                            && distToPolyline(path, approchePt, closed) < rMin; ++k) {
                pSeg *= 0.6;
                approchePt = QPointF(startPt.x() + inDir.x()*pSeg,
                                     startPt.y() + inDir.y()*pSeg);
            }
            entreeCode = QString("G1 X%1 Y%2").arg(fc(startPt.x()), fc(startPt.y()));
            entIsArc = false;
        }

        // Securite entree (tous types) : si l'approche ou l'arc entame une
        // paroi, on repasse en entree perpendiculaire raccourcie.
        {
            const double rMin = qAbs(rOutil + d.DR) - 0.01;
            bool badE = (sideSign != 0.0) && distToPolyline(path, approchePt, closed) < rMin;
            if (!badE && entIsArc && sideSign != 0.0) {
                const QPointF mid((approchePt.x()+startPt.x())*0.5, (approchePt.y()+startPt.y())*0.5);
                badE = distToPolyline(path, mid, closed) < rMin;
            }
            if (badE) {
                double pSeg = qMax(2.0, rOutil);
                for (int k = 0; k < 14; ++k) {
                    approchePt = QPointF(startPt.x() + inDir.x()*pSeg, startPt.y() + inDir.y()*pSeg);
                    if (distToPolyline(path, approchePt, closed) >= rMin || pSeg < 0.05) break;
                    pSeg *= 0.6;
                }
                entreeCode = QString("G1 X%1 Y%2").arg(fc(startPt.x()), fc(startPt.y()));
                entIsArc = false;
            }
        }

        // Sortie
        const int t2 = qBound(0, d.typeSortie, 2);
        const double pp2 = (t2 == 1) ? qMax(0.0, d.paramSortie) : qMax(0.0, d.distAux);
        // outDir est calcule plus haut (bissectrice du coin local au contour).
        // Pour TOUS les types de sortie, on s'aligne sur cette direction
        // qui pointe hors matiere meme aux rentrants serres.
        if (t2 == 1 && pp2 > 1e-3) {
            // Arc tangent rayon paramSortie, vers le brut
            double R = pp2;
            // Centre de l'arc : depuis endPt, perpendiculaire a tangOut,
            // du cote du brut (= dans la direction de outDir).
            QPointF perp1(-tangOut.y(),  tangOut.x());
            QPointF perp2( tangOut.y(), -tangOut.x());
            double dot1 = perp1.x()*outDir.x() + perp1.y()*outDir.y();
            double dot2 = perp2.x()*outDir.x() + perp2.y()*outDir.y();
            bool useP1 = dot1 >= dot2;
            QPointF perp = useP1 ? perp1 : perp2;
            // useP1 (perp = (-ty, tx)) -> tangent CCW -> G3
            // useP2 (perp = ( ty,-tx)) -> tangent CW  -> G2
            QString gArcOut = useP1 ? "G3" : "G2";
            QPointF cen(endPt.x() + perp.x()*R, endPt.y() + perp.y()*R);
            {
                const double vx = endPt.x()-cen.x(), vy = endPt.y()-cen.y();
                const double a  = useP1 ? angApp : -angApp;     // on continue l'arc de l'angle au centre
                sortiePt = QPointF(cen.x() + vx*std::cos(a) - vy*std::sin(a),
                                   cen.y() + vx*std::sin(a) + vy*std::cos(a));
            }
            double iVal = cen.x() - endPt.x();
            double jVal = cen.y() - endPt.y();
            sortieCode = QString("%1 X%2 Y%3 I%4 J%5")
                             .arg(gArcOut, fc(sortiePt.x()), fc(sortiePt.y()),
                                  fc(iVal), fc(jVal));
            sorIsArc = true;
        } else if (t2 == 2) {
            // Ligne tangente : la sortie PROLONGE le mouvement de
            // l'outil dans le sens de la trajectoire. Une sortie
            // tangente continue tout droit -> on suit tangOut tel
            // quel, SANS l'inverser (l'inverser ferait repartir
            // l'outil en arriere, vers la matiere).
            // tangOut = direction d'arrivee au point final, deja
            // orientee dans le sens du parcours.
            sortiePt = QPointF(endPt.x() + tangOut.x()*pp2,
                               endPt.y() + tangOut.y()*pp2);
            sortieCode = QString("G1 X%1 Y%2").arg(fc(sortiePt.x()), fc(sortiePt.y()));
            sorIsArc = false;
        } else {
            // Perpendiculaire : direction vers le bord du brut le plus proche
            double pSeg = (pp2 > 1e-3) ? pp2 : qMax(2.0, rOutil);
            sortiePt = QPointF(endPt.x() + outDir.x()*pSeg,
                               endPt.y() + outDir.y()*pSeg);
            const double rMin = qAbs(rOutil + d.DR) - 0.01;
            for (int k = 0; k < 12 && pSeg > 0.05
                            && distToPolyline(path, sortiePt, closed) < rMin; ++k) {
                pSeg *= 0.6;
                sortiePt = QPointF(endPt.x() + outDir.x()*pSeg,
                                   endPt.y() + outDir.y()*pSeg);
            }
            sortieCode = QString("G1 X%1 Y%2").arg(fc(sortiePt.x()), fc(sortiePt.y()));
            sorIsArc = false;
        }
        // Securite sortie (tous types)
        {
            const double rMin = qAbs(rOutil + d.DR) - 0.01;
            bool badS = (sideSign != 0.0) && distToPolyline(path, sortiePt, closed) < rMin;
            if (!badS && sorIsArc && sideSign != 0.0) {
                const QPointF mid((sortiePt.x()+endPt.x())*0.5, (sortiePt.y()+endPt.y())*0.5);
                badS = distToPolyline(path, mid, closed) < rMin;
            }
            if (badS) {
                double pSeg = qMax(2.0, rOutil);
                for (int k = 0; k < 14; ++k) {
                    sortiePt = QPointF(endPt.x() + outDir.x()*pSeg, endPt.y() + outDir.y()*pSeg);
                    if (distToPolyline(path, sortiePt, closed) >= rMin || pSeg < 0.05) break;
                    pSeg *= 0.6;
                }
                sortieCode = QString("G1 X%1 Y%2").arg(fc(sortiePt.x()), fc(sortiePt.y()));
                sorIsArc = false;
            }
        }
    };

    // Contour ouvert referme : la finition ne garde que la partie le long
    // du trait dessine (prolongements compris), rognee pres du brut.
    QVector<QPointF> finOuverte;
    if (ouvertReferme) {
        const double dOff = qAbs(offsetFin) + 0.05;
        QVector<QPointF> ring = trajFin;
        if (ring.size() >= 2 && std::hypot(ring.last().x()-ring.first().x(),
                                           ring.last().y()-ring.first().y()) < 1e-3)
            ring.removeLast();
        const int n = ring.size();
        QVector<bool> pres(n);
        for (int i = 0; i < n; ++i) pres[i] = distToPolyline(traitOuvert, ring[i], false) <= dOff;
        // plus longue suite (circulaire) de points proches du trait
        int bestDeb = -1, bestLen = 0;
        for (int i = 0; i < n; ++i) {
            if (!pres[i] || pres[(i-1+n)%n]) continue;
            int len = 0; while (len < n && pres[(i+len)%n]) ++len;
            if (len > bestLen) { bestLen = len; bestDeb = i; }
        }
        if (bestDeb < 0 && n > 0 && pres[0]) { bestDeb = 0; bestLen = n; }
        QVector<QPointF> run;
        for (int k = 0; k < bestLen; ++k) run << ring[(bestDeb+k)%n];
        const double mg = rOutil + d.DR + 2.0;    // la fraise demarre a 2 mm du brut
        finOuverte = rognerRect(run, d.blkXmin - mg, d.blkYmin - mg, d.blkXmax + mg, d.blkYmax + mg);
    }

    // Entree/sortie de la FINITION PAROI : calculee sur trajFin.
    // (L'ebauche-contour gere ses propres approches/sorties
    //  hors-brut dans emitContour ; elle n'utilise donc pas
    //  computeEntreeSortie.)
    QPointF apprFin, sortFin;
    QString entCodeFin, sorCodeFin;
    bool    entArcFin, sorArcFin;
    computeEntreeSortie(trajFin, apprFin, entCodeFin, entArcFin,
                        sortFin, sorCodeFin, sorArcFin);

    // ── 5. En-tête + outil ───────────────────────────────────
    out << blank();
    out << comment(QString("CONTOUR : %1  prof=%2mm  passe=%3mm")
                       .arg(d.contourName).arg(fc(d.profondeur)).arg(fc(d.profPasse)),
                   blkId);
    out << emitToolBlock(d.toolRef, d.toolByName,
                         d.spindleVal, d.spindleByVc,
                         0.0,                 // diametre : non utilise
                         d.brocheCW,
                         d.fonctionM1, d.fonctionM2, blkId);

    // Vitesse broche en tr/min pour convertir les avances (Fz, Fu) : en mode Vc,
    // d.spindleVal est la vitesse de coupe (m/min), pas des tr/min.
    const double sTr = (d.spindleByVc && d.spindleVal > 0 && rOutil > 0)
                           ? BlockGenerator::limiterS(d.spindleVal * 1000.0 / (M_PI * 2.0 * rOutil))
                           : BlockGenerator::limiterS(d.spindleVal);
    const QString fTrav = avanceStr(d.avanceVal,    d.avanceMode,   sTr, nbDentsOutil);
    double fDescVal = (d.descenteVal > 0) ? d.descenteVal : d.avanceVal;
    const QString fDesc = avanceStr(fDescVal,        d.descenteMode, sTr, nbDentsOutil);

    // ── 6. (Plus de sous-fichier .cnc - trajectoires inline) ─

    // ── 7. Rayons (info G10) ─────────────────────────────────
    const double rEbauche  = rOutil + d.DR + d.surepLat;
    const double rFinition = rOutil + d.DR;
    // Pour le contour, on fait UNE passe de finition au Z final
    // si surepLat > 0 (la finition reprend la matiere laissee par l'ebauche).
    // passeFinition : profondeur des passes de finition de paroi (0 = prof/passe).
    const bool   doFinition = (d.surepLat > 1e-6);

    out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride), "Plan saut bride", blkId);

    // Niveaux Z de la finition de paroi : elle respecte la profondeur de
    // passe (ou « Passe finition » si elle est renseignée), comme
    // l'ébauche, au lieu de descendre d'un coup au fond.
    auto niveauxFinition = [&]() -> QVector<double> {
        QVector<double> zs;
        const double pas = (d.passeFinition > 1e-6) ? d.passeFinition : d.profPasse;
        if (pas <= 1e-6) { zs << -d.profondeur; return zs; }
        double z = 0.0;
        while (z > -d.profondeur + 1e-6) { z = qMax(z - pas, -d.profondeur); zs << z; }
        if (zs.isEmpty()) zs << -d.profondeur;
        return zs;
    };

    // Aller-retour : 1re passe avec l'entrée choisie, puis à chaque niveau
    // on descend sur place et on repart dans l'autre sens ; sortie après
    // la dernière passe. Utilisé par la finition quand « Aller-retour » est
    // coché (la finition respecte les allers-retours comme l'ébauche).
    auto emitAllerRetour = [&](const QVector<double> &zs, const QVector<QPointF> &traj,
                               const QString &fAv, double decal, bool horsBrut) {
        if (zs.isEmpty() || traj.size() < 2) return;
        QVector<QPointF> trajRev = traj;
        std::reverse(trajRev.begin(), trajRev.end());
        QPointF apA, soA, apR, soR; QString enA, sA, enR, sR; bool eaA=false, saA=false, eaR=false, saR=false;
        if (horsBrut) {
            // contour ouvert : on entre et on sort hors brut, dans l'axe du trait
            apA = traj.first(); enA.clear();
        } else {
            computeEntreeSortie(traj, apA, enA, eaA, soA, sA, saA);
        }
        if (!horsBrut) computeEntreeSortie(trajRev, apR, enR, eaR, soR, sR, saR);
        out << comment(QString("Aller-retour : %1 passe(s)").arg(zs.size()), blkId);
        out << comment(QString("Trajectoire centre outil - decalage %1 mm").arg(fc(decal)), blkId);
        out << line(GCodeLine::Rapid, QString("G0 X%1 Y%2").arg(fc(apA.x()), fc(apA.y())), "Position approche", blkId);
        out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche), "Approche Z", blkId);
        if (horsBrut && d.plongeeRapide)
            out << line(GCodeLine::Rapid, "G0 Z"+fc(zs[0]), "Plongee hors brut", blkId);
        else
            out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(zs[0]), fDesc), "Plongee F descente", blkId);
        if (!enA.isEmpty())
            out << line(eaA ? GCodeLine::Arc : GCodeLine::Linear, enA + " " + fAv, "Entree", blkId);
        bool retour = false;
        for (int k = 0; k < zs.size(); ++k) {
            const QVector<QPointF> &tr = retour ? trajRev : traj;
            out << comment(QString("Passe %1/%2  Z=%3  (%4)").arg(k+1).arg(zs.size()).arg(fc(zs[k]))
                               .arg(retour ? "retour" : "aller"), blkId);
            if (k > 0)
                out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(zs[k]), fDesc), "Descente sur place", blkId);
            for (int i = 1; i < tr.size(); ++i)
                out << line(GCodeLine::Linear,
                            QString("G1 X%1 Y%2%3").arg(fc(tr[i].x()), fc(tr[i].y()),
                                                       (i == 1 && (k > 0 || enA.isEmpty())) ? " " + fAv : QString()),
                            "", blkId);
            if (k + 1 < zs.size()) retour = !retour;
        }
        if (!horsBrut) {
            const QString &so = retour ? sR : sA;
            out << line((retour ? saR : saA) ? GCodeLine::Arc : GCodeLine::Linear, so, "Sortie", blkId);
        }
        out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride), "Retrait", blkId);
    };

    // ── 8. Lambda emitPass (NC en G40, trajectoire inline) ──
    //  Reçoit la trajectoire à exécuter (déjà offsetée par Clipper)
    //  et l'écrit en G1 inline dans le NC. Plus aucun M98.
    auto emitPass = [&](double zNext, const QString &fAv, double rayonD,
                        const QPointF &appr, const QString &entCode, bool entArc,
                        const QPointF &sort, const QString &sorCode, bool sorArc,
                        const QVector<QPointF> &traj) {
        // Plus de G10 D R : il ecrasait le diametre de l'outil dans la
        // table de CNC12. La trajectoire est deja decalee par EazyNC.
        out << comment(QString("Trajectoire centre outil - decalage %1 mm")
                           .arg(fc(rayonD)), blkId);
        // G0 X Y au point d'approche
        out << line(GCodeLine::Rapid,
                    QString("G0 X%1 Y%2").arg(fc(appr.x()), fc(appr.y())),
                    "Position approche", blkId);
        out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche), "Approche Z", blkId);
        // R0/RL/RR : la plongee se fait DANS la matiere (gorge) -> jamais en G0
        // Bloc Contour : la matiere peut etre tout autour -> jamais de G0 en Z
        if (d.plongeeRapide && (posOutil == 0 || d.traceSimple)) {
            out << line(GCodeLine::Rapid, "G0 Z"+fc(zNext), "Plongee rapide", blkId);
        } else {
            out << line(GCodeLine::Linear,
                        QString("G1 Z%1 %2").arg(fc(zNext), fDesc),
                        "Plongee F descente", blkId);
        }
        // Entrée matière
        out << line(entArc ? GCodeLine::Arc : GCodeLine::Linear,
                    entCode + " " + fAv,
                    d.typeEntree==1 ? "Arc entree" :
                        d.typeEntree==2 ? "Entree ligne" : "Entree perpendiculaire",
                    blkId);
        // Trajectoire INLINE en G1 (calculee par Clipper, plus de M98)
        // On commence a l'index 1 car traj[0] = startPt = deja atteint par l'entree.
        for (int i = 1; i < traj.size(); ++i) {
            out << line(GCodeLine::Linear,
                        QString("G1 X%1 Y%2").arg(fc(traj[i].x()), fc(traj[i].y())),
                        "", blkId);
        }
        Q_UNUSED(sort);
        out << line(sorArc ? GCodeLine::Arc : GCodeLine::Linear,
                    sorCode,
                    d.typeSortie==1 ? "Arc sortie" :
                        d.typeSortie==2 ? "Sortie ligne" : "Sortie perpendiculaire",
                    blkId);
        out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride), "Retrait", blkId);
    };

    // ══ 8bis. Bloc CONTOUR (trace simple, facon cycle 25 TNC) ══════
    //  La fraise suit le trait (RL / RR / R0), par passes en Z, sans
    //  ebauche du brut (ca, c'est le bloc Detourage).
    //   surepLat   = ce que le bloc laisse sur la paroi
    //   surepFin   = laissee par les passes en Z, enlevee par une derniere
    //                passe (profondeur de passe : passeFinition, libre)
    //   correction = ajustement par cote (negatif = enleve plus)
    //   toolRefEbauche (pre-evidement) + strategieFinition :
    //     0 = contour seul, 1 = coins, 2 = coins + contour
    if (d.traceSimple && !d.estStep()) {
        const double sL   = qMax(0.0, d.surepLat);
        const double sF   = qMax(0.0, d.surepFin);
        const double oFin = (posOutil == 1) ? 0.0 : rOutil + d.DR + sL + d.correction;
        const double oEb  = (posOutil == 1) ? 0.0 : oFin + sF;
        const QString fFinT = avanceStr(d.avanceFinition > 0 ? d.avanceFinition : d.avanceVal,
                                        d.avanceFinMode, sTr, nbDentsOutil);
        if (pendulaire)
            out << comment("Aller-retour non gere par le bloc Contour : passes en avalant", blkId);

        // Partie utile d'un anneau (contour ouvert referme par un cadre)
        auto ouvrir = [&](const QVector<QPointF> &ring0, double off) -> QVector<QPointF> {
            QVector<QPointF> ring = ring0;
            if (ring.size() >= 2 && std::hypot(ring.last().x()-ring.first().x(),
                                               ring.last().y()-ring.first().y()) < 1e-3)
                ring.removeLast();
            const int n = ring.size();
            if (n < 2) return {};
            QVector<bool> pres(n);
            for (int i = 0; i < n; ++i) pres[i] = distToPolyline(traitOuvert, ring[i], false) <= off + 0.05;
            int bestDeb = -1, bestLen = 0;
            for (int i = 0; i < n; ++i) {
                if (!pres[i] || pres[(i-1+n)%n]) continue;
                int len = 0; while (len < n && pres[(i+len)%n]) ++len;
                if (len > bestLen) { bestLen = len; bestDeb = i; }
            }
            if (bestDeb < 0 && pres[0]) { bestDeb = 0; bestLen = n; }
            QVector<QPointF> run;
            for (int k = 0; k < bestLen; ++k) run << ring[(bestDeb+k)%n];
            const double mg = rOutil + 2.0;
            return rognerRect(run, d.blkXmin - mg, d.blkYmin - mg, d.blkXmax + mg, d.blkYmax + mg);
        };
        auto trajA = [&](double off) -> QVector<QPointF> {
            if (posOutil == 1 || off < 1e-6) return path;
            QVector<QPointF> t = offsetPolyline(path, sideSign * off, closed);
            if (t.isEmpty()) return t;
            if (ouvertReferme) return ouvrir(t, off);
            if (closed) t = alignClosedPathStart(t, path.first());
            return t;
        };
        auto niveaux = [&](double pas) {
            QVector<double> zs;
            if (pas <= 1e-6) pas = d.profPasse;
            double z = 0.0;
            while (z > -d.profondeur + 1e-6) { z = qMax(z - pas, -d.profondeur); zs << z; }
            if (zs.isEmpty()) zs << -d.profondeur;
            return zs;
        };
        // Passe complete le long du trait
        auto passeComplete = [&](const QVector<QPointF> &tr, double z, const QString &f, double off) {
            if (tr.size() < 2) return;
            if (ouvertReferme) {
                // extremites hors brut : on plonge et on sort hors brut
                out << comment(QString("Trajectoire centre outil - decalage %1 mm").arg(fc(off)), blkId);
                out << line(GCodeLine::Rapid, QString("G0 X%1 Y%2").arg(fc(tr.first().x()), fc(tr.first().y())),
                            "Approche hors brut", blkId);
                out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche), "Approche Z", blkId);
                if (d.plongeeRapide) out << line(GCodeLine::Rapid, "G0 Z"+fc(z), "Plongee hors brut", blkId);
                else out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(z), fDesc), "Plongee F descente", blkId);
                for (int i = 1; i < tr.size(); ++i)
                    out << line(GCodeLine::Linear, QString("G1 X%1 Y%2%3").arg(fc(tr[i].x()), fc(tr[i].y()),
                                i == 1 ? " " + f : QString()), "", blkId);
                out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride), "Retrait", blkId);
                return;
            }
            QPointF ap, so; QString en, sr; bool ea = false, sa = false;
            computeEntreeSortie(tr, ap, en, ea, so, sr, sa);
            emitPass(z, f, off, ap, en, ea, so, sr, sa, tr);
        };

        // ── Pre-evidement : matiere restee dans les angles ──
        double rEb = 0.0;
        {
            QString t = d.toolRefEbauche.trimmed();
            if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
            bool ok = false; const int ti = t.toInt(&ok);
            if (ok && ti > 0)
                if (const ToolData *te = ToolDatabase::instance().toolByT(ti)) rEb = te->Routil;
        }
        int strat = 0;                                   // 0 contour seul
        Paths2D resteCoins;
        if (!d.toolRefEbauche.trimmed().isEmpty()) {
            strat = qBound(0, d.strategieFinition, 2);
            if (rEb < 0.1) {
                out << comment(QString("!! ATTENTION : outil de pre-evidement %1 absent de la table -> contour seul !!")
                                   .arg(d.toolRefEbauche), blkId);
                strat = 0;
            } else if (posOutil == 1 || !closed || ouvertReferme) {
                if (strat != 0)
                    out << comment("!! Coins : seulement pour un contour ferme avec RL/RR -> contour seul !!", blkId);
                strat = 0;
            } else if (rEb <= rOutil + 1e-6) {
                out << comment(QString("!! ATTENTION : T%1 n'est pas plus petite que l'outil de pre-evidement %2 : "
                                       "pas de matiere dans les angles !!").arg(tNum).arg(d.toolRefEbauche), blkId);
                if (strat == 1) strat = -1;              // rien a faire
                else strat = 0;
            }
            if (strat > 0) {
                const double sP = d.precTrouve ? qMax(0.0, d.surepPrecedente) : 0.0;
                if (!d.precTrouve)
                    out << comment(QString("!! Bloc du pre-evidement %1 introuvable plus haut sur ce contour : "
                                           "surepaisseur laissee comptee 0 !!").arg(d.toolRefEbauche), blkId);
                else
                    out << comment(QString("Pre-evidement %1 (R%2) : surepaisseur laissee %3")
                                       .arg(d.toolRefEbauche, fc(rEb), fc(sP)), blkId);
                Path2D poly = path;
                if (poly.size() >= 2 && std::hypot(poly.last().x()-poly.first().x(),
                                                   poly.last().y()-poly.first().y()) < 1e-3)
                    poly.removeLast();
                Paths2D polyP; polyP << poly;
                if (sideSign > 0) {   // fraise dehors : angles rentrants de la piece (fermeture)
                    const Paths2D C = Clipper2Utils::offset(Clipper2Utils::offset(polyP, rEb + sP, 0, 0.01), -rEb, 0, 0.01);
                    resteCoins = Clipper2Utils::difference(C, Clipper2Utils::offset(polyP, sP + 0.02, 0, 0.01));
                } else {              // fraise dedans : angles de la cavite (ouverture)
                    const Paths2D A = Clipper2Utils::offset(Clipper2Utils::offset(polyP, -(rEb + sP), 0, 0.01), rEb, 0, 0.01);
                    resteCoins = Clipper2Utils::difference(Clipper2Utils::offset(polyP, -(sP + 0.02), 0, 0.01), A);
                }
                double aire = 0; for (const Path2D &q : resteCoins) aire += std::abs(Clipper2Utils::signedArea(q));
                if (resteCoins.isEmpty() || aire < 0.01) {
                    out << comment("Pas de matiere dans les angles", blkId);
                    if (strat == 1) strat = -1; else strat = 0;
                    resteCoins.clear();
                }
            }
        }
        const bool faitCoins   = (strat == 1 || strat == 2);
        const bool faitContour = (strat == 0 || strat == 2);

        // Morceaux de passe qui touchent la matiere des angles
        auto inPolyL = [](const Path2D &poly, const QPointF &q) {
            bool in = false; const int n = poly.size();
            for (int i = 0, j = n - 1; i < n; j = i++) {
                const QPointF &a = poly[i], &b = poly[j];
                if (((a.y() > q.y()) != (b.y() > q.y())) &&
                    (q.x() < (b.x()-a.x())*(q.y()-a.y())/(b.y()-a.y()) + a.x())) in = !in;
            }
            return in;
        };
        auto inAreaL = [&](const Paths2D &ar, const QPointF &q) {
            int n = 0; for (const Path2D &pp : ar) if (inPolyL(pp, q)) ++n; return n % 2 == 1;
        };
        auto morceauxCoins = [&](const QVector<QPointF> &tr0) -> QVector<QVector<QPointF>> {
            QVector<QVector<QPointF>> res;
            if (resteCoins.isEmpty() || tr0.size() < 3) return res;
            const Paths2D masque = Clipper2Utils::offset(resteCoins, rOutil + 0.05, 0, 0.01);
            QVector<QPointF> tr = tr0;
            if (std::hypot(tr.last().x()-tr.first().x(), tr.last().y()-tr.first().y()) < 1e-3) tr.removeLast();
            QVector<QPointF> fin;
            const int n = tr.size();
            for (int i = 0; i < n; ++i) {
                const QPointF a = tr[i], b = tr[(i+1)%n];
                const double l = std::hypot(b.x()-a.x(), b.y()-a.y());
                const int m = qMax(1, int(std::ceil(l / 0.3)));
                for (int t = 0; t < m; ++t) fin << a + (b - a) * (double(t) / m);
            }
            const int N = fin.size();
            QVector<char> u(N); bool tout = true, rien = true;
            for (int i = 0; i < N; ++i) { u[i] = inAreaL(masque, fin[i]); tout &= bool(u[i]); rien &= !u[i]; }
            if (rien) return res;
            // allonger de 1.5 mm de chaque cote (entree / sortie sur la paroi)
            const int ext = qMax(1, int(std::ceil(1.5 / 0.3)));
            QVector<char> k(N, 0);
            for (int i = 0; i < N; ++i) if (u[i]) for (int e = -ext; e <= ext; ++e) k[((i+e)%N+N)%N] = 1;
            bool toutK = true; for (char c : k) toutK &= bool(c);
            if (tout || toutK) { QVector<QPointF> all = fin; all << fin.first(); res << all; return res; }
            int st = 0; while (st < N && k[st]) ++st;
            QVector<QPointF> run;
            for (int s2 = 0; s2 <= N; ++s2) {
                const int i = (st + s2) % N;
                if (s2 < N && k[i]) run << fin[i];
                else { if (run.size() >= 2) res << run; run.clear(); }
            }
            // retirer les points alignes
            for (QVector<QPointF> &r : res) {
                QVector<QPointF> q; q << r.first();
                for (int i = 1; i + 1 < r.size(); ++i) {
                    const QPointF uu = r[i] - q.last(), vv = r[i+1] - r[i];
                    const double cr = uu.x()*vv.y() - uu.y()*vv.x();
                    const double nu = std::hypot(uu.x(), uu.y()), nv = std::hypot(vv.x(), vv.y());
                    if (nu < 1e-9 || nv < 1e-9 || std::abs(cr) > 1e-4 * nu * nv) q << r[i];
                }
                q << r.last(); r = q;
            }
            return res;
        };
        auto emitMorceau = [&](const QVector<QPointF> &mc, double z, const QString &f) {
            if (mc.size() < 2) return;
            out << line(GCodeLine::Rapid, QString("G0 X%1 Y%2").arg(fc(mc.first().x()), fc(mc.first().y())),
                        "Debut angle", blkId);
            out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche), "Approche Z", blkId);
            out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(z), fDesc), "Plongee F descente", blkId);
            for (int i = 1; i < mc.size(); ++i)
                out << line(GCodeLine::Linear, QString("G1 X%1 Y%2%3").arg(fc(mc[i].x()), fc(mc[i].y()),
                            i == 1 ? " " + f : QString()), "", blkId);
            out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche), "Degagement", blkId);
        };
        // Passes dans les angles : de la plus eloignee a la paroi
        auto passesCoins = [&](double off, double z, const QString &f) {
            const double ae = 2.0 * rOutil * 0.6;
            const int nK = qMax(0, int(std::ceil((rEb - rOutil) / ae)));
            int nb = 0;
            for (int kk = nK; kk >= 0; --kk) {
                const QVector<QPointF> tr = trajA(off + kk * ae);
                for (const QVector<QPointF> &mc : morceauxCoins(tr)) { emitMorceau(mc, z, f); ++nb; }
            }
            if (nb > 0) out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride), "Retrait", blkId);
        };

        const QVector<QPointF> trEb  = trajA(oEb);
        const QVector<QPointF> trFin = trajA(oFin);
        if (trEb.size() < 2 || trFin.size() < 2) {
            out << comment("ERREUR : decalage impossible (surepaisseur trop grande ?)", blkId);
            out << emitRetrait(d.sautBride, blkId);
            return out;
        }
        out << blank();
        out << comment(QString("-- CONTOUR : %1, surep. %2%3%4 --")
                           .arg(posOutil == 1 ? "R0 sur le trait" : (sideSign > 0 ? "fraise a l'exterieur" : "fraise a l'interieur"))
                           .arg(fc(sL))
                           .arg(sF > 1e-6 ? QString(", finition %1").arg(fc(sF)) : QString())
                           .arg(std::abs(d.correction) > 1e-6 ? QString(", correction %1").arg(fc(d.correction)) : QString()),
                       blkId);
        if (strat == -1) {
            out << comment("Rien a usiner (strategie Coins sans matiere dans les angles)", blkId);
            out << emitRetrait(d.sautBride, blkId);
            return out;
        }
        if (faitCoins)
            out << comment(strat == 1 ? "Strategie : coins" : "Strategie : coins + contour", blkId);

        // Passes en Z (ebauche) : angles puis tour, couche par couche
        const bool finSeparee = sF > 1e-6;
        const QVector<double> zE = niveaux(d.profPasse);
        for (int i = 0; i < zE.size(); ++i) {
            out << comment(QString("Passe %1/%2  Z=%3").arg(i+1).arg(zE.size()).arg(fc(zE[i])), blkId);
            const double off = finSeparee ? oEb : oFin;
            if (faitCoins)   passesCoins(off, zE[i], fTrav);
            if (faitContour) passeComplete(finSeparee ? trEb : trFin, zE[i], fTrav, off);
        }
        // Finition : passe(s) libres (profondeur de passe de finition)
        if (finSeparee) {
            const QVector<double> zF = niveaux(d.passeFinition);
            // longueur de coupe : on previent seulement, l'utilisateur decide
            if (const ToolData *td = ToolDatabase::instance().toolByT(tNum)) {
                const double pasF = d.passeFinition > 1e-6 ? d.passeFinition : d.profPasse;
                if (td->Lcoupe > 1e-6 && qMin(pasF, d.profondeur) > td->Lcoupe + 1e-6)
                    out << comment(QString("!! ATTENTION : passe de finition %1 plus grande que la longueur de coupe "
                                           "de T%2 (%3) !!").arg(fc(qMin(pasF, d.profondeur))).arg(tNum).arg(fc(td->Lcoupe)), blkId);
            }
            out << blank();
            out << comment(QString("-- FINITION : %1 passe(s) --").arg(zF.size()), blkId);
            for (int i = 0; i < zF.size(); ++i) {
                out << comment(QString("Finition %1/%2  Z=%3").arg(i+1).arg(zF.size()).arg(fc(zF[i])), blkId);
                if (faitCoins && !faitContour) passesCoins(oFin, zF[i], fFinT);
                else passeComplete(trFin, zF[i], fFinT, oFin);
            }
        }
        out << emitRetrait(d.sautBride, blkId);
        return out;
    }

    // ── 9. Mode d'usinage : decider quelles phases generer ────
    //  modeUsin :
    //   0 = Ebauche + Finition (par defaut, comportement complet)
    //   1 = Ebauche seule (pas de finition au Z final)
    //   2 = Finition seule (pas de multi-passes ebauche, juste 1 passe)
    // ── 9a. R0 / RL / RR : passes en Z le long du trajet ─────────
    //  Pas d'ebauche « zone par zone » du brut (reservee au profil
    //  exterieur). On descend par passes de profPasse jusqu'au fond,
    //  puis une finition au Z final si demandee.
    if (posOutil != 0) {
        const QString fFinG = avanceStr(
            d.avanceFinition > 0 ? d.avanceFinition : d.avanceVal,
            d.avanceFinMode, sTr, nbDentsOutil);
        const bool finG = (d.modeUsin == 0 || d.modeUsin == 2);
        const bool ebG  = (d.modeUsin == 0 || d.modeUsin == 1);
        const double zEnd = -d.profondeur;
        const double zEb  = (finG && ebG) ? -(d.profondeur - d.surepProf) : zEnd;
        QPointF apprEb, sortEb; QString entEb, sorEb; bool entArcEb = false, sorArcEb = false;
        computeEntreeSortie(trajEb, apprEb, entEb, entArcEb, sortEb, sorEb, sorArcEb);
        // Pendulaire : une passe sur deux dans l'autre sens
        QVector<QPointF> trajEbRev;
        QPointF apprEbR, sortEbR; QString entEbR, sorEbR; bool entArcEbR = false, sorArcEbR = false;
        if (pendulaire) {
            trajEbRev = trajEb;
            std::reverse(trajEbRev.begin(), trajEbRev.end());
            const QVector<QPointF> sauve = path;
            std::reverse(path.begin(), path.end());
            computeEntreeSortie(trajEbRev, apprEbR, entEbR, entArcEbR, sortEbR, sorEbR, sorArcEbR);
            path = sauve;
        }
        out << blank();
        out << comment(QString("-- %1 : passes de %2 mm --")
                           .arg(posOutil == 1 ? "R0 SUR LA LIGNE"
                                : "BORD INTERIEUR")
                           .arg(fc(d.profPasse)), blkId);
        if (ebG && pendulaire) {
            // ── Pendulaire = ALLER-RETOUR : une passe dans un sens, on
            //  descend sur place en bout de passe, la suivante revient dans
            //  l'autre sens. Pas de remontée ni de rapide entre les passes ;
            //  entrée au début de la 1re passe, sortie après la dernière.
            QVector<double> zs;
            { double z = 0.0; while (z > zEb + 1e-6) { z = qMax(z - d.profPasse, zEb); zs << z; } }
            if (!zs.isEmpty()) {
                out << comment(QString("Aller-retour : %1 passe(s)").arg(zs.size()), blkId);
                out << comment(QString("Trajectoire centre outil - decalage %1 mm").arg(fc(qAbs(offsetEb))), blkId);
                out << line(GCodeLine::Rapid, QString("G0 X%1 Y%2").arg(fc(apprEb.x()), fc(apprEb.y())),
                            "Position approche", blkId);
                out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche), "Approche Z", blkId);
                out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(zs[0]), fDesc),
                            "Plongee F descente", blkId);
                out << line(entArcEb ? GCodeLine::Arc : GCodeLine::Linear, entEb + " " + fTrav,
                            "Entree", blkId);
                bool retour = false;
                for (int k = 0; k < zs.size(); ++k) {
                    const QVector<QPointF> &tr = retour ? trajEbRev : trajEb;
                    if (k > 0) {
                        out << comment(QString("Passe %1  Z=%2  (%3)").arg(k+1).arg(fc(zs[k]))
                                           .arg(retour ? "retour" : "aller"), blkId);
                        out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(zs[k]), fDesc),
                                    "Descente sur place", blkId);
                    } else {
                        out << comment(QString("Passe 1  Z=%1  (aller)").arg(fc(zs[0])), blkId);
                    }
                    for (int i = 1; i < tr.size(); ++i)
                        out << line(GCodeLine::Linear,
                                    QString("G1 X%1 Y%2%3").arg(fc(tr[i].x()), fc(tr[i].y()),
                                                               (k > 0 && i == 1) ? " " + fTrav : QString()),
                                    "", blkId);
                    if (k + 1 < zs.size()) retour = !retour;
                }
                // Sortie dans le sens de la dernière passe
                out << line((retour ? sorArcEbR : sorArcEb) ? GCodeLine::Arc : GCodeLine::Linear,
                            retour ? sorEbR : sorEb, "Sortie", blkId);
                out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride), "Retrait", blkId);
            }
        } else if (ebG) {
            double z = 0.0; int n = 0;
            while (z > zEb + 1e-6) {
                z = qMax(z - d.profPasse, zEb);
                ++n;
                const bool retour = false;
                out << comment(QString("Passe %1  Z=%2%3").arg(n).arg(fc(z))
                                   .arg(retour ? "  (pendulaire : sens inverse)" : ""), blkId);
                if (retour)
                    emitPass(z, fTrav, qAbs(offsetEb),
                             apprEbR, entEbR, entArcEbR, sortEbR, sorEbR, sorArcEbR, trajEbRev);
                else
                    emitPass(z, fTrav, qAbs(offsetEb),
                             apprEb, entEb, entArcEb, sortEb, sorEb, sorArcEb, trajEb);
            }
        }
        if (finG && (!ebG || d.surepLat > 1e-6 || d.surepProf > 1e-6)) {
            out << blank();
            out << comment("-- FINITION --", blkId);
            const QVector<double> zFin = niveauxFinition();
            if (pendulaire && zFin.size() > 1)
                emitAllerRetour(zFin, trajFin, fFinG, qAbs(offsetFin), false);
            else
            for (int kf = 0; kf < zFin.size(); ++kf) {
                if (zFin.size() > 1)
                    out << comment(QString("Finition %1/%2  Z=%3").arg(kf+1).arg(zFin.size()).arg(fc(zFin[kf])), blkId);
                emitPass(zFin[kf], fFinG, qAbs(offsetFin),
                         apprFin, entCodeFin, entArcFin,
                         sortFin, sorCodeFin, sorArcFin, trajFin);
            }
        }
        out << emitRetrait(d.sautBride, blkId);
        return out;
    }

    const bool doEbauche  = (d.modeUsin == 0 || d.modeUsin == 1);
    const bool doFinitionPhase = doFinition && (d.modeUsin == 0 || d.modeUsin == 2);

    // ── 10. Phase ÉBAUCHE ZONE PAR ZONE ──────────────────────────
    //
    //  Strategie :
    //   1) On calcule les ZONES MATIERE = brut MOINS (contour + offsetMin)
    //      Chaque zone disjointe est traitee independamment (les coins
    //      separes du brut deviennent des poches a vider).
    //   2) Pour chaque offset croissant du contour (du plus loin vers
    //      le plus proche du contour), on coupe la polyligne fermee
    //      par le rectangle brut -> on obtient des morceaux ouverts qui
    //      mordent dans la matiere (la fraise entre/ressort par les
    //      bords du brut).
    //   3) Chaque morceau est range dans la zone qui contient son
    //      milieu. Au sein d'une zone, on emet les morceaux du plus
    //      eloigne du contour (cote brut) au plus proche (cote piece).
    //   4) Sens d'usinage : la polyligne d'offset est forcee CCW
    //      (= avalant pour contournage externe, matiere a droite).
    //      En mode opposition (modeFraisage=1), on inverse chaque
    //      morceau pour avoir matiere a gauche du mouvement.
    const double zFinal = -(d.profondeur - d.surepProf);
    double zCur     = 0.0;
    int    passNum  = 0;

    // ── 9bis. Conditions d'execution ──────────────────────────
    //  needSegments = on doit calculer les morceaux d'usinage
    //  La "finition fond" rejoue les passes au Z FINAL pour racler la
    //  surcote en fond.
    //
    //  Active toujours dans :
    //   - modeUsin=0 (ebauche+finition) : ebauche descend a -prof+surepProf
    //     puis finition fond racle a -prof
    //   - modeUsin=2 (finition seule)   : pas d'ebauche dans CE bloc, mais
    //     un bloc precedent l'a faite avec un autre outil. On racle le
    //     fond restant (surepProf) AVANT la passe paroi.
    //
    //  Ordre garanti dans tous les cas : ebauche -> finition fond -> paroi.
    const bool doFinitionFond =
        (d.modeUsin == 0 || d.modeUsin == 2) && d.surepProf > 1e-6;
    const bool needSegments = doEbauche || doFinitionFond;

    if (needSegments) {
        out << blank();
        out << blank();
        if (doEbauche)
            out << comment("-- EBAUCHE ZONE PAR ZONE --", blkId);
        else
            out << comment("-- FINITION FOND SEULE (mode 2) --", blkId);

        if (!d.blkValid) {
            out << comment("ERREUR ebauche : BLK FORM invalide ou absent", blkId);
        } else {
            // ── 10.1 Brut + parametres ────────────────────────
            const double brutMinX = d.blkXmin;
            const double brutMaxX = d.blkXmax;
            const double brutMinY = d.blkYmin;
            const double brutMaxY = d.blkYmax;
            const double cx = (brutMinX + brutMaxX) * 0.5;
            const double cy = (brutMinY + brutMaxY) * 0.5;
            const double lx = brutMaxX - brutMinX;
            const double ly = brutMaxY - brutMinY;
            Path2D brutRect = Clipper2Utils::makeRect(cx, cy, lx, ly, 0.0);
            Paths2D brutPaths; brutPaths << brutRect;

            const int    stepPct = qBound(10, d.stepOverPct, 95);
            const double stepOver = 2.0 * rOutil * stepPct / 100.0;
            const double offsetMin = rOutil + d.DR + d.surepLat;

            // offsetMax = distance max d'un point du contour aux coins
            // du brut. Au-dela, la polyligne d'offset est forcement
            // entierement hors brut -> aucun morceau utile.
            double offsetMax = 0;
            for (const QPointF &p : path) {
                double d1 = std::hypot(p.x() - brutMinX, p.y() - brutMinY);
                double d2 = std::hypot(p.x() - brutMaxX, p.y() - brutMinY);
                double d3 = std::hypot(p.x() - brutMinX, p.y() - brutMaxY);
                double d4 = std::hypot(p.x() - brutMaxX, p.y() - brutMaxY);
                double dMax = qMax(qMax(d1, d2), qMax(d3, d4));
                if (dMax > offsetMax) offsetMax = dMax;
            }
            offsetMax += stepOver;

            // ── 10.1bis Mode "Coins uniquement" (rest machining) ──
            //  Si strategieFinition = 1 ET toolRefEbauche definit un
            //  outil PLUS GROS que l'outil actuel, on suppose qu'il a
            //  deja nettoye tout ce qu'il pouvait. L'outil actuel ne
            //  s'occupe que des rayons concaves qu'il n'a pas pu faire.
            //  Concretement : on plafonne offsetMax pour ne generer que
            //  les passes situees dans l'anneau laisse par le grand outil.
            double rOutilPrec = 0.0;
            {
                QString tEb = d.toolRefEbauche.trimmed();
                if (tEb.startsWith('T', Qt::CaseInsensitive)) tEb = tEb.mid(1);
                bool ok = false; int tiEb = tEb.toInt(&ok);
                if (ok && tiEb > 0) {
                    const ToolData *tdEb = ToolDatabase::instance().toolByT(tiEb);
                    if (tdEb && tdEb->Routil > 0) rOutilPrec = tdEb->Routil;
                }
            }
            const bool restMach = (d.strategieFinition == 1 || d.strategieFinition == 2)
                                && (rOutilPrec > rOutil + 1e-3);
            if (restMach) {
                double offsetMaxAng = rOutilPrec + d.DR + d.surepLat + stepOver;
                if (offsetMaxAng < offsetMax)
                    offsetMax = offsetMaxAng;
                out << comment(QString("Resmat : outil ebauche T%1 (R=%2), "
                                       "offsetMax plafonne a %3")
                                   .arg(d.toolRefEbauche)
                                   .arg(fc(rOutilPrec)).arg(fc(offsetMax)),
                               blkId);
            } else if (d.strategieFinition == 1 || d.strategieFinition == 2) {
                out << comment("Resmat ignore : toolRefEbauche invalide ou plus petit "
                               "que l'outil actuel", blkId);
            }

            // ── 10.2 Path sans doublon de fermeture ───────────
            Path2D pathNoClose = path;
            if (closed && pathNoClose.size() >= 2 &&
                std::hypot(pathNoClose.last().x()-pathNoClose.first().x(),
                           pathNoClose.last().y()-pathNoClose.first().y()) < 1e-3)
                pathNoClose.removeLast();

            // ── 10.3 Calcul des passes : 2 phases avec CLIP par brut ──
            //  Algo :
            //   - On itere des offsets croissants du contour : offsetMin,
            //     offsetMin+ae, offsetMin+2*ae, ... ou ae = stepOver.
            //   - Chaque offset est CLIPPE par le brut elargi de rOutil.
            //     -> on garde les portions DEDANS (fermees ou ouvertes).
            //   - Une portion FERMEE   = boucle qui suit le contour
            //                            entierement dans le brut.
            //   - Une portion OUVERTE  = arc parallele au contour qui
            //                            rentre/sort par les bords du brut.
            //   - On accumule jusqu'a ce qu'aucun offset ne reste DANS
            //     le brut elargi (= matiere entierement nettoyee de ce
            //     cote).
            //   - La zone matiere RESIDUELLE (= ce qui n'a pas pu etre
            //     atteint par les offsets) est traitee en MODE POCHE
            //     concentrique.
            //   - Execution : POCHE d'abord (residu), puis CONTOURNAGE
            //     (toutes les portions clippees, de la plus eloignee du
            //     contour a la plus proche).
            const double ae = stepOver;

            // Brut elargi de rOutil (fraise peut deborder)
            Path2D brutBig = Clipper2Utils::makeRect(cx, cy,
                                                     lx + 2.0 * rOutil,
                                                     ly + 2.0 * rOutil, 0.0);
            Paths2D brutBigPaths; brutBigPaths << brutBig;

            // ── 10.3.1 Helpers de clip (Liang-Barsky par rectangle) ──
            //  Le brut elargi est un rectangle, donc clip rectangulaire
            //  efficace par Liang-Barsky parametrique.
            const double bxMin = brutMinX - rOutil;
            const double bxMax = brutMaxX + rOutil;
            const double byMin = brutMinY - rOutil;
            const double byMax = brutMaxY + rOutil;
            auto inBrutBig = [&](const QPointF &p) -> bool {
                return p.x() >= bxMin - 1e-6 && p.x() <= bxMax + 1e-6
                    && p.y() >= byMin - 1e-6 && p.y() <= byMax + 1e-6;
            };
            auto clipParam = [&](const QPointF &a, const QPointF &b,
                                  double &tEnt, double &tExt) -> bool {
                tEnt = 0.0; tExt = 1.0;
                double dx = b.x() - a.x();
                double dy = b.y() - a.y();
                auto clip1 = [&](double p, double q) -> bool {
                    if (qAbs(p) < 1e-12) return q >= 0;
                    double t = q / p;
                    if (p < 0) { if (t > tExt) return false; if (t > tEnt) tEnt = t; }
                    else       { if (t < tEnt) return false; if (t < tExt) tExt = t; }
                    return true;
                };
                if (!clip1(-dx, a.x() - bxMin)) return false;
                if (!clip1( dx, bxMax - a.x())) return false;
                if (!clip1(-dy, a.y() - byMin)) return false;
                if (!clip1( dy, byMax - a.y())) return false;
                return tEnt < tExt - 1e-9;
            };

            // Clippe une polyligne FERMEE (premier != dernier) par le brut
            // elargi. Renvoie une liste de morceaux : si tout est dedans
            // -> 1 polyligne fermee. Si decoupage -> N polylignes ouvertes.
            // Si tout est dehors -> liste vide.
            // Resultat : chaque path renvoye porte un flag implicite :
            //   isLoop = (path.size>=3 && first==last avec tolerance)
            auto clipOffsetToBrut = [&](const Path2D &closedPoly) -> Paths2D {
                Paths2D outPaths;
                int n = closedPoly.size();
                if (n < 3) return outPaths;

                // Cas 1 : tout dedans -> boucle fermee complete
                bool allIn = true;
                for (const QPointF &p : closedPoly)
                    if (!inBrutBig(p)) { allIn = false; break; }
                if (allIn) {
                    Path2D loop = closedPoly;
                    loop << loop.first();
                    outPaths << loop;
                    return outPaths;
                }

                // Cas 2 : decoupage. Demarrer depuis un vertex HORS brut.
                int startIdx = -1;
                for (int i = 0; i < n; ++i)
                    if (!inBrutBig(closedPoly[i])) { startIdx = i; break; }
                if (startIdx < 0) return outPaths; // ne devrait pas arriver

                Path2D current;
                for (int i = 0; i < n; ++i) {
                    int idx     = (startIdx + i)     % n;
                    int nextIdx = (startIdx + i + 1) % n;
                    const QPointF &a = closedPoly[idx];
                    const QPointF &b = closedPoly[nextIdx];
                    double tEnt, tExt;
                    if (!clipParam(a, b, tEnt, tExt)) {
                        if (current.size() >= 2) outPaths << current;
                        current.clear();
                        continue;
                    }
                    QPointF pEnt(a.x() + tEnt*(b.x()-a.x()),
                                 a.y() + tEnt*(b.y()-a.y()));
                    QPointF pExt(a.x() + tExt*(b.x()-a.x()),
                                 a.y() + tExt*(b.y()-a.y()));
                    if (tEnt > 1e-9) {
                        if (current.size() >= 2) outPaths << current;
                        current.clear();
                        current << pEnt;
                    }
                    if (tExt < 1.0 - 1e-9) {
                        current << pExt;
                        if (current.size() >= 2) outPaths << current;
                        current.clear();
                    } else {
                        current << b;
                    }
                }
                if (current.size() >= 2) outPaths << current;
                return outPaths;
            };

            // ── 10.3.2 Collecte des passes de contournage ──
            //  Chaque "passe" peut etre une boucle fermee OU une polyligne
            //  ouverte qui rentre/sort par les bords du brut.
            //  On itere offsets CROISSANTS : on s'arrete quand le clip
            //  est vide (= offset entierement hors brut elargi).
            struct ContourPass {
                double  offset;   // distance au contour
                Path2D  path;     // points (boucle fermee ou ouverte)
                bool    isLoop;   // true = boucle fermee
            };
            QVector<ContourPass> passesContour;

            double dCur = offsetMin;
            double dDernierContour = offsetMin;
            int safetyContour = 0;
            while (safetyContour++ < 500) {
                QVector<QPointF> off = offsetPolyline(pathNoClose, dCur, true);
                if (off.size() < 3) break;
                Path2D offP;
                int nOff = off.size();
                if (nOff >= 2 &&
                    std::hypot(off.last().x()-off.first().x(),
                               off.last().y()-off.first().y()) < 1e-3)
                    --nOff;
                for (int i = 0; i < nOff; ++i) offP << off[i];
                if (offP.size() < 3) break;

                Paths2D parts = clipOffsetToBrut(offP);
                if (parts.isEmpty()) break;   // plus rien dans le brut

                for (const Path2D &piece : parts) {
                    if (piece.size() < 2) continue;
                    bool isLoop = (piece.size() >= 3 &&
                        std::hypot(piece.last().x()-piece.first().x(),
                                   piece.last().y()-piece.first().y()) < 1e-3);
                    ContourPass cp;
                    cp.offset = dCur;
                    cp.path   = piece;
                    cp.isLoop = isLoop;
                    passesContour << cp;
                }
                dDernierContour = dCur;
                dCur += ae;
            }

            // ── 10.3.2bis Passes utiles seulement ─────────────────
            //  Une passe eloignee (offset d_k) ne sert que la ou il reste
            //  de la matiere que les passes plus proches (d_k-1 ...) ne
            //  peuvent pas atteindre : typiquement les coins du brut.
            //  Ailleurs elle ne racle que quelques dixiemes (ou de l'air).
            //  On ne garde que ces morceaux utiles, prolonges de chaque
            //  cote jusqu'a un point ou la fraise est hors du brut (pour
            //  entrer et sortir sans plonger dans la matiere).
            if (closed && !restMach && passesContour.size() > 1) {
                auto inPoly = [](const Path2D &poly, const QPointF &q) {
                    bool in = false; const int n = poly.size();
                    for (int i = 0, j = n - 1; i < n; j = i++) {
                        const QPointF &a = poly[i], &b = poly[j];
                        if (((a.y() > q.y()) != (b.y() > q.y())) &&
                            (q.x() < (b.x()-a.x())*(q.y()-a.y())/(b.y()-a.y()) + a.x())) in = !in;
                    }
                    return in;
                };
                auto inArea = [&](const Paths2D &area, const QPointF &q) {
                    int n = 0; for (const Path2D &pp : area) if (inPoly(pp, q)) ++n;
                    return n % 2 == 1;
                };
                // offsets distincts, du plus proche au plus loin
                QVector<double> offs;
                for (const ContourPass &cp : passesContour)
                    if (offs.isEmpty() || std::abs(offs.last() - cp.offset) > 1e-6) offs << cp.offset;
                // centre hors du brut (la fraise le touche de 0.5 mm au plus)
                const Paths2D brutProche = Clipper2Utils::offset(brutPaths, qMax(0.0, rOutil - 0.5), 1);
                auto entreeSure = [&](const QPointF &q) { return !inArea(brutProche, q); };

                QVector<ContourPass> garde;
                int nRetires = 0;
                for (const ContourPass &cp : passesContour) {
                    const int k = offs.indexOf(cp.offset);
                    if (k <= 0) { garde << cp; continue; }       // passe la plus proche : intacte
                    // matiere hors de portee des passes plus proches
                    const Paths2D portee = Clipper2Utils::offset(pathNoClose, offs[k-1] + rOutil, 0);
                    const Paths2D reste  = Clipper2Utils::difference(brutPaths, portee);
                    double aire = 0; for (const Path2D &q : reste) aire += Clipper2Utils::signedArea(q);
                    if (reste.isEmpty() || std::abs(aire) < 0.05) { ++nRetires; continue; }
                    const Paths2D utile = Clipper2Utils::offset(reste, qMax(0.05, rOutil - 0.1), 0);

                    // polyligne re-echantillonnee (0.5 mm), ordre conserve
                    Path2D src = cp.path;
                    if (cp.isLoop && src.size() > 1) src.removeLast();
                    Path2D fin; QVector<int> orig;
                    const int n = src.size();
                    const int nSeg = cp.isLoop ? n : n - 1;
                    for (int i = 0; i < nSeg; ++i) {
                        const QPointF a = src[i], b = src[(i+1) % n];
                        const double l = std::hypot(b.x()-a.x(), b.y()-a.y());
                        const int m = qMax(1, int(std::ceil(l / 0.5)));
                        for (int t = 0; t < m; ++t) { fin << a + (b - a) * (double(t) / m); orig << (t == 0 ? 1 : 0); }
                    }
                    if (!cp.isLoop) { fin << src.last(); orig << 1; }
                    const int N = fin.size();
                    if (N < 2) { garde << cp; continue; }
                    QVector<char> u(N), keep(N, 0);
                    bool tout = true, rien = true;
                    for (int i = 0; i < N; ++i) { u[i] = inArea(utile, fin[i]); tout &= bool(u[i]); rien &= !u[i]; }
                    if (rien) { ++nRetires; continue; }
                    if (tout) { garde << cp; continue; }
                    // prolonger chaque morceau utile jusqu'a une entree sure
                    for (int i = 0; i < N; ++i) {
                        if (!u[i]) continue;
                        keep[i] = 1;
                        for (int s2 = 1; s2 < N; ++s2) {             // vers l'arriere
                            int j = i - s2; if (j < 0) { if (!cp.isLoop) break; j += N; }
                            keep[j] = 1; if (entreeSure(fin[j])) break;
                        }
                        for (int s2 = 1; s2 < N; ++s2) {             // vers l'avant
                            int j = i + s2; if (j >= N) { if (!cp.isLoop) break; j -= N; }
                            keep[j] = 1; if (entreeSure(fin[j])) break;
                        }
                    }
                    bool toutGarde = true; for (char c : keep) toutGarde &= bool(c);
                    if (toutGarde) { garde << cp; continue; }
                    // decouper en morceaux (boucle : on part d'un point non garde)
                    int st = 0; if (cp.isLoop) { while (st < N && keep[st]) ++st; }
                    Path2D run;
                    auto pousser = [&]() {
                        if (run.size() >= 2) {
                            // retirer les points intermediaires ajoutes (alignes)
                            Path2D q; q << run.first();
                            for (int i = 1; i + 1 < run.size(); ++i) {
                                const QPointF uu = run[i] - q.last(), vv = run[i+1] - run[i];
                                const double cr = uu.x()*vv.y() - uu.y()*vv.x();
                                const double nu = std::hypot(uu.x(), uu.y()), nv = std::hypot(vv.x(), vv.y());
                                if (nu < 1e-9 || nv < 1e-9 || std::abs(cr) > 1e-4 * nu * nv) q << run[i];
                            }
                            q << run.last();
                            ContourPass np; np.offset = cp.offset; np.path = q; np.isLoop = false;
                            garde << np;
                        }
                        run.clear();
                    };
                    for (int s2 = 0; s2 < N; ++s2) {
                        const int i = cp.isLoop ? (st + s2) % N : s2;
                        if (keep[i]) run << fin[i]; else pousser();
                    }
                    pousser();
                    ++nRetires;
                }
                if (nRetires > 0) {
                    passesContour = garde;
                    out << comment(QString("Passes eloignees reduites aux zones utiles (coins du brut)"), blkId);
                }
            }

            // ── 10.3.3 Zone matiere RESIDUELLE pour la phase poche ──
            //  Zone = (brut+rOutil) MOINS (contour+dDernierContour).
            //  = parties du brut elargi qui n'ont jamais ete couvertes
            //    par les offsets clippes (= coins isoles trop loin du
            //    contour pour qu'un offset y arrive).
            Paths2D zonePolygons;
            {
                Paths2D contourPlusReserve =
                    Clipper2Utils::offset(pathNoClose, dDernierContour, 1);
                zonePolygons = Clipper2Utils::difference(brutBigPaths,
                                                        contourPlusReserve);
                // On ne garde une zone que si elle contient vraiment de la
                // matiere que la derniere passe n'a pas atteinte.
                if (closed && !zonePolygons.isEmpty()) {
                    const Paths2D portee = Clipper2Utils::offset(pathNoClose, dDernierContour + rOutil - 0.05, 0);
                    const Paths2D reste  = Clipper2Utils::difference(brutPaths, portee);
                    Paths2D zGarde;
                    for (const Path2D &z : zonePolygons) {
                        Paths2D zz; zz << z;
                        const Paths2D touche = Clipper2Utils::intersect(reste, Clipper2Utils::offset(zz, rOutil, 0));
                        double a = 0; for (const Path2D &q : touche) a += Clipper2Utils::signedArea(q);
                        if (std::abs(a) > 0.05) zGarde << z;
                    }
                    zonePolygons = zGarde;
                }
            }
            const int nZones = zonePolygons.size();

            if (passesContour.isEmpty() && nZones == 0) {
                out << comment("EBAUCHE SKIP : rien a usiner", blkId);
            } else {
                // ── 10.4 Helpers : direction hors brut + emission passe ──
                auto outDirForBrutEdge = [&](const QPointF &p) -> QPointF {
                    double dXmin = qAbs(p.x() - brutMinX);
                    double dXmax = qAbs(p.x() - brutMaxX);
                    double dYmin = qAbs(p.y() - brutMinY);
                    double dYmax = qAbs(p.y() - brutMaxY);
                    double mn = qMin(qMin(dXmin, dXmax), qMin(dYmin, dYmax));
                    if      (mn == dXmin) return QPointF(-1, 0);
                    else if (mn == dXmax) return QPointF( 1, 0);
                    else if (mn == dYmin) return QPointF( 0,-1);
                    else                  return QPointF( 0, 1);
                };
                auto distToBrut = [&](const QPointF &p) -> double {
                    double dXmin = qAbs(p.x() - brutMinX);
                    double dXmax = qAbs(p.x() - brutMaxX);
                    double dYmin = qAbs(p.y() - brutMinY);
                    double dYmax = qAbs(p.y() - brutMaxY);
                    return qMin(qMin(dXmin, dXmax), qMin(dYmin, dYmax));
                };

                // Sens des passes concentriques (poche).
                //  - avalant     : path CW  -> cw = true
                //  - opposition  : path CCW -> cw = false
                const bool cw = (((d.modeFraisage == 2 ? 0 : d.modeFraisage) == 0) == d.brocheCW);   // M4 : sens inverse

                // ── Direction sortante locale au contour ──────────────
                //  Pour un point d'une polyligne offset (pass) avec tangentes
                //  entrante (depuis le point precedent) et sortante (vers le
                //  point suivant), on calcule la direction qui s'eloigne du
                //  contour :
                //   - Coin SAILLANT (la pliure pointe vers la matiere a
                //     enlever) -> bissectrice exterieure du coin
                //   - Coin RENTRANT (creux dans la piece) -> normale moyenne
                //   - Segment droit (tangentes alignees) -> normale au segment
                //  Convention : path est dans le sens CW si avalant, CCW
                //  sinon. Pour un contour ferme avec matiere INTERIEURE...
                //  Mais ici matiere = EXTERIEURE (autour du contour ferme).
                //  La direction "hors matiere a enlever" = vers la piece
                //  finale = PAS ce qu'on veut. On veut "vers le brut" = OPPOSE.
                //
                //  En pratique : on calcule la normale qui pointe vers
                //  l'EXTERIEUR du contour (= vers le brut), perpendiculaire
                //  a la tangente. Convention :
                //   - path CW (avalant)  : normale = (-ty,  tx)
                //   - path CCW (oppos.)  : normale = ( ty, -tx)
                //  Si on est sur un coin, on combine les deux normales.
                auto outDirContourRaw = [&](const Path2D &pass, int idx) -> QPointF {
                    int n = pass.size();
                    if (n < 2) return QPointF(0, 1);
                    // Tangente entrante : pass[idx-1] -> pass[idx]
                    QPointF tIn(0,0), tOut(0,0);
                    if (idx > 0) {
                        tIn = QPointF(pass[idx].x() - pass[idx-1].x(),
                                      pass[idx].y() - pass[idx-1].y());
                        double l = std::hypot(tIn.x(), tIn.y());
                        if (l > 1e-9) tIn = QPointF(tIn.x()/l, tIn.y()/l);
                    }
                    if (idx < n - 1) {
                        tOut = QPointF(pass[idx+1].x() - pass[idx].x(),
                                       pass[idx+1].y() - pass[idx].y());
                        double l = std::hypot(tOut.x(), tOut.y());
                        if (l > 1e-9) tOut = QPointF(tOut.x()/l, tOut.y()/l);
                    }
                    // Si premier ou dernier point, utiliser une seule tangente
                    if (tIn.x() == 0 && tIn.y() == 0) tIn = tOut;
                    if (tOut.x() == 0 && tOut.y() == 0) tOut = tIn;

                    // Normale pointant vers l'EXTERIEUR du contour ferme
                    //  (= vers la matiere a enlever, vers le brut)
                    //  Pour un polygone vu de dessus :
                    //   - parcours CW  -> exterieur a GAUCHE  -> (-ty,  tx)
                    //   - parcours CCW -> exterieur a DROITE -> ( ty, -tx)
                    auto normOut = [&](QPointF t) -> QPointF {
                        return cw ? QPointF(-t.y(),  t.x())
                                  : QPointF( t.y(), -t.x());
                    };
                    QPointF nIn  = normOut(tIn);
                    QPointF nOut = normOut(tOut);

                    // Combinaison : bissectrice exterieure = moyenne
                    QPointF biss(nIn.x() + nOut.x(), nIn.y() + nOut.y());
                    double l = std::hypot(biss.x(), biss.y());
                    if (l < 1e-6) {
                        // Coin tres aigu / inverse : fallback sur nIn
                        return nIn;
                    }
                    biss = QPointF(biss.x()/l, biss.y()/l);

                    // Detection coin RENTRANT (creux) :
                    //  z = tIn × tOut. Pour path CW, coin saillant <=> z<0
                    //  Pour path CCW, coin saillant <=> z>0
                    double cross = tIn.x()*tOut.y() - tIn.y()*tOut.x();
                    bool isSaillant = cw ? (cross < -1e-6) : (cross > 1e-6);
                    if (!isSaillant) {
                        // Rentrant : la bissectrice peut pointer vers la
                        // matiere finale -> on retombe sur la normale moyenne
                        // (qui pointe vers le brut)
                        // Comme nIn et nOut pointent deja vers le brut, leur
                        // moyenne normalisee est OK. C'est ce qu'on calcule
                        // deja (biss). Mais pour ne pas creuser dans la
                        // piece, on garde simplement la bissectrice.
                        // Note : pour un rentrant TRES marque, biss est
                        // l'oppose de ce qu'on veut. Fallback : nIn.
                        // On detecte ce cas par : biss . nIn < 0
                        double dotN = biss.x()*nIn.x() + biss.y()*nIn.y();
                        if (dotN < 0) return nIn;
                    }
                    return biss;
                };
                // Distance signee a la piece (contour dessine) : <0 dedans, >0 dehors
                auto distPiece = [&](const QPointF &q) -> double {
                    const int n = path.size();
                    if (n < 2) return 0.0;
                    double best = 1e30; bool inside = false;
                    for (int i = 0, j = n - 1; i < n; j = i++) {
                        const QPointF &a = path[j], &b = path[i];
                        if (((a.y() > q.y()) != (b.y() > q.y())) &&
                            (q.x() < (b.x()-a.x())*(q.y()-a.y())/(b.y()-a.y()) + a.x()))
                            inside = !inside;
                        const double dx = b.x()-a.x(), dy = b.y()-a.y();
                        const double L2 = dx*dx + dy*dy;
                        double t = L2 > 1e-12 ? ((q.x()-a.x())*dx + (q.y()-a.y())*dy) / L2 : 0.0;
                        t = qBound(0.0, t, 1.0);
                        best = qMin(best, std::hypot(q.x()-(a.x()+t*dx), q.y()-(a.y()+t*dy)));
                    }
                    return inside ? -best : best;
                };
                // Direction de sortie : quel que soit le sens de parcours de la
                // passe (dessin, avalant, opposition), elle doit s'ELOIGNER de la piece.
                auto outDirContour = [&](const Path2D &pass, int idx) -> QPointF {
                    QPointF r = outDirContourRaw(pass, idx);
                    if (idx < 0 || idx >= pass.size()) return r;
                    const QPointF p = pass[idx];
                    const double e = qMax(0.5, rOutil * 0.5);
                    if (distPiece(p - r*e) > distPiece(p + r*e)) r = -r;
                    return r;
                };

                // Lambda : emet une passe de contournage
                //  - cp.isLoop = true  -> boucle fermee, on cherche le point
                //                         le plus proche du brut comme depart,
                //                         on entre hors brut, on suit la boucle.
                //  - cp.isLoop = false -> polyligne ouverte qui rentre/sort
                //                         par les bords du brut. On entre au
                //                         1er point hors brut, on suit, on
                //                         ressort hors brut au dernier point.
                auto emitContour = [&](const ContourPass &cp, double zNext) {
                    if (cp.path.size() < 2) return;
                    Path2D pass = cp.path;

                    if (cp.isLoop) {
                        // Retirer doublon de fermeture
                        if (pass.size() >= 2 &&
                            std::hypot(pass.last().x()-pass.first().x(),
                                       pass.last().y()-pass.first().y()) < 1e-6)
                            pass.removeLast();
                        if (pass.size() < 3) return;
                        // REGLE : on usine dans le sens du contour dessine.
                        // 'pass' vient de offsetPolyline(path) qui preserve
                        // ce sens -> on ne force PAS d'orientation absolue.
                        // Trouver point le plus proche du brut comme depart
                        int idxMin = 0; double dMin = 1e9;
                        for (int k = 0; k < pass.size(); ++k) {
                            double dd = distToBrut(pass[k]);
                            if (dd < dMin) { dMin = dd; idxMin = k; }
                        }
                        if (idxMin > 0)
                            std::rotate(pass.begin(),
                                        pass.begin()+idxMin, pass.end());
                        // Refermer la boucle
                        pass.append(pass.first());
                    } else {
                        // Polyligne ouverte (contournage le long du profil).
                        // REGLE : on usine dans le sens du contour dessine.
                        // offsetPolyline preserve ce sens -> on ne touche
                        // a rien, 'pass' garde l'ordre herite.
                    }

                    QPointF startPt = pass.first();
                    QPointF outDirS = outDirContour(pass, 0);
                    // ── Mode d'approche (le même que la finition) ──
                    //  arc tangent : rayon + angle au centre, côté hors matière
                    //  droite tangente : recul dans l'axe de la passe
                    //  perpendiculaire : recul vers l'extérieur
                    auto dirPasse = [&](bool debut) -> QPointF {
                        const int n = pass.size();
                        for (int k = 1; k < n; ++k) {
                            const QPointF a = debut ? pass[0] : pass[n-1];
                            const QPointF b = debut ? pass[k] : pass[n-1-k];
                            const double l = std::hypot(b.x()-a.x(), b.y()-a.y());
                            if (l > 0.01) return debut ? QPointF((b.x()-a.x())/l, (b.y()-a.y())/l)
                                                       : QPointF((a.x()-b.x())/l, (a.y()-b.y())/l);
                        }
                        return QPointF(1, 0);
                    };
                    const double angA = qDegreesToRadians(qBound(1.0, d.angleApproche, 180.0));
                    const double dAux = qMax(d.distAux, 2.0);
                    auto dansBrut = [&](const QPointF &q) {
                        return q.x() > d.blkXmin + 0.01 && q.x() < d.blkXmax - 0.01
                            && q.y() > d.blkYmin + 0.01 && q.y() < d.blkYmax - 0.01;
                    };
                    // Arc tangent : centre du côté hors matière (outDir)
                    auto arcTangent = [&](const QPointF &pt, const QPointF &t, const QPointF &dirHors,
                                          bool entree, QPointF &autre, QString &code) -> bool {
                        const double R = d.paramEntree;
                        if (R < 0.01) return false;
                        QPointF nG(-t.y(), t.x());                       // normale à gauche
                        const bool gauche = (nG.x()*dirHors.x() + nG.y()*dirHors.y()) >= 0;
                        const QPointF n = gauche ? nG : QPointF(-nG.x(), -nG.y());
                        const QPointF cen(pt.x() + n.x()*R, pt.y() + n.y()*R);
                        const double vx = pt.x()-cen.x(), vy = pt.y()-cen.y();
                        // centre à gauche -> trigo (G3) ; à droite -> horaire (G2)
                        const double a = entree ? (gauche ? -angA : angA) : (gauche ? angA : -angA);
                        autre = QPointF(cen.x() + vx*std::cos(a) - vy*std::sin(a),
                                        cen.y() + vx*std::sin(a) + vy*std::cos(a));
                        if (dansBrut(autre)) return false;              // l'arc entamerait le brut
                        const QPointF de = entree ? autre : pt, vers = entree ? pt : autre;
                        code = QString("%1 X%2 Y%3 I%4 J%5").arg(gauche ? "G3" : "G2")
                                   .arg(fc(vers.x()), fc(vers.y()))
                                   .arg(fc(cen.x()-de.x()), fc(cen.y()-de.y()));
                        return true;
                    };
                    const QPointF t0 = dirPasse(true);
                    QPointF appPt;
                    QString codeEntree;
                    const int tE = qBound(0, d.typeEntree, 2);
                    if (!(tE == 1 && arcTangent(startPt, t0, outDirS, true, appPt, codeEntree))) {
                        if (tE == 2) {
                            appPt = QPointF(startPt.x() - t0.x()*dAux, startPt.y() - t0.y()*dAux);
                            if (dansBrut(appPt))
                                appPt = QPointF(startPt.x() + outDirS.x()*dAux, startPt.y() + outDirS.y()*dAux);
                        } else
                            appPt = QPointF(startPt.x() + outDirS.x()*dAux, startPt.y() + outDirS.y()*dAux);
                        codeEntree.clear();
                    }

                    // Plongee vraiment hors brut : la fraise ne doit pas
                    // toucher le brut (au plus 0.3 mm) a l'endroit ou elle
                    // descend, sinon on recule dans la direction de sortie.
                    {
                        auto horsBrut = [&](const QPointF &q) {   // distance exterieure au brut
                            const double dx = qMax(qMax(d.blkXmin - q.x(), q.x() - d.blkXmax), 0.0);
                            const double dy = qMax(qMax(d.blkYmin - q.y(), q.y() - d.blkYmax), 0.0);
                            return std::hypot(dx, dy);
                        };
                        if (horsBrut(appPt) < rOutil - 0.3) {
                            QPointF q = startPt;
                            for (int it = 0; it < 400 && horsBrut(q) < rOutil + 0.5; ++it)
                                q += outDirS * 0.5;
                            appPt = q;
                            codeEntree.clear();
                        }
                    }
                    // Approche + plongee
                    out << line(GCodeLine::Rapid,
                                QString("G0 X%1 Y%2").arg(fc(appPt.x()), fc(appPt.y())),
                                "Approche hors brut", blkId);
                    out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche),
                                "Plan approche Z", blkId);
                    if (d.plongeeRapide)
                        out << line(GCodeLine::Rapid, "G0 Z"+fc(zNext),
                                    "Plongee Z hors brut", blkId);
                    else
                        out << line(GCodeLine::Linear,
                                    QString("G1 Z%1 %2").arg(fc(zNext), fDesc),
                                    "Plongee F descente", blkId);
                    if (!codeEntree.isEmpty())
                        out << line(GCodeLine::Arc, codeEntree + " " + fTrav, "Entree arc tangent", blkId);
                    else
                        out << line(GCodeLine::Linear,
                                    QString("G1 X%1 Y%2 %3")
                                        .arg(fc(startPt.x()), fc(startPt.y()), fTrav),
                                    "Entree matiere", blkId);
                    for (int i = 1; i < pass.size(); ++i) {
                        out << line(GCodeLine::Linear,
                                    QString("G1 X%1 Y%2")
                                        .arg(fc(pass[i].x()), fc(pass[i].y())),
                                    "", blkId);
                    }
                    // Si polyligne ouverte : sortie hors brut au dernier point
                    if (!cp.isLoop) {
                        QPointF endPt = pass.last();
                        QPointF outDirE = outDirContour(pass, pass.size() - 1);
                        const QPointF t1 = dirPasse(false);
                        QPointF sortiePt; QString codeSortie;
                        const int tS = qBound(0, d.typeSortie, 2);
                        if (tS == 1 && arcTangent(endPt, t1, outDirE, false, sortiePt, codeSortie)) {
                            out << line(GCodeLine::Arc, codeSortie, "Sortie arc tangent", blkId);
                        } else {
                            if (tS == 2) {
                                sortiePt = QPointF(endPt.x() + t1.x()*dAux, endPt.y() + t1.y()*dAux);
                                if (dansBrut(sortiePt))
                                    sortiePt = QPointF(endPt.x() + outDirE.x()*dAux, endPt.y() + outDirE.y()*dAux);
                            } else
                                sortiePt = QPointF(endPt.x() + outDirE.x()*dAux, endPt.y() + outDirE.y()*dAux);
                            out << line(GCodeLine::Linear,
                                        QString("G1 X%1 Y%2")
                                            .arg(fc(sortiePt.x()), fc(sortiePt.y())),
                                        "Sortie hors brut", blkId);
                        }
                    }
                    out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride),
                                "Retrait", blkId);
                };

                // Lambda : emet une passe poche (boucle fermee) avec
                // plongee hors brut si possible, sinon plongee verticale.
                const double seuilProche = qMax(1.0, rOutil * 0.6);
                auto emitPoche = [&](const Path2D &passIn, double zNext) {
                    if (passIn.size() < 3) return;
                    Path2D pass = passIn;
                    if (pass.size() >= 2 &&
                        std::hypot(pass.last().x()-pass.first().x(),
                                   pass.last().y()-pass.first().y()) < 1e-6)
                        pass.removeLast();
                    if (pass.size() < 3) return;
                    pass = cw ? Clipper2Utils::ensureCW(pass)
                              : Clipper2Utils::ensureCCW(pass);
                    // Cherche point le plus proche du brut
                    int idxMin = 0; double dMin = 1e9;
                    for (int k = 0; k < pass.size(); ++k) {
                        double dd = distToBrut(pass[k]);
                        if (dd < dMin) { dMin = dd; idxMin = k; }
                    }
                    if (idxMin > 0)
                        std::rotate(pass.begin(),
                                    pass.begin()+idxMin, pass.end());
                    pass.append(pass.first());
                    QPointF startPt = pass.first();

                    if (dMin <= seuilProche) {
                        // Entree hors brut (cote pres du brut)
                        // Bissectrice du coin local pour eviter de manger
                        // les rayons du contour.
                        QPointF outDir = outDirContour(pass, 0);
                        const double pE = qMax(d.distAux, qMax(2.0, rOutil));
                        QPointF appPt(startPt.x() + outDir.x()*pE,
                                      startPt.y() + outDir.y()*pE);
                        out << line(GCodeLine::Rapid,
                                    QString("G0 X%1 Y%2").arg(fc(appPt.x()), fc(appPt.y())),
                                    "Approche hors brut", blkId);
                        out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche),
                                    "Plan approche Z", blkId);
                        if (d.plongeeRapide)
                            out << line(GCodeLine::Rapid, "G0 Z"+fc(zNext),
                                        "Plongee Z hors brut", blkId);
                        else
                            out << line(GCodeLine::Linear,
                                        QString("G1 Z%1 %2").arg(fc(zNext), fDesc),
                                        "Plongee F descente", blkId);
                        out << line(GCodeLine::Linear,
                                    QString("G1 X%1 Y%2 %3")
                                        .arg(fc(startPt.x()), fc(startPt.y()), fTrav),
                                    "Entree matiere", blkId);
                    } else {
                        // Plongee matiere (verticale pour l'instant, rampe a venir)
                        out << line(GCodeLine::Rapid,
                                    QString("G0 X%1 Y%2")
                                        .arg(fc(startPt.x()), fc(startPt.y())),
                                    "Position plongee matiere", blkId);
                        out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche),
                                    "Plan approche Z", blkId);
                        out << line(GCodeLine::Linear,
                                    QString("G1 Z%1 %2").arg(fc(zNext), fDesc),
                                    "Plongee matiere (vertical)", blkId);
                    }
                    for (int i = 1; i < pass.size(); ++i) {
                        out << line(GCodeLine::Linear,
                                    QString("G1 X%1 Y%2")
                                        .arg(fc(pass[i].x()), fc(pass[i].y())),
                                    "", blkId);
                    }
                    out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride),
                                "Retrait", blkId);
                };

                // ── 10.5 Pre-calcul passes POCHE par zone ─────────
                //  Passes concentriques dans chaque zone matiere residuelle.
                //  concentricPasses retourne CENTRE -> PAROI ; on inverse
                //  pour avoir PAROI -> CENTRE (attaque par les bords d'abord).
                struct PochePass { int zoneIdx; Path2D path; };
                QVector<PochePass> pochePasses;
                for (int z = 0; z < nZones; ++z) {
                    Paths2D pp = Clipper2Utils::concentricPasses(
                        zonePolygons[z], rOutil, d.DR, stepPct);
                    for (int idx = pp.size() - 1; idx >= 0; --idx) {
                        if (pp[idx].size() < 3) continue;
                        PochePass x; x.zoneIdx = z; x.path = pp[idx];
                        pochePasses << x;
                    }
                }

                // ── 10.5b Ordre des passes de contournage : ZONE PAR ZONE ──
                //  Les passes coupées par le brut font des morceaux dans
                //  plusieurs coins. Avant : on sautait d'un coin à l'autre à
                //  chaque décalage. Maintenant : morceaux regroupés en zones
                //  (morceaux de décalages voisins qui se touchent), chaque zone
                //  finie en entier (du plus loin au plus près du contour) avant
                //  la suivante, en prenant toujours la zone la plus proche.
                QVector<int> ordreCt;
                {
                    const int nP = passesContour.size();
                    QVector<double> niv;
                    for (const ContourPass &cp : std::as_const(passesContour)) niv << cp.offset;
                    std::sort(niv.begin(), niv.end());
                    double pasNiv = 0.0;
                    for (int i = 1; i < niv.size(); ++i) pasNiv = qMax(pasNiv, niv[i] - niv[i - 1]);
                    if (pasNiv < 1e-6) pasNiv = qMax(0.5, rOutil);
                    auto distMorceaux = [](const Path2D &a, const Path2D &b) {
                        double m = 1e30;
                        const int sa = qMax(1, int(a.size()) / 200), sb = qMax(1, int(b.size()) / 200);
                        for (int i = 0; i < a.size(); i += sa)
                            for (int j = 0; j < b.size(); j += sb)
                                m = qMin(m, std::hypot(a[i].x() - b[j].x(), a[i].y() - b[j].y()));
                        return m;
                    };
                    // Dépendances : un morceau ne peut être fait qu'après les morceaux
                    // du décalage juste au-dessus (plus loin du contour) qui le touchent.
                    QVector<QVector<int>> avant(nP);
                    for (int i = 0; i < nP; ++i)
                        for (int j = 0; j < nP; ++j) {
                            if (i == j) continue;
                            const double di = passesContour[i].offset, dj = passesContour[j].offset;
                            if (!(di > dj + 1e-9) || di - dj > pasNiv * 1.01 + 1e-6) continue;
                            if (distMorceaux(passesContour[i].path, passesContour[j].path) > pasNiv * 1.6 + 0.5) continue;
                            avant[j] << i;                 // i (plus loin) avant j
                        }
                    // Glouton : parmi les morceaux disponibles, toujours le plus proche
                    // de la fraise -> on finit un coin avant de passer au suivant.
                    QVector<char> fait(nP, 0);
                    QPointF pos(0, 0); bool aPos = false;
                    for (int k = 0; k < nP; ++k) {
                        int best = -1; double bd = 1e30; double bOff = -1e30;
                        for (int i = 0; i < nP; ++i) {
                            if (fait[i]) continue;
                            bool libre = true;
                            for (int d : std::as_const(avant[i])) if (!fait[d]) { libre = false; break; }
                            if (!libre) continue;
                            const Path2D &pp = passesContour[i].path;
                            double dd = 0;
                            if (aPos && !pp.isEmpty()) {
                                dd = 1e30;
                                for (const QPointF &q : pp) dd = qMin(dd, std::hypot(q.x() - pos.x(), q.y() - pos.y()));
                            }
                            // départ : le plus loin du contour d'abord, puis au plus près
                            if (!aPos ? passesContour[i].offset > bOff + 1e-9 : dd < bd - 1e-9) {
                                best = i; bd = dd; bOff = passesContour[i].offset;
                            }
                        }
                        if (best < 0) {                         // sécurité : rien de libre
                            for (int i = 0; i < nP; ++i) if (!fait[i]) { best = i; break; }
                        }
                        fait[best] = 1;
                        ordreCt << best;
                        const Path2D &der = passesContour[best].path;
                        if (!der.isEmpty()) { pos = der.last(); aPos = true; }
                    }
                }

                // ── 10.6 Boucle des passes Z (EBAUCHE) ────────────
                out << comment(QString("%1 zone(s) poche, %2 passe(s) poche, "
                                       "%3 passe(s) contour")
                                   .arg(nZones)
                                   .arg(pochePasses.size())
                                   .arg(passesContour.size()), blkId);

                if (doEbauche) {
                    while (zCur > zFinal - 1e-6) {
                        ++passNum;
                        const double zNext = qMax(zCur - d.profPasse, zFinal);
                        if (qAbs(zNext - zCur) < 1e-9) break;
                        out << blank();
                        out << comment(QString("Passe Z %1  Z=%2")
                                           .arg(passNum).arg(fc(zNext)), blkId);

                        // ── Phase 1 : POCHE (gros volumes d'abord) ──
                        if (!pochePasses.isEmpty()) {
                            out << comment(QString("Phase 1 POCHE (%1 passe(s))")
                                               .arg(pochePasses.size()), blkId);
                            for (const PochePass &pp : std::as_const(pochePasses))
                                emitPoche(pp.path, zNext);
                        }

                        // ── Phase 2 : CONTOURNAGE (pelage du contour) ──
                        if (!passesContour.isEmpty()) {
                            out << comment(QString("Phase 2 CONTOURNAGE (%1 passe(s))")
                                               .arg(passesContour.size()), blkId);
                            // Ordre : zone par zone (dans chaque zone : du plus loin au plus près)
                            for (int k : std::as_const(ordreCt))
                                emitContour(passesContour[k], zNext);
                        }

                        zCur = zNext;
                        if (zCur <= zFinal + 1e-6) break;
                    }
                }

                // ── 10.7 FINITION FOND (poche + contour a Z final) ──
                if (doFinitionFond) {
                    const double zFond = -d.profondeur;
                    out << blank();
                    out << comment("-- FINITION FOND (passes a Z final) --",
                                   blkId);
                    if (!pochePasses.isEmpty()) {
                        out << comment(QString("Finition fond poche (%1 passe(s))")
                                           .arg(pochePasses.size()), blkId);
                        for (const PochePass &pp : std::as_const(pochePasses))
                            emitPoche(pp.path, zFond);
                    }
                    if (!passesContour.isEmpty()) {
                        out << comment(QString("Finition fond contournage (%1 passe(s))")
                                           .arg(passesContour.size()), blkId);
                        for (int k : std::as_const(ordreCt))
                            emitContour(passesContour[k], zFond);
                    }
                }
            }
        }
    } else {
        // Cas : pas de calcul de segments (ex: modeUsin 2 + Contour complet,
        // ou modeUsin 1 sans ebauche, etc.) -> on saute directement aux
        // phases de finition paroi (11) si applicable.
        out << blank();
        out << comment("-- PAS DE CALCUL DE SEGMENTS (passe directe a finition paroi) --",
                       blkId);
    }

    // ── 11. Phase FINITION PAROI (1 passe le long du contour) ─
    //  Skipped quand strategieFinition = 1 (coins uniquement) :
    //  la passe contour a deja ete faite par l'outil precedent.
    if (doFinitionPhase && d.strategieFinition != 1) {
        const QString fFin = avanceStr(
            d.avanceFinition > 0 ? d.avanceFinition : d.avanceVal,
            d.avanceFinMode, sTr, nbDentsOutil);
        out << blank();
        out << comment("-- FINITION PAROI (passe contour) --", blkId);
        const QVector<double> zFin = niveauxFinition();
        if (pendulaire && zFin.size() > 1) {
            if (ouvertReferme) emitAllerRetour(zFin, finOuverte, fFin, rFinition, true);
            else               emitAllerRetour(zFin, trajFin,    fFin, rFinition, false);
        } else
        for (int kf = 0; kf < zFin.size(); ++kf) {
        const double zF = zFin[kf];
        if (zFin.size() > 1)
            out << comment(QString("Finition paroi %1/%2  Z=%3").arg(kf+1).arg(zFin.size()).arg(fc(zF)), blkId);
        if (ouvertReferme) {
            // Contour ouvert : on entre et on sort hors du brut, le long du trait
            if (finOuverte.size() >= 2) {
                out << comment(QString("Trajectoire centre outil - decalage %1 mm").arg(fc(rFinition)), blkId);
                out << line(GCodeLine::Rapid, QString("G0 X%1 Y%2").arg(fc(finOuverte[0].x()), fc(finOuverte[0].y())),
                            "Position hors brut", blkId);
                out << line(GCodeLine::Rapid, "G0 Z"+fc(d.approche), "Approche Z", blkId);
                if (d.plongeeRapide)
                    out << line(GCodeLine::Rapid, "G0 Z"+fc(zF), "Plongee hors brut", blkId);
                else
                    out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(zF), fDesc),
                                "Plongee F descente", blkId);
                for (int i = 1; i < finOuverte.size(); ++i)
                    out << line(GCodeLine::Linear,
                                QString("G1 X%1 Y%2%3").arg(fc(finOuverte[i].x()), fc(finOuverte[i].y()),
                                                           i == 1 ? " " + fFin : QString()),
                                "", blkId);
                out << line(GCodeLine::Rapid, "G0 Z"+fc(d.sautBride), "Retrait", blkId);
            } else {
                out << comment("ERREUR : finition du contour ouvert vide", blkId);
            }
        } else
        emitPass(zF, fFin, rFinition,
                 apprFin, entCodeFin, entArcFin,
                 sortFin, sorCodeFin, sorArcFin,
                 trajFin);
        }
    } else if (doFinitionPhase && d.strategieFinition == 1) {
        out << blank();
        out << comment("-- FINITION PAROI SKIP (strategie Coins uniquement) --", blkId);
    }

    // ── 12. Retrait final ─────────────────────────────────────
    out << emitRetrait(d.sautBride, blkId);
    return out;
}
