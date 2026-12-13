#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  pochecontourgenerator.cpp — cycle POCHE DE CONTOUR (liste poches/ilots)
//
//  Principe (facon TNC cycles SL) :
//   region = contour exterieur (CCW) + ilots (CW)
//   niveau k = offset(region, -(rEff + surepLat + k*ae))
//   Chaque niveau = une ou plusieurs ZONES (1 boucle ext + ses trous).
//   Une zone du niveau k+1 est toujours dans UNE zone du niveau k
//   -> arbre. On usine en post-ordre : du coeur vers les parois.
//   Une feuille = matiere pleine -> plongee (directe/helice/rampe).
//   Liaisons entre boucles : directe si le segment reste dans la
//   zone videe, sinon remontee au Z securite.
// ═══════════════════════════════════════════════════════════════
#include "pochecontourgenerator.h"
#include "../contourelement.h"
#include "../tooldatabase.h"
#include "../clipper2utils.h"
#include "../clipper2/clipper.h"
#include "usinage3dgenerator.h"
#include <QtMath>
#include <QFileInfo>
#include <algorithm>
#include <functional>

namespace {

// Contour .cnt -> polyligne fermee (sans point final repete)
Path2D loadClosedPath(const QString &file, QString &err)
{
    ContourFile cf;
    if (!cf.load(file)) { err = "lecture impossible : " + QFileInfo(file).fileName(); return {}; }
    Path2D path;
    for (const auto &s : cf.toSegments(64)) {
        if (s.pts.isEmpty()) continue;
        const int start = path.isEmpty() ? 0 : 1;
        for (int k = start; k < s.pts.size(); ++k) path << s.pts[k];
    }
    Path2D c;
    for (const QPointF &p : path)
        if (c.isEmpty() || std::hypot(p.x()-c.last().x(), p.y()-c.last().y()) > 1e-3) c << p;
    if (c.size() < 3) { err = "contour vide : " + QFileInfo(file).fileName(); return {}; }
    if (std::hypot(c.last().x()-c.first().x(), c.last().y()-c.first().y()) > 0.01) {
        err = "contour non ferme : " + QFileInfo(file).fileName(); return {};
    }
    c.removeLast();
    return c;
}

bool pointInPoly(const Path2D &p, const QPointF &q)
{
    bool in = false;
    for (int i = 0, j = p.size()-1; i < p.size(); j = i++) {
        const QPointF &a = p[j], &b = p[i];
        if (((a.y() > q.y()) != (b.y() > q.y())) &&
            (q.x() < (b.x()-a.x())*(q.y()-a.y())/(b.y()-a.y()) + a.x())) in = !in;
    }
    return in;
}
// Dans la zone = dans un nombre impair de boucles (exterieur + trous)
bool pointInArea(const Paths2D &area, const QPointF &q)
{ int n = 0; for (const Path2D &p : area) if (pointInPoly(p, q)) ++n; return n % 2 == 1; }

double distToLoop(const Path2D &p, const QPointF &q)
{
    double best = 1e30;
    for (int i = 0; i < p.size(); ++i) {
        const QPointF &a = p[i], &b = p[(i+1) % p.size()];
        const double dx = b.x()-a.x(), dy = b.y()-a.y(), L2 = dx*dx+dy*dy;
        double t = L2 > 1e-12 ? ((q.x()-a.x())*dx + (q.y()-a.y())*dy)/L2 : 0.0;
        t = qBound(0.0, t, 1.0);
        best = qMin(best, std::hypot(q.x()-(a.x()+t*dx), q.y()-(a.y()+t*dy)));
    }
    return best;
}
double distToLoops(const Paths2D &ps, const QPointF &q)
{ double b = 1e30; for (const Path2D &p : ps) b = qMin(b, distToLoop(p, q)); return b; }

// Point de la zone le plus loin des bords (grille + affinage)
QPointF deepestPoint(const Paths2D &area, double *room = nullptr)
{
    double x0 = 1e30, y0 = 1e30, x1 = -1e30, y1 = -1e30;
    for (const Path2D &p : area) for (const QPointF &q : p) {
        x0 = qMin(x0, q.x()); x1 = qMax(x1, q.x());
        y0 = qMin(y0, q.y()); y1 = qMax(y1, q.y());
    }
    QPointF best = area.first().first(); double bd = -1;
    auto probe = [&](double cx, double cy, double w, double h, int N) {
        for (int i = 0; i <= N; ++i) for (int j = 0; j <= N; ++j) {
            const QPointF q(cx - w/2 + w*i/N, cy - h/2 + h*j/N);
            if (!pointInArea(area, q)) continue;
            const double d = distToLoops(area, q);
            if (d > bd) { bd = d; best = q; }
        }
    };
    probe((x0+x1)/2, (y0+y1)/2, x1-x0, y1-y0, 30);
    double w = (x1-x0)/15, h = (y1-y0)/15;
    for (int it = 0; it < 4 && bd >= 0; ++it) { probe(best.x(), best.y(), w, h, 10); w /= 5; h /= 5; }
    if (bd < 0) {   // zone tres fine : on prend un sommet
        best = area.first().first(); bd = 0;
    }
    if (room) *room = bd;
    return best;
}

bool segCross(const QPointF &a, const QPointF &b, const QPointF &c, const QPointF &d)
{
    auto cr = [](const QPointF &o, const QPointF &p, const QPointF &q){
        return (p.x()-o.x())*(q.y()-o.y()) - (p.y()-o.y())*(q.x()-o.x()); };
    const double d1 = cr(c,d,a), d2 = cr(c,d,b), d3 = cr(a,b,c), d4 = cr(a,b,d);
    return ((d1 > 1e-9 && d2 < -1e-9) || (d1 < -1e-9 && d2 > 1e-9)) &&
           ((d3 > 1e-9 && d4 < -1e-9) || (d3 < -1e-9 && d4 > 1e-9));
}
// Le segment [a,b] coupe-t-il une des boucles ?
bool segHitsLoops(const QPointF &a, const QPointF &b, const Paths2D &loops)
{
    for (const Path2D &p : loops)
        for (int i = 0; i < p.size(); ++i)
            if (segCross(a, b, p[i], p[(i+1) % p.size()])) return true;
    return false;
}

struct Area {
    Paths2D loops;          // [0] = exterieur CCW, puis trous CW
    QVector<int> children;
    int level = 0;
    int root  = -1;         // zone de niveau 0 a laquelle elle appartient
};

// Regroupe les chemins d'un offset en zones (exterieur + ses trous)
QVector<Paths2D> groupAreas(const Paths2D &paths)
{
    QVector<Paths2D> areas;
    QVector<double>  aArea;
    Paths2D holes;
    for (const Path2D &p : paths) {
        if (p.size() < 3) continue;
        const double s = Clipper2Utils::signedArea(p);
        if (s > 1e-6) { areas << Paths2D{p}; aArea << s; }
        else if (s < -1e-6) holes << p;
    }
    for (const Path2D &h : holes) {
        int bi = -1; double ba = 1e30;
        for (int i = 0; i < areas.size(); ++i)
            if (pointInPoly(areas[i].first(), h.first()) && aArea[i] < ba) { ba = aArea[i]; bi = i; }
        if (bi >= 0) areas[bi] << h;
    }
    return areas;
}


// ── Booleens Clipper2 en double ─────────────────────────────
Clipper2Lib::PathsD toD(const Paths2D &ps)
{
    Clipper2Lib::PathsD r;
    for (const Path2D &p : ps) {
        Clipper2Lib::PathD q;
        for (const QPointF &pt : p) q.push_back(Clipper2Lib::PointD(pt.x(), pt.y()));
        r.push_back(q);
    }
    return r;
}
Paths2D fromD(const Clipper2Lib::PathsD &ps)
{
    Paths2D r;
    for (const auto &p : ps) {
        Path2D q;
        for (const auto &pt : p) q << QPointF(pt.x, pt.y);
        if (q.size() >= 3) r << q;
    }
    return r;
}
// Remet l'orientation d'apres l'imbrication : exterieur CCW, trou CW
// (Clipper2 rend les boucles dans le sens inverse de notre convention)
Paths2D normalize(const Paths2D &ps)
{
    Paths2D r;
    for (int i = 0; i < ps.size(); ++i) {
        int depth = 0;
        for (int j = 0; j < ps.size(); ++j)
            if (j != i && pointInPoly(ps[j], ps[i].first())) ++depth;
        r << ((depth % 2 == 0) ? Clipper2Utils::ensureCCW(ps[i]) : Clipper2Utils::ensureCW(ps[i]));
    }
    return r;
}

Paths2D unite(const Paths2D &a, const Paths2D &b)
{
    if (a.isEmpty()) return normalize(fromD(Clipper2Lib::Union(toD(b), Clipper2Lib::FillRule::NonZero, 4)));
    return normalize(fromD(Clipper2Lib::Union(toD(a), toD(b), Clipper2Lib::FillRule::NonZero, 4)));
}
Paths2D subtract(const Paths2D &a, const Paths2D &b)
{
    if (a.isEmpty()) return {};
    return normalize(fromD(Clipper2Lib::Difference(toD(a), toD(b), Clipper2Lib::FillRule::NonZero, 4)));
}

// Un contour de la liste, charge
struct Entry {
    Path2D pts;          // CCW
    bool   ilot = false;
    double zTop = 0;     // poche : 0 (surface)   ilot : Z depart
    double zBot = 0;     // poche : -prof          ilot : Z depart - prof
    QString name;
};

// Zone a vider a la cote z (z negatif, centre de tranche) : calques dans l'ordre
Paths2D regionAt(const QVector<Entry> &E, double z)
{
    Paths2D r;
    for (const Entry &e : E) {
        if (!e.ilot) { if (z > e.zBot && z < e.zTop) r = unite(r, Paths2D{e.pts}); }
        else         { if (z < e.zTop) r = subtract(r, Paths2D{e.pts}); }
    }
    return r;
}

// Arbre des zones (passes concentriques) pour une region donnee
struct Tree {
    QVector<Area> areas;
    QVector<int>  roots, order;
};
Tree buildTree(const Paths2D &region, double d0, double ae, double rOutil)
{
    Tree T;
    QVector<int> prev;
    double off = d0, lastOff = d0; bool extraDone = false;
    for (int k = 0; k < 3000; ) {
        const QVector<Paths2D> lvl = groupAreas(Clipper2Utils::offset(region, -off, 0));
        if (lvl.isEmpty()) {
            if (k > 0 && !extraDone && ae > 0.95 * rOutil) { extraDone = true; off = lastOff + 0.9 * rOutil; continue; }
            break;
        }
        QVector<int> cur;
        for (const Paths2D &a : lvl) {
            Area A; A.loops = a; A.level = k;
            int parent = -1;
            for (int pi : prev) if (pointInArea(T.areas[pi].loops, a.first().first())) { parent = pi; break; }
            if (parent < 0 && !prev.isEmpty()) {
                double bd = 1e30;
                for (int pi : prev) { const double dd = distToLoops(T.areas[pi].loops, a.first().first());
                                      if (dd < bd) { bd = dd; parent = pi; } }
            }
            T.areas << A;
            const int id = T.areas.size() - 1;
            T.areas[id].root = (parent >= 0) ? T.areas[parent].root : id;
            if (parent >= 0) T.areas[parent].children << id;
            cur << id;
        }
        prev = cur; lastOff = off; off += ae; ++k;
    }
    for (int i = 0; i < T.areas.size(); ++i) if (T.areas[i].level == 0) T.roots << i;
    std::function<void(int)> post = [&](int i){ for (int c : T.areas[i].children) post(c); T.order << i; };
    for (int r : T.roots) post(r);
    return T;
}

} // namespace

QVector<GCodeLine> PocheContourGenerator::generate(int blkId)
{
    const ContourData &d = m_d;
    QVector<GCodeLine> out;
    auto skip = [&](const QString &why){ out << comment("POCHE CONTOUR SKIP : " + why, blkId); return out; };
    if (d.profPasse <= 0) return skip("prise de passe invalide");

    // ── Outil ─────────────────────────────────────────────────
    double rOutil = 0; int tNum = 0, nbDents = 1; double angleRampe = 5.0;
    {
        QString t = d.toolRef.trimmed();
        if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
        bool ok = false; const int ti = t.toInt(&ok);
        if (ok && ti > 0) {
            tNum = ti;
            if (const ToolData *td = ToolDatabase::instance().toolByT(ti)) {
                rOutil = td->Routil;
                if (td->nbDents > 0) nbDents = td->nbDents;
                if (td->angleRampe > 0.1) angleRampe = qMin(td->angleRampe, 30.0);
            }
        }
    }
    if (rOutil < 0.1 || tNum <= 0) return skip(QString("outil %1 absent de la table").arg(d.toolRef));
    const double rEff = rOutil + d.DR;

    // ── Liste des contours ────────────────────────────────────
    QVector<Entry> E;
    QStringList warn;
    double zFloorMin = 0;
    // dessus de la matière : surfaçage déjà fait plus haut -> on commence là
    const double zMat = qMin(0.0, d.zMatiere);
    for (const PocEntry &pe : d.pocList) {
        if (pe.file.trimmed().isEmpty()) continue;
        QString err;
        Path2D p = loadClosedPath(pe.file, err);
        if (p.isEmpty()) { warn << "CONTOUR IGNORE : " + err; continue; }
        Entry e; e.pts = Clipper2Utils::ensureCCW(p); e.ilot = pe.ilot;
        e.name = QFileInfo(pe.file).baseName();
        if (!pe.ilot) {
            if (pe.profondeur <= 0) { warn << "POCHE IGNOREE (profondeur nulle) : " + e.name; continue; }
            // Z depart 0 -> profondeur totale ; Z depart < 0 -> profondeur depuis ce Z
            e.zTop = qMin(0.0, pe.zDepart); e.zBot = e.zTop - pe.profondeur;
            zFloorMin = qMin(zFloorMin, e.zBot);
            e.zTop = qMin(e.zTop, zMat);
            if (e.zBot > e.zTop - 1e-4) { warn << "POCHE DEJA FAITE (au-dessus du surfacage) : " + e.name; continue; }
        } else {
            e.zTop = qMin(0.0, pe.zDepart);
            e.zBot = e.zTop - qMax(0.0, pe.profondeur);
        }
        E << e;
    }
    int nPoches = 0, nIlots = 0;
    for (const Entry &e : E) (e.ilot ? nIlots : nPoches)++;
    if (nPoches == 0) return skip("aucune poche dans la liste");

    // Ilot qui ne descend pas jusqu'au fond de la poche qui l'entoure :
    // on ne peut pas usiner dessous -> il est prolonge jusqu'au fond (on previent)
    for (const Entry &e : E) {
        if (!e.ilot) continue;
        double floorUnder = 0;
        for (const Entry &p : E)
            if (!p.ilot && pointInPoly(p.pts, e.pts.first())) floorUnder = qMin(floorUnder, p.zBot);
        if (floorUnder < 0 && e.zBot > floorUnder + 0.01 && e.zTop > floorUnder + 0.01)
            warn << QString("ATTENTION : ilot %1 s'arrete a Z%2, fond a Z%3 -> ilot prolonge jusqu'au fond")
                        .arg(e.name, fc(e.zBot), fc(floorUnder));
    }

    // ── Tranches en Z : coupure a chaque cote de la liste ─────
    QVector<double> cuts{zMat};
    for (const Entry &e : E) {
        if (!e.ilot) { cuts << e.zBot; if (e.zTop < zMat - 1e-6) cuts << e.zTop; }
        else if (e.zTop < zMat - 1e-6 && e.zTop > zFloorMin) cuts << e.zTop;
    }
    if (zMat < -1e-6)
        warn << QString("Surfacage deja fait plus haut : poche commencee a Z%1 (dessus de la matiere)").arg(fc(zMat));
    std::sort(cuts.begin(), cuts.end(), std::greater<double>());
    cuts.erase(std::unique(cuts.begin(), cuts.end(), [](double a, double b){ return std::abs(a-b) < 1e-4; }), cuts.end());

    const int    stepPct = qBound(10, d.stepOverPct, 95);
    const double ae      = 2.0 * rOutil * stepPct / 100.0;
    const double d0      = rEff + qMax(0.0, d.surepLat);
    const double sF      = qMax(0.0, d.surepProf);

    struct Band { double top, bot; Paths2D region; Tree tree; Paths2D level0; bool presume = false;
                  Tree restTree; bool restVide = false; Paths2D restMat, restMasque; };
    QVector<Band> bands;
    for (int i = 0; i + 1 < cuts.size(); ++i) {
        Band b; b.top = cuts[i]; b.bot = cuts[i+1];
        b.region = regionAt(E, 0.5*(b.top + b.bot));
        if (b.region.isEmpty()) continue;
        b.tree = buildTree(b.region, d0, ae, rOutil);
        if (b.tree.roots.isEmpty()) {
            warn << QString("Tranche Z%1 a Z%2 trop etroite pour l'outil D%3").arg(fc(b.top), fc(b.bot), fc(2*rOutil));
            continue;
        }
        for (int r : b.tree.roots) b.level0 << b.tree.areas[r].loops;
        // Zone qui n'est pas videe par une tranche au-dessus : on PRESUME
        // qu'elle est deja vide (poche avec Z depart < 0) -> descente en avance + alerte
        {
            const bool contigu = !bands.isEmpty() && std::abs(bands.last().bot - b.top) < 1e-4;
            Paths2D neuf = (b.top > zMat - 1e-6) ? Paths2D{} : (contigu ? subtract(b.region, bands.last().region) : b.region);
            double aire = 0; for (const Path2D &p : neuf) aire += Clipper2Utils::signedArea(p);
            if (std::abs(aire) > 1.0) {
                b.presume = true;
                warn << QString("ATTENTION : au-dessus de Z%1 la zone est supposee DEJA VIDE (poche a Z depart). "
                                "Descente en avance jusqu'a Z%1.").arg(fc(b.top));
            }
        }
        bands << b;
    }
    if (bands.isEmpty()) return skip(QString("poche trop etroite pour l'outil D%1").arg(fc(2*rOutil)));

    // ── Matière déjà enlevée par les blocs d'avant (surfaçage, contournage,
    //    autre poche...) : chaque tranche commence au plus haut de la matière
    //    qui reste dedans ; tranche déjà vide -> sautée.
    if (m_avant && !m_avant->isEmpty()) {
        double xa = 1e30, ya = 1e30, xb = -1e30, yb = -1e30;
        for (const Entry &e : E) if (!e.ilot) for (const QPointF &q : e.pts) {
            xa = qMin(xa, q.x()); ya = qMin(ya, q.y()); xb = qMax(xb, q.x()); yb = qMax(yb, q.y());
        }
        QVector<float> hm; double mx0 = 0, my0 = 0, mg = 0; int mnx = 0, mny = 0;
        if (xb > xa && Usinage3DGenerator::carteMatiere(*m_avant, xa - 1, ya - 1, xb + 1, yb + 1, zMat, zFloorMin - 1.0,
                                                         hm, mx0, my0, mg, mnx, mny)) {
            QVector<Band> gardees;
            for (Band b : bands) {
                // cellules de la tranche, un peu en retrait des parois (la fraise
                // d'avant laisse le coin) : plus haute matière
                const Paths2D dedans = Clipper2Utils::offset(b.region, -qMax(0.3, rEff), 0, 0.01);
                const Paths2D &zoneT = dedans.isEmpty() ? b.region : dedans;
                double hTop = -1e30;
                // balayage par lignes (pair-impair) : cellules dans la zone
                QVector<double> xs;
                for (int j = 0; j < mny; ++j) {
                    const double yc = my0 + (j + 0.5) * mg;
                    xs.clear();
                    for (const Path2D &pth : zoneT) for (int k = 0, n = pth.size(); k < n; ++k) {
                        const QPointF &a = pth[k], &c = pth[(k + 1) % n];
                        if ((a.y() <= yc) == (c.y() <= yc)) continue;
                        xs << a.x() + (yc - a.y()) * (c.x() - a.x()) / (c.y() - a.y());
                    }
                    std::sort(xs.begin(), xs.end());
                    for (int k = 0; k + 1 < xs.size(); k += 2) {
                        const int i0 = qMax(0, int(std::ceil((xs[k] - mx0) / mg - 0.5)));
                        const int i1 = qMin(mnx - 1, int(std::floor((xs[k + 1] - mx0) / mg - 0.5)));
                        for (int i = i0; i <= i1; ++i) hTop = qMax(hTop, double(hm[j * mnx + i]));
                    }
                }
                if (hTop < -1e29) { gardees << b; continue; }
                if (hTop <= b.bot + 0.02) {
                    warn << QString("Tranche Z%1 a Z%2 deja videe par les blocs d'avant : sautee").arg(fc(b.top), fc(b.bot));
                    continue;
                }
                if (hTop < b.top - 0.02) {
                    warn << QString("Matiere deja enlevee au-dessus de Z%1 (blocs d'avant) : tranche commencee a Z%1")
                                .arg(fc(hTop));
                    b.top = hTop;
                    b.presume = false;
                }
                gardees << b;
            }
            bands = gardees;
            if (bands.isEmpty()) return skip("poche deja videe par les blocs d'avant");
        }
    }

    // ── Outil d'ebauche (facon Q18 du cycle 22 TNC) ───────────
    //    Un outil plus gros a deja ebauche la poche en laissant les
    //    surepaisseurs. L'outil de l'unit ne vide que ce que le gros
    //    n'a pas pu atteindre (coins, couloirs etroits), jusqu'aux
    //    surepaisseurs ; les passes de finition programmees suivent.
    double rEb = 0; bool reprise = false; QString tEbTxt;
    if (d.modeUsin != 0 && !d.toolRefEbauche.trimmed().isEmpty()) {
        tEbTxt = d.toolRefEbauche.trimmed().toUpper();
        QString t = tEbTxt;
        if (t.startsWith('T')) t = t.mid(1);
        bool ok = false; const int ti = t.toInt(&ok);
        if (ok && ti > 0)
            if (const ToolData *td = ToolDatabase::instance().toolByT(ti)) rEb = td->Routil;
        if (rEb < 0.1) {
            warn << QString("ATTENTION : outil d'ebauche %1 absent de la table -> reprise ignoree, toute la poche est videe")
                        .arg(tEbTxt);
        } else {
            reprise = true;
            if (rEb <= rOutil + 1e-6)
                warn << QString("ATTENTION : outil d'ebauche %1 (D%2) pas plus gros que T%3 (D%4) -> rien a reprendre")
                            .arg(tEbTxt, fc(2*rEb)).arg(tNum).arg(fc(2*rOutil));
            const double sL = qMax(0.0, d.surepLat);
            auto aireTot = [](const Paths2D &P){ double a = 0; for (const Path2D &p : P) a += Clipper2Utils::signedArea(p); return std::abs(a); };
            int nVides = 0;
            for (Band &b : bands) {
                // matiere a enlever (jusqu'a la surepaisseur laterale)
                const Paths2D cible   = Clipper2Utils::offset(b.region, -sL, 0, 0.01);
                // ce que l'outil d'ebauche a pu balayer (centre a rEb+sL des parois)
                const Paths2D centreEb = Clipper2Utils::offset(b.region, -(rEb + sL), 0, 0.01);
                const Paths2D faitEb   = centreEb.isEmpty() ? Paths2D{} : Clipper2Utils::offset(centreEb, rEb + 0.05, 0, 0.01);
                Paths2D reste = subtract(cible, faitEb);
                // on oublie les poussieres
                Paths2D garde;
                for (const Paths2D &z : groupAreas(reste)) if (aireTot(z) > 0.05) garde << z;
                if (garde.isEmpty()) { b.restVide = true; ++nVides; continue; }
                // matiere que meme l'outil de l'unit ne peut pas atteindre
                const Paths2D centreF = Clipper2Utils::offset(b.region, -(rEff + sL), 0, 0.01);
                const Paths2D faitF   = centreF.isEmpty() ? Paths2D{} : Clipper2Utils::offset(centreF, rEff + 0.05, 0, 0.01);
                // (les coins vifs, que tout outil rond laisse, ne comptent pas :
                //  on erode un peu avant de regarder s'il reste quelque chose)
                const Paths2D horsF = subtract(garde, faitF);
                const Paths2D horsFe = horsF.isEmpty() ? Paths2D{}
                                     : Clipper2Utils::offset(horsF, -qMax(0.25, 0.2 * rOutil), 0, 0.01);
                if (aireTot(horsFe) > 0.05)
                    warn << QString("ATTENTION : tranche Z%1 a Z%2 : il reste de la matiere que T%3 (D%4) ne peut pas atteindre")
                                .arg(fc(b.top), fc(b.bot)).arg(tNum).arg(fc(2*rOutil));
                // zone de travail : le reste + une bande deja videe autour pour
                // que les passes concentriques le couvrent entierement
                //  (booleen local : remet l'orientation attendue par buildTree)
                const Paths2D zone = normalize(fromD(Clipper2Lib::Intersect(toD(b.region),
                                        toD(Clipper2Utils::offset(garde, d0 + rOutil + 0.5, 0, 0.01)),
                                        Clipper2Lib::FillRule::NonZero, 4)));
                b.restTree   = buildTree(zone, d0, ae, rOutil);
                b.restMat    = garde;
                b.restMasque = Clipper2Utils::offset(garde, rEff + 0.3, 0, 0.01);
                if (b.restTree.roots.isEmpty()) { b.restVide = true; ++nVides; }
            }
            if (nVides == bands.size())
                warn << QString("Reprise : %1 a tout atteint, pas de matiere restante pour T%2").arg(tEbTxt).arg(tNum);
        }
    }

    // ── En-tete + outil ──────────────────────────────────────
    out << blank();
    out << comment(QString("POCHE CONTOUR : %1 poche(s), %2 ilot(s), %3 tranche(s), passe=%4")
                       .arg(nPoches).arg(nIlots).arg(bands.size()).arg(fc(d.profPasse)), blkId);
    for (const Entry &e : E)
        out << comment(e.ilot ? QString("  ilot  %1 : Z%2 a Z%3").arg(e.name, fc(e.zTop), fc(e.zBot))
                              : QString("  poche %1 : prof %2").arg(e.name, fc(-e.zBot)), blkId);
    for (const QString &w : warn) out << comment(w, blkId);
    out << emitToolBlock(d.toolRef, d.toolByName, d.spindleVal, d.spindleByVc, 0.0,
                         d.brocheCW, d.fonctionM1, d.fonctionM2, blkId);
    // Vitesse broche en tr/min pour convertir les avances (Fz, Fu) : en mode Vc,
    // d.spindleVal est la vitesse de coupe (m/min), pas des tr/min.
    const double sTr = (d.spindleByVc && d.spindleVal > 0 && rOutil > 0)
                           ? BlockGenerator::limiterS(d.spindleVal * 1000.0 / (M_PI * 2.0 * rOutil))
                           : BlockGenerator::limiterS(d.spindleVal);
    const QString fTrav = avanceStr(d.avanceVal, d.avanceMode, sTr, nbDents);
    const QString fDesc = avanceStr(d.descenteVal > 0 ? d.descenteVal : d.avanceVal,
                                    d.descenteMode, sTr, nbDents);
    const bool    pendulDef = (d.pendulVal > 0);
    const QString fRampe = pendulDef ? avanceStr(d.pendulVal, d.pendulMode, sTr, nbDents) : fDesc;
    const QString fFin  = avanceStr(d.avanceFinition > 0 ? d.avanceFinition : d.avanceVal,
                                    d.avanceFinMode, sTr, nbDents);
    const double zSafe = qMax(qMax(d.zLiaison, d.approche), 1.0);
    const bool climb = (d.modeFraisage == 0);

    // Suivi de ce qui est deja coupe a la profondeur en cours (passZ) : sert
    // a ne jamais replonger droit dans la matiere quand on change de zone.
    QVector<QPointF> coupes; QPointF posXY(1e9, 1e9); bool suiviCoupe = false;
    auto G0xy = [&](const QPointF &p){ posXY = p; out << line(GCodeLine::Rapid, QString("G0 X%1 Y%2").arg(fc(p.x()), fc(p.y())), "", blkId); };
    auto G0z  = [&](double z){ out << line(GCodeLine::Rapid, "G0 Z" + fc(z), "", blkId); };
    QString lastF;
    auto G1   = [&](const QPointF &p, const QString &f){
        if (suiviCoupe && posXY.x() < 1e8) {
            const double l = std::hypot(p.x()-posXY.x(), p.y()-posXY.y());
            const int n = qMax(1, int(std::ceil(l / 1.0)));
            for (int k = 1; k <= n; ++k) coupes << posXY + (p - posXY) * (double(k) / n);
        }
        posXY = p;
        const bool nf = (f != lastF); lastF = f;
        out << line(GCodeLine::Linear, QString("G1 X%1 Y%2%3").arg(fc(p.x()), fc(p.y()), nf ? " " + f : QString()), "", blkId); };
    auto G1z  = [&](double z, const QString &f){
        lastF = f; out << line(GCodeLine::Linear, "G1 Z" + fc(z) + " " + f, "", blkId); };
    auto rotated = [&](Path2D p, const QPointF &from){
        // Les boucles arrivent « exterieur CCW » au sens de signedArea(),
        // dont le signe est inverse du sens trigo reel (Y vers le haut) :
        // l'exterieur tourne donc en realite en sens HORAIRE. En M3,
        // l'avalant demande l'exterieur en sens TRIGO (paroi a droite de
        // l'outil) et les ilots en sens horaire -> on retourne en avalant.
        if (climb) std::reverse(p.begin(), p.end());
        int bi = 0; double bd = 1e30;
        for (int i = 0; i < p.size(); ++i) {
            const double dd = std::hypot(p[i].x()-from.x(), p[i].y()-from.y());
            if (dd < bd) { bd = dd; bi = i; }
        }
        std::rotate(p.begin(), p.begin()+bi, p.end());
        p << p.first();
        return p;
    };

    const QPointF manualPt(d.entreeX, d.entreeY);
    const bool    manualOn = (d.pocPlongee == 0 && d.entreeDefinie);
    bool manualWarned = false;
    if (!pendulDef && d.pocPlongee != 0)
        out << comment("ATTENTION : avance pendulaire non definie -> avance de descente utilisee", blkId);

    // Descente vers un Z dans la poche : rapide si tout est vide au-dessus,
    // sinon (zone presumee deja vide) rapide jusqu'a l'approche puis en avance.
    bool curPresume = false;
    auto descendTo = [&](double zLevel) {
        if (curPresume && zLevel < d.approche - 1e-6) { G0z(d.approche); G1z(zLevel, fDesc); }
        else G0z(zLevel);
    };

    const double tanA = std::tan(qDegreesToRadians(angleRampe));
    const QString gHel = climb ? "G3" : "G2";

    // Plongee dans une feuille de l'arbre de la tranche
    auto plunge = [&](const Tree &T, int leaf, double zFrom, double zCut, bool &manualUsed) -> QPointF {
        const Paths2D &A   = T.areas[leaf].loops;
        const Paths2D &env = T.areas[T.areas[leaf].root].loops;
        QPointF c = deepestPoint(A);
        const double room = distToLoops(env, c);
        int mode = d.pocPlongee;
        G0z(zSafe);
        if (manualOn && !manualUsed) {
            if (pointInArea(env, manualPt) && !segHitsLoops(manualPt, c, env)) {
                manualUsed = true;
                G0xy(manualPt); descendTo(zFrom + d.approche); G1z(zCut, fDesc);
                if (std::hypot(c.x()-manualPt.x(), c.y()-manualPt.y()) > 0.01) G1(c, fTrav);
                return c;
            }
        }
        double rh = qMin(0.9 * rOutil, room);
        if (mode == 1 && rh < 0.25 * rOutil) { mode = 2; out << comment("Helice impossible (zone trop etroite) -> rampe", blkId); }
        if (mode == 1) {
            const QPointF s(c.x() + rh, c.y());
            G0xy(s); descendTo(zFrom + d.approche); G1z(zFrom, fDesc);
            const double half = qMax(0.05, M_PI * rh * tanA);
            double z = zFrom; bool first = true;
            while (z > zCut + 1e-6) {
                const double z1 = qMax(zCut, z - half);
                out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 Z%4 I%5 J0%6").arg(gHel, fc(c.x()-rh), fc(c.y()), fc(z1), fc(-rh),
                            first ? " " + fRampe : QString()), first ? "Plongee helice" : "", blkId);
                first = false;
                const double z2 = qMax(zCut, z1 - half);
                out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 Z%4 I%5 J0").arg(gHel, fc(s.x()), fc(s.y()), fc(z2), fc(rh)), "", blkId);
                z = z2;
            }
            out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0 %5").arg(gHel, fc(c.x()-rh), fc(c.y()), fc(-rh), fTrav), "", blkId);
            out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0").arg(gHel, fc(s.x()), fc(s.y()), fc(rh)), "", blkId);
            lastF = fTrav;
            posXY = s;
            if (suiviCoupe) { coupes << c << s << QPointF(c.x()-rh, c.y()); }
            return s;
        }
        if (mode == 2) {
            double bestL = 0; QPointF dir(1, 0);
            for (int a = 0; a < 12; ++a) {
                const double th = M_PI * a / 12;
                const QPointF u(std::cos(th), std::sin(th));
                double L = 0;
                while (L < 8*rOutil) {
                    const QPointF q1 = c + u*(L+0.2), q2 = c - u*(L+0.2);
                    if (!pointInArea(env, q1) || !pointInArea(env, q2)
                        || distToLoops(env, q1) < 0.05 || distToLoops(env, q2) < 0.05) break;
                    L += 0.2;
                }
                if (L > bestL) { bestL = L; dir = u; }
            }
            if (bestL < 0.3 * rOutil) {
                out << comment("Rampe impossible (zone trop etroite) -> plongee directe", blkId);
                G0xy(c); descendTo(zFrom + d.approche); G1z(zCut, fDesc);
                return c;
            }
            const QPointF pA = c - dir*bestL, pB = c + dir*bestL;
            G0xy(pA); descendTo(zFrom + d.approche); G1z(zFrom, fDesc);
            const double L = 2*bestL;
            double z = zFrom; bool toB = true, first = true;
            while (z > zCut + 1e-6) {
                z = qMax(zCut, z - L*tanA);
                const QPointF t = toB ? pB : pA;
                out << line(GCodeLine::Linear, QString("G1 X%1 Y%2 Z%3%4").arg(fc(t.x()), fc(t.y()), fc(z),
                            first ? " " + fRampe : QString()), first ? "Plongee rampe" : "", blkId);
                first = false; toB = !toB;
            }
            const QPointF t = toB ? pB : pA;
            out << line(GCodeLine::Linear, QString("G1 X%1 Y%2 %3").arg(fc(t.x()), fc(t.y()), fTrav), "", blkId);
            lastF = fTrav;
            posXY = t;
            if (suiviCoupe) { const int n = qMax(1, int(std::ceil(2*bestL))); for (int k = 0; k <= n; ++k) coupes << pA + (pB - pA) * (double(k) / n); }
            return t;
        }
        G0xy(c); descendTo(zFrom + d.approche); G1z(zCut, fDesc);
        return c;
    };

    Paths2D envLien;     // zone permise au centre de la fraise (tranche en cours)
    auto linkTo = [&](const QPointF &from, const QPointF &to, const Paths2D &cleared,
                      double zFrom, double zCut, const QString &f) {
        const double L = std::hypot(to.x()-from.x(), to.y()-from.y());
        if (L < 1e-3) return;
        // Liaison droite seulement si le segment reste ENTIEREMENT dans la
        // zone permise : une corde entre deux points pris sur le bord d'un
        // ilot ne coupe aucune boucle mais traverse l'ilot.
        auto resteDedans = [&]{
            const int n = qMax(2, int(std::ceil(L / 0.3)));
            for (int k = 1; k < n; ++k) {
                const QPointF p = from + (to - from) * (double(k) / n);
                if (!pointInArea(cleared, p) && distToLoops(cleared, p) > 0.005) return false;
            }
            return true;
        };
        if (L <= 2.0*ae + 0.01 && !segHitsLoops(from, to, cleared) && resteDedans()) { G1(to, f); return; }
        // Plus de plongee droite dans la matiere : si 'to' n'est pas sur une
        // zone deja coupee a cette profondeur, on redescend sur le point coupe
        // le plus proche d'ou l'on rejoint 'to' en ligne droite, dans la poche.
        double dCoupe = 1e30;
        for (const QPointF &c : coupes) dCoupe = qMin(dCoupe, std::hypot(c.x()-to.x(), c.y()-to.y()));
        if (suiviCoupe && dCoupe > 0.5 * rEff && !envLien.isEmpty()) {
            QVector<QPair<double, QPointF>> cand;
            for (const QPointF &c : coupes) {
                const double dd = std::hypot(c.x()-to.x(), c.y()-to.y());
                if (dd < 10.0 * rOutil) cand.push_back({dd, c});
            }
            std::sort(cand.begin(), cand.end(), [](const auto &x1, const auto &x2){ return x1.first < x2.first; });
            auto dansEnv = [&](const QPointF &a1, const QPointF &b1) {
                const double l = std::hypot(b1.x()-a1.x(), b1.y()-a1.y());
                const int n = qMax(2, int(std::ceil(l / 0.3)));
                for (int k = 0; k <= n; ++k) {
                    const QPointF q = a1 + (b1 - a1) * (double(k) / n);
                    if (!pointInArea(envLien, q) && distToLoops(envLien, q) > 0.005) return false;
                }
                return true;
            };
            for (int i = 0, essais = 0; i < cand.size() && essais < 60; i += qMax(1, cand.size() / 200), ++essais) {
                if (!dansEnv(cand[i].second, to)) continue;
                // point deja coupe a cette profondeur : vide jusqu'a zCut -> rapide jusqu'a 0,5 au-dessus
                G0z(zSafe); G0xy(cand[i].second); G0z(zCut + 0.5); G1z(zCut, fDesc);
                G1(to, f);
                return;
            }
        }
        G0z(zSafe); G0xy(to); descendTo(zFrom + d.approche); G1z(zCut, fDesc);
    };

    // masque (reprise outil d'ebauche) : centres d'outil utiles = la ou la
    // fraise touche encore de la matiere ; hors masque on ne coupe que de
    // l'air (deja vide par l'outil d'ebauche) -> on n'y passe pas.
    // matiere : la matiere restante, pour ne chercher les « restes entre
    // passes » que la ou il y en a vraiment.
    const bool doFinPoche = (d.modeUsin == 0 || d.modeUsin == 2);
    auto passZ = [&](const Tree &T, double zFrom, double zCut, const QString &f,
                     const Paths2D *masque = nullptr, const Paths2D *matiere = nullptr) {
        QPointF cur(1e9, 1e9); bool manualUsed = false;
        // (pas en reprise / fonds : la, tout a deja ete vide par la passe d'avant)
        coupes.clear(); suiviCoupe = (masque == nullptr);
        envLien.clear();
        for (int r : T.roots) envLien << T.areas[r].loops;
        for (int idx : T.order) {
            const Area &A = T.areas[idx];
            // reprise : pas de plongee, on descend a cote de la matiere
            // restante, dans une zone deja videe par l'outil d'ebauche
            if (A.children.isEmpty() && !masque) cur = plunge(T, idx, zFrom, zCut, manualUsed);
            QVector<bool> done(A.loops.size(), false);
            for (int n = 0; n < A.loops.size(); ++n) {
                int bi = -1; double bd = 1e30;
                for (int i = 0; i < A.loops.size(); ++i) {
                    if (done[i]) continue;
                    const double dd = distToLoop(A.loops[i], cur);
                    if (dd < bd) { bd = dd; bi = i; }
                }
                done[bi] = true;
                const Path2D p = rotated(A.loops[bi], cur);
                if (!masque) {
                    linkTo(cur, p.first(), A.loops, zFrom, zCut, f);
                    for (int i = 1; i < p.size(); ++i) G1(p[i], f);
                    cur = p.last();
                    continue;
                }
                // Boucle decoupee : on ne garde que les morceaux dans le masque
                // (points re-echantillonnes tous les 0.25 mm, ordre conserve)
                Path2D fin;
                fin << p.first();
                for (int i = 1; i < p.size(); ++i) {
                    const QPointF a1 = p[i-1], b1 = p[i];
                    const double l = std::hypot(b1.x()-a1.x(), b1.y()-a1.y());
                    const int nseg = qMax(1, int(std::ceil(l / 0.25)));
                    for (int k = 1; k <= nseg; ++k) fin << a1 + (b1 - a1) * (double(k) / nseg);
                }
                QVector<Path2D> morceaux; Path2D run;
                for (const QPointF &q : fin) {
                    if (pointInArea(*masque, q)) run << q;
                    else { if (run.size() > 1) morceaux << run; run.clear(); }
                }
                if (run.size() > 1) morceaux << run;
                // boucle fermee : le dernier morceau rejoint le premier
                if (morceaux.size() > 1 && pointInArea(*masque, fin.first()) && pointInArea(*masque, fin.last())) {
                    Path2D joint = morceaux.takeLast();
                    joint << morceaux.first().mid(1);
                    morceaux.first() = joint;
                }
                for (const Path2D &m : morceaux) {
                    // on garde les points d'origine (moins de lignes G-code) :
                    // les points re-echantillonnes alignes sont retires
                    Path2D q; q << m.first();
                    for (int i = 1; i + 1 < m.size(); ++i) {
                        const QPointF u = m[i] - q.last(), v = m[i+1] - m[i];
                        const double cr = u.x()*v.y() - u.y()*v.x();
                        const double nu = std::hypot(u.x(), u.y()), nv = std::hypot(v.x(), v.y());
                        if (nu < 1e-9 || nv < 1e-9 || std::abs(cr) > 1e-4 * nu * nv) q << m[i];
                    }
                    q << m.last();
                    linkTo(cur, q.first(), A.loops, zFrom, zCut, f);
                    for (int i = 1; i < q.size(); ++i) G1(q[i], f);
                    cur = q.last();
                }
            }
        }
        // ── Restes entre passes : la ou les passes concentriques se separent
        //    ou se rejoignent, il peut rester de fines pointes de matiere.
        //    Zone atteignable - zone balayee = restes -> on va les chercher.
        {
            Paths2D allowed;
            for (int r : T.roots) allowed << T.areas[r].loops;
            const Paths2D reach = Clipper2Utils::offset(allowed, rEff, 0);
            Clipper2Lib::PathsD lignes;
            for (const Area &A2 : T.areas)
                for (const Path2D &p : A2.loops) {
                    if (p.size() < 2) continue;
                    Clipper2Lib::PathD q;
                    for (const QPointF &pt : p) q.push_back(Clipper2Lib::PointD(pt.x(), pt.y()));
                    q.push_back(q.front());
                    lignes.push_back(q);
                }
            const Paths2D balaye = normalize(fromD(Clipper2Lib::Union(
                Clipper2Lib::InflatePaths(lignes, qMax(0.01, rEff - 0.02), Clipper2Lib::JoinType::Round,
                                          Clipper2Lib::EndType::Round, 2.0, 4),
                Clipper2Lib::FillRule::NonZero, 4)));
            Paths2D restes = subtract(reach, balaye);
            if (matiere) restes = normalize(fromD(Clipper2Lib::Intersect(toD(restes), toD(*matiere),
                                                                         Clipper2Lib::FillRule::NonZero, 4)));
            auto plusProche = [&](const QPointF &c) {
                QPointF best = c; double bd = 1e30;
                for (const Path2D &p : allowed)
                    for (int i = 0; i < p.size(); ++i) {
                        const QPointF a1 = p[i], b1 = p[(i+1) % p.size()];
                        const QPointF ab = b1 - a1;
                        const double l2 = ab.x()*ab.x() + ab.y()*ab.y();
                        double t = l2 > 1e-12 ? ((c.x()-a1.x())*ab.x() + (c.y()-a1.y())*ab.y()) / l2 : 0;
                        t = qBound(0.0, t, 1.0);
                        const QPointF q = a1 + ab*t;
                        const double dd = std::hypot(q.x()-c.x(), q.y()-c.y());
                        if (dd < bd) { bd = dd; best = q; }
                    }
                return best;
            };
            int nR = 0;
            // restes trop petits : la finition (ou la surepaisseur) les prend -> on ne va pas les chercher
            const double aireMin = doFinPoche ? 0.5 : 0.05;
            QVector<QPointF> centres;
            for (const Paths2D &zone : groupAreas(restes)) {
                if (zone.isEmpty() || std::abs(Clipper2Utils::signedArea(zone.first())) < aireMin) continue;
                QPointF c(0, 0);
                for (const QPointF &pt : zone.first()) c += pt;
                c /= double(zone.first().size());
                if (!pointInArea(allowed, c) || distToLoops(allowed, c) < 0.01) c = plusProche(c);
                centres << c;
            }
            // ordre : toujours le reste le plus proche (avant : ordre quelconque, allers-retours)
            QVector<QPointF> ordre;
            {
                QPointF pos = cur.x() < 1e8 ? cur : (centres.isEmpty() ? QPointF() : centres.first());
                QVector<bool> pris(centres.size(), false);
                for (int n = 0; n < centres.size(); ++n) {
                    int bi = -1; double bd = 1e30;
                    for (int i = 0; i < centres.size(); ++i)
                        if (!pris[i]) { const double dd = std::hypot(centres[i].x()-pos.x(), centres[i].y()-pos.y()); if (dd < bd) { bd = dd; bi = i; } }
                    pris[bi] = true; ordre << centres[bi]; pos = centres[bi];
                }
            }
            for (const QPointF &c : ordre) {
                if (nR++ == 0) out << comment("Reprise des restes entre passes", blkId);
                // Jamais de plongee sur le reste : on y entre par le cote, a la
                // profondeur de la passe, depuis une zone deja videe.
                auto dedans = [&](const QPointF &a1, const QPointF &b1) {
                    const double l = std::hypot(b1.x()-a1.x(), b1.y()-a1.y());
                    const int n = qMax(2, int(std::ceil(l / 0.3)));
                    for (int k = 1; k < n; ++k) {
                        const QPointF p = a1 + (b1 - a1) * (double(k) / n);
                        if (!pointInArea(allowed, p) && distToLoops(allowed, p) > 0.005) return false;
                    }
                    return true;
                };
                if (cur.x() < 1e8 && dedans(cur, c)) {
                    G1(c, f);
                } else {
                    // point d'entree : un point des passes de cette profondeur
                    // (donc deja vide) d'ou l'on rejoint le reste en ligne droite
                    QVector<QPair<double, QPointF>> cand;
                    for (const Area &A2 : T.areas)
                        for (const Path2D &p : A2.loops)
                            for (const QPointF &pt : p)
                                cand.push_back({std::hypot(pt.x()-c.x(), pt.y()-c.y()), pt});
                    std::sort(cand.begin(), cand.end(),
                              [](const auto &x1, const auto &x2){ return x1.first < x2.first; });
                    QPointF entree; bool ok = false, sansMonter = false;
                    // d'abord une entree qu'on rejoint aussi depuis la position actuelle
                    // sans quitter la poche : on reste en bas, pas de remontee
                    if (cur.x() < 1e8)
                        for (int i = 0; i < cand.size() && i < 200; ++i)
                            if (cand[i].first > 0.05 && dedans(cand[i].second, c) && dedans(cur, cand[i].second)) {
                                entree = cand[i].second; ok = true; sansMonter = true; break; }
                    if (!ok)
                        for (int i = 0; i < cand.size() && i < 80; ++i)
                            if (cand[i].first > 0.05 && dedans(cand[i].second, c)) { entree = cand[i].second; ok = true; break; }
                    if (sansMonter) {
                        G1(entree, f); G1(c, f);
                    } else if (ok) {
                        // l'entree est sur une passe de cette profondeur : vide jusqu'en bas
                        G0z(zSafe); G0xy(entree); G0z(zCut + 0.5); G1z(zCut, fDesc);
                        G1(c, f);
                    } else {
                        G0z(zSafe); G0xy(c); descendTo(zFrom + d.approche); G1z(zCut, fDesc);
                    }
                }
                cur = c;
            }
        }
        if (manualOn && !manualUsed && !manualWarned) {
            manualWarned = true;
            out << comment(QString("ATTENTION : point d'entree X%1 Y%2 hors zone ou trop pres d'une paroi -> point calcule")
                               .arg(fc(manualPt.x()), fc(manualPt.y())), blkId);
        }
        suiviCoupe = false;
        G0z(zSafe);
    };

    const bool doEb  = (d.modeUsin == 0 || d.modeUsin == 1);
    const bool doFin = (d.modeUsin == 0 || d.modeUsin == 2);

    // ── EBAUCHE : tranche par tranche, surcote fond au bas de chaque tranche
    //    (la surcote est reprise par la tranche suivante la ou elle continue)
    if (doEb || reprise) {
        const QString plTxt = d.pocPlongee == 0 ? "directe" : d.pocPlongee == 2 ? "rampe" : "helice";
        out << blank();
        if (reprise)
            out << comment(QString("-- REPRISE MATIERE RESTANTE apres %1 (D%2) : ae=%3, plongee %4 --")
                               .arg(tEbTxt, fc(2*rEb), fc(ae), plTxt), blkId);
        else
            out << comment(QString("-- EBAUCHE : ae=%1, plongee %2 --").arg(fc(ae), plTxt), blkId);
        double zPrev = 0.0; int n = 0;
        for (int bi = 0; bi < bands.size(); ++bi) {
            const Band &b = bands[bi];
            const bool contigu = bi > 0 && std::abs(bands[bi-1].bot - b.top) < 1e-4;
            const double zStart = (bi == 0 || !contigu) ? b.top : zPrev;
            const double zEnd   = b.bot + (sF < (b.top - b.bot) ? sF : 0.0);
            const double h = zStart - zEnd;
            if (h <= 1e-6) { zPrev = zEnd; continue; }
            if (reprise && b.restVide) { zPrev = zEnd; continue; }
            const Tree &arbre = reprise ? b.restTree : b.tree;
            const int np = qMax(1, int(std::ceil(h / d.profPasse - 1e-6)));
            out << comment(QString("Tranche Z%1 a Z%2 : %3 passe(s)").arg(fc(b.top), fc(b.bot)).arg(np), blkId);
            curPresume = b.presume;
            double z = zStart;
            for (int k = 1; k <= np; ++k) {
                const double zn = (k == np) ? zEnd : zStart - h * k / np;
                out << comment(QString("Passe %1  Z=%2").arg(++n).arg(fc(zn)), blkId);
                if (reprise) passZ(arbre, z, zn, fTrav, &b.restMasque, &b.restMat);
                else         passZ(arbre, z, zn, fTrav);
                z = zn;
            }
            zPrev = zEnd;
        }
    }

    if (doFin) {
        // Finition des fonds : chaque bas de tranche (fonds de poche + dessus d'ilots)
        if ((doEb || reprise) && sF > 1e-6) {
            out << blank();
            out << comment("-- FINITION FONDS --", blkId);
            for (int bi = 0; bi < bands.size(); ++bi) {
                const Band &b = bands[bi];
                if (sF >= (b.top - b.bot)) continue;
                // Le vrai fond a cette cote = la tranche moins ce qui continue
                // plus bas (tranche suivante collee) : ailleurs la poche est
                // deja plus profonde, y passer serait couper dans le vide.
                Paths2D fond = b.region;
                if (bi + 1 < bands.size() && std::abs(bands[bi+1].top - b.bot) < 1e-4)
                    fond = subtract(b.region, bands[bi+1].region);
                double aFond = 0;
                for (const Path2D &q : fond) aFond += Clipper2Utils::signedArea(q);
                if (fond.isEmpty() || std::abs(aFond) < 0.05) continue;
                out << comment(QString("Fond Z%1").arg(fc(b.bot)), blkId);
                curPresume = b.presume;
                const Paths2D masqueFond = Clipper2Utils::offset(fond, rEff + 0.1, 0, 0.01);
                passZ(b.tree, b.bot + sF, b.bot, fFin, &masqueFond, &fond);
            }
        }
        // Finition des parois : par tranche, sur leur hauteur reelle
        out << blank();
        out << comment("-- FINITION PAROIS --", blkId);
        // Une même paroi traverse souvent plusieurs tranches (la tranche
        // s'arrête au fond d'une autre poche ou au sommet d'un îlot ailleurs) :
        // on la reconnaît d'une tranche à l'autre et on la finit en une fois
        // sur toute sa hauteur, sinon elle était refaite à chaque tranche.
        struct Paroi { Path2D p; double top, bot; bool presume; Paths2D ctx; };
        auto signature = [](const Path2D &w, double &aire, QRectF &bb) {
            aire = Clipper2Utils::signedArea(w);
            double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
            for (const QPointF &q : w) { x0 = qMin(x0, q.x()); y0 = qMin(y0, q.y()); x1 = qMax(x1, q.x()); y1 = qMax(y1, q.y()); }
            bb = QRectF(QPointF(x0, y0), QPointF(x1, y1));
        };
        auto meme = [&](const Path2D &a, const Path2D &b) {
            double aa, ab; QRectF ba, bbx; signature(a, aa, ba); signature(b, ab, bbx);
            return std::abs(aa - ab) < 0.05 + 1e-4 * std::abs(aa)
                && std::abs(ba.left() - bbx.left()) < 0.02 && std::abs(ba.right() - bbx.right()) < 0.02
                && std::abs(ba.top() - bbx.top()) < 0.02 && std::abs(ba.bottom() - bbx.bottom()) < 0.02;
        };
        QVector<Paroi> parois;
        QVector<int> ouvertes;                       // parois prolongeables (tranche précédente)
        double botPrec = 1e18;
        for (const Band &b : bands) {
            const bool collee = std::abs(b.top - botPrec) < 1e-4;
            QVector<int> nouvelles;
            const Paths2D wallsB = Clipper2Utils::offset(b.region, -rEff, 0, 0.005);
            for (const Path2D &w : wallsB) {
                if (w.size() < 3) continue;
                int trouve = -1;
                if (collee)
                    for (int k : ouvertes) if (meme(parois[k].p, w)) { trouve = k; break; }
                if (trouve >= 0) { parois[trouve].bot = b.bot; nouvelles << trouve; }
                else { parois.append({w, b.top, b.bot, b.presume, wallsB}); nouvelles << parois.size() - 1; }
            }
            ouvertes = nouvelles; botPrec = b.bot;
        }
        const double pasF = d.passeFinition > 1e-6 ? d.passeFinition : d.profPasse;
        for (const Paroi &pr : parois) {
            const Path2D p = rotated(pr.p, pr.p.first());
            const QPointF a = p[0], c1 = p[1];
            QPointF t(c1.x()-a.x(), c1.y()-a.y());
            const double tl = std::hypot(t.x(), t.y());
            if (tl > 1e-9) t /= tl;
            QPointF nIn(-t.y(), t.x());
            if (!climb) nIn = -nIn;
            // point d'approche dans la zone vidée (contexte : toutes les parois
            // de la tranche, sinon l'intérieur d'un îlot passerait pour libre)
            double e = qMax(1.0, d.surepLat + 0.5);
            QPointF ap = a + nIn*e;
            for (int k = 0; k < 10 && (!pointInArea(pr.ctx, ap) || distToLoops(pr.ctx, ap) < 0.5*e); ++k) { e *= 0.6; ap = a + nIn*e; }
            curPresume = pr.presume;
            G0z(zSafe); G0xy(ap); descendTo(pr.top + d.approche);
            const double h = pr.top - pr.bot;
            const int np = qMax(1, int(std::ceil(h / pasF - 1e-6)));
            out << comment(QString("Paroi Z%1 a Z%2 : %3 passe(s)").arg(fc(pr.top), fc(pr.bot)).arg(np), blkId);
            for (int k = 1; k <= np; ++k) {
                G1z(pr.top - h * k / np, fDesc);
                G1(a, fFin);
                for (int i = 1; i < p.size(); ++i) G1(p[i], fFin);
                G1(ap, fFin);
            }
            G0z(zSafe);
        }
    }
    out << emitRetrait(d.sautBride, blkId);
    return out;
}
