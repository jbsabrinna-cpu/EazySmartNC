#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  usinage3dgenerator.cpp — voir usinage3dgenerator.h
// ═══════════════════════════════════════════════════════════════
#include "usinage3dgenerator.h"
#include "../cadimporter.h"
#include "../tooldatabase.h"
#include "../clipper2/clipper.h"
#include "../contourelement.h"
#include "../uniteditor.h"
#include "contourgenerator.h"
#include "../progression.h"
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QJsonDocument>
#include <QCryptographicHash>
#include <QDateTime>
#include <QHash>
#include <QRegularExpression>

#include <QJsonArray>
#include <QSet>
#include <QMap>
#include <QFileInfo>
#include <QtMath>
#include <QDebug>
#include <QElapsedTimer>
#include <functional>
#include <algorithm>
#include <QVector3D>
#include <QVector2D>
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <climits>

namespace {

using namespace Clipper2Lib;

PathsD versClip(const Contours2D &cs)
{
    PathsD r;
    for (const Contour2D &c : cs) {
        PathD p;
        for (const QPointF &q : c) p.push_back(PointD(q.x(), q.y()));
        if (p.size() >= 3) r.push_back(p);
    }
    return r;
}

// Bords de contours fermés, coupés par une zone : morceaux ouverts
PathsD bordsDans(const PathsD &fermes, const PathsD &zone)
{
    PathsD ouverts;
    for (PathD p : fermes) {
        if (p.size() < 3) continue;
        p.push_back(p.front());                 // refermer en chemin ouvert
        ouverts.push_back(p);
    }
    ClipperD c(4);
    c.AddOpenSubject(ouverts);
    c.AddClip(zone);
    PathsD ferm, ouv;
    c.Execute(ClipType::Intersection, FillRule::NonZero, ferm, ouv);
    PathsD res;
    for (const PathD &p : ouv) if (p.size() >= 2) res.push_back(p);
    return res;
}

double longueur(const PathD &p)
{
    double L = 0;
    for (size_t i = 1; i < p.size(); ++i) L += std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
    return L;
}

// Forme du bout de l'outil : hauteur au-dessus de la pointe à la distance d de l'axe
//  0 plate, 1 boule, 2 conique (chanfrein / gravure : cône, pointe plate de rayon rp),
//  3 torique (rayon de coin rc)
// Hauteur au-dessus de la pointe où le profil (h, r croissant) atteint le rayon d ; 1e30 si jamais
static double hauteurProfil(const QVector<QPointF> &p, double d)
{
    if (p.isEmpty()) return 1e30;
    if (d <= p.first().y()) return p.first().x();
    for (int i = 1; i < p.size(); ++i) {
        const QPointF &a = p[i - 1], &b = p[i];
        if (d <= b.y() + 1e-12) {
            if (b.y() - a.y() < 1e-12) return a.x();
            return a.x() + (d - a.y()) * (b.x() - a.x()) / (b.y() - a.y());
        }
    }
    return 1e30;
}
static double rayonProfil(const QVector<QPointF> &p, double h)
{
    if (p.isEmpty()) return 0.0;
    if (h <= p.first().x()) return p.first().y();
    for (int i = 1; i < p.size(); ++i) {
        const QPointF &a = p[i - 1], &b = p[i];
        if (h <= b.x()) return b.x() - a.x() < 1e-12 ? b.y() : a.y() + (h - a.x()) * (b.y() - a.y()) / (b.x() - a.x());
    }
    return p.last().y();
}

struct Forme {
    double R = 0; int type = 0; double ta = 1.0; double rp = 0.0;
    QVector<QPointF> prof;    // type 4 : profil réel (h, r) importé d'un STL
    double dz(double d) const {
        if (d <= 0) return 0.0;
        switch (type) {
        case 4: { const double h = hauteurProfil(prof, d); return h > 1e29 ? hauteurProfil(prof, R) : h; }
        case 1: { const double q = qMin(d, R); return R - std::sqrt(qMax(0.0, R * R - q * q)); }
        case 2: return d <= rp ? 0.0 : (d - rp) / qMax(1e-6, ta);
        case 3: { const double c = R - rp; if (d <= c) return 0.0;
                  const double q = qMin(d - c, rp); return rp - std::sqrt(qMax(0.0, rp * rp - q * q)); }
        default: return 0.0;
        }
    }
    double rPlat() const { return type == 0 ? R : type == 2 ? rp : type == 3 ? R - rp
                                  : type == 4 ? (prof.isEmpty() ? 0.0 : prof.first().y()) : 0.0; }   // partie plate du bout
    qint64 cle() const {
        qint64 k = std::llround(R * 1000.0) * 1000003LL + qint64(type) * 7919LL + std::llround(rp * 1000.0) * 31LL
                 + std::llround(ta * 1000.0) * 1000000007LL;
        for (const QPointF &q : prof) k = k * 131 + std::llround(q.x() * 1000.0) * 17 + std::llround(q.y() * 1000.0);
        return k;
    }
    Forme agrandie(double dr) const {
        Forme f = *this; f.R += dr; if (type == 3) f.rp = rp; if (type == 2) f.rp = rp + dr;
        if (type == 4) for (QPointF &q : f.prof) q.setY(q.y() + dr);
        return f;
    }
};

struct Outil {
    int T = 0; double R = 0; int dents = 0; bool boule = false; QString nom;
    Forme f;                  // forme du bout (plate / boule / conique / torique)
    double rampe = 15.0;      // angle de rampe (tableau outil)
    // Corps de l'outil (tableau) : coupe Ø2R sur Lc, puis cou jusqu'à Lu
    // (gorge cylindrique si rg > 0, sinon cône de R à rq), puis queue rq.
    double Lc = 0, Lu = 0, rq = 0, rg = 0;
    // Hauteur au-dessus de la pointe du corps de l'outil à la distance d
    // de l'axe (d > R). 1e30 : rien à cette distance (ou corps inconnu).
    double hCorps(double d) const {
        if (f.type == 4) return d <= R ? 1e30 : hauteurProfil(f.prof, d);      // forme réelle (STL)
        if (Lc <= 0 || d <= R) return 1e30;
        const double q = qMax(rq, R), lu = qMax(Lu, Lc);
        if (d > q + 1e-9) return 1e30;
        if (lu <= Lc + 1e-9 || q <= R + 1e-9) return Lc;                  // queue tout de suite
        if (rg > R) return d <= rg ? Lc : lu;                           // gorge cylindrique
        return Lc + (d - R) * (lu - Lc) / (q - R);                      // cou conique
    }
    double rCorps() const {
        if (f.type == 4 && !f.prof.isEmpty()) return qMax(R, f.prof.last().y());
        return (Lc > 0) ? qMax(qMax(rq, rg), R) : R;
    }
    // Rayon du corps de l'outil à la hauteur h au-dessus de la pointe
    double rayonA(double h) const {
        if (f.type == 4 && !f.prof.isEmpty()) return qMax(R, rayonProfil(f.prof, h));
        if (Lc <= 0 || h <= Lc) return R;
        const double q = qMax(rq, R), lu = qMax(Lu, Lc);
        if (h >= lu || lu <= Lc + 1e-9) return q;
        if (rg > R) return rg;
        return R + (h - Lc) * (q - R) / (lu - Lc);
    }
};

Outil lireOutil(const QString &t)
{
    Outil o;
    bool ok = false;
    o.T = t.trimmed().toInt(&ok);
    if (!ok || o.T <= 0) { o.T = 0; return o; }
    if (const ToolData *td = ToolDatabase::instance().toolByT(o.T)) {
        o.R = td->Routil; o.dents = td->nbDents; o.nom = td->description;
        o.boule = (td->toolType == ToolData::Boule);
        o.f.R = o.R;
        if (o.boule) o.f.type = 1;
        else if (td->toolType == ToolData::Conique && td->AnglePointe > 1.0 && td->AnglePointe < 179.0) {
            o.f.type = 2; o.f.ta = std::tan(td->AnglePointe * M_PI / 360.0); o.f.rp = qBound(0.0, td->rayonPointe, o.R);
        } else if (td->toolType == ToolData::Torique && td->Routil2 > 1e-3) {
            o.f.type = 3; o.f.rp = qMin(td->Routil2, o.R);
        }
        if (td->profil.size() >= 2) {          // forme réelle importée d'un STL : elle prime
            o.f.type = 4; o.f.prof = td->profil;
            if (o.R <= 1e-6) o.R = td->profil.first().y();
            o.f.R = o.R;
            o.boule = false;
        }
        if (td->angleRampe > 0.5) o.rampe = td->angleRampe;
        o.Lc = td->Lcoupe; o.Lu = td->Lu; o.rq = td->rayonQueue; o.rg = td->rayonGorge;
    }
    return o;
}

double tr(const QJsonArray &a, int i) { return a.size() > i ? a[i].toDouble() : 0.0; }

// Douglas-Peucker sur une suite de points 3D (garde les extrémités)
void simplifier(const QVector<QVector3D> &in, double tol, QVector<QVector3D> &out)
{
    const int n = in.size();
    if (n <= 2) { out = in; return; }
    QVector<bool> garde(n, false);
    garde[0] = garde[n - 1] = true;
    QVector<QPair<int, int>> pile{{0, n - 1}};
    while (!pile.isEmpty()) {
        auto [a, b] = pile.takeLast();
        const QVector3D A = in[a], B = in[b], AB = B - A;
        const float L2 = AB.lengthSquared();
        double dMax = -1; int iMax = -1;
        for (int i = a + 1; i < b; ++i) {
            const QVector3D AP = in[i] - A;
            const float t = L2 > 1e-12f ? qBound(0.0f, QVector3D::dotProduct(AP, AB) / L2, 1.0f) : 0.0f;
            const double d = (AP - AB * t).length();
            if (d > dMax) { dMax = d; iMax = i; }
        }
        if (dMax > tol && iMax > 0) { garde[iMax] = true; pile << qMakePair(a, iMax) << qMakePair(iMax, b); }
    }
    out.clear();
    for (int i = 0; i < n; ++i) if (garde[i]) out << in[i];
}


// ── Carte des hauteurs de la pièce (plus haut Z de la pièce à chaque nœud) ──
const float VIDE_H = -1e9f;
struct CarteH { double x0 = 0, y0 = 0, res = 0.25; int nx = 0, ny = 0; QVector<float> h; };

CarteH carteHauteurs(const CadDocument &doc, double res, double marge)
{
    CarteH g; g.res = res;
    g.x0 = doc.bbMin[0] - marge; g.y0 = doc.bbMin[1] - marge;
    g.nx = int((doc.bbMax[0] - doc.bbMin[0] + 2 * marge) / res) + 2;
    g.ny = int((doc.bbMax[1] - doc.bbMin[1] + 2 * marge) / res) + 2;
    g.h = QVector<float>(g.nx * g.ny, VIDE_H);
    const int nx = g.nx, ny = g.ny; const double gx0 = g.x0, gy0 = g.y0;
    for (int t = 0; t + 17 < doc.mesh.size(); t += 18) {
        const float *p = doc.mesh.constData() + t;
        const double ax = p[0], ay = p[1], az = p[2], bx = p[6], by = p[7], bz = p[8], cx = p[12], cy = p[13], cz = p[14];
        const double den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
        if (std::fabs(den) < 1e-12) continue;
        // Triangle « bombé » : le maillage STEP est fait de facettes plates
        // (quelques µm sous la vraie surface au milieu de chaque triangle) ->
        // plaques visibles sur les dessus. Avec les normales lissées des
        // sommets, chaque arête est remplacée par un arc (flèche estimée), et
        // le triangle par la surface du 2e degré qui passe par ces arcs.
        // Seulement sur les zones lisses et peu raides (sinon facette plate).
        double dq[3][3] = {};                       // flèche des arêtes ab, bc, ca
        bool bombe = false;
        double gxp = 0, gyp = 0;                    // pente du plan du triangle
        {
            auto nrm = [&](int o, double n[3]) {
                n[0] = p[o + 3]; n[1] = p[o + 4]; n[2] = p[o + 5];
                const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                if (l < 1e-9) return false;
                n[0] /= l; n[1] /= l; n[2] /= l; return true;
            };
            double na[3], nb[3], nc[3];
            const double ux = bx - ax, uy = by - ay, uz = bz - az, vx = cx - ax, vy = cy - ay, vz = cz - az;
            double fn[3] = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
            const double fl = std::sqrt(fn[0] * fn[0] + fn[1] * fn[1] + fn[2] * fn[2]);
            if (fl > 1e-12 && nrm(0, na) && nrm(6, nb) && nrm(12, nc)) {
                for (double &v : fn) v /= fl;
                if (fn[2] < 0) for (double &v : fn) v = -v;
                auto haut = [](double n[3]) { if (n[2] < 0) { n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2]; } };
                haut(na); haut(nb); haut(nc);
                auto dot = [](const double a[3], const double b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
                if (fn[2] > 0.5 && dot(na, nb) > 0.98 && dot(nb, nc) > 0.98 && dot(na, nc) > 0.98) {
                    const double P[3][3] = {{ax, ay, az}, {bx, by, bz}, {cx, cy, cz}};
                    const double *N[3] = {na, nb, nc};
                    const int ar[3][2] = {{0, 1}, {1, 2}, {2, 0}};
                    for (int e = 0; e < 3; ++e) {
                        const int i = ar[e][0], j = ar[e][1];
                        double d[3], m[3];
                        for (int k = 0; k < 3; ++k) { d[k] = P[j][k] - P[i][k]; m[k] = N[i][k] + N[j][k]; }
                        const double fl2 = -(d[0] * (N[i][0] - N[j][0]) + d[1] * (N[i][1] - N[j][1]) + d[2] * (N[i][2] - N[j][2])) / 8.0;
                        const double ml = std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
                        for (int k = 0; k < 3; ++k) dq[e][k] = fl2 * m[k] / ml;
                    }
                    gxp = -fn[0] / fn[2]; gyp = -fn[1] / fn[2];
                    bombe = true;
                }
            }
        }
        const int i0 = qMax(0, int((qMin(ax, qMin(bx, cx)) - gx0) / res)), i1 = qMin(nx - 1, int((qMax(ax, qMax(bx, cx)) - gx0) / res) + 1);
        const int j0 = qMax(0, int((qMin(ay, qMin(by, cy)) - gy0) / res)), j1 = qMin(ny - 1, int((qMax(ay, qMax(by, cy)) - gy0) / res) + 1);
        for (int jj = j0; jj <= j1; ++jj) for (int ii = i0; ii <= i1; ++ii) {
            const double x = gx0 + ii * res, y = gy0 + jj * res;
            const double l1 = ((by - cy) * (x - cx) + (cx - bx) * (y - cy)) / den;
            const double l2 = ((cy - ay) * (x - cx) + (ax - cx) * (y - cy)) / den;
            const double l3 = 1 - l1 - l2;
            if (l1 < -1e-6 || l2 < -1e-6 || l3 < -1e-6) continue;
            double zz = l1 * az + l2 * bz + l3 * cz;
            if (bombe) {
                double d[3];
                for (int k = 0; k < 3; ++k) d[k] = 4 * (l1 * l2 * dq[0][k] + l2 * l3 * dq[1][k] + l3 * l1 * dq[2][k]);
                zz += qBound(-0.05, d[2] - gxp * d[0] - gyp * d[1], 0.05);
            }
            const float z = float(zz);
            float &hv = g.h[jj * nx + ii];
            if (z > hv) hv = z;
        }
    }
    return g;
}

// Empreinte XY des cavités exclues (faces cliquées en rouge), bouchée pleine.
//  Fonds : triangles projetés. Parois verticales (trou débouchant, alésage) :
//  leur projection est un trait -> trait épaissi ; l'anneau obtenu est
//  rempli (on ne garde que les contours extérieurs).
PathsD empreinteExclue(const CadDocument &doc, const QJsonArray &faces)
{
    if (faces.isEmpty()) return {};
    QSet<int> ex;
    for (const QJsonValue &v : faces) ex.insert(v.toInt());
    PathsD tris, traits;
    for (int t = 0; t < doc.meshFace.size() && (t + 1) * 18 <= doc.mesh.size(); ++t) {
        if (!ex.contains(doc.meshFace[t])) continue;
        const float *p = doc.mesh.constData() + t * 18;
        PathD tr{PointD(p[0], p[1]), PointD(p[6], p[7]), PointD(p[12], p[13])};
        if (std::fabs(Area(tr)) < 1e-4) {                   // paroi : le plus long côté
            int k = 0; double dm = -1;
            for (int i = 0; i < 3; ++i) {
                const double d = std::hypot(tr[(i + 1) % 3].x - tr[i].x, tr[(i + 1) % 3].y - tr[i].y);
                if (d > dm) { dm = d; k = i; }
            }
            if (dm > 1e-4) traits.push_back(PathD{tr[k], tr[(k + 1) % 3]});
            continue;
        }
        if (Area(tr) < 0) std::reverse(tr.begin(), tr.end());
        tris.push_back(tr);
    }
    if (!traits.empty()) {
        const PathsD ep = InflatePaths(traits, 0.06, JoinType::Round, EndType::Round, 2.0, 4);
        tris.insert(tris.end(), ep.begin(), ep.end());
    }
    if (tris.empty()) return {};
    const PathsD emp = InflatePaths(Union(tris, FillRule::NonZero, 4), 0.05, JoinType::Round, EndType::Polygon, 2.0, 4);
    PathsD res;
    for (const PathD &c : emp) if (Area(c) > 0.01) res.push_back(c);   // extérieurs seulement : plein
    return res;
}

// Masque de nœuds (carte g) -> contours (repère modèle), petites taches retirées, + débord
Contours2D masqueVersContours(const CarteH &g, const QVector<char> &m, double debord, double aireMin)
{
    const double r = g.res;
    PathsD carres;
    for (int j = 0; j < g.ny; ++j) {
        int i = 0;
        while (i < g.nx) {
            if (!m[j * g.nx + i]) { ++i; continue; }
            const int a = i; while (i < g.nx && m[j * g.nx + i]) ++i;
            const double x0 = g.x0 + (a - 0.5) * r, x1 = g.x0 + (i - 0.5) * r;
            const double y0 = g.y0 + (j - 0.5) * r, y1 = g.y0 + (j + 0.5) * r;
            carres.push_back(PathD{PointD(x0, y0), PointD(x1, y0), PointD(x1, y1), PointD(x0, y1)});
        }
    }
    PathsD u = Union(carres, FillRule::NonZero, 4);
    PathsD garde;
    for (const PathD &p : u) if (Area(p) < 0 || std::fabs(Area(p)) >= aireMin) garde.push_back(p);
    u = Union(garde, FillRule::Positive, 4);
    u = SimplifyPaths(u, 0.5 * r);
    if (std::fabs(debord) > 1e-6) u = InflatePaths(u, debord, JoinType::Round, EndType::Polygon, 2.0, 4);
    Contours2D res;
    for (const PathD &p : u) {
        Contour2D c; for (const PointD &q : p) c << QPointF(q.x, q.y);
        if (c.size() >= 3) res << c;
    }
    return res;
}

// ── Zones « parties planes » / « parties non planes » ─────────────
//  Plat = pente < 3° sur une surface d'un seul tenant de plus de 50 mm²
//  (fond, dessus du cadre...). Les petits plats (dessus du nez...) restent
//  dans les parties non planes. Planes : finies à la fraise plate à grand pas ;
//  non planes : la boule.
Contours2D zonePlats(const CadDocument &doc, bool planes, double debord)
{
    static QString cle; static Contours2D cache;
    const QString k = QStringLiteral("%1|%2|%3|%4|%5|%6").arg(doc.mesh.size()).arg(doc.bbMin[0]).arg(doc.bbMin[1])
                          .arg(doc.bbMax[2]).arg(debord).arg(planes);
    if (k == cle) return cache;
    const double r = 0.2;
    const CarteH g = carteHauteurs(doc, r, 0.0);
    const int nx = g.nx, ny = g.ny, n = nx * ny;
    QVector<char> plat(n, 0);
    const double tmax = std::tan(3.0 * M_PI / 180.0);
    auto H = [&](int i, int j) -> double {          // moyenne 3x3 (bruit du maillage)
        double s = 0; int c = 0;
        for (int dj = -1; dj <= 1; ++dj) for (int di = -1; di <= 1; ++di) {
            const int a = i + di, b = j + dj;
            if (a < 0 || b < 0 || a >= nx || b >= ny) continue;
            const float h = g.h[b * nx + a]; if (h <= VIDE_H / 2) continue;
            s += h; ++c;
        }
        return c ? s / c : VIDE_H;
    };
    for (int j = 2; j + 2 < ny; ++j) for (int i = 2; i + 2 < nx; ++i) {
        if (g.h[j * nx + i] <= VIDE_H / 2) continue;
        const double hx0 = H(i - 2, j), hx1 = H(i + 2, j), hy0 = H(i, j - 2), hy1 = H(i, j + 2);
        if (hx0 <= VIDE_H / 2 || hx1 <= VIDE_H / 2 || hy0 <= VIDE_H / 2 || hy1 <= VIDE_H / 2) continue;
        const double gx = (hx1 - hx0) / (4 * r), gy = (hy1 - hy0) / (4 * r);
        plat[j * nx + i] = std::hypot(gx, gy) < tmax ? 1 : 0;
    }
    // grandes surfaces planes seulement
    QVector<int> lab(n, 0); int nl = 0;
    const int minN = int(50.0 / (r * r));
    QVector<char> grand(n, 0);
    for (int s0 = 0; s0 < n; ++s0) {
        if (!plat[s0] || lab[s0]) continue;
        ++nl; QVector<int> pile{s0}, comp; lab[s0] = nl;
        while (!pile.isEmpty()) {
            const int c = pile.takeLast(); comp << c;
            const int ci = c % nx, cj = c / nx;
            const int vs[4] = {ci > 0 ? c - 1 : -1, ci < nx - 1 ? c + 1 : -1, cj > 0 ? c - nx : -1, cj < ny - 1 ? c + nx : -1};
            for (int v : vs) if (v >= 0 && plat[v] && !lab[v]) { lab[v] = nl; pile << v; }
        }
        if (comp.size() >= minN) for (int c : comp) grand[c] = 1;
    }
    QVector<char> m(n, 0);
    for (int c = 0; c < n; ++c) {
        if (g.h[c] <= VIDE_H / 2) continue;
        m[c] = planes ? grand[c] : !grand[c];
    }
    Contours2D res = masqueVersContours(g, m, debord, planes ? 20.0 : 2.0);
    qDebug() << "[U3D] zone" << (planes ? "planes" : "non planes") << "contours" << res.size();
    cle = k; cache = res;
    return res;
}

// Zone automatique d'une opération : "relief" / "nonplanes" / "planes" (vide = aucune)
QString typeZoneAuto(const QJsonObject &d)
{
    const QString t = d.value(QStringLiteral("zoneAuto")).toString();
    if (!t.isEmpty()) return t;
    return d.value(QStringLiteral("zoneRelief")).toBool(false) ? QStringLiteral("relief") : QString();
}

// ── Zone « contour du relief » ─────────────────────────────────
//  Relief sur un fond plat (portrait, bas-relief) : la silhouette de ce
//  qui dépasse du fond devient la zone de l'opération, décalée du débord.
//  Fond = plus grande zone d'altitude commune (histogramme) ; seuil auto.
//  Le cadre et ce qui est hors de la « fenêtre » du fond ne comptent pas.
Contours2D zoneRelief(const CadDocument &doc, double debord)
{
    static QString cle; static Contours2D cache;
    const QString k = QStringLiteral("%1|%2|%3|%4|%5").arg(doc.mesh.size()).arg(doc.bbMin[0]).arg(doc.bbMin[1])
                          .arg(doc.bbMax[2]).arg(debord);
    if (k == cle) return cache;
    Contours2D res;
    const double r = 0.2;
    const CarteH g = carteHauteurs(doc, r, 0.0);
    const int nx = g.nx, ny = g.ny, n = nx * ny;
    if (n <= 0) return res;
    // 1) fond : pic de l'histogramme des hauteurs (pas de 0.1 mm)
    double hmin = 1e30, hmax = -1e30;
    for (float h : g.h) if (h > VIDE_H / 2) { hmin = qMin(hmin, double(h)); hmax = qMax(hmax, double(h)); }
    if (hmax <= hmin) return res;
    const int nb = qMax(1, int((hmax - hmin) / 0.1) + 1);
    QVector<int> hist(nb, 0);
    for (float h : g.h) if (h > VIDE_H / 2) hist[qMin(nb - 1, int((h - hmin) / 0.1))]++;
    const int kb = int(std::max_element(hist.begin(), hist.end()) - hist.begin());
    const double zf = hmin + (kb + 0.5) * 0.1;
    QVector<char> fond(n, 0);
    for (int i = 0; i < n; ++i) fond[i] = (g.h[i] > VIDE_H / 2 && std::fabs(g.h[i] - zf) < 0.4) ? 1 : 0;
    // plus grande composante connexe du fond
    QVector<int> lab(n, 0); int best = 0, bestN = 0, nl = 0;
    for (int s = 0; s < n; ++s) {
        if (!fond[s] || lab[s]) continue;
        ++nl; int cnt = 0; QVector<int> pile{s}; lab[s] = nl;
        while (!pile.isEmpty()) {
            const int c = pile.takeLast(); ++cnt;
            const int ci = c % nx, cj = c / nx;
            const int vs[4] = {ci > 0 ? c - 1 : -1, ci < nx - 1 ? c + 1 : -1, cj > 0 ? c - nx : -1, cj < ny - 1 ? c + nx : -1};
            for (int v : vs) if (v >= 0 && fond[v] && !lab[v]) { lab[v] = nl; pile << v; }
        }
        if (cnt > bestN) { bestN = cnt; best = nl; }
    }
    if (bestN < n / 20) { cle = k; cache = res; return res; }          // pas de vrai fond : toute la pièce
    int i0 = nx, i1 = -1, j0 = ny, j1 = -1;
    for (int c = 0; c < n; ++c) if (lab[c] == best) {
        const int ci = c % nx, cj = c / nx;
        i0 = qMin(i0, ci); i1 = qMax(i1, ci); j0 = qMin(j0, cj); j1 = qMax(j1, cj);
    }
    // fenêtre du fond, rentrée de 1.5 mm (le bord du cadre n'est pas le relief)
    const int rent = int(std::ceil(1.5 / r));
    i0 += rent; i1 -= rent; j0 += rent; j1 -= rent;
    QVector<char> sil(n, 0);
    for (int j = qMax(0, j0); j <= qMin(ny - 1, j1); ++j)
        for (int i = qMax(0, i0); i <= qMin(nx - 1, i1); ++i) {
            const int c = j * nx + i;
            sil[c] = (g.h[c] > VIDE_H / 2 && g.h[c] > zf + 0.4 && lab[c] != best) ? 1 : 0;
        }
    // 2) ouverture (retire les filets < ~1 mm), carré de 3 nœuds
    auto filtre = [&](QVector<char> m, int rr, bool erosion) {
        QVector<char> t(n), o(n);
        for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
            bool v = erosion;
            for (int d = -rr; d <= rr; ++d) { const int ii = i + d; const char x = (ii >= 0 && ii < nx) ? m[j * nx + ii] : 0;
                if (erosion) { if (!x) { v = false; break; } } else if (x) { v = true; break; } }
            t[j * nx + i] = v;
        }
        for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
            bool v = erosion;
            for (int d = -rr; d <= rr; ++d) { const int jj = j + d; const char x = (jj >= 0 && jj < ny) ? t[jj * nx + i] : 0;
                if (erosion) { if (!x) { v = false; break; } } else if (x) { v = true; break; } }
            o[j * nx + i] = v;
        }
        return o;
    };
    sil = filtre(filtre(sil, 2, true), 2, false);
    // 3) contours : union des segments de ligne (carrés de nœuds), puis débord
    PathsD carres;
    for (int j = 0; j < ny; ++j) {
        int i = 0;
        while (i < nx) {
            if (!sil[j * nx + i]) { ++i; continue; }
            const int a = i; while (i < nx && sil[j * nx + i]) ++i;
            const double x0 = g.x0 + (a - 0.5) * r, x1 = g.x0 + (i - 0.5) * r;
            const double y0 = g.y0 + (j - 0.5) * r, y1 = g.y0 + (j + 0.5) * r;
            carres.push_back(PathD{PointD(x0, y0), PointD(x1, y0), PointD(x1, y1), PointD(x0, y1)});
        }
    }
    PathsD u = Union(carres, FillRule::NonZero, 4);
    // petites taches (< 5 mm²) retirées
    PathsD garde;
    for (const PathD &p : u) if (std::fabs(Area(p)) >= 5.0 || Area(p) < 0) garde.push_back(p);
    u = Union(garde, FillRule::Positive, 4);
    u = SimplifyPaths(u, 0.5 * r);
    if (debord > 1e-6) u = InflatePaths(u, debord, JoinType::Round, EndType::Polygon, 2.0, 4);
    for (const PathD &p : u) {
        Contour2D c; for (const PointD &q : p) c << QPointF(q.x, q.y);
        if (c.size() >= 3) res << c;
    }
    qDebug() << "[U3D] zone relief : fond z=" << zf << "fenetre" << i0 << i1 << j0 << j1 << "contours" << res.size();
    cle = k; cache = res;
    return res;
}


// Remplit la carte dans l'empreinte en PROLONGEANT la surface autour
// (« peau tendue » : équation de Laplace, bords = la pièce juste autour).
// masque[i] = 1 pour les nœuds remplis. La surface n'est jamais baissée.
void remplirExclus(CarteH &g, const PathsD &emp, QVector<char> &masque)
{
    masque = QVector<char>(g.nx * g.ny, 0);
    if (emp.empty()) return;
    const int nx = g.nx, ny = g.ny;
    QVector<int> cel;
    for (const PathD &c : emp) {
        const Rect<double> bb = GetBounds(c);
        const int i0 = qMax(1, int((bb.left - g.x0) / g.res)), i1 = qMin(nx - 2, int((bb.right - g.x0) / g.res) + 1);
        const int j0 = qMax(1, int((bb.top - g.y0) / g.res)), j1 = qMin(ny - 2, int((bb.bottom - g.y0) / g.res) + 1);
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
            const int k = j * nx + i;
            if (masque[k]) continue;
            if (PointInPolygon(PointD(g.x0 + i * g.res, g.y0 + j * g.res), c) == PointInPolygonResult::IsOutside) continue;
            masque[k] = 1; cel << k;
        }
    }
    if (cel.isEmpty()) return;
    const int vois[4] = {1, -1, nx, -nx};
    auto ajouter = [&](int q) {
        const int i = q % nx, j = q / nx;
        if (i < 1 || j < 1 || i > nx - 2 || j > ny - 2 || masque[q]) return false;
        masque[q] = 1; cel << q; return true;
    };
    // bord pris 0,75 mm plus loin : jamais sur l'arête de la cavité
    for (int pas = 0; pas < 3; ++pas) {
        const QVector<int> c0 = cel;
        for (int k : c0) for (int d : vois) if (g.h[k + d] > VIDE_H) ajouter(k + d);   // pas hors de la pièce
    }
    // Par cavité (morceau connexe) : 1) surface du 2e degré ajustée sur la
    // couronne de pièce autour -> la courbure est prolongée (une peau tendue
    // seule reste trop plate : les couches « sautent » au passage) ;
    // 2) peau tendue sur le petit écart restant -> raccord exact au bord.
    QVector<float> f = g.h;
    QVector<int> comp(nx * ny, -1);
    QVector<double> ec(nx * ny, 0.0);
    QVector<char> estCreux(nx * ny, 0);
    int nc = 0;
    for (int k0 : cel) {
        if (comp[k0] >= 0) continue;
        QVector<int> zone{k0}; comp[k0] = nc;
        for (int i = 0; i < zone.size(); ++i)
            for (int d : vois) { const int q = zone[i] + d; if (masque[q] && comp[q] < 0) { comp[q] = nc; zone << q; } }
        // couronne : nœuds de pièce à 1..3 nœuds du morceau
        QSet<int> cour;
        QVector<int> front = zone;
        QSet<int> vu(zone.begin(), zone.end());
        for (int pas = 0; pas < 3; ++pas) {
            QVector<int> nf;
            for (int k : front) for (int d : vois) {
                const int q = k + d;
                if (q < 0 || q >= nx * ny || vu.contains(q)) continue;
                vu.insert(q);
                if (masque[q] || g.h[q] <= VIDE_H) continue;
                cour.insert(q); nf << q;
            }
            front = nf;
        }
        if (!cour.isEmpty()) {                               // pas le bas d'un bord de pièce voisin
            QVector<float> hz; for (int q : cour) hz << g.h[q];
            std::nth_element(hz.begin(), hz.begin() + hz.size() / 2, hz.end());
            const float med = hz[hz.size() / 2];
            for (auto it = cour.begin(); it != cour.end(); ) { if (g.h[*it] < med - 1.0f) it = cour.erase(it); else ++it; }
        }
        if (cour.isEmpty()) { for (int k : zone) masque[k] = 0; ++nc; continue; }
        // moindres carrés z = a + b u + c v + d u² + e uv + f v²  (u, v centrés)
        double cx = 0, cy = 0;
        for (int q : cour) { cx += q % nx; cy += q / nx; }
        cx /= cour.size(); cy /= cour.size();
        const int np = cour.size() >= 3 ? 3 : 1;     // plan : la courbure vient des vrais bords
        double A[6][7] = {};
        for (int q : cour) {
            const double u = (q % nx - cx) * g.res, v = (q / nx - cy) * g.res;
            const double t[6] = {1, u, v, u * u, u * v, v * v};
            for (int r = 0; r < np; ++r) { for (int c2 = 0; c2 < np; ++c2) A[r][c2] += t[r] * t[c2]; A[r][6] += t[r] * g.h[q]; }
        }
        double co[6] = {};
        bool ok = true;
        for (int r = 0; r < np && ok; ++r) {                 // Gauss avec pivot
            int pv = r;
            for (int r2 = r + 1; r2 < np; ++r2) if (std::fabs(A[r2][r]) > std::fabs(A[pv][r])) pv = r2;
            if (std::fabs(A[pv][r]) < 1e-12) { ok = false; break; }
            if (pv != r) for (int c2 = 0; c2 < 7; ++c2) std::swap(A[r][c2], A[pv][c2]);
            for (int r2 = 0; r2 < np; ++r2) if (r2 != r) {
                const double m = A[r2][r] / A[r][r];
                for (int c2 = r; c2 < 7; ++c2) A[r2][c2] -= m * A[r][c2];
            }
        }
        if (ok) for (int r = 0; r < np; ++r) co[r] = A[r][6] / A[r][r];
        else { double sb = 0; for (int q : cour) sb += g.h[q]; co[0] = sb / cour.size(); }
        auto quad = [&](int k) {
            const double u = (k % nx - cx) * g.res, v = (k / nx - cy) * g.res;
            return co[0] + co[1] * u + co[2] * v + co[3] * u * u + co[4] * u * v + co[5] * v * v;
        };
        // Inconnus = vrai creux (vide, ou nettement sous le plan). Tout le reste
        // (y compris la bande autour) garde la VRAIE surface et sert d'appui :
        // la peau part exactement du bord réel -> les couches ne sautent plus.
        QVector<int> creux;
        for (int k : zone) if (g.h[k] <= VIDE_H || g.h[k] < quad(k) - 0.05) creux << k;
        for (int k : creux) estCreux[k] = 1;
        for (int k : creux) ec[k] = 0.0;
        for (int it = 0; it < 20000 && !creux.isEmpty(); ++it) {
            double dmax = 0;
            for (int k : creux) {
                double s2 = 0; int n = 0;
                for (int d : vois) {
                    const int q = k + d;
                    if (estCreux[q]) { s2 += ec[q]; ++n; }
                    else if (g.h[q] > VIDE_H) { s2 += g.h[q] - quad(q); ++n; }
                }
                if (n == 0) continue;
                const double old = ec[k], nv = old + 1.8 * (s2 / n - old);
                dmax = qMax(dmax, std::fabs(nv - old));
                ec[k] = nv;
            }
            if (dmax < 1e-6) break;
        }
        // 2e passe : peau « à courbure continue » (biharmonique), partie de la
        // peau tendue. La peau tendue seule reste sous un dessus bombé (jusqu'à
        // 0,02 mm au milieu d'un trou) : la boule marquait le tour des trous.
        {
            auto val = [&](int q, bool &ok) -> double {
                if (q < 0 || q >= nx * ny) { ok = false; return 0; }
                if (estCreux[q]) return ec[q];
                if (g.h[q] > VIDE_H) return g.h[q] - quad(q);
                ok = false; return 0;
            };
            QVector<char> bih(nx * ny, 0);
            for (int k : creux) {
                bool ok = true;
                const int st[12] = {1, -1, nx, -nx, nx + 1, nx - 1, -nx + 1, -nx - 1, 2, -2, 2 * nx, -2 * nx};
                for (int d : st) { val(k + d, ok); if (!ok) break; }
                bih[k] = ok;
            }
            for (int it = 0; it < 40000; ++it) {
                double dmax = 0;
                for (int k : creux) {
                    if (!bih[k]) continue;
                    bool ok = true;
                    const double s8 = val(k + 1, ok) + val(k - 1, ok) + val(k + nx, ok) + val(k - nx, ok);
                    const double s2 = val(k + nx + 1, ok) + val(k + nx - 1, ok) + val(k - nx + 1, ok) + val(k - nx - 1, ok);
                    const double s1 = val(k + 2, ok) + val(k - 2, ok) + val(k + 2 * nx, ok) + val(k - 2 * nx, ok);
                    if (!ok) continue;
                    const double nv = ec[k] + 1.5 * ((8 * s8 - 2 * s2 - s1) / 20.0 - ec[k]);
                    dmax = qMax(dmax, std::fabs(nv - ec[k]));
                    ec[k] = nv;
                }
                if (dmax < 1e-7) break;
            }
        }
        for (int k : creux) f[k] = float(quad(k) + ec[k]);
        ++nc;
    }
    for (int k : cel) if (masque[k]) g.h[k] = qMax(g.h[k], f[k]);
}

// Partie du bouchon plus haute que z (pour l'ombre d'une couche d'ébauche) :
// courbe de niveau exacte (carrés marchants, interpolée) de la surface
// prolongée, limitée aux nœuds bouchés. Pas de marge : le bouchon recouvre
// déjà la pièce sur 0,75 mm autour de la cavité, il s'y soude tout seul.
PathsD bouchonAuDessus(const CarteH &g, const QVector<char> &masque, double z)
{
    const int nx = g.nx, ny = g.ny;
    const float L = float(z), BAS = -1e9f;
    auto val = [&](int a, int b) { const int k = b * nx + a; return masque[k] ? g.h[k] : BAS; };
    auto dedans = [&](int a, int b) { return val(a, b) > L; };
    auto pt = [&](qint64 e) -> PointD {
        const bool vert = e & 1; const qint64 n = e >> 1;
        const int a = int(n % nx), b = int(n / nx);
        const int a2 = vert ? a : a + 1, b2 = vert ? b + 1 : b;
        const float v1 = val(a, b), v2 = val(a2, b2);
        double t = (std::fabs(v2 - v1) > 1e-9f) ? (L - v1) / double(v2 - v1) : 0.5;
        t = qBound(0.0, t, 1.0);
        return PointD(g.x0 + (a + (a2 - a) * t) * g.res, g.y0 + (b + (b2 - b) * t) * g.res);
    };
    QHash<qint64, qint64> suivant;
    bool rien = true;
    for (int b = 0; b + 1 < ny; ++b) for (int a = 0; a + 1 < nx; ++a) {
        const int k = b * nx + a;
        if (!masque[k] && !masque[k + 1] && !masque[k + nx] && !masque[k + nx + 1]) continue;
        const int cas = (dedans(a, b) ? 1 : 0) | (dedans(a + 1, b) ? 2 : 0)
                      | (dedans(a + 1, b + 1) ? 4 : 0) | (dedans(a, b + 1) ? 8 : 0);
        if (cas == 0 || cas == 15) { if (cas == 15) rien = false; continue; }
        rien = false;
        const qint64 B = 2 * (qint64(b) * nx + a), Tt = 2 * (qint64(b + 1) * nx + a);
        const qint64 Lf = 2 * (qint64(b) * nx + a) + 1, R = 2 * (qint64(b) * nx + a + 1) + 1;
        auto seg = [&](qint64 de, qint64 vers) { suivant.insert(de, vers); };
        switch (cas) {
        case 1: seg(B, Lf); break;   case 2: seg(R, B); break;
        case 3: seg(R, Lf); break;   case 4: seg(Tt, R); break;
        case 5: seg(B, R); seg(Tt, Lf); break;
        case 6: seg(Tt, B); break;   case 7: seg(Tt, Lf); break;
        case 8: seg(Lf, Tt); break;  case 9: seg(B, Tt); break;
        case 10: seg(Lf, B); seg(R, Tt); break;
        case 11: seg(R, Tt); break;  case 12: seg(Lf, R); break;
        case 13: seg(B, R); break;   case 14: seg(Lf, B); break;
        }
    }
    if (rien) return {};
    PathsD boucles;
    while (!suivant.isEmpty()) {
        const qint64 depart = suivant.begin().key();
        PathD boucle;
        qint64 e = depart;
        for (int garde = 0; garde < 10000000; ++garde) {
            auto it = suivant.find(e);
            if (it == suivant.end()) break;
            boucle.push_back(pt(e));
            const qint64 n = it.value();
            suivant.erase(it);
            e = n;
            if (e == depart) break;
        }
        if (boucle.size() >= 3) boucles.push_back(SimplifyPath(boucle, 0.005, true));
    }
    return Union(boucles, FillRule::EvenOdd, 4);
}


// ═══════════════════════════════════════════════════════════════
//  MATIÈRE RESTANTE — carte des hauteurs du brut (repère PIÈCE)
//  Construite en rejouant le G-code des opérations précédentes
//  (blocs d'avant + opérations d'avant du même bloc) sur TOUT le brut :
//  là où une opération ne passe pas (talon, zone non choisie, cavité
//  exclue, endroit trop étroit pour la fraise), la matière RESTE.
//  Sert à : n'ébaucher que là où il reste de la matière, choisir des
//  entrées dans le vide, et ne jamais descendre en rapide / glisser
//  dans de la matière laissée (ébauche ET finition).
//  (G41/G42 : chemin programmé pris comme centre outil -> on suppose un
//   peu plus de matière qu'en vrai, jamais moins.)
// ═══════════════════════════════════════════════════════════════
struct Matiere {
    double x0 = 0, y0 = 0, g = 0.25, zHaut = 0, zBas = -1e30;
    int nx = 0, ny = 0;
    bool modifiee = false;                  // au moins un coup d'outil a enlevé de la matière
    // état du « lecteur » de G-code (gardé d'un appel à l'autre)
    double sx = 0, sy = 0, sz = 1e3; int smode = 0; bool sinc = false; Forme sF; bool aOutil = false;
    QVector<float> h;
    struct Disque { QVector<int> di, dj; QVector<float> s; int kr = 0; };
    QHash<qint64, Disque> disques;
    // cache « hauteur de contact » d'un outil (clé outil -> carte)
    QHash<qint64, QVector<float>> contact;

    bool ok() const { return nx > 0 && ny > 0; }
    void init(double xa, double ya, double xb, double yb, double zt, double zb) {
        zBas = zb;
        const double aire = qMax(1.0, (xb - xa) * (yb - ya));
        g = qMax(0.25, std::sqrt(aire / 3.0e6));
        x0 = xa; y0 = ya; zHaut = zt;
        nx = qMax(1, int(std::ceil((xb - xa) / g))); ny = qMax(1, int(std::ceil((yb - ya) / g)));
        h = QVector<float>(nx * ny, float(zt));
        contact.clear();
    }
    double cx(int i) const { return x0 + (i + 0.5) * g; }
    double cy(int j) const { return y0 + (j + 0.5) * g; }
    const Disque &disque(const Forme &f) {
        const double R = f.R;
        const qint64 cle = f.cle();
        auto it = disques.find(cle);
        if (it != disques.end()) return it.value();
        Disque d; d.kr = int(R / g) + 1;
        for (int dj = -d.kr; dj <= d.kr; ++dj) for (int di = -d.kr; di <= d.kr; ++di) {
            const double dd = std::hypot(di * g, dj * g);
            if (dd > R + 1e-9) continue;
            d.di << di; d.dj << dj;
            d.s << float(f.dz(dd));
        }
        return disques.insert(cle, d).value();
    }
    // outil (pointe en z) posé en (x, y) : la matière sous lui descend à z + forme
    void tamponner(double x, double y, double z, const Disque &d) {
        if (z >= zHaut) return;
        const int i0 = int(std::floor((x - x0) / g)), j0 = int(std::floor((y - y0) / g));
        if (i0 + d.kr < 0 || j0 + d.kr < 0 || i0 - d.kr >= nx || j0 - d.kr >= ny) return;
        for (int k = 0; k < d.di.size(); ++k) {
            const int i = i0 + d.di[k], j = j0 + d.dj[k];
            if (i < 0 || j < 0 || i >= nx || j >= ny) continue;
            float &v = h[j * nx + i];
            const float zz = float(z) + d.s[k];
            if (zz < v) { if (v - zz > 0.01f && v > float(zBas) + 0.01f) modifiee = true; v = zz; }
        }
    }
    void segment(double xa, double ya, double za, double xb, double yb, double zb, const Disque &d, double R) {
        if (za >= zHaut && zb >= zHaut) return;
        const double L = std::hypot(xb - xa, yb - ya);
        const double pas = qBound(0.25, R / 8.0, 1.0);
        const int n = qMax(1, int(std::ceil(L / pas)));
        for (int k = 1; k <= n; ++k) {
            const double t = double(k) / n;
            tamponner(xa + (xb - xa) * t, ya + (yb - ya) * t, za + (zb - za) * t, d);
        }
    }
    // Rejoue des lignes de G-code (repère pièce)
    void simuler(const QVector<GCodeLine> &lignes) {
        if (!ok()) return;
        static const QRegularExpression reMot("([A-Z])\\s*([-+]?\\d*\\.?\\d+)");
        double x = sx, y = sy, z = sz; int mode = smode; bool inc = sinc;
        int T = 0; Forme F = sF; double R = F.R;
        const Disque *dq = (aOutil && R > 0) ? &disque(F) : nullptr;
        QHash<int, Forme> outils;
        const int nLignes = int(lignes.size());
        const bool suivi = nLignes > 20000;            // gros programme d'avant : on montre l'avancement
        int iLigne = 0;
        for (const GCodeLine &l : lignes) {
            if (suivi && (++iLigne % 4000) == 0) {
                Progression::phase = 4; Progression::nbEtapes = nLignes; Progression::etape = iLigne;
                if (Progression::annuler) break;
            }
            QString c = l.code;
            const int p = c.indexOf('(');
            if (p >= 0) c.truncate(p);
            c = c.trimmed().toUpper();
            if (c.isEmpty()) continue;
            if (c.contains("G53")) { z = 1e3; continue; }           // dégagement machine : en haut
            double nxv = x, nyv = y, nzv = z, I = 0, J = 0; bool aXYZ = false, aCycle = false; int nT = -1; bool m6 = false;
            auto it = reMot.globalMatch(c);
            while (it.hasNext()) {
                const auto m = it.next();
                const QChar w = m.captured(1)[0];
                const double v = m.captured(2).toDouble();
                if (w == 'G') {
                    const int gv = int(std::lround(v));
                    if (gv >= 0 && gv <= 3) mode = gv;
                    else if (gv == 80) mode = 0;
                    else if (gv >= 81 && gv <= 89) { mode = gv; aCycle = true; }
                    else if (gv == 90) inc = false;
                    else if (gv == 91) inc = true;
                } else if (w == 'X') { nxv = inc ? x + v : v; aXYZ = true; }
                else if (w == 'Y') { nyv = inc ? y + v : v; aXYZ = true; }
                else if (w == 'Z') { nzv = inc ? z + v : v; aXYZ = true; }
                else if (w == 'I') I = v;
                else if (w == 'J') J = v;
                else if (w == 'T') nT = int(v);
                else if (w == 'M' && int(std::lround(v)) == 6) m6 = true;
            }
            if (nT > 0 && (m6 || nT != T)) {
                if (!outils.contains(nT)) outils.insert(nT, lireOutil(QString::number(nT)).f);
                T = nT; F = outils[nT]; R = F.R;
                dq = (R > 0) ? &disque(F) : nullptr;
                aOutil = true;
            }
            if (!aXYZ) continue;
            if (dq && (mode == 1)) segment(x, y, z, nxv, nyv, nzv, *dq, R);
            else if (dq && (mode == 2 || mode == 3)) {
                const double ccx = x + I, ccy = y + J, rr = std::hypot(x - ccx, y - ccy);
                double a0 = std::atan2(y - ccy, x - ccx), a1 = std::atan2(nyv - ccy, nxv - ccx);
                double da = a1 - a0;
                if (mode == 2) { while (da >= -1e-9) da -= 2 * M_PI; } else { while (da <= 1e-9) da += 2 * M_PI; }
                const int n = qMax(2, int(std::ceil(std::fabs(da) * rr / qBound(0.25, R / 8.0, 1.0))));
                double px = x, py = y, pz = z;
                for (int k = 1; k <= n; ++k) {
                    const double t = double(k) / n, a = a0 + da * t;
                    const double qx = (k == n) ? nxv : ccx + rr * std::cos(a), qy = (k == n) ? nyv : ccy + rr * std::sin(a);
                    const double qz = z + (nzv - z) * t;
                    segment(px, py, pz, qx, qy, qz, *dq, R);
                    px = qx; py = qy; pz = qz;
                }
            } else if (dq && mode >= 81 && mode <= 89 && (aCycle || aXYZ)) {
                tamponner(nxv, nyv, nzv, *dq);                       // perçage : trou à la cote Z du cycle
                x = nxv; y = nyv;                                   // Z du cycle = fond, pas la position
                continue;
            }
            x = nxv; y = nyv; z = nzv;
        }
        sx = x; sy = y; sz = z; smode = mode; sinc = inc; sF = F;
        contact.clear();                    // la matière a pu changer
    }
    // Plus haute matière dans un disque (repère pièce) ; -1e30 si rien
    double hMax(double x, double y, double rayon) const {
        if (!ok()) return -1e30;
        const int kr = int(rayon / g) + 1;
        const int i0 = int(std::floor((x - x0) / g)), j0 = int(std::floor((y - y0) / g));
        double m = -1e30;
        for (int j = qMax(0, j0 - kr); j <= qMin(ny - 1, j0 + kr); ++j)
            for (int i = qMax(0, i0 - kr); i <= qMin(nx - 1, i0 + kr); ++i) {
                if (std::hypot(cx(i) - x, cy(j) - y) > rayon + 0.5 * g) continue;
                if (h[j * nx + i] <= zBas + 1e-3) continue;                 // brut traversé : plus rien
                m = qMax(m, double(h[j * nx + i]));
            }
        return m;
    }
    // Plus basse pointe d'outil sans toucher la matière en (x, y) ; -1e30 si rien
    double hContact(double x, double y, const Forme &F) {
        const double R = F.R;
        if (!ok() || R <= 0) return -1e30;
        const int i0 = int(std::floor((x - x0) / g)), j0 = int(std::floor((y - y0) / g));
        const int kr = int(R / g) + 1;
        if (i0 + kr < 0 || j0 + kr < 0 || i0 - kr >= nx || j0 - kr >= ny) return -1e30;
        const qint64 cle = F.cle();
        QVector<float> &c = contact[cle];
        if (c.isEmpty()) c = QVector<float>(nx * ny, std::numeric_limits<float>::quiet_NaN());
        const int ii = qBound(0, i0, nx - 1), jj = qBound(0, j0, ny - 1);
        const bool dedans = (i0 >= 0 && j0 >= 0 && i0 < nx && j0 < ny);
        if (dedans && !std::isnan(c[jj * nx + ii])) return c[jj * nx + ii];
        const Disque &d = disque(F.agrandie(0.5 * g));
        double m = -1e30;
        for (int k = 0; k < d.di.size(); ++k) {
            const int i = i0 + d.di[k], j = j0 + d.dj[k];
            if (i < 0 || j < 0 || i >= nx || j >= ny) continue;
            if (h[j * nx + i] <= zBas + 1e-3) continue;
            m = qMax(m, double(h[j * nx + i] - d.s[k]));
        }
        if (dedans) c[jj * nx + ii] = float(m);
        return m;
    }
    // Matière plus haute que z (+ tolérance) : contours (repère pièce)
    PathsD auDessus(double z, double tol = 0.05) const {
        PathsD cases;
        if (!ok()) return cases;
        z = qMax(z, zBas);                  // sous le brut : rien
        for (int j = 0; j < ny; ++j) {
            int d = -1;
            for (int i = 0; i <= nx; ++i) {
                const bool v = (i < nx) && h[j * nx + i] > z + tol;
                if (v && d < 0) d = i;
                if (!v && d >= 0) {
                    const double xa = x0 + d * g, xb = x0 + i * g, ya = y0 + j * g, yb = ya + g;
                    cases.push_back(PathD{PointD(xa, ya), PointD(xb, ya), PointD(xb, yb), PointD(xa, yb)});
                    d = -1;
                }
            }
        }
        PathsD u = Union(cases, FillRule::NonZero, 3);
        PathsD r;
        for (const PathD &p : u) if (std::fabs(Area(p)) > 4 * g * g) r.push_back(p);
        return r;
    }
};

} // namespace

// ═══════════════════════════════════════════════════════════════
void Orientation3D::appliquer(CadDocument &doc) const
{
    if (identite()) return;
    auto tourne = [this](float *v) {
        const QVector3D q = versMachine(QVector3D(v[0], v[1], v[2]));
        v[0] = q.x(); v[1] = q.y(); v[2] = q.z();
    };
    for (int i = 0; i + 5 < doc.mesh.size(); i += 6) { tourne(doc.mesh.data() + i); tourne(doc.mesh.data() + i + 3); }
    for (int i = 0; i + 2 < doc.edges3d.size(); i += 3) tourne(doc.edges3d.data() + i);
    for (int i = 0; i + 2 < doc.centres3d.size(); i += 3) tourne(doc.centres3d.data() + i);
    // un quart de tour peut inverser l'ordre des sommets : on garde les
    // normales (déjà tournées), l'ordre n'est pas utilisé par les calculs
    for (int k = 0; k < 3; ++k) { doc.bbMin[k] = 1e30f; doc.bbMax[k] = -1e30f; }
    for (int i = 0; i + 5 < doc.mesh.size(); i += 6)
        for (int k = 0; k < 3; ++k) { doc.bbMin[k] = qMin(doc.bbMin[k], doc.mesh[i + k]); doc.bbMax[k] = qMax(doc.bbMax[k], doc.mesh[i + k]); }
}

// ═══════════════════════════════════════════════════════════════
void Usinage3DGenerator::origineEtBrut(const QJsonObject &d, const double pMin[3], const double pMax[3],
                                       double o[3], double bMin[3], double bMax[3])
{
    if (d["brutMode"].toInt(0) == 0) {
        const double sx = d["brutSx"].toDouble(5.0), sy = d["brutSy"].toDouble(5.0);
        bMin[0] = pMin[0] - sx; bMax[0] = pMax[0] + sx;
        bMin[1] = pMin[1] - sy; bMax[1] = pMax[1] + sy;
        bMin[2] = pMin[2] - d["brutZm"].toDouble(3.0); bMax[2] = pMax[2] + d["brutZp"].toDouble(1.0);
    } else {
        const double cx = (pMin[0] + pMax[0]) / 2, cy = (pMin[1] + pMax[1]) / 2;
        const double L = d["brutL"].toDouble(220.0), W = d["brutW"].toDouble(70.0), H = d["brutH"].toDouble(15.0);
        bMin[0] = cx - L / 2; bMax[0] = cx + L / 2; bMin[1] = cy - W / 2; bMax[1] = cy + W / 2;
        if (d["brutZal"].toInt(0) == 1) { bMin[2] = pMin[2]; bMax[2] = bMin[2] + H; }   // pièce en bas du brut
        else { bMax[2] = pMax[2] + d["brutZp"].toDouble(1.0); bMin[2] = bMax[2] - H; }  // en haut (+ surép.)
    }
    // Méthode « point choisi en 3D » : chaque axe a sa référence
    //  valeur (point cliqué : sommet, centre de rayon, face), bmin/bmax
    //  (faces du brut), pmin/pmax (faces de la pièce), pmil/bmil (milieux)
    if (d["origMode"].toInt(0) == 1) {
        const QJsonArray pt = d["origPoint"].toArray(), rf = d["origRef3"].toArray();
        for (int k = 0; k < 3; ++k) {
            const QString tag = rf.size() == 3 ? rf[k].toString() : QString("valeur");
            if      (tag == "bmin") o[k] = bMin[k];
            else if (tag == "bmax") o[k] = bMax[k];
            else if (tag == "pmin") o[k] = pMin[k];
            else if (tag == "pmax") o[k] = pMax[k];
            else if (tag == "pmil") o[k] = (pMin[k] + pMax[k]) / 2;
            else if (tag == "bmil") o[k] = (bMin[k] + bMax[k]) / 2;
            else o[k] = pt.size() == 3 ? pt[k].toDouble() : (k == 2 ? bMax[2] : (bMin[k] + bMax[k]) / 2);
        }
        return;
    }
    const int pos = d["origPos"].toInt(7);
    const bool refBrut = d["origRef"].toInt(0) == 0;
    const double *rMin = refBrut ? bMin : pMin, *rMax = refBrut ? bMax : pMax;
    const int colX = (pos - 1) % 3, rowY = (pos - 1) / 3;
    o[0] = rMin[0] + colX * 0.5 * (rMax[0] - rMin[0]);
    o[1] = rMin[1] + rowY * 0.5 * (rMax[1] - rMin[1]);
    const int oz = d["origZ"].toInt(0);
    o[2] = oz == 0 ? bMax[2] : (oz == 1 ? pMax[2] : pMin[2]);
}

// ═══════════════════════════════════════════════════════════════
//  Plan d'ébauche : niveaux + ombre + zone à vider
// ═══════════════════════════════════════════════════════════════
Usinage3DPlan Usinage3DGenerator::plan(const QJsonObject &d, const CadDocument &doc, double rayonEb)
{
    Usinage3DPlan pl;
    if (doc.mesh.isEmpty()) { pl.erreur = "modele 3D vide ou introuvable"; return pl; }
    // Origine + brut recalculés depuis l'encombrement réel de la pièce
    {
        const double pMin[3] = {doc.bbMin[0], doc.bbMin[1], doc.bbMin[2]};
        const double pMax[3] = {doc.bbMax[0], doc.bbMax[1], doc.bbMax[2]};
        origineEtBrut(d, pMin, pMax, pl.origine, pl.brutMin, pl.brutMax);
    }

    double zBas = d["zBasModele"].toDouble(0.0);
    const bool zone = !d["contoursZone"].toArray().isEmpty() || !d["facesZone"].toArray().isEmpty();
    if (!zone && std::fabs(zBas) < 1e-9) zBas = doc.bbMin[2];      // défaut : dessous de la pièce
    pl.zFin = zBas - d["decoupeSous"].toDouble(0.5);
    const double zHaut = pl.brutMax[2];
    const double passe = qMax(0.05, d["passeEb"].toDouble(2.0));
    const double sFond = d["surepFond"].toDouble(0.2);
    const double sLat  = d["surepLat"].toDouble(0.3);

    // Fonds plats : faces B-rep dont toutes les normales sont vers +Z
    QMap<int, bool> plane; QMap<int, double> zs; QMap<int, int> nb; QMap<int, double> aireF;
    for (int t = 0; t < doc.meshFace.size() && (t + 1) * 18 <= doc.mesh.size(); ++t) {
        const int f = doc.meshFace[t];
        const float *p = doc.mesh.constData() + t * 18;
        bool ok = plane.value(f, true);
        for (int k = 0; k < 3; ++k) { if (p[k * 6 + 5] < 0.999f) ok = false; zs[f] += p[k * 6 + 2]; nb[f] += 1; }
        aireF[f] += 0.5 * std::fabs((p[6] - p[0]) * (p[13] - p[1]) - (p[12] - p[0]) * (p[7] - p[1]));
        plane[f] = ok;
    }
    // Surfaçage : s'il y a du brut au-dessus de la pièce, on descend
    // jusqu'au dessus de la pièce + surép. de fond (niveau « surfaçage »),
    // puis les couches continuent au pas de passe à partir de là.
    QVector<QPair<double, bool>> niv;
    const double zSurf = doc.bbMax[2] + sFond;
    double zDep = zHaut;
    if (zHaut > zSurf + 1e-3) {
        for (double z = zHaut - passe; z > zSurf + 1e-6; z -= passe) niv << qMakePair(z, false);
        niv << qMakePair(zSurf, false);
        zDep = zSurf;
    }
    for (double z = zDep - passe; z > pl.zFin + 1e-6; z -= passe) niv << qMakePair(z, false);
    niv << qMakePair(pl.zFin, false);
    for (auto it = plane.cbegin(); it != plane.cend(); ++it) {
        if (!it.value() || aireF[it.key()] < 1.0) continue;
        const double zf = zs[it.key()] / nb[it.key()] + sFond;
        if (zf >= zHaut - 1e-6 || zf <= pl.zFin + 1e-6) continue;
        bool deja = false;
        for (const auto &n : niv) if (n.second && std::fabs(n.first - zf) < 1e-3) deja = true;
        if (deja) continue;
        for (int k = niv.size() - 1; k >= 0; --k)
            if (!niv[k].second && std::fabs(niv[k].first - zf) < 0.3 && k != niv.size() - 1) niv.remove(k);
        niv << qMakePair(zf, true);
    }
    std::sort(niv.begin(), niv.end(), [](const auto &a, const auto &b){ return a.first > b.first; });
    // Surépaisseur de FOND sur les surfaces courbes : la couche z est découpée
    // à z - sFond (ombre de la pièce relevée de sFond). Avant, sFond ne valait
    // que sur les fonds plats : sur un relief l'ébauche descendait au ras de la
    // surface entre deux couches. (fonds plats : niveau déjà = face + sFond)
    {
        QVector<int> ordre(niv.size());
        for (int k = 0; k < niv.size(); ++k) ordre[k] = k;
        auto zDec = [&](int k) { return niv[k].second ? niv[k].first : niv[k].first - sFond; };
        std::stable_sort(ordre.begin(), ordre.end(), [&](int a, int b) { return zDec(a) > zDec(b); });
        QVector<QPair<double, bool>> nivC;
        for (int k : ordre) nivC << qMakePair(zDec(k), niv[k].second);
        const QVector<Couche3D> cc = Decoupe3D::couchesAuxNiveaux(doc.mesh, nivC);
        pl.couches = QVector<Couche3D>(niv.size());
        for (int i = 0; i < ordre.size() && i < cc.size(); ++i) {
            pl.couches[ordre[i]] = cc[i];
            pl.couches[ordre[i]].z = niv[ordre[i]].first;
        }
    }
    // cavités exclues : bouchées par la surface prolongée (peau tendue) ->
    // l'ébauche ne tourne plus autour, à aucune hauteur
    {
        const PathsD emp = empreinteExclue(doc, d["facesExclues"].toArray());
        if (!emp.empty()) {
            CarteH g = carteHauteurs(doc, 0.25, 2.0);
            QVector<char> masque;
            remplirExclus(g, emp, masque);
            for (Couche3D &c : pl.couches) {
                const PathsD b = bouchonAuDessus(g, masque, c.z);
                if (b.empty()) continue;
                const PathsD u = Union(versClip(c.ombre), b, FillRule::NonZero, 4);
                Contours2D o;
                for (const PathD &p : u) { Contour2D cc; for (const PointD &q : p) cc << QPointF(q.x, q.y); o << cc; }
                c.ombre = o;
            }
        }
    }

    // Limite : le brut, ou la zone choisie agrandie (dans le brut)
    const Contours2D brut{ Contour2D{ QPointF(pl.brutMin[0], pl.brutMin[1]), QPointF(pl.brutMax[0], pl.brutMin[1]),
                                      QPointF(pl.brutMax[0], pl.brutMax[1]), QPointF(pl.brutMin[0], pl.brutMax[1]) } };
    pl.limite = brut;
    // Zone choisie = contours cliqués + empreinte des faces vertes. Avant, les
    // faces vertes n'étaient pas prises : tout le brut était usiné.
    const QJsonArray cz = d["contoursZone"].toArray();
    {
        Contours2D z2;
        for (const QJsonValue &ct : cz) {
            Contour2D c;
            for (const QJsonValue &p : ct.toArray()) c << QPointF(p.toArray()[0].toDouble(), p.toArray()[1].toDouble());
            if (c.size() >= 3) z2 << c;
        }
        for (const PathD &p : empreinteExclue(doc, d["facesZone"].toArray())) {
            Contour2D c;
            for (const PointD &q : p) c << QPointF(q.x, q.y);
            if (c.size() >= 3) z2 << c;
        }
        {
            const QString za = typeZoneAuto(d);
            const double deb = d["debordRelief"].toDouble(1.0);
            if (za == QLatin1String("relief")) z2 << zoneRelief(doc, deb);
            else if (za == QLatin1String("nonplanes")) z2 << zonePlats(doc, false, deb);
            else if (za == QLatin1String("planes")) z2 << zonePlats(doc, true, deb);
        }
        if (!z2.isEmpty()) {
            PathsD u = Union(versClip(z2), FillRule::NonZero, 4);
            Contours2D zu;
            for (const PathD &p : u) { Contour2D c; for (const PointD &q : p) c << QPointF(q.x, q.y); if (c.size() >= 3) zu << c; }
            pl.zone = zu;
            pl.limite = Decoupe3D::intersection(brut, Decoupe3D::decaler(zu, 2.0 * rayonEb + sLat + 1.0));
        }
    }
    for (Couche3D &c : pl.couches) c.aVider = Decoupe3D::zoneAVider(pl.limite, c.ombre, sLat);
    return pl;
}

// ═══════════════════════════════════════════════════════════════
Usinage3DGenerator::Usinage3DGenerator(const QJsonObject &d, double approche, double sautBride)
    : m_d(d), m_approche(approche), m_sautBride(sautBride) {}

namespace {

// Enveloppe convexe (chaîne monotone)
Contour2D enveloppe(QVector<QPointF> p)
{
    std::sort(p.begin(), p.end(), [](const QPointF &a, const QPointF &b){
        return a.x() < b.x() || (a.x() == b.x() && a.y() < b.y()); });
    if (p.size() < 3) return p;
    auto cr = [](const QPointF &o, const QPointF &a, const QPointF &b){
        return (a.x() - o.x()) * (b.y() - o.y()) - (a.y() - o.y()) * (b.x() - o.x()); };
    QVector<QPointF> h(2 * p.size());
    int k = 0;
    for (int i = 0; i < p.size(); ++i) { while (k >= 2 && cr(h[k - 2], h[k - 1], p[i]) <= 0) --k; h[k++] = p[i]; }
    for (int i = p.size() - 2, t = k + 1; i >= 0; --i) { while (k >= t && cr(h[k - 2], h[k - 1], p[i]) <= 0) --k; h[k++] = p[i]; }
    h.resize(k - 1);
    return h;
}

// Dessin d'une couche : UN contour extérieur (les trous sont ignorés,
// la matière y reste). Plusieurs morceaux -> on les relie (fermeture
// du Ø outil), sinon enveloppe : on laisse plus de matière, jamais moins.
// Ce qu'une série de passes (chemins du centre outil) laisse de « zone »
// sans l'avoir touché (rayon R) : bandes oubliées entre les anneaux.
PathsD nonCouvert(const PathsD &zone, const PathsD &trajets, double R)
{
    if (trajets.empty()) return zone;
    const PathsD bande = InflatePaths(trajets, qMax(0.05, R - 0.05), JoinType::Round, EndType::Joined, 2.0, 3);
    PathsD res;
    for (const PathD &p : Difference(zone, bande, FillRule::NonZero, 3))
        if (std::fabs(Area(p)) > 0.02) res.push_back(p);
    return res;
}

// Morceaux de matière d'une couche (extérieurs, reliés si l'outil ne passe pas entre)
PathsD morceauxCouche(const Contours2D &ombre, double rOutil)
{
    PathsD ext;
    for (const PathD &p : versClip(ombre)) {
        double a = 0;
        for (size_t i = 0, n = p.size(); i < n; ++i) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
        if (a > 0) ext.push_back(p);                       // extérieurs (CCW)
    }
    if (ext.empty()) return {};
    if (ext.size() > 1) {
        const double g = rOutil + 0.5;
        PathsD f = InflatePaths(InflatePaths(ext, g, JoinType::Round, EndType::Polygon, 2.0, 4),
                                -g, JoinType::Round, EndType::Polygon, 2.0, 4);
        PathsD fe;
        for (const PathD &p : f) {
            double a = 0;
            for (size_t i = 0, n = p.size(); i < n; ++i) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y;
            if (a > 0) fe.push_back(p);
        }
        ext = fe;
    }
    return ext;
}

// Ombre complète d'une couche (extérieurs ET trous) pour l'ébauche : un trou
// de l'ombre, c'est une poche à vider à ce Z (relief, fond entre deux bossages).
// Les passages plus étroits que l'outil (+0,5 mm) sont refermés : il n'y entre pas.
PathsD sectionCouche(const Contours2D &ombre, double rOutil)
{
    PathsD tous = versClip(ombre);
    if (tous.empty()) return {};
    tous = Union(tous, FillRule::NonZero, 4);
    const double g = rOutil + 0.5;
    PathsD f = InflatePaths(InflatePaths(tous, g, JoinType::Round, EndType::Polygon, 2.0, 4),
                            -g, JoinType::Round, EndType::Polygon, 2.0, 4);
    return f;
}

Contour2D dessinCouche(const Contours2D &ombre, double rOutil)
{
    const PathsD ext = morceauxCouche(ombre, rOutil);
    if (ext.empty()) return {};
    Contour2D r;
    if (ext.size() == 1) {
        for (const PointD &q : SimplifyPath(ext[0], 0.01, true)) r << QPointF(q.x, q.y);
    } else {
        QVector<QPointF> tous;
        for (const PathD &p : ext) for (const PointD &q : p) tous << QPointF(q.x, q.y);
        r = enveloppe(tous);
    }
    return r;
}

// Garder les mouvements d'un cycle Contour (l'outil est appelé une
// seule fois pour tout le bloc : pas de T M6 / S / M5 / M9 à chaque couche)
void ajouterMouvements(QVector<GCodeLine> &out, const QVector<GCodeLine> &cyc, double decalZ = 0.0)
{
    // Le cycle Contour travaille sous Z0 : il est calculé avec Z0 = dessus
    // du brut, puis tous les Z sont décalés de « decalZ » (repère pièce).
    static const QRegularExpression reZ("Z(-?\\d+(?:\\.\\d*)?)");
    for (GCodeLine l : cyc) {
        if (std::fabs(decalZ) > 1e-9 && !l.code.startsWith("(")) {
            QString code; int pos = 0;
            auto it = reZ.globalMatch(l.code);
            while (it.hasNext()) {
                const auto m = it.next();
                code += l.code.mid(pos, m.capturedStart() - pos);
                code += "Z" + QString::number(m.captured(1).toDouble() + decalZ, 'f', 3);
                pos = m.capturedEnd();
            }
            code += l.code.mid(pos);
            l.code = code;
        }
        const QString c = l.code.trimmed();
        if (l.type == GCodeLine::ToolCall || l.type == GCodeLine::Spindle || l.type == GCodeLine::MFunction) continue;
        if (c.startsWith("G4 P") || c.startsWith("( Appel outil")) continue;
        if (l.type == GCodeLine::Blank) continue;
        out << l;
    }
}

} // namespace

// Mémoire du résultat : le G-code du bloc est gardé sur disque ; s'il n'a
// rien de changé (bloc, fichier STEP, outils), il est repris tel quel.
static const char *U3D_VERSION = "u3d-86";   // 86 : ebauche, la fraise sort du brut de 1 mm ; 85 : ebauche, plus de cordon au bord des couches (matiere fine jugee vide) ;   // (84 : zones auto parties planes / non planes, sans changer le cache) 83 : fraises coniques (chanfrein) et toriques en finition ; 82 : reprise de la matiere restante ; 81 : zone « contour du relief » ; 80 : liaisons d ebauche au-dessus de la piece ; 79 : degrossissage par 1 mm ; 78 : degrossissage sur le chemin de finition ; 77 : ebauche, cou de l outil ; 76 : tours d ebauche de proche en proche ; 75 : surep. de fond sur surfaces courbes ; 74 : ebauche, seuls les tours utiles (carte de la matiere) ; 73 : ebauche dans les trous de l ombre (poches) ; 72 : STL faces dessus/dessous/flancs ; 71 : finition sans entaille sur parois raides (grille fine, outil grossi), cou et queue de l outil ; 70 : escargot en dessin (contour exact), rayons concentriques, remplissage des pointes ; 68 : écart constant, remplissage des coutures ; 67 : écart constant bord lissé, hypoténuse sur parois du mixte ; 66 : écart constant, entrées en rampe ; 65 : finition à écart constant (distance le long de la surface) ;   // 56 : matière restante (opérations précédentes, talon) ;   // 55 : escargot depuis la zone utile, approche, rampe au centre ;   // 53 : surfaçage escargot en avalant (horaire) ; 52 : ébauche par couches fraise dehors (RR + trigo) ; 51 : escargot, morceaux < 1 mm ignorés ; 44 : surfacage, jamais de G0 sous le dessus du brut

bool Usinage3DGenerator::carteMatiere(const QVector<GCodeLine> &avant, double xa, double ya, double xb, double yb,
                                      double zt, double zb, QVector<float> &h, double &x0, double &y0, double &g, int &nx, int &ny)
{
    if (avant.isEmpty() || xb <= xa || yb <= ya) return false;
    Matiere M;
    M.init(xa, ya, xb, yb, zt, zb);
    M.simuler(avant);
    if (!M.ok() || !M.modifiee) return false;
    h = M.h; x0 = M.x0; y0 = M.y0; g = M.g; nx = M.nx; ny = M.ny;
    return true;
}

// ── Opérations du bloc ─────────────────────────────────────────
QString Usinage3DGenerator::nomCycle(const QString &t)
{
    if (t == "ebauche")  return QString::fromUtf8("Ébauche par couches");
    if (t == "zconst")   return QString::fromUtf8("Finition Z constant");
    if (t == "balayage") return QString::fromUtf8("Finition balayage");
    if (t == "zbal")     return QString::fromUtf8("Finition Z constant puis balayage");
    if (t == "mixte")    return QString::fromUtf8("Finition mixte");
    if (t == "contour")  return QString::fromUtf8("Contournage");
    return t;
}

QString Usinage3DGenerator::nomBloc(const QJsonObject &op)
{
    const QString t = op.value(QStringLiteral("type")).toString();
    if (t == QLatin1String("ebauche"))  return QString::fromUtf8("Ébauche 3D");
    if (t == QLatin1String("contour"))  return QString::fromUtf8("Contournage 3D");
    if (t == QLatin1String("zconst"))   return QString::fromUtf8("Finition Z constant");
    if (t == QLatin1String("mixte"))    return QString::fromUtf8("Finition mixte");
    if (t == QLatin1String("zbal"))     return QString::fromUtf8("Finition Z const. + balayage");
    if (t == QLatin1String("balayage"))
    {
        const int m = op.value(QStringLiteral("motifBal")).toInt(0);
        return m == 1 ? QString::fromUtf8("Finition escargot") : m == 2 ? QString::fromUtf8("Finition écart constant")
                                                                        : QString::fromUtf8("Finition balayage");
    }
    return QString::fromUtf8("Usinage 3D");
}

QJsonArray Usinage3DGenerator::operations(const QJsonObject &d)
{
    if (d.contains(QStringLiteral("operations"))) return d.value(QStringLiteral("operations")).toArray();
    // Ancien bloc : modeUsin 0 éb+fin, 1 éb, 2 fin ; une seule zone pour les deux
    const QStringList clesZone = {QStringLiteral("facesZone"), QStringLiteral("contoursZone"),
                                  QStringLiteral("zBasModele"), QStringLiteral("zBas")};
    QJsonObject eb, fi;
    eb.insert(QStringLiteral("type"), QStringLiteral("ebauche"));
    eb.insert(QStringLiteral("outil"), d.value(QStringLiteral("outilEb")).toString());
    eb.insert(QStringLiteral("passe"), d.value(QStringLiteral("passeEb")).toDouble(2.0));
    eb.insert(QStringLiteral("recouvrement"), d.value(QStringLiteral("recouvrement")).toInt(40));
    eb.insert(QStringLiteral("surepLat"), d.value(QStringLiteral("surepLat")).toDouble(0.3));
    eb.insert(QStringLiteral("surepFond"), d.value(QStringLiteral("surepFond")).toDouble(0.2));
    const QStringList types = {QStringLiteral("zconst"), QStringLiteral("balayage"), QStringLiteral("zbal"), QStringLiteral("mixte")};
    int strat = 3;
    if (d.contains(QStringLiteral("stratFin"))) strat = d.value(QStringLiteral("stratFin")).toInt(2);
    strat = qBound(0, strat, 3);
    fi.insert(QStringLiteral("type"), types.at(strat));
    fi.insert(QStringLiteral("outil"), d.value(QStringLiteral("outilFin")).toString());
    fi.insert(QStringLiteral("passe"), d.value(QStringLiteral("passeFin")).toDouble(0.5));
    fi.insert(QStringLiteral("pas"), d.value(QStringLiteral("pasFin")).toDouble(0.3));
    fi.insert(QStringLiteral("angleSep"), d.value(QStringLiteral("angleSep")).toDouble(35.0));
    const QStringList cles = {QStringLiteral("s"), QStringLiteral("modeS"), QStringLiteral("avance"),
                              QStringLiteral("modeAvance"), QStringLiteral("avPlongee"), QStringLiteral("modeAvPlongee")};
    for (const QString &c : cles) {
        if (d.contains(c + QStringLiteral("Eb")))  eb.insert(c, d.value(c + QStringLiteral("Eb")));
        if (d.contains(c + QStringLiteral("Fin"))) fi.insert(c, d.value(c + QStringLiteral("Fin")));
    }
    for (const QString &k : clesZone)
        if (d.contains(k)) { eb.insert(k, d.value(k)); fi.insert(k, d.value(k)); }
    const int mode = d.value(QStringLiteral("modeUsin")).toInt(0);
    QJsonArray ops;
    if (mode != 2) ops.append(eb);
    if (mode != 1) ops.append(fi);
    return ops;
}

QJsonObject Usinage3DGenerator::pourOperation(const QJsonObject &d, const QJsonObject &op)
{
    QJsonObject r = d;
    r.remove(QStringLiteral("operations"));
    const QStringList aRetirer = {QStringLiteral("zoneRelief"), QStringLiteral("debordRelief"), QStringLiteral("zoneAuto"),
                                  QStringLiteral("facesZone"), QStringLiteral("contoursZone"), QStringLiteral("zBasModele"),
                                  QStringLiteral("zBas"), QStringLiteral("outilEb"), QStringLiteral("outilFin")};
    for (const QString &k : aRetirer) r.remove(k);
    const QStringList deLOp = {QStringLiteral("facesZone"), QStringLiteral("contoursZone"), QStringLiteral("zBasModele"),
                               QStringLiteral("zBas"), QStringLiteral("decoupeSous"),
                               QStringLiteral("zoneRelief"), QStringLiteral("debordRelief"), QStringLiteral("zoneAuto"),
                               QStringLiteral("reprise"), QStringLiteral("seuilReprise")};
    for (const QString &k : deLOp) if (op.contains(k)) r.insert(k, op.value(k));
    const QString t = op.value(QStringLiteral("type")).toString();
    const bool eb = estEbauche(op);
    const bool ct = estContour(op);
    const QString suf = (eb || ct) ? QStringLiteral("Eb") : QStringLiteral("Fin");
    const QStringList cles = {QStringLiteral("s"), QStringLiteral("modeS"), QStringLiteral("avance"),
                              QStringLiteral("modeAvance"), QStringLiteral("avPlongee"), QStringLiteral("modeAvPlongee")};
    for (const QString &c : cles) if (op.contains(c)) r.insert(c + suf, op.value(c));
    if (ct) {
        // Contournage : fraise plate sur le contour de la pièce (cycle Contour RR)
        r.insert(QStringLiteral("modeUsin"), 3);
        r.insert(QStringLiteral("outilEb"), op.value(QStringLiteral("outil")).toString());
        r.insert(QStringLiteral("passeEb"), 1000.0);          // le plan n'a besoin que de la couche du bas
        r.insert(QStringLiteral("passeCt"), op.value(QStringLiteral("passe")).toDouble(2.0));
        r.insert(QStringLiteral("surepLatCt"), op.value(QStringLiteral("surepLat")).toDouble(0.2));
        r.insert(QStringLiteral("finCt"), op.value(QStringLiteral("finCt")).toBool(true));
        r.insert(QStringLiteral("sensCt"), op.value(QStringLiteral("sensCt")).toInt(0));
        r.insert(QStringLiteral("rEntreeCt"), op.value(QStringLiteral("rEntreeCt")).toDouble(3.0));
        if (op.contains(QStringLiteral("avanceFinCt")))
            r.insert(QStringLiteral("avanceFinCt"), op.value(QStringLiteral("avanceFinCt")).toDouble());
    } else if (eb) {
        r.insert(QStringLiteral("modeUsin"), 1);
        r.insert(QStringLiteral("outilEb"), op.value(QStringLiteral("outil")).toString());
        r.insert(QStringLiteral("passeEb"), op.value(QStringLiteral("passe")).toDouble(2.0));
        r.insert(QStringLiteral("recouvrement"), op.value(QStringLiteral("recouvrement")).toInt(40));
        r.insert(QStringLiteral("sensEb"), op.value(QStringLiteral("sensEb")).toInt(0));
        r.insert(QStringLiteral("surepLat"), op.value(QStringLiteral("surepLat")).toDouble(0.3));
        r.insert(QStringLiteral("surepFond"), op.value(QStringLiteral("surepFond")).toDouble(0.2));
    } else {
        r.insert(QStringLiteral("modeUsin"), 2);
        r.insert(QStringLiteral("outilFin"), op.value(QStringLiteral("outil")).toString());
        r.insert(QStringLiteral("passeFin"), op.value(QStringLiteral("passe")).toDouble(0.5));
        r.insert(QStringLiteral("pasFin"), op.value(QStringLiteral("pas")).toDouble(0.3));
        r.insert(QStringLiteral("angleSep"), op.value(QStringLiteral("angleSep")).toDouble(35.0));
        r.insert(QStringLiteral("stratFin"), t == QLatin1String("zconst") ? 0 : t == QLatin1String("balayage") ? 1
                                           : t == QLatin1String("zbal") ? 2 : 3);
        r.insert(QStringLiteral("profFin"), op.value(QStringLiteral("profondeurs")).toBool(false));
        r.insert(QStringLiteral("passeProfFin"), op.value(QStringLiteral("passeProf")).toDouble(1.0));
        r.insert(QStringLiteral("sensBal"),   op.value(QStringLiteral("sensBal")).toInt(0));
        r.insert(QStringLiteral("angleBal"),  op.value(QStringLiteral("angleBal")).toDouble(-1.0));
        r.insert(QStringLiteral("motifBal"),  op.value(QStringLiteral("motifBal")).toInt(0));
        r.insert(QStringLiteral("departEsc"), op.value(QStringLiteral("departEsc")).toInt(0));
    }
    return r;
}

Contours2D Usinage3DGenerator::zoneOperation(const QJsonObject &op, const CadDocument &doc)
{
    Contours2D z2;
    for (const QJsonValue &ct : op.value(QStringLiteral("contoursZone")).toArray()) {
        Contour2D c;
        for (const QJsonValue &p : ct.toArray()) c << QPointF(p.toArray()[0].toDouble(), p.toArray()[1].toDouble());
        if (c.size() >= 3) z2 << c;
    }
    for (const PathD &p : empreinteExclue(doc, op.value(QStringLiteral("facesZone")).toArray())) {
        Contour2D c;
        for (const PointD &q : p) c << QPointF(q.x, q.y);
        if (c.size() >= 3) z2 << c;
    }
    {
        const QString za = typeZoneAuto(op);
        const double deb = op.value(QStringLiteral("debordRelief")).toDouble(1.0);
        if (za == QLatin1String("relief")) z2 << zoneRelief(doc, deb);
        else if (za == QLatin1String("nonplanes")) z2 << zonePlats(doc, false, deb);
        else if (za == QLatin1String("planes")) z2 << zonePlats(doc, true, deb);
    }
    if (z2.isEmpty()) return z2;
    Contours2D zu;
    for (const PathD &p : Union(versClip(z2), FillRule::NonZero, 4)) {
        Contour2D c; for (const PointD &q : p) c << QPointF(q.x, q.y);
        if (c.size() >= 3) zu << c;
    }
    return zu;
}

QString Usinage3DGenerator::avertissement(const QJsonArray &ops, int i, const CadDocument &doc)
{
    if (i < 0 || i >= ops.size()) return QString();
    const QJsonObject op = ops[i].toObject();
    if (estEbauche(op) || estContour(op) || op.value(QStringLiteral("profondeurs")).toBool(false)) return QString();
    if (doc.mesh.isEmpty()) return QString();
    QVector<QJsonObject> ebs;
    for (int k = 0; k < i; ++k) if (estEbauche(ops[k].toObject())) ebs << ops[k].toObject();
    if (ebs.isEmpty())
        return QString::fromUtf8("pas d'ébauche avant : la boule prend toute la matière — ajouter une ébauche avant, "
                                 "ou cocher « Passes en profondeur »");
    Contours2D couvert;
    for (const QJsonObject &e : ebs) {
        const Contours2D z = zoneOperation(e, doc);
        if (z.isEmpty()) return QString();                    // une ébauche sur toute la pièce : tout est fait
        const double R = lireOutil(e.value(QStringLiteral("outil")).toString()).R;
        couvert << Decoupe3D::decaler(z, 2.0 * R + e.value(QStringLiteral("surepLat")).toDouble(0.3) + 1.0);
    }
    Contours2D fin = zoneOperation(op, doc);
    if (fin.isEmpty())
        fin << Contour2D{QPointF(doc.bbMin[0], doc.bbMin[1]), QPointF(doc.bbMax[0], doc.bbMin[1]),
                         QPointF(doc.bbMax[0], doc.bbMax[1]), QPointF(doc.bbMin[0], doc.bbMax[1])};
    else fin = Decoupe3D::decaler(fin, lireOutil(op.value(QStringLiteral("outil")).toString()).R);
    const PathsD reste = Difference(versClip(fin), Union(versClip(couvert), FillRule::NonZero, 4), FillRule::NonZero, 4);
    double aire = 0; for (const PathD &p : reste) aire += std::fabs(Area(p));
    if (aire < 1.0) return QString();
    return QString::fromUtf8("sort de la zone de l'ébauche : matière non ébauchée — mettre l'ébauche sur « Toute la pièce », "
                             "ou cocher « Passes en profondeur »");
}

// ═══════════════════════════════════════════════════════════════
//  Allègement du G-code 3D : dans une suite de « G1 X Y Z » sans F
//  ni commentaire, on retire les points qui restent à moins de `tol`
//  du trajet simplifié (Douglas-Peucker 3D). Le trajet usiné ne
//  bouge pas de plus de `tol` ; le fichier devient beaucoup plus
//  court (moins de lignes pour EazyNC, la simulation et CNC12).
// ═══════════════════════════════════════════════════════════════
static QVector<GCodeLine> simplifierG1(const QVector<GCodeLine> &in, double tol)
{
    static const QRegularExpression reG1(R"(^G1 X(-?\d+(?:\.\d*)?) Y(-?\d+(?:\.\d*)?) Z(-?\d+(?:\.\d*)?)$)");
    static const QRegularExpression reAxe(R"(\b([XYZ])\s*(-?\d+(?:\.\d*)?))");
    QVector<GCodeLine> out;
    out.reserve(in.size());
    double cur[3] = {0, 0, 0};
    struct P { double x, y, z; int idx; };
    QVector<P> run;                       // run[0] = point de départ (déjà émis)
    auto dist = [](const P &q, const P &a, const P &b) {
        const double vx = b.x - a.x, vy = b.y - a.y, vz = b.z - a.z;
        const double wx = q.x - a.x, wy = q.y - a.y, wz = q.z - a.z;
        const double L2 = vx * vx + vy * vy + vz * vz;
        double t = L2 > 1e-18 ? (wx * vx + wy * vy + wz * vz) / L2 : 0.0;
        t = qBound(0.0, t, 1.0);
        const double dx = wx - t * vx, dy = wy - t * vy, dz = wz - t * vz;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    };
    auto vider = [&]() {
        if (run.size() <= 1) { run.clear(); return; }
        const int n = int(run.size());
        QVector<char> garde(n, 0);
        garde[0] = 1; garde[n - 1] = 1;
        QVector<QPair<int,int>> pile; pile << qMakePair(0, n - 1);
        while (!pile.isEmpty()) {
            const auto s = pile.takeLast();
            double dmax = -1; int imax = -1;
            for (int i = s.first + 1; i < s.second; ++i) {
                const double d = dist(run[i], run[s.first], run[s.second]);
                if (d > dmax) { dmax = d; imax = i; }
            }
            if (imax >= 0 && dmax > tol) {
                garde[imax] = 1;
                pile << qMakePair(s.first, imax) << qMakePair(imax, s.second);
            }
        }
        for (int i = 1; i < n; ++i) if (garde[i]) out << in[run[i].idx];
        run.clear();
    };
    for (int i = 0; i < in.size(); ++i) {
        const GCodeLine &l = in[i];
        const auto m = (l.type == GCodeLine::Linear && l.comment.isEmpty()) ? reG1.match(l.code) : QRegularExpressionMatch();
        if (m.hasMatch()) {
            if (run.isEmpty()) run << P{cur[0], cur[1], cur[2], -1};
            const P q{m.captured(1).toDouble(), m.captured(2).toDouble(), m.captured(3).toDouble(), i};
            run << q;
            cur[0] = q.x; cur[1] = q.y; cur[2] = q.z;
            continue;
        }
        vider();
        out << l;
        if (l.type != GCodeLine::Comment && l.type != GCodeLine::Blank && !l.code.contains("G53")) {
            auto it = reAxe.globalMatch(l.code);
            while (it.hasNext()) {
                const auto a = it.next();
                cur[a.captured(1)[0].unicode() - 'X'] = a.captured(2).toDouble();
            }
        }
    }
    vider();
    return out;
}

QVector<GCodeLine> Usinage3DGenerator::generate(int blkId)
{
    if (!m_d.contains("operations")) return simplifierG1(generateUne(blkId), 0.01);   // ancien bloc
    QVector<GCodeLine> out;
    const QJsonArray ops = m_d["operations"].toArray();
    if (ops.isEmpty()) { out << comment("!! Usinage 3D : aucune operation", blkId); return out; }
    int n = 0;
    for (const QJsonValue &v : ops) {
        const QJsonObject op = v.toObject();
        ++n;
        out << comment(QString("--- Operation %1/%2 : %3 ---").arg(n).arg(ops.size()).arg(nomCycle(op["type"].toString())), blkId);
        if (!op.value(QStringLiteral("avertissement")).toString().isEmpty()) {
            QString a = op.value(QStringLiteral("avertissement")).toString().normalized(QString::NormalizationForm_D);
            QString asc; for (const QChar c : a) if (c.unicode() >= 32 && c.unicode() < 127 && c != '(' && c != ')') asc += c;
            out << comment("!! ATTENTION : " + asc.simplified(), blkId);
        }
        Usinage3DGenerator g(pourOperation(m_d, op), m_approche, m_sautBride);
        g.m_avant = m_avant + out;          // blocs d'avant + opérations d'avant de ce bloc
        const int avant = out.size();
        const QVector<GCodeLine> brut = g.generateUne(blkId);
        out << simplifierG1(brut, 0.01);
        qDebug() << "[U3D] allegement G1 :" << brut.size() << "->" << (out.size() - avant) << "lignes";
        if (Progression::annuler) break;
    }
    return out;
}

QVector<GCodeLine> Usinage3DGenerator::generateUne(int blkId)
{
    const QString fichier0 = m_d["fichier"].toString();
    QByteArray cle = QJsonDocument(m_d).toJson(QJsonDocument::Compact);
    cle += QByteArray::number(m_approche) + "|" + QByteArray::number(m_sautBride) + "|" + U3D_VERSION;
    cle += "|" + QByteArray::number(QFileInfo(fichier0).lastModified().toMSecsSinceEpoch());
    {   // matière laissée par les opérations précédentes : fait partie du calcul
        QCryptographicHash hAv(QCryptographicHash::Md5);
        for (const GCodeLine &l : m_avant) { hAv.addData(l.code.toUtf8()); hAv.addData(QByteArrayView("\n")); }
        cle += "|av:" + hAv.result().toHex();
    }
    for (const char *k : {"outilEb", "outilFin"}) {
        const Outil o = lireOutil(m_d[QString::fromLatin1(k)].toString());
        cle += "|" + QByteArray::number(o.T) + ":" + QByteArray::number(o.R, 'f', 4) + ":" +
               QByteArray::number(o.dents) + ":" + QByteArray::number(int(o.boule)) + ":" + QByteArray::number(o.f.cle()) + ":" +
               QByteArray::number(o.Lc, 'f', 3) + ":" + QByteArray::number(o.Lu, 'f', 3) + ":" +
               QByteArray::number(o.rq, 'f', 3) + ":" + QByteArray::number(o.rg, 'f', 3);   // corps de l'outil
    }
    const QString dosCache = QDir::tempPath() + "/eazync_u3d";
    QDir().mkpath(dosCache);
    const QString fCache = dosCache + "/cache_" +
        QString::fromLatin1(QCryptographicHash::hash(cle, QCryptographicHash::Md5).toHex()) + ".txt";
    {
        QFile f(fCache);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QVector<GCodeLine> out;
            QTextStream ts(&f);
            ts.setEncoding(QStringConverter::Utf8);
            while (!ts.atEnd()) {
                const QStringList p = ts.readLine().split(QChar(0x1F));
                if (p.size() < 3) continue;
                GCodeLine l; l.type = GCodeLine::Type(p[0].toInt()); l.code = p[1]; l.comment = p[2]; l.blockId = blkId;
                out << l;
            }
            if (!out.isEmpty()) { qDebug() << "[U3D] G-code repris de la memoire" << fCache; return out; }
        }
    }
    QVector<GCodeLine> out = calculer(blkId);
    if (Progression::annuler) return out;          // calcul annulé : rien en mémoire
    QFile f(fCache);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QTextStream ts(&f);
        ts.setEncoding(QStringConverter::Utf8);
        for (const GCodeLine &l : out)
            ts << int(l.type) << QChar(0x1F) << l.code << QChar(0x1F) << l.comment << "\n";
    }
    return out;
}

QVector<GCodeLine> Usinage3DGenerator::calculer(int blkId)
{
    QVector<GCodeLine> out;
    const QString fichier = m_d["fichier"].toString();
    out << blank();
    out << comment("===== USINAGE 3D : " + QFileInfo(fichier).fileName() + " =====", blkId);
    if (fichier.isEmpty()) { out << comment("!! aucun fichier 3D", blkId); return out; }

    CadDocument docBrut = CadImporter::load(fichier);
    // Sens des axes choisi dans le BLK FORM : tout est calculé dans le repère machine
    const Orientation3D orient = Orientation3D::depuis(m_d["orient"].toArray());
    if (!orient.identite()) {
        orient.appliquer(docBrut);
        QJsonArray cz;
        double zMin = 1e30;
        for (const QJsonValue &ct : m_d["contoursZone"].toArray()) {
            QJsonArray pa;
            for (const QJsonValue &p : ct.toArray()) {
                const QJsonArray a = p.toArray();
                const QVector3D q = orient.versMachine(QVector3D(a[0].toDouble(), a[1].toDouble(), a[2].toDouble()));
                pa.append(QJsonArray{q.x(), q.y(), q.z()});
                zMin = qMin(zMin, double(q.z()));
            }
            cz.append(pa);
        }
        m_d["contoursZone"] = cz;
        m_d["zBasModele"] = cz.isEmpty() ? double(docBrut.bbMin[2]) : zMin;
    }
    const CadDocument &doc = docBrut;
    const int mode = m_d["modeUsin"].toInt(0);              // 0 éb+fin, 1 éb, 2 fin
    const Outil oEb = lireOutil(m_d["outilEb"].toString());
    const Outil oFin = lireOutil(m_d["outilFin"].toString());
    Usinage3DPlan pl = plan(m_d, doc, oEb.R);
    if (!pl.erreur.isEmpty()) { out << comment("!! " + pl.erreur, blkId); return out; }

    const double ox = pl.origine[0], oy = pl.origine[1], oz = pl.origine[2];
    const double zSecu = pl.brutMax[2] - oz + m_approche;       // repère pièce
    const double zDessus = pl.brutMax[2] - oz;                  // dessus du brut, repère pièce
    const QString dossier = QDir::tempPath() + "/eazync_u3d";
    QDir().mkpath(dossier);

    // Contour de base commun aux couches (brut, avances, outil...)
    auto base = [&](const Outil &ot, const QString &suf) {
        ContourData cd;
        cd.toolRef      = QString::number(ot.T);
        cd.spindleVal   = m_d["s" + suf].toDouble();
        cd.spindleByVc  = m_d["modeS" + suf].toInt(0) == 1;
        cd.avanceVal    = m_d["avance" + suf].toDouble();
        cd.avanceMode   = m_d["modeAvance" + suf].toInt(0);
        cd.avanceFinition = cd.avanceVal;
        cd.avanceFinMode  = cd.avanceMode;
        cd.descenteVal  = m_d["avPlongee" + suf].toDouble();
        cd.descenteMode = m_d["modeAvPlongee" + suf].toInt(0);
        cd.approche     = m_approche;      // au-dessus du brut (Z0 du cycle = dessus du brut)
        cd.sautBride    = m_approche;      // pas de remontée à 50 mm entre couches
        cd.positionOutil = 0;              // extérieur auto : ébauche depuis le brut
        cd.blkValid = true;
        cd.blkXmin = pl.brutMin[0] - ox; cd.blkXmax = pl.brutMax[0] - ox;
        cd.blkYmin = pl.brutMin[1] - oy; cd.blkYmax = pl.brutMax[1] - oy;
        cd.surepProf = 0.0;
        return cd;
    };
    // Écrit le dessin d'une couche en .cnt (repère pièce)
    // Toujours en sens TRIGO : avec « RR » (fraise à droite du trait), l'outil
    // reste DEHORS quel que soit le sens d'usinage (avalant / opposition).
    // Le cycle Contour décide maintenant du côté d'après le sens du dessin :
    // un dessin dans le mauvais sens mettait la fraise DANS la pièce.
    auto ecrireDessin = [&](const Contour2D &ct0, const QString &nom) -> QString {
        Contour2D ct = ct0;
        double aire = 0;
        for (int i = 0; i < ct.size(); ++i) {
            const QPointF &a = ct[i], &b = ct[(i + 1) % ct.size()];
            aire += a.x() * b.y() - b.x() * a.y();
        }
        if (aire < 0) std::reverse(ct.begin(), ct.end());
        ContourFile cf;
        cf.name = nom;
        for (int i = 0; i <= ct.size(); ++i) {
            const QPointF &p = ct[i % ct.size()];
            ContourElement e; e.type = ContourElement::L;
            e.x2 = p.x() - ox; e.y2 = p.y() - oy;
            cf.elements << e;
        }
        const QString chemin = dossier + "/" + nom + ".cnt";
        cf.save(chemin);
        return chemin;
    };
    auto appelOutil = [&](const Outil &ot, const QString &suf) {
        out << emitToolBlock(QString::number(ot.T), false, m_d["s" + suf].toDouble(),
                             m_d["modeS" + suf].toInt(0) == 1, 2.0 * ot.R, true, "", "", blkId);
        out << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "Hauteur de securite", blkId);
    };

    // ─────────────── CONTOURNAGE : tour du contour de la pièce ───────────────
    //  Contour = ombre de la pièce (ou de la zone) à Z bas ; cycle Contour 2D
    //  à droite d'un contour tracé en sens trigo (outil dehors), passes en Z,
    //  puis finition à 0 sur toute la hauteur ; entrée / sortie en arc tangent.
    if (mode == 3) {
        if (oEb.T <= 0 || oEb.R <= 0) {
            out << comment("!! contournage : outil absent ou sans rayon dans le tableau", blkId);
            return out;
        }
        if (pl.couches.isEmpty()) { out << comment("!! contournage : rien a usiner", blkId); return out; }
        const Couche3D &c = pl.couches.last();
        const double zFond = c.z - oz;
        Contour2D ct;
        if (!pl.zone.isEmpty()) {                        // faces choisies : le plus grand contour de la zone
            double aMax = 0;
            for (const Contour2D &z : pl.zone) {
                double a = 0;
                for (int i = 0; i < z.size(); ++i) a += z[i].x() * z[(i + 1) % z.size()].y() - z[(i + 1) % z.size()].x() * z[i].y();
                if (std::fabs(a) > aMax) { aMax = std::fabs(a); ct = z; }
            }
        } else {
            ct = dessinCouche(c.ombre, oEb.R);           // toute la pièce : son ombre à Z bas
        }
        if (ct.size() < 3) { out << comment("!! contournage : contour de la piece introuvable", blkId); return out; }
        double aire = 0.0;
        for (int i = 0; i < ct.size(); ++i) {
            const QPointF &a = ct[i], &b = ct[(i + 1) % ct.size()];
            aire += a.x() * b.y() - b.x() * a.y();
        }
        if (aire < 0) std::reverse(ct.begin(), ct.end());   // sens trigo : la pièce est à gauche
        const bool fin = m_d["finCt"].toBool(true);
        const double sLat = qMax(0.0, m_d["surepLatCt"].toDouble(0.2));
        const double passe = qMax(0.1, m_d["passeCt"].toDouble(2.0));
        out << comment(QString("CONTOURNAGE  T%1 %2  jusqu'a Z%3  passe %4  surep. %5%6")
                       .arg(oEb.T).arg(oEb.nom).arg(fc(zFond), fc(passe), fc(sLat),
                            fin ? QString("  + finition a 0") : QString()), blkId);
        appelOutil(oEb, "Eb");
        ContourData cd = base(oEb, "Eb");
        cd.positionOutil = 3;                            // RR : à droite du sens trigo = dehors
        cd.modeUsin      = fin ? 0 : 1;
        cd.surepLat      = sLat;
        cd.surepProf     = 0.0;
        cd.profondeur    = zDessus - zFond;
        cd.profPasse     = passe;
        cd.modeFraisage  = qBound(0, m_d["sensCt"].toInt(0), 1);
        cd.typeEntree    = 1; cd.typeSortie = 1;
        cd.paramEntree   = cd.paramSortie = qMax(0.5, m_d["rEntreeCt"].toDouble(3.0));
        cd.plongeeRapide = false;
        if (m_d.contains("avanceFinCt") && m_d["avanceFinCt"].toDouble() > 0) {
            cd.avanceFinition = m_d["avanceFinCt"].toDouble();
            cd.avanceFinMode  = cd.avanceMode;
        }
        cd.contourName = "u3d_contour";
        cd.contourFile = ecrireDessin(ct, cd.contourName);
        ContourGenerator gen(cd);
        ajouterMouvements(out, gen.generate(blkId), zDessus);
        out << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "Fin contournage", blkId);
        return out;
    }

    // ─────────────── MATIÈRE RESTANTE (tout le brut, talon compris) ───────────────
    Matiere mat;
    mat.init(pl.brutMin[0] - ox, pl.brutMin[1] - oy, pl.brutMax[0] - ox, pl.brutMax[1] - oy,
             zDessus, pl.brutMin[2] - oz);
    mat.simuler(m_avant);
    bool matUtile = mat.modifiee;                // des opérations précédentes ont enlevé de la matière
    auto versModele = [&](PathsD p) { for (PathD &q : p) for (PointD &a : q) { a.x += ox; a.y += oy; } return p; };
    if (matUtile) out << comment("Matiere restante : calcul sur le brut deja usine par les operations precedentes", blkId);

    // ─────────────── REPRISE : finition seulement où il reste de la matière ───────────────
    //  Matière laissée par les opérations précédentes (carte « mat ») comparée à
    //  la pièce : la zone de la finition devient les endroits où il reste plus que
    //  le seuil (agrandis d'un peu), dans la zone choisie s'il y en a une.
    if (mode == 2 && m_d["reprise"].toBool(false)) {
        if (!matUtile) {
            out << comment("!! Reprise : pas d'operation avant ce bloc, toute la zone est usinee", blkId);
        } else {
            const double seuil = qMax(0.001, m_d["seuilReprise"].toDouble(0.05));
            const CarteH gp = carteHauteurs(doc, mat.g * 0.5, 1.0);
            auto hPiece = [&](double xm, double ym) -> double {        // repère modèle
                const int i = int(std::lround((xm - gp.x0) / gp.res)), j = int(std::lround((ym - gp.y0) / gp.res));
                if (i < 0 || j < 0 || i >= gp.nx || j >= gp.ny) return VIDE_H;
                return gp.h[j * gp.nx + i];
            };
            PathsD carres;
            int nCel = 0;
            for (int j = 0; j < mat.ny; ++j) {
                int i = 0;
                while (i < mat.nx) {
                    auto reste = [&](int ii) {
                        const double xm = mat.cx(ii) + ox, ym = mat.cy(j) + oy;
                        // plus haut point de la pièce dans la maille (4 coins + centre)
                        double hp = VIDE_H;
                        for (double dx : {-0.5, 0.0, 0.5}) for (double dy : {-0.5, 0.0, 0.5})
                            hp = qMax(hp, hPiece(xm + dx * mat.g, ym + dy * mat.g));
                        if (hp <= VIDE_H / 2) return false;
                        return mat.h[j * mat.nx + ii] - (hp - oz) > seuil;
                    };
                    if (!reste(i)) { ++i; continue; }
                    const int a = i; while (i < mat.nx && reste(i)) ++i;
                    nCel += i - a;
                    const double x0 = mat.x0 + a * mat.g + ox, x1 = mat.x0 + i * mat.g + ox;
                    const double y0 = mat.y0 + j * mat.g + oy, y1 = y0 + mat.g;
                    carres.push_back(PathD{PointD(x0, y0), PointD(x1, y0), PointD(x1, y1), PointD(x0, y1)});
                }
            }
            PathsD u = Union(carres, FillRule::NonZero, 4);
            // fermeture : les îlots à moins de 2 mm sont réunis (moins de liaisons),
            // puis marge de raccord de 0,3 mm autour de la matière restante
            u = InflatePaths(u, 1.0, JoinType::Round, EndType::Polygon, 2.0, 4);
            u = InflatePaths(u, -0.7, JoinType::Round, EndType::Polygon, 2.0, 4);
            PathsD garde;
            for (const PathD &q : u) if (Area(q) < 0 || std::fabs(Area(q)) >= 2.0) garde.push_back(q);
            u = Union(garde, FillRule::Positive, 4);
            u = SimplifyPaths(u, 0.05);
            if (!pl.zone.isEmpty()) u = Intersect(u, versClip(pl.zone), FillRule::NonZero, 4);
            Contours2D zr;
            double aire = 0;
            for (const PathD &q : u) {
                Contour2D c; for (const PointD &a : q) c << QPointF(a.x, a.y);
                if (c.size() >= 3) { zr << c; aire += Area(q); }
            }
            out << comment(QString("Reprise : matiere restante > %1 mm sur %2 mm2 (%3 zones)")
                               .arg(seuil, 0, 'f', 3).arg(aire, 0, 'f', 0).arg(zr.size()), blkId);
            qDebug() << "[U3D] reprise seuil" << seuil << "cellules" << nCel << "aire" << aire << "zones" << zr.size();
            if (zr.isEmpty()) {
                out << comment("Reprise : rien a reprendre", blkId);
                return out;
            }
            pl.zone = zr;
        }
    }

    // ─────────────── ÉBAUCHE : une couche = un dessin = une passe ───────────────
    if (mode == 0 || mode == 1) {
        if (oEb.T <= 0 || oEb.R <= 0) {
            out << comment("!! ebauche : outil d'ebauche absent ou sans rayon dans le tableau", blkId);
        } else {
            const double sLat = m_d["surepLat"].toDouble(0.3);
            const int iTeteEb = out.size();
            out << comment(QString("EBAUCHE  T%1 %2  %3 couches  surep. lat %4 / fond %5")
                           .arg(oEb.T).arg(oEb.nom).arg(pl.couches.size())
                           .arg(fc(sLat), fc(m_d["surepFond"].toDouble())), blkId);
            appelOutil(oEb, "Eb");
            // ═══ ÉBAUCHE PAR COUCHES, comme le bloc contournage, zone par zone ═══
            //  À chaque couche : passes parallèles au contour de la pièce, de la plus
            //  éloignée vers la pièce (dernière passe à la surépaisseur), seulement là
            //  où il reste de la matière (carte : opérations précédentes + couches
            //  déjà faites). Sens unique au choix : avalant / opposition / les deux.
            //  Jamais de plongée dans la matière : descente dans le vide, sinon rampe.
            //  Couche sans pièce au-dessus : tours de l'extérieur vers le centre.
            double SEbG = m_d["sEb"].toDouble();
            if (m_d["modeSEb"].toInt(0) == 1 && oEb.R > 0) SEbG = SEbG * 1000.0 / (M_PI * 2.0 * oEb.R);
            const QString FEbG  = avanceStr(m_d["avanceEb"].toDouble(), m_d["modeAvanceEb"].toInt(0), SEbG, oEb.dents);
            const QString FpEbG = avanceStr(m_d["avPlongeeEb"].toDouble(), m_d["modeAvPlongeeEb"].toInt(0), SEbG, oEb.dents);
            const double pasG = qMax(0.1, 2.0 * oEb.R * (100 - m_d["recouvrement"].toInt(40)) / 100.0);
            const int sensEb = qBound(0, m_d["sensEb"].toInt(0), 2);    // 0 avalant, 1 opposition, 2 les deux
            const double tanR = std::tan(qDegreesToRadians(qBound(2.0, oEb.rampe, 45.0)));
            const PathsD limP = versClip(pl.limite);
            // centres d'outil permis : brut entier -> jusqu'à R dehors (c'est du vide) ;
            // zone choisie -> dans la limite (la matière hors zone reste : talon...)
            //  (règle : si rien ne gêne, la fraise SORT de la pièce -> centre jusqu'à R + 1 mm
            //   dehors : le bord de la fraise dépasse le brut d'1 mm, aucune peau au bord)
            const PathsD limA = pl.zone.isEmpty() ? InflatePaths(limP, oEb.R + 1.0, JoinType::Round, EndType::Polygon, 2.0, 4) : limP;
            out << comment(QString("    passes de l'exterieur vers la piece, sens %1, pas %2 mm, entree dans le vide ou en rampe %3 deg")
                           .arg(sensEb == 0 ? "avalant" : sensEb == 1 ? "opposition" : "aller-retour")
                           .arg(fc(pasG)).arg(fc(qBound(2.0, oEb.rampe, 45.0))), blkId);
            // Hauteur à survoler : matière restante ET pièce elle-même (avec le
            // corps de l'outil) - la carte de matière seule a déjà laissé passer
            // une liaison en rapide au travers d'un relief
            const CarteH cartePiece = carteHauteurs(doc, 0.25, 2.0);
            const double rSurvol = oEb.rCorps() + 0.5;
            auto hPiece = [&](double xm, double ym) -> double {
                const CarteH &g = cartePiece;
                const int kr = int(rSurvol / g.res) + 1;
                const int i0 = int(std::lround((xm - g.x0) / g.res)), j0 = int(std::lround((ym - g.y0) / g.res));
                double m = -1e30;
                for (int j = qMax(0, j0 - kr); j <= qMin(g.ny - 1, j0 + kr); ++j)
                    for (int i = qMax(0, i0 - kr); i <= qMin(g.nx - 1, i0 + kr); ++i) {
                        const float h = g.h[j * g.nx + i];
                        if (h <= VIDE_H) continue;
                        if (std::hypot((i - i0) * g.res, (j - j0) * g.res) > rSurvol + g.res) continue;
                        m = qMax(m, double(h));
                    }
                return m < -1e29 ? m : m - oz;
            };
            auto hSous = [&](double xm, double ym) { return qMax(mat.hMax(xm - ox, ym - oy, oEb.R + 0.5), hPiece(xm, ym)); };
            auto dansPoly = [](const PathsD &ps, double x, double y) {
                bool in = false;
                for (const PathD &q : ps) if (PointInPolygon(PointD(x, y), q) != PointInPolygonResult::IsOutside) in = !in;
                return in;
            };
            // Contours rangés : extérieurs en sens trigo, trous en sens horaire
            auto ranger = [](const PathsD &in) {
                PathsD res;
                ClipperD cl(4);
                cl.AddSubject(in);
                PolyTreeD arbre;
                cl.Execute(ClipType::Union, FillRule::NonZero, arbre);
                std::function<void(const PolyPathD &, bool)> parc = [&](const PolyPathD &nd, bool trou) {
                    for (size_t i = 0; i < nd.Count(); ++i) {
                        const PolyPathD *c = nd.Child(i);
                        PathD p = SimplifyPath(c->Polygon(), 0.01, true);
                        if (p.size() >= 3) {
                            if ((Area(p) > 0) == trou) std::reverse(p.begin(), p.end());
                            res.push_back(p);
                        }
                        parc(*c, !trou);
                    }
                };
                parc(arbre, false);
                return res;
            };
            int dernierSim = out.size();
            PointD pos(0, 0); bool aPos = false;
            int numPasse = 0;
            // Une passe (contour fermé rangé) : orientée selon le sens, coupée aux
            // morceaux qui enlèvent de la matière, chaque morceau usiné.
            //  Avalant (M3) : matière à DROITE de la fraise = inverse du sens rangé.
            auto passe = [&](PathD p, double z, const PathsD &permis, const PathsD &obst) {
                const bool inv = (sensEb == 0) || (sensEb == 2 && numPasse % 2 == 0);
                if (inv) std::reverse(p.begin(), p.end());
                mat.simuler(out.mid(dernierSim)); dernierSim = out.size();
                PathD dp;
                for (size_t i = 0; i < p.size(); ++i) {
                    const PointD &u = p[i], &v = p[(i + 1) % p.size()];
                    dp.push_back(u);
                    const int k = int(std::hypot(v.x - u.x, v.y - u.y) / 1.0);
                    for (int j = 1; j <= k; ++j) dp.push_back(PointD(u.x + (v.x - u.x) * j / (k + 1), u.y + (v.y - u.y) * j / (k + 1)));
                }
                const size_t m = dp.size();
                if (m < 3) return;
                std::vector<char> ok(m, 0), dedans(m, 0);
                size_t nOk = 0;
                for (size_t i = 0; i < m; ++i) {
                    dedans[i] = permis.empty() || dansPoly(permis, dp[i].x, dp[i].y);
                    // Toute la largeur de la fraise (avant : R - 0,3 et z + 0,1 -> une bande de
                    // matière fine au bord de la fraise passait pour du vide : passe sautée,
                    // et un mince cordon restait au bord de chaque couche)
                    ok[i] = dedans[i] && mat.hMax(dp[i].x - ox, dp[i].y - oy, oEb.R) > z + 0.03;
                    if (ok[i]) ++nOk;
                }
                if (nOk == 0) return;                                   // passe dans le vide : pas faite
                ++numPasse;
                // morceaux qui coupent (+ un point dans le vide de chaque côté)
                std::vector<PathD> runs; std::vector<bool> fermes;
                if (nOk == m) { runs.push_back(dp); fermes.push_back(true); }
                else {
                    size_t s0 = 0; while (ok[s0]) ++s0;                // un point qui ne coupe pas
                    PathD cur;
                    for (size_t k = 1; k <= m; ++k) {
                        const size_t i = (s0 + k) % m;
                        if (ok[i]) {
                            if (cur.empty()) { const size_t ip = (i + m - 1) % m; if (dedans[ip]) cur.push_back(dp[ip]); }
                            cur.push_back(dp[i]);
                        } else if (!cur.empty()) {
                            if (dedans[i]) cur.push_back(dp[i]);
                            runs.push_back(cur); fermes.push_back(false); cur.clear();
                        }
                    }
                    if (!cur.empty()) { runs.push_back(cur); fermes.push_back(false); }
                }
                auto traverse = [&](const PointD &a, const PointD &b) {
                    if (obst.empty()) return false;
                    ClipperD cl(4);
                    cl.AddOpenSubject(PathsD{PathD{a, b}});
                    cl.AddClip(obst);
                    PathsD f1, o1;
                    cl.Execute(ClipType::Intersection, FillRule::NonZero, f1, o1);
                    for (const PathD &q : o1) if (longueur(q) > 0.01) return true;
                    return false;
                };
                // morceaux dans l'ordre, du plus proche au plus loin
                std::vector<bool> faitR(runs.size(), false);
                for (size_t nr = 0; nr < runs.size(); ++nr) {
                    size_t ir = 0; double bd = 1e30;
                    for (size_t k = 0; k < runs.size(); ++k) {
                        if (faitR[k]) continue;
                        const double dk = aPos ? std::hypot(runs[k][0].x - pos.x, runs[k][0].y - pos.y) : double(k);
                        if (dk < bd) { bd = dk; ir = k; }
                    }
                    faitR[ir] = true;
                    PathD r = runs[ir];
                    const bool ferme = fermes[ir];
                    if (r.size() < 2) continue;
                    if (ferme && aPos) {
                        size_t im = 0; double dm = 1e30;
                        for (size_t i = 0; i < r.size(); ++i) {
                            const double dd = std::hypot(r[i].x - pos.x, r[i].y - pos.y);
                            if (dd < dm) { dm = dd; im = i; }
                        }
                        std::rotate(r.begin(), r.begin() + long(im), r.end());
                    }
                    if (ferme) r.push_back(r.front());
                    const bool lier = aPos && std::hypot(r[0].x - pos.x, r[0].y - pos.y) <= 2.5 * pasG
                                      && !traverse(pos, r[0])
                                      && (permis.empty() || dansPoly(permis, 0.5 * (pos.x + r[0].x), 0.5 * (pos.y + r[0].y)));
                    size_t i0 = 1;
                    if (lier) {
                        out << line(GCodeLine::Linear, "G1 X" + fc(r[0].x - ox) + " Y" + fc(r[0].y - oy) + " " + FEbG, "", blkId);
                    } else {
                        // Départ : s'il y a de la matière sous la fraise, on cherche le point
                        // dans le vide le plus proche (hors du brut / à côté de la matière) :
                        // descente là, puis entrée de côté. Rampe seulement si matière partout.
                        bool vide = mat.hMax(r[0].x - ox, r[0].y - oy, oEb.R - 0.1) <= z + 0.1;
                        PointD cAir = r[0];
                        for (double dd = 1.0; !vide && dd <= oEb.R + 3.0; dd += 1.0)
                            for (int ia = 0; ia < 32 && !vide; ++ia) {
                                const double an = ia * M_PI / 16.0;
                                const PointD cc(r[0].x + dd * std::cos(an), r[0].y + dd * std::sin(an));
                                if (!permis.empty() && !dansPoly(permis, cc.x, cc.y)) continue;
                                if (mat.hMax(cc.x - ox, cc.y - oy, oEb.R - 0.1) > z + 0.1) continue;
                                if (traverse(cc, r[0])) continue;
                                cAir = cc; vide = true;
                            }
                        const PointD dep = vide ? cAir : r[0];
                        const double zH = qMin(zSecu, qMax(z, hSous(dep.x, dep.y)) + 0.5);
                        if (aPos) {
                            double hm = zH - 0.5;
                            const double L = std::hypot(dep.x - pos.x, dep.y - pos.y);
                            const int nS = qMax(1, int(L / 2.0));
                            for (int i = 0; i <= nS; ++i)
                                hm = qMax(hm, hSous(pos.x + (dep.x - pos.x) * i / nS, pos.y + (dep.y - pos.y) * i / nS));
                            out << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, hm + qMax(0.5, m_approche))), "", blkId);
                        } else {
                            out << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "", blkId);
                        }
                        out << line(GCodeLine::Rapid, "G0 X" + fc(dep.x - ox) + " Y" + fc(dep.y - oy), vide ? "Depart dans le vide" : "", blkId);
                        out << line(GCodeLine::Rapid, "G0 Z" + fc(zH), "", blkId);
                        if (vide) {
                            out << line(GCodeLine::Linear, "G1 Z" + fc(z) + " " + FpEbG, "Descente dans le vide", blkId);
                            if (std::hypot(cAir.x - r[0].x, cAir.y - r[0].y) > 1e-6)
                                out << line(GCodeLine::Linear, "G1 X" + fc(r[0].x - ox) + " Y" + fc(r[0].y - oy) + " " + FEbG, "Entree de cote", blkId);
                        } else {
                            // matière sous l'outil : entrée en RAMPE le long de la passe
                            double s = 0, zc = zH;
                            bool prem = true;
                            for (; i0 < r.size(); ++i0) {
                                s += std::hypot(r[i0].x - r[i0 - 1].x, r[i0].y - r[i0 - 1].y);
                                zc = qMax(z, zH - s * tanR);
                                out << line(GCodeLine::Linear, "G1 X" + fc(r[i0].x - ox) + " Y" + fc(r[i0].y - oy) + " Z" + fc(zc)
                                                               + (prem ? " " + FpEbG : QString()), prem ? "Entree en rampe" : "", blkId);
                                prem = false;
                                if (zc <= z + 1e-6) { ++i0; break; }
                            }
                            if (zc > z + 1e-6) {                        // passe trop courte : on revient en rampe
                                for (size_t j = r.size() - 1; j-- > 0 && zc > z + 1e-6; ) {
                                    s += std::hypot(r[j + 1].x - r[j].x, r[j + 1].y - r[j].y);
                                    zc = qMax(z, zH - s * tanR);
                                    out << line(GCodeLine::Linear, "G1 X" + fc(r[j].x - ox) + " Y" + fc(r[j].y - oy) + " Z" + fc(zc), "", blkId);
                                    if (j == 0) break;
                                }
                                out << line(GCodeLine::Linear, "G1 X" + fc(r[0].x - ox) + " Y" + fc(r[0].y - oy) + " Z" + fc(z), "", blkId);
                                i0 = 1;
                            } else if (ferme) {
                                // fermé : on refera le début (la rampe) à la fin du tour
                                for (size_t j = 1; j < i0 && j < r.size(); ++j) r.push_back(r[j]);
                            }
                        }
                    }
                    for (size_t q = i0; q < r.size(); ++q)
                        out << line(GCodeLine::Linear, "G1 X" + fc(r[q].x - ox) + " Y" + fc(r[q].y - oy)
                                                       + (q == i0 ? " " + FEbG : QString()), "", blkId);
                    pos = r.back(); aPos = true;
                }
            };
            int n = 0;
            for (const Couche3D &c : pl.couches) {
                ++n;
                Progression::phase = 1; Progression::nbEtapes = int(pl.couches.size()); Progression::etape = n;
                if (Progression::annuler) break;
                const double z = c.z - oz;
                mat.simuler(out.mid(dernierSim)); dernierSim = out.size();
                out << comment(QString("--- Couche %1/%2  Z%3%4 ---").arg(n).arg(pl.couches.size())
                               .arg(fc(z), c.facePlane ? "  (fond plat)" : ""), blkId);
                QElapsedTimer chrono; chrono.start();
                const PathsD Mr = versModele(mat.auDessus(z));
                if (Mr.empty()) { out << comment("    plus de matiere a ce Z", blkId); continue; }
                PathsD morc = sectionCouche(c.ombre, oEb.R);   // trous compris : poches du relief
                // Corps de l'outil (cou, queue) : la pièce plus haut que la coupe
                // est agrandie de la différence de rayon (sinon le cou frotte dans
                // les poches profondes avec une petite fraise)
                if (oEb.rCorps() > oEb.R + 1e-3) {
                    PathsD tous = morc;
                    for (int j = 0; j + 1 < n; ++j) {
                        const double hHaut = (j == 0 ? pl.brutMax[2] : pl.couches[j - 1].z) - c.z;   // haut de la tranche j
                        const double dr = oEb.rayonA(hHaut) - oEb.R;
                        if (dr < 0.01) continue;
                        const PathsD sj = sectionCouche(pl.couches[j].ombre, oEb.R);
                        if (sj.empty()) continue;
                        const PathsD gj = InflatePaths(SimplifyPaths(sj, 0.005), dr, JoinType::Round, EndType::Polygon, 2.0, 4);
                        tous.insert(tous.end(), gj.begin(), gj.end());
                    }
                    morc = Union(tous, FillRule::NonZero, 4);
                }
                if (!morc.empty()) {
                    // ── passes autour de la pièce, de la plus loin vers la pièce ──
                    const PathsD obst = InflatePaths(morc, oEb.R + sLat - 0.01, JoinType::Round, EndType::Polygon, 2.0, 4);
                    const PathsD horsPiece = Difference(Mr, InflatePaths(morc, sLat + 0.05, JoinType::Round, EndType::Polygon, 2.0, 4),
                                                        FillRule::NonZero, 4);
                    double aH = 0; for (const PathD &q : horsPiece) aH += std::fabs(Area(q));
                    if (aH < 0.5) { out << comment("    rien autour de la piece a ce Z", blkId); continue; }
                    // ── Quels tours servent ? Carte de la matière restante : distance
                    //    de chaque maille (matière au-dessus de z, hors pièce) au bord de
                    //    la pièce -> seuls les tours qui passent à moins de R de cette
                    //    matière sont calculés (reprise après une grosse fraise : la
                    //    plupart des tours sont dans le vide, avant on les calculait tous).
                    int K = 0;
                    QVector<char> utile;
                    if (mat.ok()) {
                        const int nx = mat.nx, ny = mat.ny; const double g = mat.g;
                        QVector<char> dedans(nx * ny, 0);
                        {   // remplissage par lignes (pair-impair) de l'ombre de la pièce
                            QVector<double> xs;
                            for (int j = 0; j < ny; ++j) {
                                const double yc = mat.cy(j) + oy;
                                xs.clear();
                                for (const PathD &q : morc)
                                    for (size_t a = 0, n = q.size(); a < n; ++a) {
                                        const PointD &u = q[a], &v = q[(a + 1) % n];
                                        if ((u.y <= yc) != (v.y <= yc)) xs << u.x + (yc - u.y) * (v.x - u.x) / (v.y - u.y);
                                    }
                                std::sort(xs.begin(), xs.end());
                                for (int k = 0; k + 1 < xs.size(); k += 2) {
                                    const int i0 = qMax(0, int(std::ceil((xs[k] - ox - mat.x0) / g - 0.5)));
                                    const int i1 = qMin(nx - 1, int(std::floor((xs[k + 1] - ox - mat.x0) / g - 0.5)));
                                    for (int i = i0; i <= i1; ++i) dedans[j * nx + i] = 1;
                                }
                            }
                        }
                        // distance au bord de la pièce (chanfrein 3-4, en mailles x3)
                        const int INF = 1 << 29;
                        QVector<int> dist(nx * ny, INF);
                        for (int k = 0; k < nx * ny; ++k) if (dedans[k]) dist[k] = 0;
                        for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
                            int &d = dist[j * nx + i]; if (d == 0) continue;
                            if (i > 0) d = qMin(d, dist[j * nx + i - 1] + 3);
                            if (j > 0) { d = qMin(d, dist[(j - 1) * nx + i] + 3);
                                         if (i > 0) d = qMin(d, dist[(j - 1) * nx + i - 1] + 4);
                                         if (i + 1 < nx) d = qMin(d, dist[(j - 1) * nx + i + 1] + 4); }
                        }
                        for (int j = ny - 1; j >= 0; --j) for (int i = nx - 1; i >= 0; --i) {
                            int &d = dist[j * nx + i]; if (d == 0) continue;
                            if (i + 1 < nx) d = qMin(d, dist[j * nx + i + 1] + 3);
                            if (j + 1 < ny) { d = qMin(d, dist[(j + 1) * nx + i] + 3);
                                              if (i + 1 < nx) d = qMin(d, dist[(j + 1) * nx + i + 1] + 4);
                                              if (i > 0) d = qMin(d, dist[(j + 1) * nx + i - 1] + 4); }
                        }
                        utile = QVector<char>(402, 0);
                        for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
                            const int k0 = j * nx + i;
                            if (dedans[k0] || dist[k0] >= INF) continue;
                            const float hv = mat.h[k0];
                            if (hv <= float(mat.zBas) + 1e-3f || hv <= float(z) + 0.1f) continue;
                            const double d = dist[k0] * g / 3.0;              // mm
                            if (d < sLat + 0.05) continue;                    // surépaisseur : on la laisse
                            // tour k (axe à R+sLat+k.pas du bord) touche cette maille si |d - axe| <= R (+ maille)
                            const double tol = oEb.R + 0.75 * g;
                            const int ka = qMax(0, int(std::floor((d - tol - oEb.R - sLat) / pasG)));
                            const int kb = qMin(400, int(std::ceil((d + tol - oEb.R - sLat) / pasG)));
                            for (int k = ka; k <= kb; ++k) utile[k] = 1;
                        }
                        for (int k = 400; k >= 0; --k) if (utile[k]) { K = k; break; }
                    } else {
                        for (; K < 400; ++K) {
                            const PathsD couv = InflatePaths(morc, oEb.R + sLat + K * pasG + oEb.R - 0.05, JoinType::Round, EndType::Polygon, 2.0, 4);
                            double aR = 0; for (const PathD &q : Difference(horsPiece, couv, FillRule::NonZero, 4)) aR += std::fabs(Area(q));
                            if (aR < 0.5) break;
                        }
                    }
                    qint64 tPrep = chrono.elapsed(); int nTours = 0, nPasses0 = numPasse;
                    // Tours calculés de proche en proche (k-1 -> k : petit décalage du
                    // tour précédent, déjà arrondi) : bien plus rapide qu'un grand
                    // décalage du contour de la pièce pour chaque tour.
                    QVector<PathsD> tours(K + 1);
                    {
                        PathsD cur = SimplifyPaths(InflatePaths(SimplifyPaths(morc, 0.005), oEb.R + sLat, JoinType::Round, EndType::Polygon, 2.0, 4), 0.005);
                        for (int k = 0; k <= K && !Progression::annuler; ++k) {
                            if (k > 0) cur = SimplifyPaths(InflatePaths(cur, pasG, JoinType::Round, EndType::Polygon, 2.0, 4), 0.005);
                            if (cur.empty()) break;
                            if (utile.isEmpty() || utile[k]) tours[k] = cur;
                        }
                    }
                    for (int k = K; k >= 0; --k) {
                        if (Progression::annuler) break;
                        if (!utile.isEmpty() && !utile[k]) continue;          // aucun morceau de matière à portée
                        if (tours[k].empty()) continue;
                        ++nTours;
                        PathsD tour = ranger(tours[k]);
                        // tours de ce niveau : le plus proche d'abord
                        while (!tour.empty()) {
                            size_t ib = 0; double bd = 1e30;
                            if (aPos) for (size_t t = 0; t < tour.size(); ++t)
                                for (const PointD &q : tour[t]) { const double dd = std::hypot(q.x - pos.x, q.y - pos.y); if (dd < bd) { bd = dd; ib = t; } }
                            const PathD p = tour[ib];
                            tour.erase(tour.begin() + long(ib));
                            passe(p, z, limA, obst);
                        }
                    }
                    qDebug().noquote() << QString("[U3D] ebauche T%1 couche z=%2 : K=%3 tours=%4 passes=%5 prep=%6 ms total=%7 ms pts morc=%8")
                        .arg(oEb.T).arg(z, 0, 'f', 2).arg(K).arg(nTours).arg(numPasse - nPasses0).arg(tPrep).arg(chrono.elapsed())
                        .arg([&]{ qint64 n = 0; for (const PathD &q : morc) n += qint64(q.size()); return n; }());
                } else {
                    // ── surfaçage : tours de l'extérieur vers le centre ──
                    PathsD zoneC = Intersect(InflatePaths(Mr, qMax(0.1, oEb.R - 0.5 * pasG), JoinType::Round, EndType::Polygon, 2.0, 4),
                                             limA, FillRule::NonZero, 4);
                    out << comment("    surfacage de l'exterieur vers le centre", blkId);
                    int garde = 0;
                    while (!zoneC.empty() && garde++ < 2000) {
                        if (Progression::annuler) break;
                        PathsD tour = ranger(zoneC);
                        while (!tour.empty()) {
                            size_t ib = 0; double bd = 1e30;
                            if (aPos) for (size_t t = 0; t < tour.size(); ++t)
                                for (const PointD &q : tour[t]) { const double dd = std::hypot(q.x - pos.x, q.y - pos.y); if (dd < bd) { bd = dd; ib = t; } }
                            const PathD p = tour[ib];
                            tour.erase(tour.begin() + long(ib));
                            passe(p, z, limA, {});
                        }
                        zoneC = InflatePaths(zoneC, -pasG, JoinType::Round, EndType::Polygon, 2.0, 3);
                    }
                    // centre / coins aigus restés : leurs contours, même sens, entrée en rampe si besoin
                    mat.simuler(out.mid(dernierSim)); dernierSim = out.size();
                    const PathsD resteC = Intersect(InflatePaths(versModele(mat.auDessus(z, 0.3)), qMax(0.1, oEb.R - 0.5 * pasG),
                                                                 JoinType::Round, EndType::Polygon, 2.0, 4), limA, FillRule::NonZero, 4);
                    for (const PathD &p : ranger(resteC)) passe(p, z, limA, {});
                }
            }
            out << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "Fin ebauche", blkId);
            mat.simuler(out.mid(dernierSim));
            Q_UNUSED(iTeteEb);
        }
    }

    // ─────────────── FINITION : un dessin par couche fine, contournage ───────────────
    //  Fraise boule : le centre de la boule doit rester hors de
    //     ∪ ombre(z + h) ⊕ ρ(h),  ρ(h) = √(2rh − h²),  h ∈ [0, r]
    //  (la boule touche une pente plus haut que sa pointe). Le bord de cette
    //  zone est le CHEMIN DU CENTRE : usiné « sur la ligne » (R0).
    //  Fraise plate : ombre(z) ⊕ r.
    if (mode == 0 || mode == 2) {
        if (oFin.T <= 0 || oFin.R <= 0) {
            out << comment("!! finition : outil de finition absent ou sans rayon dans le tableau", blkId);
        } else {
            const double passeFin = qMax(0.05, m_d["passeFin"].toDouble(0.5));
            const double ecartMax = qMax(0.02, m_d["pasFin"].toDouble(0.3));
            const double r = oFin.R;
            // Limite de la finition : zone choisie agrandie du rayon de l'outil
            // (la boule finit tout le bord de la zone), sinon le brut entier.
            Contours2D limFin = pl.limite;
            if (!pl.zone.isEmpty()) limFin = Decoupe3D::intersection(pl.limite, Decoupe3D::decaler(pl.zone, r));
            const bool aZone = !pl.zone.isEmpty();
            const PathsD limFinP = versClip(limFin);
            QVector<double> hs, rho;                             // profil de l'outil
            if (oFin.boule) {
                for (int j = 0; j <= 8; ++j) { const double h = r * j / 8.0; hs << h; rho << std::sqrt(qMax(0.0, 2 * r * h - h * h)); }
            } else if (oFin.f.type == 2 || oFin.f.type == 3 || oFin.f.type == 4) {   // conique / torique / STL : profil échantillonné
                const double d0 = oFin.f.rPlat();
                for (int j = 0; j <= 8; ++j) { const double d = d0 + (r - d0) * j / 8.0; hs << oFin.f.dz(d); rho << d; }
            } else { hs << 0.0; rho << r; }

            // ── Carte des hauteurs de la pièce H, puis hauteur de la pointe T ──
            //  T(x,y) = plus haute position de la pointe de l'outil centré en
            //  (x,y) sans toucher la pièce (« drop-cutter »). Le chemin du centre
            //  à une hauteur zt est la courbe de niveau T = zt. Calcul fait UNE fois.
            // Grille : 0,25 mm, plus fine pour les petites fraises (Ø1 : ~0,08 mm).
            // Sur une paroi raide, une grille trop large ne voit pas le haut de la
            // paroi entre deux nœuds -> l'outil entaillait la pièce.
            const double res = qBound(0.06, r / 6.0, 0.25);
            CarteH carte = carteHauteurs(doc, res, r + 2 * res);
            {   // cavités exclues : surface prolongée (la finition passe dessus)
                QVector<char> masque;
                remplirExclus(carte, empreinteExclue(doc, m_d["facesExclues"].toArray()), masque);
            }
            const double gx0 = carte.x0, gy0 = carte.y0;
            const int nx = carte.nx, ny = carte.ny;
            const float VIDE = VIDE_H;
            QVector<float> &H = carte.h;
            QVector<float> T(nx * ny, VIDE);
            QVector<int> src(nx * ny, -1);                             // nœud où l'outil touche la pièce
            // Outil grossi d'une diagonale de maille : la hauteur T d'un nœud
            // couvre toute position de l'outil dans les 4 mailles autour
            // (Tval ne peut alors jamais donner une pointe trop basse).
            const double infl = res * 1.4143;
            {
                struct K { int di, dj; float dz; };
                QVector<K> noyau;
                const int kr = int((r + infl) / res) + 1;
                for (int dj = -kr; dj <= kr; ++dj) for (int di = -kr; di <= kr; ++di) {
                    const double dd = qMax(0.0, std::hypot(di * res, dj * res) - infl);
                    if (dd > r) continue;
                    noyau << K{di, dj, float(-oFin.f.dz(dd))};
                }
                for (int jj = 0; jj < ny; ++jj) for (int ii = 0; ii < nx; ++ii) {
                    const float h = H[jj * nx + ii];
                    if (h <= VIDE) continue;
                    for (const K &k : noyau) {                         // « tampon » de l'outil
                        const int a = ii + k.di, b = jj + k.dj;
                        if (a < 1 || b < 1 || a >= nx - 1 || b >= ny - 1) continue;
                        float &tv = T[b * nx + a];
                        if (h + k.dz > tv) { tv = h + k.dz; src[b * nx + a] = jj * nx + ii; }
                    }
                }
                // ── Corps de l'outil (cou, queue) : il ne doit pas frotter ──
                //  Carte grossière des MAX de la pièce (mailles de ~0,5 mm), puis
                //  pour chaque nœud : la pointe monte si le cou ou la queue
                //  touchent une maille (distance au BORD de la maille : prudent).
                const double rc = oFin.rCorps();
                if (rc > r + 1e-6) {
                    const int f = qMax(1, int(0.5 / res));
                    const int cx = (nx + f - 1) / f, cy = (ny + f - 1) / f;
                    QVector<float> M(cx * cy, VIDE);
                    float hMax = VIDE;
                    for (int jj = 0; jj < ny; ++jj) for (int ii = 0; ii < nx; ++ii) {
                        const float h = H[jj * nx + ii];
                        if (h <= VIDE) continue;
                        float &m = M[(jj / f) * cx + ii / f];
                        if (h > m) m = h;
                        if (h > hMax) hMax = h;
                    }
                    const double cs = f * res;                       // taille d'une maille grossière
                    struct KC { int dI, dJ; float h; };
                    QVector<KC> kc;                                  // décalages de mailles, rangés par hauteur du corps
                    const int kcr = int(rc / cs) + 2;
                    for (int dJ = -kcr; dJ <= kcr; ++dJ) for (int dI = -kcr; dI <= kcr; ++dI) {
                        // distance mini d'un point de la maille d'origine à un point de la maille décalée
                        const double ex = qMax(0.0, (std::abs(dI) - 1) * cs), ey = qMax(0.0, (std::abs(dJ) - 1) * cs);
                        const double dmin = std::hypot(ex, ey);
                        if (dmin > rc) continue;
                        const double hc = oFin.hCorps(qMax(dmin, r + 1e-6));
                        if (hc > 1e29) continue;
                        kc << KC{dI, dJ, float(hc)};
                    }
                    std::sort(kc.begin(), kc.end(), [](const KC &a, const KC &b) { return a.h < b.h; });
                    for (int jj = 0; jj < ny; ++jj) for (int ii = 0; ii < nx; ++ii) {
                        float &tv = T[jj * nx + ii];
                        if (tv <= VIDE) continue;
                        const int I = ii / f, J = jj / f;
                        float best = tv;
                        for (const KC &k : kc) {
                            if (hMax - k.h <= best) break;           // plus rien ne peut dépasser
                            const int a = I + k.dI, b = J + k.dJ;
                            if (a < 0 || b < 0 || a >= cx || b >= cy) continue;
                            const float m = M[b * cx + a];
                            if (m <= VIDE) continue;
                            if (m - k.h > best) best = m - k.h;
                        }
                        tv = best;
                    }
                }
                // Contact entre deux nœuds : la boule ne touche pas forcément PILE
                // un nœud de la grille. Parabole sur les voisins du nœud porteur
                // -> vrai sommet. Sans ça : petits paliers (1-2 µm) en plaques
                // sur les dessus peu pentus, visibles en simulation.
                if (oFin.boule) {
                    auto g = [&](int ta, int tb, int q) -> double {   // hauteur pointe si contact sur le nœud q
                        const float h = H[q];
                        if (h <= VIDE) return -1e30;
                        const double dd = std::hypot((q % nx - ta) * res, (q / nx - tb) * res);
                        if (dd > r) return -1e30;
                        return h + std::sqrt(r * r - dd * dd) - r;
                    };
                    QVector<float> T2 = T;
                    for (int tb = 1; tb + 1 < ny; ++tb) for (int ta = 1; ta + 1 < nx; ++ta) {
                        const int k = tb * nx + ta, q = src[k];
                        if (q < 0) continue;
                        const int qa = q % nx, qb = q / nx;
                        if (qa < 1 || qb < 1 || qa + 1 >= nx || qb + 1 >= ny) continue;
                        const double g0 = g(ta, tb, q);
                        double gain = 0;
                        const double gxm = g(ta, tb, q - 1), gxp = g(ta, tb, q + 1);
                        const double gym = g(ta, tb, q - nx), gyp = g(ta, tb, q + nx);
                        const double cx = gxm - 2 * g0 + gxp, cy = gym - 2 * g0 + gyp;
                        if (gxm > -1e29 && gxp > -1e29 && cx < -1e-9) gain += qMin(0.01, (gxp - gxm) * (gxp - gxm) / (-8 * cx));
                        if (gym > -1e29 && gyp > -1e29 && cy < -1e-9) gain += qMin(0.01, (gyp - gym) * (gyp - gym) / (-8 * cy));
                        if (gain > 0) T2[k] = float(T[k] + gain);
                    }
                    T = T2;
                }
            }
            // ── Bord de zone au POINT DE CONTACT (comme Fusion) ──
            //  Une position de l'outil est gardée si l'endroit où il touche la
            //  pièce est sur les faces choisies. La face est finie jusqu'à son
            //  arête, sans que l'outil descende sur les faces voisines.
            QVector<char> surFaces;                                   // par nœud de H
            if (aZone) {
                surFaces = QVector<char>(nx * ny, 0);
                const PathsD zp = versClip(Decoupe3D::decaler(pl.zone, 0.6 * res));
                // somme des enroulements : les trous de la zone (contours en sens
                // inverse) ne comptent pas (avant : un trou était pris comme zone)
                QVector<signed char> enr(nx * ny, 0);
                for (const PathD &p : zp) {
                    const int sg = Area(p) >= 0 ? 1 : -1;
                    const Rect<double> bb = GetBounds(p);
                    const int i0 = qMax(0, int((bb.left - gx0) / res)), i1 = qMin(nx - 1, int((bb.right - gx0) / res) + 1);
                    const int j0 = qMax(0, int((bb.top - gy0) / res)), j1 = qMin(ny - 1, int((bb.bottom - gy0) / res) + 1);
                    for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
                        const PointInPolygonResult rr = PointInPolygon(PointD(gx0 + i * res, gy0 + j * res), p);
                        if (rr == PointInPolygonResult::IsInside) enr[j * nx + i] += sg;
                        else if (rr == PointInPolygonResult::IsOn && sg > 0) enr[j * nx + i] += 1;
                    }
                }
                for (int k = 0; k < nx * ny; ++k) surFaces[k] = enr[k] > 0 ? 1 : 0;
            }
            // Nœuds d'ARÊTE : bord de la pièce (voisin vide) ou bord des faces choisies.
            // Un outil dont le contact est sur l'arête « roule » dessus (tour de la
            // pièce inutile, déjà fait au contournage) : position refusée.
            QVector<char> arete(nx * ny, 0);
            for (int jj = 1; jj + 1 < ny; ++jj) for (int ii = 1; ii + 1 < nx; ++ii) {
                const int k = jj * nx + ii;
                if (H[k] <= VIDE) continue;
                const int vs[4] = {k - 1, k + 1, k - nx, k + nx};
                for (int v : vs) {
                    if (H[v] <= VIDE || (aZone && surFaces[k] && !surFaces[v])) { arete[k] = 1; break; }
                }
            }
            auto contactSurFaces = [&](double x, double y) -> bool {
                const int i = int(std::lround((x - gx0) / res)), j = int(std::lround((y - gy0) / res));
                if (i < 0 || j < 0 || i >= nx || j >= ny) return !aZone;
                const int q = src[j * nx + i];
                if (q >= 0 && arete[q]) return false;
                if (!aZone) return true;
                return q >= 0 && surFaces[q];
            };
            // ── Finition mixte (stratégie 3) : séparation selon la pente ──
            //  Pente de la surface vue par l'outil (T) : >= angle -> Z constant,
            //  < angle -> balayage. Chaque zone agrandie de ~1 mm pour que les
            //  deux finitions se recouvrent (pas de marche au raccord).
            const int stratM = m_d["stratFin"].toInt(2);
            QVector<char> zoneZ, zoneB;
            if (stratM == 3) {
                const double tanSep = std::tan(qDegreesToRadians(qBound(5.0, m_d["angleSep"].toDouble(35.0), 85.0)));
                QVector<char> raide(nx * ny, 0), doux(nx * ny, 0);
                for (int jj = 1; jj + 1 < ny; ++jj) for (int ii = 1; ii + 1 < nx; ++ii) {
                    const int k = jj * nx + ii;
                    const float c = T[k];
                    if (c <= VIDE) continue;
                    const float a = T[k - 1], b = T[k + 1], u = T[k - nx], v = T[k + nx];
                    if (a <= VIDE || b <= VIDE || u <= VIDE || v <= VIDE) { raide[k] = 1; continue; }   // bord : paroi
                    const double gx = (b - a) / (2 * res), gy = (v - u) / (2 * res);
                    if (std::hypot(gx, gy) >= tanSep) raide[k] = 1; else doux[k] = 1;
                }
                auto dilater = [&](QVector<char> m, int pas) {
                    for (int p = 0; p < pas; ++p) {
                        QVector<char> m2 = m;
                        for (int jj = 1; jj + 1 < ny; ++jj) for (int ii = 1; ii + 1 < nx; ++ii) {
                            const int k = jj * nx + ii;
                            if (m[k]) continue;
                            if (m[k - 1] || m[k + 1] || m[k - nx] || m[k + nx]) m2[k] = 1;
                        }
                        m = m2;
                    }
                    return m;
                };
                const int rec = qMax(1, int(std::lround(1.0 / res)));   // ~1 mm de recouvrement
                zoneZ = dilater(raide, rec);
                zoneB = dilater(doux, rec);
            }
            auto dansMasque = [&](const QVector<char> &m, double x, double y) {
                if (m.isEmpty()) return true;
                const int i = int(std::lround((x - gx0) / res)), j = int(std::lround((y - gy0) / res));
                if (i < 0 || j < 0 || i >= nx || j >= ny) return false;
                return m[j * nx + i] != 0;
            };
            // Courbe de niveau T = zt (carrés marchants) -> contours fermés,
            // zone interdite à gauche (extérieurs dans le sens trigo)
            QMap<qint64, PathsD> cache;
            auto Tval = [&](double x, double y) -> double {
                const double fx = (x - gx0) / res, fy = (y - gy0) / res;
                const int a = int(std::floor(fx)), b = int(std::floor(fy));
                if (a < 0 || b < 0 || a + 1 >= nx || b + 1 >= ny) return VIDE;
                const float t00 = T[b * nx + a], t10 = T[b * nx + a + 1], t01 = T[(b + 1) * nx + a], t11 = T[(b + 1) * nx + a + 1];
                if (t00 <= VIDE || t10 <= VIDE || t01 <= VIDE || t11 <= VIDE)   // bord : le plus haut des voisins (prudent)
                    return qMax(qMax(t00, t10), qMax(t01, t11));
                const double u = fx - a, v = fy - b;
                const double bil = (1 - u) * (1 - v) * t00 + u * (1 - v) * t10 + (1 - u) * v * t01 + u * v * t11;
                // Bicubique (Catmull-Rom) : surface lisse, sans les « cassures »
                // tous les 0,25 mm du bilinéaire (elles marquaient la pièce).
                // (écart avec la vraie surface : très faible à ce pas de grille)
                if (a < 1 || b < 1 || a + 2 >= nx || b + 2 >= ny) return bil;
                auto cr = [](double p0, double p1, double p2, double p3, double t) {
                    return p1 + 0.5 * t * (p2 - p0 + t * (2 * p0 - 5 * p1 + 4 * p2 - p3 + t * (3 * (p1 - p2) + p3 - p0)));
                };
                double col[4];
                for (int jj = 0; jj < 4; ++jj) {
                    const int row = (b - 1 + jj) * nx;
                    float p[4];
                    for (int ii = 0; ii < 4; ++ii) {
                        p[ii] = T[row + a - 1 + ii];
                        if (p[ii] <= VIDE) return bil;
                    }
                    col[jj] = cr(p[0], p[1], p[2], p[3], u);
                }
                // jamais sous le plus bas des 4 nœuds (le bicubique peut
                // plonger au pied d'une paroi raide)
                const double bas = qMin(qMin(t00, t10), qMin(t01, t11));
                return qMax(bas, cr(col[0], col[1], col[2], col[3], v));
            };
            auto chemin = [&](double zt) -> PathsD {
                const qint64 cle = qRound64(zt * 1e4);
                auto itc = cache.constFind(cle);
                if (itc != cache.constEnd()) return itc.value();
                const float L = float(zt);
                auto dedans = [&](int a, int b) { return T[b * nx + a] > L; };
                auto pt = [&](qint64 e) -> PointD {                  // point sur une arête
                    const bool vert = e & 1; const qint64 n = e >> 1;
                    const int a = int(n % nx), b = int(n / nx);
                    const int a2 = vert ? a : a + 1, b2 = vert ? b + 1 : b;
                    const float v1 = T[b * nx + a], v2 = T[b2 * nx + a2];
                    double t = (std::fabs(v2 - v1) > 1e-9f) ? (L - v1) / double(v2 - v1) : 0.5;
                    t = qBound(0.0, t, 1.0);
                    return PointD(gx0 + (a + (a2 - a) * t) * res, gy0 + (b + (b2 - b) * t) * res);
                };
                QHash<qint64, qint64> suivant;
                for (int b = 0; b + 1 < ny; ++b) for (int a = 0; a + 1 < nx; ++a) {
                    const int cas = (dedans(a, b) ? 1 : 0) | (dedans(a + 1, b) ? 2 : 0)
                                  | (dedans(a + 1, b + 1) ? 4 : 0) | (dedans(a, b + 1) ? 8 : 0);
                    if (cas == 0 || cas == 15) continue;
                    const qint64 B = 2 * (qint64(b) * nx + a), Tt = 2 * (qint64(b + 1) * nx + a);
                    const qint64 Lf = 2 * (qint64(b) * nx + a) + 1, R = 2 * (qint64(b) * nx + a + 1) + 1;
                    auto seg = [&](qint64 de, qint64 vers) { suivant.insert(de, vers); };
                    switch (cas) {
                    case 1: seg(B, Lf); break;   case 2: seg(R, B); break;
                    case 3: seg(R, Lf); break;   case 4: seg(Tt, R); break;
                    case 5: seg(B, R); seg(Tt, Lf); break;          // col : régions reliées (prudent)
                    case 6: seg(Tt, B); break;   case 7: seg(Tt, Lf); break;
                    case 8: seg(Lf, Tt); break;  case 9: seg(B, Tt); break;
                    case 10: seg(Lf, B); seg(R, Tt); break;
                    case 11: seg(R, Tt); break;  case 12: seg(Lf, R); break;
                    case 13: seg(B, R); break;   case 14: seg(Lf, B); break;
                    }
                }
                PathsD ext;
                while (!suivant.isEmpty()) {
                    const qint64 depart = suivant.begin().key();
                    PathD boucle;
                    qint64 e = depart;
                    for (int garde = 0; garde < 10000000; ++garde) {
                        auto it = suivant.find(e);
                        if (it == suivant.end()) break;
                        boucle.push_back(pt(e));
                        const qint64 n = it.value();
                        suivant.erase(it);
                        e = n;
                        if (e == depart) break;
                    }
                    if (boucle.size() >= 3 && Area(boucle) > 0) {     // extérieurs ; trous : matière laissée
                        // Lissage : la grille de 0,25 mm donne des zigzags, surtout
                        // sur les pentes douces (chemin « tordu »). Moyenne glissante
                        // légère (déplacement de quelques centièmes au plus).
                        const int nb = int(boucle.size());
                        if (nb >= 8) {
                            for (int it = 0; it < 4; ++it) {
                                PathD l2(boucle.size());
                                for (int i = 0; i < nb; ++i) {
                                    const PointD &a0 = boucle[(i + nb - 1) % nb], &a1 = boucle[i], &a2 = boucle[(i + 1) % nb];
                                    l2[i] = PointD(0.25 * a0.x + 0.5 * a1.x + 0.25 * a2.x, 0.25 * a0.y + 0.5 * a1.y + 0.25 * a2.y);
                                }
                                boucle = l2;
                            }
                        }
                        // Recalage : chaque point remis EXACTEMENT sur T = zt (surface
                        // bicubique, pas de Newton le long de la pente). Sans ça, le
                        // lissage et l'interpolation linéaire font descendre l'outil
                        // de quelques centièmes sous la surface -> traces sur la pièce.
                        for (PointD &q : boucle) {
                            for (int it = 0; it < 4; ++it) {
                                const double v = Tval(q.x, q.y);
                                if (v <= VIDE + 1) break;
                                const double e = 0.02;
                                const double gxp = Tval(q.x + e, q.y), gxm = Tval(q.x - e, q.y);
                                const double gyp = Tval(q.x, q.y + e), gym = Tval(q.x, q.y - e);
                                if (gxp <= VIDE + 1 || gxm <= VIDE + 1 || gyp <= VIDE + 1 || gym <= VIDE + 1) break;
                                const double gx = (gxp - gxm) / (2 * e), gy = (gyp - gym) / (2 * e);
                                const double g2 = gx * gx + gy * gy;
                                if (g2 < 1e-6) break;
                                double dx = -(v - zt) * gx / g2, dy = -(v - zt) * gy / g2;
                                const double d = std::hypot(dx, dy);
                                if (d > 0.1) { dx *= 0.1 / d; dy *= 0.1 / d; }
                                q.x += dx; q.y += dy;
                                if (d < 1e-5) break;
                            }
                        }
                        ext.push_back(SimplifyPath(boucle, 0.001, true));
                    }
                }
                cache.insert(cle, ext);
                return ext;
            };
            // Écart à plat trop grand ? (test rapide Clipper) : la passe basse
            // doit tenir dans la passe haute agrandie de « écart max »
            auto tropEcarte = [&](const PathsD &haut, const PathsD &bas) -> bool {
                if (bas.empty() || haut.empty()) return false;
                const PathsD g = InflatePaths(haut, ecartMax, JoinType::Round, EndType::Polygon, 2.0, 3);
                const PathsD dif = Difference(bas, g, FillRule::NonZero, 3);
                double a = 0;
                for (const PathD &p : dif) a += std::fabs(Area(p));
                return a > 0.05;
            };

            // Couches : pas maximum = passe de finition, puis couches ajoutées
            // tant que l'écart à plat dépasse « écart max » (dessus peu pentu)
            //  Mixte + écart constant : règle de l'HYPOTÉNUSE sur les parois. Le pas en Z
            //  vaut écart x sin(angle de séparation) : sur toute paroi plus raide que
            //  l'angle, l'écart mesuré le long de la surface (hypoténuse) <= écart.
            //  Même écart partout (dessus en écart constant, parois en Z constant).
            const bool hypo = m_d["stratFin"].toInt(2) == 3 && m_d["motifBal"].toInt(0) == 2;
            const double angSepH = qBound(5.0, m_d["angleSep"].toDouble(35.0), 85.0);
            const double passeZ = hypo ? qMax(0.01, ecartMax * std::sin(qDegreesToRadians(angSepH))) : passeFin;
            QVector<double> zf;
            for (double z = doc.bbMax[2] - passeZ; z > pl.zFin + 1e-6; z -= passeZ) zf << z;
            zf << pl.zFin;
            if (!hypo) {
                QVector<double> res;
                double zHautPrec = doc.bbMax[2];                  // au-dessus : rien
                for (double zb : zf) {
                    QVector<QPair<double, double>> pile{{zHautPrec, zb}};
                    QVector<double> ajout;
                    int garde = 0;
                    while (!pile.isEmpty() && garde++ < 60) {
                        auto [za, zc] = pile.takeLast();
                        if (za - zc < 0.1) { ajout << zc; continue; }    // pas mini ~0,06 mm
                        const PathsD ha = (za >= doc.bbMax[2] - 1e-9) ? PathsD() : chemin(za);
                        if (tropEcarte(ha, chemin(zc))) { const double zm = (za + zc) / 2; pile << qMakePair(zm, zc) << qMakePair(za, zm); }
                        else ajout << zc;
                    }
                    std::sort(ajout.begin(), ajout.end(), std::greater<double>());
                    for (double z : ajout) if (res.isEmpty() || std::fabs(res.last() - z) > 1e-6) res << z;
                    zHautPrec = zb;
                }
                zf = res;
            }

            if (m_d["stratFin"].toInt(2) == 1)                // balayage seul : pas de couches en Z
                out << comment(QString("FINITION  T%1 %2 (%3)  suit la surface, ecart %4 mm, chemin du centre calcule")
                               .arg(oFin.T).arg(oFin.nom, oFin.boule ? "boule" : oFin.f.type == 2 ? "conique" : oFin.f.type == 3 ? "torique" : oFin.f.type == 4 ? "forme STL" : "plate").arg(fc(ecartMax)), blkId);
            else
                out << comment(QString("FINITION  T%1 %2 (%3)  %4 couches : pas max %5 mm, ecart max %6 mm, chemin du centre calcule")
                               .arg(oFin.T).arg(oFin.nom, oFin.boule ? "boule" : oFin.f.type == 2 ? "conique" : oFin.f.type == 3 ? "torique" : oFin.f.type == 4 ? "forme STL" : "plate")
                               .arg(zf.size()).arg(fc(passeZ), fc(ecartMax)), blkId);
            if (hypo)
                out << comment(QString("MIXTE : parois (> %1 deg) en Z constant pas %2 mm = ecart x sin %1 deg (hypotenuse <= %3 mm), dessus en ecart constant %3 mm")
                               .arg(fc(angSepH), fc(passeZ), fc(ecartMax)), blkId);
            const int iTeteFin = out.size();
            appelOutil(oFin, "Fin");
            double SFin = m_d["sFin"].toDouble();
            if (m_d["modeSFin"].toInt(0) == 1 && oFin.R > 0) SFin = SFin * 1000.0 / (M_PI * 2.0 * oFin.R);
            const QString FFin  = avanceStr(m_d["avanceFin"].toDouble(), m_d["modeAvanceFin"].toInt(0), SFin, oFin.dents);
            const QString FpFin = avanceStr(m_d["avPlongeeFin"].toDouble(), m_d["modeAvPlongeeFin"].toInt(0), SFin, oFin.dents);
            const int strat = m_d["stratFin"].toInt(2);       // 0 Z constant, 1 balayage, 2 les deux, 3 mixte (pente)
            if (strat == 1) zf.clear();                      // balayage seul : pas de niveaux
            // ── Position de l'outil et liaisons (repère du modèle) ──
            //  Proche : on glisse SUR la surface (pointe = T), pas de remontée.
            //  Loin   : petit saut juste au-dessus de la surface survolée (+1 mm),
            //           jamais toute la hauteur de sécurité.
            bool posOk = false;
            bool fAMettre = true;                         // prochain G1 : remettre l'avance de travail
            double px = 0, py = 0, pz = 0;
            const double zMinF = pl.zFin;
            // Matière réellement restante (ébauche, opérations précédentes, talon
            // non usiné) : plus basse pointe de l'outil de finition qui ne la touche
            // pas, repère modèle ; -1e30 s'il n'y a rien (ou pas de carte).
            auto zMat = [&](double x, double y) -> double {
                if (!matUtile) return -1e30;
                const double hc = mat.hContact(x - ox, y - oy, oFin.f);
                return hc < -1e29 ? -1e30 : hc + oz;
            };
            // au-delà : ce n'est plus la surépaisseur d'ébauche, on ne glisse pas dedans
            const double seuilMat = m_d["passeEb"].toDouble(2.0)
                                    + qMax(m_d["surepLat"].toDouble(0.3), m_d["surepFond"].toDouble(0.2)) + 0.3;
            // Hauteur survolée : pointe sur la pièce le long du trajet, avec une
            // bande de ±1,5 mm de chaque côté (surépaisseur laissée par l'ébauche),
            // et au-dessus de la matière restante (talon...)
            auto zSurvol = [&](double x0, double y0, double x1, double y1) -> double {
                double m = -1e30;
                const double L = std::hypot(x1 - x0, y1 - y0);
                const double nxp = L > 1e-9 ? -(y1 - y0) / L : 0.0, nyp = L > 1e-9 ? (x1 - x0) / L : 0.0;
                const int nS = qMax(1, int(L / 0.5));
                for (int i = 0; i <= nS; ++i)
                    for (double dec : {-1.5, -0.75, 0.0, 0.75, 1.5}) {
                        const double t = Tval(x0 + (x1 - x0) * i / nS + nxp * dec, y0 + (y1 - y0) * i / nS + nyp * dec);
                        if (t > VIDE + 1) m = qMax(m, t);
                        if (dec == 0.0) m = qMax(m, zMat(x0 + (x1 - x0) * i / nS, y0 + (y1 - y0) * i / nS));
                    }
                return m;
            };
            // Distance d'approche (BLK FORM) : rapide jusqu'à cette hauteur au-dessus
            // du point d'entrée, puis descente à l'avance de plongée
            const double dApp = qMax(0.5, m_approche);
            auto allerA = [&](double x, double y, double z, double lienMax) {
                if (!posOk) {
                    out << line(GCodeLine::Rapid, "G0 X" + fc(x - ox) + " Y" + fc(y - oy), "", blkId);
                    out << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, qMax(z, zMat(x, y)) - oz + dApp)), "", blkId);
                    out << line(GCodeLine::Linear, "G1 Z" + fc(z - oz) + " " + FpFin, "", blkId);
                    posOk = true; px = x; py = y; pz = z; fAMettre = true;
                    return;
                }
                const double d = std::hypot(x - px, y - py);
                if (d < 1e-4 && std::fabs(z - pz) < 1e-4) return;
                if (d <= lienMax) {                       // glisser sur la surface
                    const int nS = qMax(1, int(d / 0.1));
                    QVector<QPointF> pts; bool ok = true;
                    for (int i = 1; i <= nS; ++i) {
                        const double xx = px + (x - px) * i / nS, yy = py + (y - py) * i / nS;
                        const double t = Tval(xx, yy);
                        if (t <= VIDE + 1) { ok = false; break; }
                        if (zMat(xx, yy) > qMax(t, zMinF) + seuilMat) { ok = false; break; }   // matière non ébauchée
                        pts << QPointF(xx, yy);
                    }
                    if (ok) {
                        for (int i = 0; i < pts.size(); ++i) {
                            const double zz = (i == pts.size() - 1) ? z : qMax(Tval(pts[i].x(), pts[i].y()), zMinF);
                            out << line(GCodeLine::Linear, "G1 X" + fc(pts[i].x() - ox) + " Y" + fc(pts[i].y() - oy)
                                                           + " Z" + fc(zz - oz) + (i == 0 ? " " + FFin : QString()), "", blkId);
                        }
                        px = x; py = y; pz = z; fAMettre = false;
                        return;
                    }
                }
                double zp = qMax(qMax(pz, z), zSurvol(px, py, x, y)) + dApp;    // distance d'approche au-dessus de la surface
                const double zpG = qMin(zSecu, zp - oz);
                out << line(GCodeLine::Rapid, "G0 Z" + fc(zpG), "", blkId);
                out << line(GCodeLine::Rapid, "G0 X" + fc(x - ox) + " Y" + fc(y - oy), "", blkId);
                {
                    const double zD = qMax(z, zMat(x, y)) - oz + dApp;   // jamais de rapide dans la matière laissée
                    if (zD < zpG - 1e-6) out << line(GCodeLine::Rapid, "G0 Z" + fc(zD), "", blkId);
                }
                out << line(GCodeLine::Linear, "G1 Z" + fc(z - oz) + " " + FpFin, "", blkId);
                px = x; py = y; pz = z; fAMettre = true;
            };
            auto couper = [&](double x, double y, double z, bool premierF) {
                const bool f = premierF || fAMettre;
                out << line(GCodeLine::Linear, "G1 X" + fc(x - ox) + " Y" + fc(y - oy) + " Z" + fc(z - oz)
                                               + (f ? " " + FFin : QString()), "", blkId);
                px = x; py = y; pz = z; fAMettre = false;
            };
            struct MorcZ { double zt; int niv; QVector<QPointF> pts; };
            QVector<MorcZ> tousZ;
            int n = 0;
            for (double zt : zf) {
                ++n;
                Progression::phase = 2; Progression::nbEtapes = int(zf.size()); Progression::etape = n;
                if (Progression::annuler) break;
                const double z = zt - oz;
                if (z >= zDessus - 1e-6) continue;
                int k = 0;
                for (const PathD &p : chemin(zt)) {
                    Contour2D ct;
                    for (auto it = p.rbegin(); it != p.rend(); ++it) ct << QPointF(it->x, it->y);   // sens horaire = avalant en M3
                    if (ct.size() < 3) continue;
                    ++k;
                    const GCodeLine titre = comment(QString("--- Finition %1/%2  Z%3%4 ---").arg(n).arg(zf.size()).arg(fc(z))
                                   .arg(k > 1 ? QString("  morceau %1").arg(k) : QString()), blkId);
                    // Passe émise directement : descente PILE sur le chemin (sûr :
                    // l'outil y touche juste la pièce), tour complet, remontée.
                    // Pas d'entrée/sortie tangente (elle peut rentrer dans la pièce).
                    // Finition mixte : seulement les morceaux sur les parois raides.
                    const double zLib = qMin(zSecu, z + m_d["passeEb"].toDouble(2.0) + 1.0);
                    QVector<QVector<QPointF>> morcZ;
                    if (aZone) {
                        // zone choisie : seulement les morceaux du tour dans la zone,
                        // puis (mixte) seulement sur les parois raides
                        PathD fer; for (const QPointF &q : ct) fer.push_back(PointD(q.x(), q.y()));
                        for (const PathD &o : bordsDans(PathsD{fer}, limFinP)) {
                            // points tous les 0,2 mm au plus : le bord tombe au bon endroit
                            QVector<QPointF> pts;
                            for (size_t i = 0; i < o.size(); ++i) {
                                if (i > 0) {
                                    const double dx = o[i].x - o[i - 1].x, dy = o[i].y - o[i - 1].y;
                                    const int nd = int(std::hypot(dx, dy) / 0.2);
                                    for (int k = 1; k <= nd; ++k)
                                        pts << QPointF(o[i - 1].x + dx * k / (nd + 1), o[i - 1].y + dy * k / (nd + 1));
                                }
                                pts << QPointF(o[i].x, o[i].y);
                            }
                            QVector<QPointF> cur;
                            for (const QPointF &q : pts) {
                                if ((zoneZ.isEmpty() || dansMasque(zoneZ, q.x(), q.y())) && contactSurFaces(q.x(), q.y())) cur << q;
                                else { if (cur.size() >= 2) morcZ << cur; cur.clear(); }
                            }
                            if (cur.size() >= 2) morcZ << cur;
                        }
                    } else if (zoneZ.isEmpty()) {
                        QVector<QPointF> tout = ct; tout << ct[0];
                        morcZ << tout;
                    } else {
                        // départ sur un point hors zone pour ne pas couper un morceau en deux
                        int dep = 0;
                        for (int q = 0; q < ct.size(); ++q) if (!dansMasque(zoneZ, ct[q].x(), ct[q].y())) { dep = q; break; }
                        QVector<QPointF> cur;
                        for (int q = 0; q <= ct.size(); ++q) {
                            const QPointF &pq = ct[(dep + q) % ct.size()];
                            if (dansMasque(zoneZ, pq.x(), pq.y())) cur << pq;
                            else { if (cur.size() >= 2) morcZ << cur; cur.clear(); }
                        }
                        if (cur.size() >= 2) morcZ << cur;
                    }
                    Q_UNUSED(zLib);
                    for (const QVector<QPointF> &m : std::as_const(morcZ))
                        if (m.size() >= 2) tousZ.push_back(MorcZ{zt, n, m});
                    Q_UNUSED(titre);
                }
            }

            // ── Z constant : ZONE PAR ZONE ──
            //  Les morceaux de tous les niveaux sont regroupés en zones (morceaux
            //  de niveaux voisins qui se touchent : un flanc, une pente). Chaque
            //  zone est finie de haut en bas avant la suivante, la plus proche d'abord.
            if (!tousZ.isEmpty()) {
                const int nM = tousZ.size();
                auto distM = [](const QVector<QPointF> &a, const QVector<QPointF> &b) {
                    double m = 1e30;
                    const int sa = qMax(1, int(a.size()) / 60), sb = qMax(1, int(b.size()) / 60);
                    for (int i = 0; i < a.size(); i += sa)
                        for (int j = 0; j < b.size(); j += sb)
                            m = qMin(m, std::hypot(a[i].x() - b[j].x(), a[i].y() - b[j].y()));
                    return m;
                };
                QVector<int> par(nM);
                for (int i = 0; i < nM; ++i) par[i] = i;
                std::function<int(int)> rac = [&](int i) { return par[i] == i ? i : par[i] = rac(par[i]); };
                // niveaux voisins : écart de niveau <= 2 indices ; contact à plat <= 2 × écart + 1 mm
                for (int i = 0; i < nM; ++i)
                    for (int j = i + 1; j < nM; ++j) {
                        if (std::abs(tousZ[i].niv - tousZ[j].niv) > 2
                            && std::fabs(tousZ[i].zt - tousZ[j].zt) > passeZ * 1.5 + 0.01) continue;
                        if (distM(tousZ[i].pts, tousZ[j].pts) > 2.0 * ecartMax + 1.0) continue;
                        par[rac(i)] = rac(j);
                    }
                QMap<int, QVector<int>> zonesZ;
                for (int i = 0; i < nM; ++i) zonesZ[rac(i)] << i;
                QList<QVector<int>> restZ = zonesZ.values();
                out << comment(QString("FINITION Z CONSTANT  %1 zone(s), chacune de haut en bas").arg(restZ.size()), blkId);
                int numZone = 0;
                while (!restZ.isEmpty()) {
                    // zone la plus proche (de son morceau le plus haut)
                    int bz = 0; double bd = 1e30;
                    for (int z = 0; z < restZ.size(); ++z) {
                        int haut = restZ[z].first();
                        for (int k : restZ[z]) if (tousZ[k].zt > tousZ[haut].zt) haut = k;
                        const QPointF &a = tousZ[haut].pts.first();
                        const double dd = posOk ? std::hypot(a.x() - px, a.y() - py) : double(z);
                        if (dd < bd) { bd = dd; bz = z; }
                    }
                    QVector<int> zn = restZ.takeAt(bz);
                    std::stable_sort(zn.begin(), zn.end(), [&](int a, int b) { return tousZ[a].zt > tousZ[b].zt; });
                    out << comment(QString("--- Zone %1 : %2 morceau(x) ---").arg(++numZone).arg(zn.size()), blkId);
                    // dans un même niveau : le morceau le plus proche d'abord
                    int i0 = 0;
                    while (i0 < zn.size()) {
                        int i1 = i0;
                        while (i1 < zn.size() && std::fabs(tousZ[zn[i1]].zt - tousZ[zn[i0]].zt) < 1e-9) ++i1;
                        QVector<int> niv = zn.mid(i0, i1 - i0);
                        const double zt = tousZ[zn[i0]].zt;
                        out << comment(QString("--- Finition %1/%2  Z%3 ---").arg(tousZ[zn[i0]].niv).arg(zf.size()).arg(fc(zt - oz)), blkId);
                        while (!niv.isEmpty()) {
                            int best = 0; double bdd = 1e30;
                            for (int i = 0; i < niv.size(); ++i) {
                                const QPointF &a = tousZ[niv[i]].pts.first();
                                const double dd = posOk ? std::hypot(a.x() - px, a.y() - py) : double(i);
                                if (dd < bdd) { bdd = dd; best = i; }
                            }
                            QVector<QPointF> m = tousZ[niv.takeAt(best)].pts;
                            const bool ferme = m.size() > 3 && std::hypot(m.first().x() - m.last().x(), m.first().y() - m.last().y()) < 0.05;
                            if (ferme && posOk) {
                                m.removeLast();
                                int kb = 0; double db = 1e30;
                                for (int i = 0; i < m.size(); ++i) {
                                    const double dd = std::hypot(m[i].x() - px, m[i].y() - py);
                                    if (dd < db) { db = dd; kb = i; }
                                }
                                std::rotate(m.begin(), m.begin() + kb, m.end());
                                m << m.first();
                            }
                            allerA(m[0].x(), m[0].y(), zt, 2.0);
                            for (int q = 1; q < m.size(); ++q) couper(m[q].x(), m[q].y(), zt, q == 1);
                        }
                        i0 = i1;
                    }
                }
            }

            // ── Zones plates : toute la surface vidée (plus d'îlot au milieu) ──
            //  (elle gère ses propres approches : on remonte d'abord à la sécurité)
            if (strat != 1 && strat != 3 && posOk) {
                out << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "", blkId);
                posOk = false;
            }
            if (strat != 1 && strat != 3)          // mixte : le balayage fait les zones plates
            //  Pour chaque face plane horizontale : zone où la pointe peut
            //  descendre au Z de la face = chemin(z−δ) − chemin(z+δ), vidée
            //  en passes concentriques vers l'intérieur au Z de la face.
            {
                QMap<int, bool> plane; QMap<int, double> zs; QMap<int, int> nb; QMap<int, double> aireF;
                for (int t = 0; t < doc.meshFace.size() && (t + 1) * 18 <= doc.mesh.size(); ++t) {
                    const int f = doc.meshFace[t];
                    const float *p = doc.mesh.constData() + t * 18;
                    bool ok = plane.value(f, true);
                    for (int kk = 0; kk < 3; ++kk) { if (p[kk * 6 + 5] < 0.999f) ok = false; zs[f] += p[kk * 6 + 2]; nb[f] += 1; }
                    aireF[f] += 0.5 * std::fabs((p[6] - p[0]) * (p[13] - p[1]) - (p[12] - p[0]) * (p[7] - p[1]));
                    plane[f] = ok;
                }
                QVector<double> zPlats;
                for (auto it = plane.cbegin(); it != plane.cend(); ++it) {
                    if (!it.value() || aireF[it.key()] < 1.0) continue;
                    const double z0 = zs[it.key()] / nb[it.key()];
                    if (z0 <= pl.zFin + 1e-6 || z0 - oz >= zDessus - 1e-6) continue;
                    bool deja = false;
                    for (double z : zPlats) if (std::fabs(z - z0) < 1e-3) deja = true;
                    if (!deja) zPlats << z0;
                }
                std::sort(zPlats.begin(), zPlats.end(), std::greater<double>());
                // pas entre passes : crête de 0,01 mm pour la boule
                const double pas = oFin.boule ? qBound(0.1, 2.0 * std::sqrt(2.0 * r * 0.01), r)
                                 : qMax(0.1, 1.2 * (oFin.f.rPlat() > 0.05 ? oFin.f.rPlat() : 0.1));
                for (double z0 : zPlats) {
                    PathsD zone = Difference(chemin(z0 - 0.003), chemin(z0 + 0.003), FillRule::NonZero, 3);
                    // limité à la zone choisie (contour agrandi) s'il y en a une
                    if (!limFin.isEmpty()) {
                        PathsD lim;
                        for (const Contour2D &c : limFin) { PathD pp; for (const QPointF &q : c) pp.push_back(PointD(q.x(), q.y())); lim.push_back(pp); }
                        zone = Intersect(zone, lim, FillRule::NonZero, 3);
                    }
                    double aire = 0; for (const PathD &p : zone) aire += std::fabs(Area(p));
                    if (aire < 1.0) continue;
                    const double z = z0 - oz;
                    out << comment(QString("--- Finition zone plate Z%1 : vidage, pas %2 ---").arg(fc(z), fc(pas)), blkId);
                    PathsD anneau = InflatePaths(zone, -pas * 0.5, JoinType::Round, EndType::Polygon, 2.0, 3);
                    // hauteur de liaison : au-dessus de la matière restante de la zone
                    double zLibP = z + 1.0;
                    if (matUtile) {
                        const Rect<double> bb = GetBounds(zone);
                        for (double yy = bb.top; yy <= bb.bottom; yy += 1.0)
                            for (double xx = bb.left; xx <= bb.right; xx += 1.0) {
                                bool in = false;
                                for (const PathD &pz2 : zone) if (PointInPolygon(PointD(xx, yy), pz2) == PointInPolygonResult::IsInside) in = !in;
                                if (in) zLibP = qMax(zLibP, zMat(xx, yy) - oz + 0.5);
                            }
                        zLibP = qMin(zSecu, zLibP);
                    }
                    int garde = 0;
                    while (!anneau.empty() && garde++ < 2000) {
                        for (const PathD &p0 : anneau) {
                            const PathD p = SimplifyPath(p0, 0.005, true);
                            if (p.size() < 3) continue;
                            Contour2D ct;
                            for (auto it = p.rbegin(); it != p.rend(); ++it) ct << QPointF(it->x, it->y);
                            out << line(GCodeLine::Rapid, "G0 X" + fc(ct[0].x() - ox) + " Y" + fc(ct[0].y() - oy), "", blkId);
                            out << line(GCodeLine::Rapid, "G0 Z" + fc(zLibP), "", blkId);
                            out << line(GCodeLine::Linear, "G1 Z" + fc(z) + " " + FpFin, "", blkId);
                            for (int q = 1; q <= ct.size(); ++q) {
                                const QPointF &pq = ct[q % ct.size()];
                                out << line(GCodeLine::Linear, "G1 X" + fc(pq.x() - ox) + " Y" + fc(pq.y() - oy)
                                                               + (q == 1 ? " " + FFin : QString()), "", blkId);
                            }
                            out << line(GCodeLine::Rapid, "G0 Z" + fc(zLibP), "", blkId);
                        }
                        anneau = InflatePaths(anneau, -pas, JoinType::Round, EndType::Polygon, 2.0, 3);
                    }
                    out << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "", blkId);
                }
            }

            // ── Balayage parallèle : allers-retours qui suivent la surface ──
            //  Lignes dans le sens de la plus grande longueur, écartées de
            //  « écart max ». Z = hauteur de pointe T (drop-cutter) lue tous
            //  les 0,1 mm (bilinéaire), simplifiée à 0,005 mm.
            if (strat != 0) {
                PathsD lim;
                for (const Contour2D &c : limFin) { PathD pp; for (const QPointF &q : c) pp.push_back(PointD(q.x(), q.y())); lim.push_back(pp); }
                auto dansZone = [&](double x, double y) {
                    if (lim.empty()) return true;
                    for (const PathD &pp : lim) if (PointInPolygon(PointD(x, y), pp) != PointInPolygonResult::IsOutside) return true;
                    return false;
                };
                // ── Réglages : motif (lignes / escargot), sens, angle, départ ──
                //  sensBal : 0 aller-retour, 1 avalant, 2 opposition (M3)
                //  angleBal : < 0 = auto (dans la plus grande longueur), sinon degrés (0 = X)
                //  motifBal : 0 lignes, 1 escargot, 2 écart constant ; departEsc : 0 extérieur, 1 centre
                const int sensBal  = qBound(0, m_d["sensBal"].toInt(0), 2);
                const int motifBal = qBound(0, m_d["motifBal"].toInt(0), 2);
                const bool depCentre = m_d["departEsc"].toInt(0) == 1;
                double angB = m_d["angleBal"].toDouble(-1.0);
                if (angB < 0) angB = (doc.bbMax[1] - doc.bbMin[1]) >= (doc.bbMax[0] - doc.bbMin[0]) ? 90.0 : 0.0;
                const double ca = std::cos(qDegreesToRadians(angB)), sa = std::sin(qDegreesToRadians(angB));
                // repère des lignes : w le long de la ligne, u d'une ligne à l'autre
                auto XY = [&](double w, double u) { return QPointF(w * ca - u * sa, w * sa + u * ca); };
                double u0 = 1e30, u1 = -1e30, w0 = 1e30, w1 = -1e30;
                for (int c = 0; c < 4; ++c) {
                    const double x = (c & 1) ? doc.bbMax[0] + r : doc.bbMin[0] - r;
                    const double y = (c & 2) ? doc.bbMax[1] + r : doc.bbMin[1] - r;
                    const double w = x * ca + y * sa, u = -x * sa + y * ca;
                    w0 = qMin(w0, w); w1 = qMax(w1, w); u0 = qMin(u0, u); u1 = qMax(u1, u);
                }
                const double pasB = ecartMax;
                const double pech = 0.1;
                const double zMin = pl.zFin;
                auto pointValide = [&](double x, double y) {
                    const double t = Tval(x, y);
                    if (t <= VIDE + 1 || !dansZone(x, y) || !dansMasque(zoneB, x, y) || !contactSurFaces(x, y)) return false;
                    return true;
                };
                static const char *nomsSens[3] = {"aller-retour", "avalant", "opposition"};
                if (motifBal == 0)
                    out << comment(QString("FINITION BALAYAGE  %1 lignes a %2 deg, ecart %3 mm, %4")
                                   .arg(int((u1 - u0) / pasB) + 1).arg(fc(angB)).arg(fc(pasB)).arg(nomsSens[sensBal]), blkId);
                // simplification (w, z) : Douglas-Peucker
                std::function<void(const QVector<QPointF>&, int, int, QVector<bool>&)> dp =
                    [&](const QVector<QPointF> &p, int i0, int i1, QVector<bool> &garde) {
                        if (i1 <= i0 + 1) return;
                        const QPointF a = p[i0], b = p[i1];
                        double dMax = -1; int iM = -1;
                        for (int i = i0 + 1; i < i1; ++i) {
                            const double t = (p[i].x() - a.x()) / qMax(1e-9, b.x() - a.x());
                            const double d = std::fabs(p[i].y() - (a.y() + t * (b.y() - a.y())));
                            if (d > dMax) { dMax = d; iM = i; }
                        }
                        if (dMax > 0.0005) { garde[iM] = true; dp(p, i0, iM, garde); dp(p, iM, i1, garde); }
                    };
                auto fz = [](double v) {
                    QString t = QString::number(v, 'f', 4);
                    while (t.endsWith('0')) t.chop(1);
                    if (t.endsWith('.')) t += '0';
                    return t;
                };
                QVector<double> niveaux;
                if (m_d["profFin"].toBool(false)) {
                    const double pp = qMax(0.1, m_d["passeProfFin"].toDouble(1.0));
                    float tMin = 1e30f;
                    for (float tv : T) if (tv > VIDE + 1) tMin = qMin(tMin, tv);
                    tMin = qMax(tMin, float(zMin));
                    for (double L = pl.brutMax[2] - pp; L > tMin + 0.05; L -= pp) niveaux << L;
                }
                niveaux << std::numeric_limits<double>::quiet_NaN();   // passe finale sur la surface

                // ════════ ESCARGOT : tours concentriques qui suivent la surface ════════
                if (motifBal == 1) {
                    // ── Contour de départ : DESSIN exact (pas de grille) ──
                    //  Sans zone : ombre de la pièce (coupe du STEP au plus bas, comme
                    //  l'ébauche). Avec zone : la zone choisie. Avant, le bord venait
                    //  de cases de 0,25 mm : son escalier était recopié dans tous les
                    //  tours (passes ondulées).
                    PathsD base;
                    if (aZone) base = Intersect(versClip(pl.zone), versClip(pl.limite), FillRule::NonZero, 4);
                    else if (!pl.couches.isEmpty()) base = versClip(pl.couches.last().ombre);
                    if (base.empty()) base = chemin(zMin + 0.01);
                    // contour du maillage : des milliers de points serrés -> allégé à 2 µm
                    base = SimplifyPaths(base, 0.002);
                    qDebug() << "[U3D] escargot : base" << base.size() << "contours,"
                             << [&]{ size_t n = 0; for (const PathD &q : base) n += q.size(); return n; }() << "points";
                    // ── Tours à pas constant ──
                    //  1er tour : le contour lui-même (pointes vives). Ensuite, dans les
                    //  angles, RAYONS CONCENTRIQUES (rayon − pas à chaque tour, depuis
                    //  R0) : l'écart reste exactement le pas. Plus loin que R0 : décalage
                    //  simple. Ce que les rayons ne couvrent pas (bout des pointes, ligne
                    //  où les tours se rejoignent) : passes de remplissage plus bas.
                    const double R0 = qMax(3.0, 6.0 * pasB);
                    std::vector<PathsD> tours;
                    {
                        const PathsD noyau = InflatePaths(base, -R0, JoinType::Round, EndType::Polygon, 2.0, 4, 0.001);
                        for (int k = 0; k < 5000 && !Progression::annuler; ++k) {
                            const double d = 0.05 + k * pasB;
                            PathsD t;
                            if (k == 0) t = InflatePaths(base, -d, JoinType::Miter, EndType::Polygon, 50.0, 4);
                            else if (d < R0) t = noyau.empty() ? PathsD() : InflatePaths(noyau, R0 - d, JoinType::Round, EndType::Polygon, 2.0, 4, 0.001);
                            else t = InflatePaths(base, -d, JoinType::Round, EndType::Polygon, 2.0, 4, 0.001);
                            if (t.empty()) { if (d >= R0 || noyau.empty()) break; continue; }
                            tours.push_back(SimplifyPaths(t, 0.002));
                        }
                    }
                    // ── Remplissage : là où un point est à plus d'un demi-pas d'un tour ──
                    PathsD rempl;
                    {
                        const PathsD dedans = InflatePaths(base, -0.05, JoinType::Miter, EndType::Polygon, 50.0, 4);
                        PathsD lignes;                                   // contrôle de couverture : précision 0,01 suffit
                        for (const PathsD &t : tours) { const PathsD ts = SimplifyPaths(t, 0.01); lignes.insert(lignes.end(), ts.begin(), ts.end()); }
                        for (int it = 0; it < 3 && !dedans.empty() && !Progression::annuler; ++it) {
                            PathsD couv = InflatePaths(lignes, 0.55 * pasB, JoinType::Round, EndType::Joined, 2.0, 3);
                            if (!rempl.empty()) {
                                const PathsD co = InflatePaths(rempl, 0.55 * pasB, JoinType::Round, EndType::Round, 2.0, 4);
                                couv.insert(couv.end(), co.begin(), co.end());
                            }
                            PathsD trou = Difference(dedans, Union(couv, FillRule::NonZero, 4), FillRule::NonZero, 4);
                            PathsD trouOk;
                            for (const PathD &q : trou) if (std::fabs(Area(q)) > 0.05 * pasB * pasB) trouOk.push_back(q);
                            if (trouOk.empty()) break;
                            const PathsD zoneR = InflatePaths(trouOk, 0.5 * pasB, JoinType::Round, EndType::Polygon, 2.0, 4);
                            // passes vives (décalage simple) à mi-pas, coupées dans les trous
                            PathsD vives;
                            for (int k = 0; k < 5000 && !Progression::annuler; ++k) {
                                const double d = 0.05 + (k + (it % 2 ? 0.0 : 0.5)) * pasB;
                                const PathsD t = InflatePaths(base, -d, JoinType::Miter, EndType::Polygon, 50.0, 4);
                                if (t.empty()) break;
                                // seulement les décalages qui passent près d'un trou
                                if (Intersect(t, zoneR, FillRule::NonZero, 3).empty()) continue;
                                vives.insert(vives.end(), t.begin(), t.end());
                            }
                            int ajout = 0;
                            for (const PathD &q : bordsDans(vives, zoneR))
                                if (longueur(q) >= 0.3) { rempl.push_back(q); ++ajout; }
                            if (!ajout) break;
                        }
                    }
                    if (depCentre) std::reverse(tours.begin(), tours.end());
                    // avalant en M3 : matière non finie à droite. De l'extérieur : elle est
                    // au centre -> sens horaire. Du centre : elle est dehors -> sens trigo.
                    const bool horaire = (sensBal == 2) ? depCentre : !depCentre;
                    out << comment(QString("FINITION ESCARGOT  %1 tours, ecart %2 mm, depart %3, %4")
                                   .arg(int(tours.size())).arg(fc(pasB)).arg(depCentre ? "centre" : "exterieur")
                                   .arg(sensBal == 2 ? "opposition" : "avalant"), blkId);
                    // Départ du centre : entrée en RAMPE le long du premier tour, depuis la
                    // distance d'approche, à l'angle de rampe de l'outil (tableau outil).
                    // Renvoie l'indice du point où la rampe rejoint la surface.
                    bool premiereEntree = true;
                    // Morceau qui commence au bord de la pièce : au lieu de piquer en Z
                    // sur la surface (trace), descente DANS LE VIDE dans le prolongement
                    // du morceau, puis entrée de côté à la hauteur du point de départ.
                    auto glisse = [&](double x, double y, double lienMax) {
                        if (!posOk) return false;
                        const double d = std::hypot(x - px, y - py);
                        if (d > lienMax) return false;
                        const int nS = qMax(1, int(d / 0.1));
                        for (int i = 1; i <= nS; ++i) {
                            const double xx = px + (x - px) * i / nS, yy = py + (y - py) * i / nS;
                            const double t = Tval(xx, yy);
                            if (t <= VIDE + 1) return false;
                            if (zMat(xx, yy) > qMax(t, zMinF) + seuilMat) return false;
                        }
                        return true;
                    };
                    auto entreeLaterale = [&](const QVector<QVector3D> &m, double lienMax) -> bool {
                        if (m.size() < 2 || glisse(m[0].x(), m[0].y(), lienMax)) return false;
                        const int k = qMin(3, int(m.size()) - 1);
                        double dx = m[0].x() - m[k].x(), dy = m[0].y() - m[k].y();
                        const double L = std::hypot(dx, dy);
                        if (L < 1e-6) return false;
                        dx /= L; dy /= L;
                        const double z0 = m[0].z();
                        const double Lx = qMin(r, 4.0) + 0.5;
                        for (double s2 = 0.2; s2 <= Lx + 1e-9; s2 += 0.2) {
                            const double x = m[0].x() + dx * s2, y = m[0].y() + dy * s2;
                            if (Tval(x, y) > z0 + 0.02) return false;        // la pièce remonte : pas de place
                            if (zMat(x, y) > z0 + seuilMat) return false;    // matière laissée
                        }
                        allerA(m[0].x() + dx * Lx, m[0].y() + dy * Lx, z0, 0.0);
                        couper(m[0].x(), m[0].y(), z0, true);
                        return true;
                    };
                    auto entreeRampe = [&](const QVector<QVector3D> &m) -> int {
                        const double x0 = m[0].x(), y0 = m[0].y(), z0 = m[0].z();
                        if (posOk) {
                            const double zp = qMax(qMax(pz, z0), zSurvol(px, py, x0, y0)) + dApp;
                            out << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, zp - oz)), "", blkId);
                        }
                        out << line(GCodeLine::Rapid, "G0 X" + fc(x0 - ox) + " Y" + fc(y0 - oy), "", blkId);
                        out << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, qMax(z0, zMat(x0, y0)) - oz + dApp)), "Entree en rampe", blkId);
                        const double tanA = std::tan(qDegreesToRadians(qBound(1.0, oFin.rampe, 45.0)));
                        double s = 0; int i = 1; bool premier = true;
                        for (; i < m.size(); ++i) {
                            s += double((m[i] - m[i - 1]).toVector2D().length());
                            const double sur = qMax(0.0, dApp - s * tanA);
                            out << line(GCodeLine::Linear, "G1 X" + fc(m[i].x() - ox) + " Y" + fc(m[i].y() - oy)
                                                           + " Z" + fc(m[i].z() + sur - oz) + (premier ? " " + FpFin : QString()), "", blkId);
                            premier = false;
                            if (sur <= 0.0) break;
                        }
                        if (i >= m.size()) {                       // tour trop court : fin de descente sur place
                            i = int(m.size()) - 1;
                            out << line(GCodeLine::Linear, "G1 Z" + fc(m[i].z() - oz) + " " + FpFin, "", blkId);
                        }
                        posOk = true; px = m[i].x(); py = m[i].y(); pz = m[i].z(); fAMettre = true;
                        return qMin(i + 1, int(m.size()) - 1);
                    };
                    qDebug() << "[U3D] escargot :" << tours.size() << "tours," << rempl.size() << "remplissages";
                    // remplissage : après les tours, morceaux dans l'ordre du plus proche
                    const int nTours = int(tours.size());
                    {
                        std::vector<bool> pris(rempl.size(), false);
                        PointD cur = tours.empty() || tours.back().empty() ? PointD(0, 0) : tours.back().front().front();
                        for (size_t n = 0; n < rempl.size(); ++n) {
                            size_t kb = 0; double db = 1e30; bool inv = false;
                            for (size_t i = 0; i < rempl.size(); ++i) {
                                if (pris[i]) continue;
                                const double d0 = std::hypot(rempl[i].front().x - cur.x, rempl[i].front().y - cur.y);
                                const double d1 = std::hypot(rempl[i].back().x - cur.x, rempl[i].back().y - cur.y);
                                if (d0 < db) { db = d0; kb = i; inv = false; }
                                if (d1 < db) { db = d1; kb = i; inv = true; }
                            }
                            pris[kb] = true;
                            PathD q = rempl[kb];
                            if (inv) std::reverse(q.begin(), q.end());
                            cur = q.back();
                            tours.push_back(PathsD{q});
                        }
                    }
                    if (!rempl.empty())
                        out << comment(QString("--- %1 tours a pas constant (rayons concentriques R%2 dans les angles) + %3 passes de remplissage ---")
                                       .arg(nTours).arg(fc(R0)).arg(int(rempl.size())), blkId);
                    int nt = 0;
                    for (const PathsD &tour : tours) {
                        Progression::phase = 3; Progression::nbEtapes = int(tours.size()); Progression::etape = ++nt;
                        if (Progression::annuler) break;
                        const bool ferme = nt <= nTours;
                        for (PathD pth : tour) {
                            if (pth.size() < (ferme ? 3u : 2u)) continue;
                            if (ferme) {
                                const bool trigo = Area(pth) > 0;
                                if (trigo == horaire) std::reverse(pth.begin(), pth.end());
                            }
                            // départ au plus près de l'outil
                            if (posOk && ferme) {
                                size_t kb = 0; double db = 1e30;
                                for (size_t i = 0; i < pth.size(); ++i) {
                                    const double dd = std::hypot(pth[i].x - px, pth[i].y - py);
                                    if (dd < db) { db = dd; kb = i; }
                                }
                                std::rotate(pth.begin(), pth.begin() + kb, pth.end());
                            }
                            // points tous les 0,1 mm, Z sur la surface, morceaux valides
                            QVector<QVector<QVector3D>> morc; QVector<QVector3D> cur;
                            const size_t nseg = ferme ? pth.size() : pth.size() - 1;   // ouvert : pas de retour au début
                            for (size_t i = 0; i <= nseg; ++i) {
                                const PointD &a = pth[i % pth.size()], &bq = pth[(i + 1) % pth.size()];
                                const int nd = (i == nseg) ? 1 : qMax(1, int(std::hypot(bq.x - a.x, bq.y - a.y) / pech));
                                for (int k = 0; k < nd; ++k) {
                                    const double x = a.x + (bq.x - a.x) * k / nd, y = a.y + (bq.y - a.y) * k / nd;
                                    if (pointValide(x, y)) cur << QVector3D(float(x), float(y), float(qMax(Tval(x, y), zMin)));
                                    else { if (cur.size() >= 2) morc << cur; cur.clear(); }
                                    if (i == nseg) break;
                                }
                            }
                            if (cur.size() >= 2) morc << cur;
                            // Les tours extérieurs longent le bord de la pièce : la boule y
                            // touche tour à tour le dessus et la paroi, le tour se coupe en
                            // petits morceaux, et chaque morceau coûtait une remontée et un
                            // piquage. Les morceaux de moins de 1 mm sont ignorés : les tours
                            // voisins (à « écart » près) couvrent déjà ces points.
                            // (Pas de glissement d'un morceau à l'autre : la hauteur de pointe
                            //  hors des faces choisies ne tient pas compte des autres faces.)
                            auto longueur = [](const QVector<QVector3D> &m) {
                                double l = 0;
                                for (int i = 1; i < m.size(); ++i) l += double((m[i] - m[i - 1]).toVector2D().length());
                                return l;
                            };
                            for (const auto &m : morc) {
                                if (longueur(m) < (ferme ? 1.0 : 0.3)) continue;
                                int i0 = 1;
                                if (depCentre && premiereEntree) i0 = entreeRampe(m);   // départ du centre : en rampe
                                else if (!entreeLaterale(m, 2.5 * pasB + 0.2)) allerA(m[0].x(), m[0].y(), m[0].z(), 2.5 * pasB + 0.2);
                                premiereEntree = false;
                                // simplification légère : on garde un point sur 3 hors des virages
                                for (int i = i0; i < m.size(); ++i)
                                    if (i == m.size() - 1 || i % 3 == 0 || i == i0) couper(m[i].x(), m[i].y(), m[i].z(), i < i0 + 2);
                            }
                        }
                    }
                }

                // ════════ ÉCART CONSTANT : passes à distance constante LE LONG DE LA SURFACE ════════
                //  Le Z constant laisse le dessus peu pentu sans passe (plat jamais touché,
                //  bandes entre les couches) ; l'escargot XY s'écarte trop sur les flancs.
                //  Ici : distance mesurée SUR la surface de la pointe (T), depuis le bord de
                //  la zone (Dijkstra 16 voisins, poids = longueur 3D). Chaque passe est la
                //  courbe d'égale distance (carrés marchants interpolés : pas d'escalier),
                //  à (k + ½) × écart. Les passes sont reliées en SPIRALE continue : pendant
                //  le tour, l'outil se rapproche progressivement de la passe suivante.
                if (motifBal == 2) {
                    const int N = nx * ny;
                    QVector<char> okc(N, 0);
                    for (int j = 1; j + 1 < ny; ++j) for (int i = 1; i + 1 < nx; ++i)
                        okc[j * nx + i] = pointValide(gx0 + i * res, gy0 + j * res) ? 1 : 0;
                    // morceaux isolés trop petits (< 2 mm²) retirés
                    {
                        QVector<int> lab(N, -1); QVector<int> pile;
                        const int mini = int(2.0 / (res * res));
                        for (int k0 = 0; k0 < N; ++k0) {
                            if (!okc[k0] || lab[k0] >= 0) continue;
                            QVector<int> comp; pile.clear(); pile << k0; lab[k0] = k0;
                            while (!pile.isEmpty()) {
                                const int k = pile.takeLast(); comp << k;
                                const int i = k % nx, j = k / nx;
                                const int vs[4] = {i > 0 ? k - 1 : -1, i + 1 < nx ? k + 1 : -1, j > 0 ? k - nx : -1, j + 1 < ny ? k + nx : -1};
                                for (int v : vs) if (v >= 0 && okc[v] && lab[v] < 0) { lab[v] = k0; pile << v; }
                            }
                            if (comp.size() < mini) for (int k : comp) okc[k] = 0;
                        }
                    }
                    // BORD LISSÉ : la zone en cases de 0,25 mm a un bord en escalier ; la
                    // distance partant de ce bord recopiait l'escalier dans toutes les
                    // passes (ondulations de ±0,3 mm). On floute la zone (~0,9 mm), le
                    // bord devient le niveau 0,5 et la distance de départ est continue.
                    QVector<float> S(N, 0.f);
                    for (int k = 0; k < N; ++k) S[k] = okc[k] ? 1.f : 0.f;
                    {
                        const int rb = 3;                        // boîte 7 cases, 3 passes ≈ gaussienne σ ≈ 3,5 cases
                        QVector<float> tmp(N);
                        for (int pass = 0; pass < 3; ++pass) {
                            for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
                                double a = 0; for (int d = -rb; d <= rb; ++d) a += S[j * nx + qBound(0, i + d, nx - 1)];
                                tmp[j * nx + i] = float(a / (2 * rb + 1));
                            }
                            for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
                                double a = 0; for (int d = -rb; d <= rb; ++d) a += tmp[qBound(0, j + d, ny - 1) * nx + i];
                                S[j * nx + i] = float(a / (2 * rb + 1));
                            }
                        }
                    }
                    for (int k = 0; k < N; ++k) okc[k] = (okc[k] && S[k] > 0.5f) ? 1 : 0;
                    // distance le long de la surface depuis le bord (lissé) de la zone
                    QVector<float> D(N, 1e30f);
                    {
                        using Q = std::pair<float, int>;
                        std::priority_queue<Q, std::vector<Q>, std::greater<Q>> pq;
                        for (int j = 1; j + 1 < ny; ++j) for (int i = 1; i + 1 < nx; ++i) {
                            const int k = j * nx + i;
                            if (!okc[k] || S[k] >= 0.97f) continue;
                            // distance (continue) au niveau 0,5 du flou
                            const double gx = (S[k + 1] - S[k - 1]) / (2 * res), gy = (S[k + nx] - S[k - nx]) / (2 * res);
                            const double g = std::hypot(gx, gy);
                            const float d0 = g > 1e-3 ? float(qMin(1.5, (S[k] - 0.5) / g)) : 0.f;
                            if (d0 < D[k]) { D[k] = d0; pq.push({d0, k}); }
                        }
                        static const int V[16][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1},
                                                     {2,1},{2,-1},{-2,1},{-2,-1},{1,2},{1,-2},{-1,2},{-1,-2}};
                        while (!pq.empty()) {
                            const auto [dk, k] = pq.top(); pq.pop();
                            if (dk > D[k]) continue;
                            const int i = k % nx, j = k / nx;
                            for (const auto &v : V) {
                                const int i2 = i + v[0], j2 = j + v[1];
                                if (i2 < 0 || j2 < 0 || i2 >= nx || j2 >= ny) continue;
                                const int k2 = j2 * nx + i2;
                                if (!okc[k2]) continue;
                                const double dz = double(T[k2]) - double(T[k]);
                                const float nd = dk + float(std::sqrt(double(v[0] * v[0] + v[1] * v[1]) * res * res + dz * dz));
                                if (nd < D[k2]) { D[k2] = nd; pq.push({nd, k2}); }
                            }
                        }
                        // lissage (bruit de grille de Dijkstra) : σ ≈ 0,4 mm
                        for (int it = 0; it < 6; ++it) {
                            QVector<float> D2 = D;
                            for (int j = 1; j + 1 < ny; ++j) for (int i = 1; i + 1 < nx; ++i) {
                                const int k = j * nx + i;
                                if (!okc[k] || D[k] > 1e29f) continue;
                                double s = 0, w = 0;
                                for (int dj = -1; dj <= 1; ++dj) for (int di = -1; di <= 1; ++di) {
                                    const int k2 = k + dj * nx + di;
                                    if (!okc[k2] || D[k2] > 1e29f) continue;
                                    const double wt = (di == 0 ? 2.0 : 1.0) * (dj == 0 ? 2.0 : 1.0);
                                    s += wt * D[k2]; w += wt;
                                }
                                D2[k] = float(s / w);
                            }
                            D = D2;
                        }
                    }
                    float dMaxZ = 0.f;
                    for (int k = 0; k < N; ++k) if (okc[k] && D[k] < 1e29f) dMaxZ = qMax(dMaxZ, D[k]);
                    for (int k = 0; k < N; ++k) if (okc[k] && D[k] > 1e29f) okc[k] = 0;   // case non atteinte
                    // courbes d'égale distance (carrés marchants, segments reliés par arête)
                    struct Passe { int niv; QVector<QPointF> p; bool ferme; };
                    QVector<Passe> passes;
                    auto isolignes = [&](double L, int niv, QVector<Passe> &dest) {
                        QHash<qint64, QPointF> pt;               // point d'une arête
                        QHash<qint64, QVector<qint64>> voisin;   // arête -> arêtes reliées
                        auto ar = [&](int i, int j, int dir) { return (qint64(j) * nx + i) * 2 + dir; };   // 0 = horizontale, 1 = verticale
                        auto pose = [&](qint64 e, int i, int j, int dir) {
                            if (pt.contains(e)) return;
                            const int k1 = j * nx + i, k2 = dir == 0 ? k1 + 1 : k1 + nx;
                            const double a = D[k1], b = D[k2];
                            const double t = qBound(0.0, (L - a) / (b - a), 1.0);
                            pt.insert(e, dir == 0 ? QPointF(gx0 + (i + t) * res, gy0 + j * res) : QPointF(gx0 + i * res, gy0 + (j + t) * res));
                        };
                        for (int j = 1; j + 2 < ny; ++j) for (int i = 1; i + 2 < nx; ++i) {
                            const int k = j * nx + i;
                            if (!okc[k] || !okc[k + 1] || !okc[k + nx] || !okc[k + nx + 1]) continue;
                            const double c0 = D[k], c1 = D[k + 1], c2 = D[k + nx + 1], c3 = D[k + nx];   // bas-g, bas-d, haut-d, haut-g
                            const int code = (c0 > L ? 1 : 0) | (c1 > L ? 2 : 0) | (c2 > L ? 4 : 0) | (c3 > L ? 8 : 0);
                            if (code == 0 || code == 15) continue;
                            const qint64 eB = ar(i, j, 0), eD = ar(i + 1, j, 1), eH = ar(i, j + 1, 0), eG = ar(i, j, 1);
                            auto seg = [&](qint64 e1, qint64 e2) { voisin[e1] << e2; voisin[e2] << e1; };
                            pose(eB, i, j, 0); pose(eD, i + 1, j, 1); pose(eH, i, j + 1, 0); pose(eG, i, j, 1);
                            switch (code) {
                            case 1: case 14: seg(eG, eB); break;
                            case 2: case 13: seg(eB, eD); break;
                            case 3: case 12: seg(eG, eD); break;
                            case 4: case 11: seg(eD, eH); break;
                            case 6: case 9:  seg(eB, eH); break;
                            case 7: case 8:  seg(eG, eH); break;
                            case 5: case 10: {
                                const bool centre = (c0 + c1 + c2 + c3) * 0.25 > L;
                                if ((code == 5) == centre) { seg(eG, eH); seg(eB, eD); }
                                else { seg(eG, eB); seg(eD, eH); }
                                break;
                            }
                            }
                        }
                        QSet<qint64> vu;
                        for (auto it = voisin.cbegin(); it != voisin.cend(); ++it) {
                            if (vu.contains(it.key())) continue;
                            // départ : un bout de ligne ouverte s'il y en a un, sinon n'importe où
                            qint64 dep = it.key();
                            {
                                QSet<qint64> vu2; qint64 e = dep, prec = -1;
                                while (true) {
                                    vu2.insert(e);
                                    const QVector<qint64> &v = voisin[e];
                                    if (v.size() < 2) { dep = e; break; }
                                    const qint64 n2 = (v[0] != prec) ? v[0] : v[1];
                                    if (vu2.contains(n2)) break;
                                    prec = e; e = n2;
                                }
                            }
                            Passe ps; ps.niv = niv; ps.ferme = false;
                            qint64 e = dep, prec = -1;
                            while (true) {
                                vu.insert(e); ps.p << pt.value(e);
                                const QVector<qint64> &v = voisin[e];
                                qint64 n2 = -1;
                                for (qint64 c : v) if (c != prec && !vu.contains(c)) { n2 = c; break; }
                                if (n2 < 0) { for (qint64 c : v) if (c == dep && prec != -1 && c != prec) ps.ferme = true; break; }
                                prec = e; e = n2;
                            }
                            if (ps.p.size() >= 3) dest << ps;
                        }
                    };
                    int nNiv = 0;
                    for (double L = 0.5 * pasB; L < dMaxZ; L += pasB, ++nNiv) {
                        Progression::phase = 3; Progression::nbEtapes = int(dMaxZ / pasB) + 1; Progression::etape = nNiv + 1;
                        if (Progression::annuler) break;
                        isolignes(L, nNiv, passes);
                    }
                    // rééchantillonnage tous les 0,1 mm, longueur, sens (avalant en M3 : horaire de l'extérieur)
                    const bool horaire = (sensBal == 2) ? false : true;
                    auto reech = [&](const QVector<QPointF> &p, bool ferme) {
                        QVector<QPointF> r2; if (p.isEmpty()) return r2;
                        const int n = p.size(); r2 << p[0]; double reste = 0;
                        for (int i = 0; i + 1 < n + (ferme ? 1 : 0); ++i) {
                            const QPointF a = p[i], b = p[(i + 1) % n];
                            const double L = std::hypot(b.x() - a.x(), b.y() - a.y());
                            double t = pech - reste;
                            while (t <= L) { r2 << a + (b - a) * (t / L); t += pech; }
                            reste = L - (t - pech);
                        }
                        if (!ferme && (r2.last() - p.last()).manhattanLength() > 1e-6) r2 << p.last();
                        if (ferme && r2.size() > 1 && std::hypot(r2.last().x() - r2[0].x(), r2.last().y() - r2[0].y()) < 0.5 * pech) r2.removeLast();
                        return r2;
                    };
                    auto longueurP = [](const QVector<QPointF> &p, bool ferme) {
                        double l = 0; for (int i = 1; i < p.size(); ++i) l += std::hypot(p[i].x() - p[i - 1].x(), p[i].y() - p[i - 1].y());
                        if (ferme && p.size() > 1) l += std::hypot(p[0].x() - p.last().x(), p[0].y() - p.last().y());
                        return l;
                    };
                    QVector<Passe> P2;
                    for (Passe ps : passes) {
                        if (longueurP(ps.p, ps.ferme) < (ps.ferme ? 1.0 : 3.0)) continue;   // bouts ouverts < 3 mm : dents de scie du bord
                        if (ps.ferme) {
                            double a = 0; const int n = ps.p.size();
                            for (int i = 0; i < n; ++i) { const QPointF &u = ps.p[i], &v = ps.p[(i + 1) % n]; a += u.x() * v.y() - v.x() * u.y(); }
                            if ((a > 0) == horaire) std::reverse(ps.p.begin(), ps.p.end());
                        }
                        ps.p = reech(ps.p, ps.ferme);
                        if (ps.p.size() >= 3) P2 << ps;
                    }
                    passes = P2;
                    out << comment(QString("FINITION ECART CONSTANT  %1 passes, ecart %2 mm mesure le long de la surface, depart exterieur, %3")
                                   .arg(passes.size()).arg(fc(pasB)).arg(sensBal == 2 ? "opposition" : "avalant"), blkId);
                    // simplification 3D (Douglas-Peucker, 0,002 mm)
                    auto simplifier = [](const QVector<QVector3D> &m) {
                        const int n = m.size(); if (n < 3) return m;
                        QVector<char> g(n, 0); g[0] = g[n - 1] = 1;
                        QVector<QPair<int, int>> pile{{0, n - 1}};
                        while (!pile.isEmpty()) {
                            const auto [i0, i1] = pile.takeLast();
                            if (i1 <= i0 + 1) continue;
                            const QVector3D a = m[i0], ab = m[i1] - m[i0]; const float L2 = QVector3D::dotProduct(ab, ab);
                            float dM = -1; int iM = -1;
                            for (int i = i0 + 1; i < i1; ++i) {
                                const QVector3D ap = m[i] - a;
                                const float t = L2 > 1e-12f ? qBound(0.f, QVector3D::dotProduct(ap, ab) / L2, 1.f) : 0.f;
                                const float d = (ap - ab * t).length();
                                if (d > dM) { dM = d; iM = i; }
                            }
                            if (dM > 0.002f) { g[iM] = 1; pile << qMakePair(i0, iM) << qMakePair(iM, i1); }
                        }
                        QVector<QVector3D> r2; for (int i = 0; i < n; ++i) if (g[i]) r2 << m[i];
                        return r2;
                    };
                    auto Dval = [&](double x, double y) -> double {
                        const double fx = (x - gx0) / res, fy = (y - gy0) / res;
                        const int a = int(std::floor(fx)), b = int(std::floor(fy));
                        if (a < 0 || b < 0 || a + 1 >= nx || b + 1 >= ny) return 0;
                        const double u = fx - a, v = fy - b;
                        auto g = [&](int i, int j) { const int k = j * nx + i; return okc[k] ? double(D[k]) : 0.0; };
                        return (1 - u) * (1 - v) * g(a, b) + u * (1 - v) * g(a + 1, b) + (1 - u) * v * g(a, b + 1) + u * v * g(a + 1, b + 1);
                    };
                    // entrée de côté, venant de l'extérieur de la zone (sens où la distance diminue)
                    auto entreeCote = [&](const QVector3D &p0) -> bool {
                        const double e = 0.3;
                        double gx = Dval(p0.x() + e, p0.y()) - Dval(p0.x() - e, p0.y());
                        double gy = Dval(p0.x(), p0.y() + e) - Dval(p0.x(), p0.y() - e);
                        const double g = std::hypot(gx, gy);
                        if (g < 1e-6) return false;
                        gx = -gx / g; gy = -gy / g;                        // vers le bord
                        const double z0 = p0.z();
                        const double Lx = qMin(r, 4.0) + 0.5 + 0.5 * pasB;
                        for (double s2 = 0.2; s2 <= Lx + 1e-9; s2 += 0.2) {
                            const double x = p0.x() + gx * s2, y = p0.y() + gy * s2;
                            const double t = Tval(x, y);
                            if (t > VIDE + 1 && t > z0 + 0.02) return false;     // la pièce remonte : pas de place
                            if (zMat(x, y) > z0 + seuilMat) return false;        // matière laissée
                        }
                        allerA(p0.x() + gx * Lx, p0.y() + gy * Lx, z0, 0.0);
                        couper(p0.x(), p0.y(), z0, true);
                        return true;
                    };
                    auto versSurface = [&](const QVector<QPointF> &p) {
                        QVector<QVector3D> m; m.reserve(p.size());
                        for (const QPointF &q : p) m << QVector3D(float(q.x()), float(q.y()), float(qMax(Tval(q.x(), q.y()), zMin)));
                        return m;
                    };
                    auto tourner = [](QVector<QPointF> &p, double x, double y) {   // départ au plus près de (x, y)
                        int kb = 0; double db = 1e30;
                        for (int i = 0; i < p.size(); ++i) { const double d = std::hypot(p[i].x() - x, p[i].y() - y); if (d < db) { db = d; kb = i; } }
                        std::rotate(p.begin(), p.begin() + kb, p.end());
                        return db;
                    };
                    // entrée en RAMPE le long de la passe (au milieu de la pièce : pas de
                    // piquage vertical sur la surface finie), à l'angle de rampe de l'outil
                    auto entreeRampeEC = [&](const QVector<QVector3D> &m) -> int {
                        const double x0 = m[0].x(), y0 = m[0].y(), z0 = m[0].z();
                        if (posOk) {
                            const double zp = qMax(qMax(pz, z0), zSurvol(px, py, x0, y0)) + dApp;
                            out << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, zp - oz)), "", blkId);
                        }
                        out << line(GCodeLine::Rapid, "G0 X" + fc(x0 - ox) + " Y" + fc(y0 - oy), "", blkId);
                        out << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, qMax(z0, zMat(x0, y0)) - oz + dApp)), "Entree en rampe", blkId);
                        const double tanA = std::tan(qDegreesToRadians(qBound(1.0, oFin.rampe, 45.0)));
                        double s2 = 0; int i = 1; bool premier = true;
                        for (; i < m.size(); ++i) {
                            s2 += double((m[i] - m[i - 1]).toVector2D().length());
                            const double sur = qMax(0.0, dApp - s2 * tanA);
                            out << line(GCodeLine::Linear, "G1 X" + fc(m[i].x() - ox) + " Y" + fc(m[i].y() - oy)
                                                           + " Z" + fc(m[i].z() + sur - oz) + (premier ? " " + FpFin : QString()), "", blkId);
                            premier = false;
                            if (sur <= 0.0) break;
                        }
                        if (i >= m.size()) { i = int(m.size()) - 1; out << line(GCodeLine::Linear, "G1 Z" + fc(m[i].z() - oz) + " " + FpFin, "", blkId); }
                        posOk = true; px = m[i].x(); py = m[i].y(); pz = m[i].z(); fAMettre = true;
                        return qMin(i + 1, int(m.size()) - 1);
                    };
                    auto emettre = [&](const QVector<QPointF> &p, bool cote = true) {
                        const QVector<QVector3D> m = simplifier(versSurface(p));
                        if (m.size() < 2) return;
                        const double lien = 2.5 * pasB + 0.2;
                        const double dl = posOk ? std::hypot(m[0].x() - px, m[0].y() - py) : 1e30;
                        int i0 = 1;
                        if (dl <= lien) allerA(m[0].x(), m[0].y(), m[0].z(), lien);   // passe voisine : on glisse
                        else if (!cote || !entreeCote(m[0])) {
                            // trop dense pour une rampe (moins de 3 mm) : descente classique
                            double Lm = 0; for (int i = 1; i < m.size(); ++i) Lm += double((m[i] - m[i - 1]).toVector2D().length());
                            if (Lm >= 3.0) i0 = entreeRampeEC(m);
                            else allerA(m[0].x(), m[0].y(), m[0].z(), lien);
                        }
                        for (int i = i0; i < m.size(); ++i) couper(m[i].x(), m[i].y(), m[i].z(), i == i0);
                    };
                    QVector<char> fait(passes.size(), 0);
                    int restant = passes.size();
                    while (restant > 0 && !Progression::annuler) {
                        // la passe la plus extérieure, puis la plus proche de l'outil
                        int cur = -1; int nivB = INT_MAX; double dB = 1e30;
                        for (int i = 0; i < passes.size(); ++i) {
                            if (fait[i]) continue;
                            const double d = posOk ? std::hypot(passes[i].p[0].x() - px, passes[i].p[0].y() - py) : 0.0;
                            if (passes[i].niv < nivB || (passes[i].niv == nivB && d < dB)) { cur = i; nivB = passes[i].niv; dB = d; }
                        }
                        if (cur < 0) break;
                        QVector<QPointF> A = passes[cur].p;
                        if (passes[cur].ferme && posOk) tourner(A, px, py);
                        else if (!passes[cur].ferme && posOk) {
                            // passe ouverte : on la prend par le bout le plus proche
                            if (std::hypot(A.last().x() - px, A.last().y() - py) < std::hypot(A[0].x() - px, A[0].y() - py))
                                std::reverse(A.begin(), A.end());
                        }
                        bool fermeA = passes[cur].ferme;
                        while (cur >= 0) {
                            fait[cur] = 1; --restant;
                            // passe suivante : fermée, niveau +1, proche du départ de A (même îlot)
                            int nxt = -1;
                            QVector<QPointF> B;
                            if (fermeA) {
                                double dN = 3.0 * pasB;
                                for (int i = 0; i < passes.size(); ++i) {
                                    if (fait[i] || !passes[i].ferme || passes[i].niv != passes[cur].niv + 1) continue;
                                    double dm = 1e30;
                                    for (const QPointF &q : passes[i].p) dm = qMin(dm, std::hypot(q.x() - A[0].x(), q.y() - A[0].y()));
                                    if (dm < dN) { dN = dm; nxt = i; }
                                }
                                if (nxt >= 0) { B = passes[nxt].p; tourner(B, A[0].x(), A[0].y()); }
                            }
                            QVector<QPointF> chemin2;
                            if (nxt >= 0) {
                                // spirale : passage progressif de A vers B pendant le tour
                                const double LA = longueurP(A, true);
                                double s = 0; int jc = 0; const int nB = B.size();
                                for (int i = 0; i < A.size(); ++i) {
                                    if (i) s += std::hypot(A[i].x() - A[i - 1].x(), A[i].y() - A[i - 1].y());
                                    const double t = qBound(0.0, s / LA, 1.0);
                                    // point de B le plus proche (fenêtre qui avance) puis projection sur le segment
                                    int jb = jc; double db = 1e30;
                                    for (int dj = -3; dj <= 60; ++dj) {
                                        const int j = ((jc + dj) % nB + nB) % nB;
                                        const double d = std::hypot(B[j].x() - A[i].x(), B[j].y() - A[i].y());
                                        if (d < db) { db = d; jb = j; }
                                    }
                                    jc = jb;
                                    QPointF q = B[jb]; double dq = db;
                                    for (int sg : {-1, 0}) {
                                        const QPointF a = B[((jb + sg) % nB + nB) % nB], b = B[(jb + sg + 1) % nB];
                                        const QPointF ab = b - a; const double L2 = ab.x() * ab.x() + ab.y() * ab.y();
                                        if (L2 < 1e-12) continue;
                                        const double u = qBound(0.0, ((A[i].x() - a.x()) * ab.x() + (A[i].y() - a.y()) * ab.y()) / L2, 1.0);
                                        const QPointF pr = a + ab * u;
                                        const double d = std::hypot(pr.x() - A[i].x(), pr.y() - A[i].y());
                                        if (d < dq) { dq = d; q = pr; }
                                    }
                                    chemin2 << A[i] + (q - A[i]) * t;
                                }
                            } else {
                                chemin2 = A;
                                if (fermeA) chemin2 << A[0];                // tour complet
                            }
                            emettre(chemin2);
                            if (nxt < 0) break;
                            cur = nxt; A = B; fermeA = true;
                        }
                    }

                    // ── REMPLISSAGE DES COUTURES ──
                    //  Là où les passes de deux bords opposés se rejoignent (couture) et au
                    //  fond des passes qui se referment (îlot), l'écart entre passes peut
                    //  aller jusqu'à 2 x écart. On mesure la distance de chaque case à la
                    //  passe la plus proche et on ajoute, seulement là où elle dépasse
                    //  0,55 x écart, les morceaux des courbes de mi-niveau ((k+1) x écart).
                    if (!Progression::annuler) {
                        QVector<float> C(N, 1e30f);
                        using Q = std::pair<float, int>;
                        std::priority_queue<Q, std::vector<Q>, std::greater<Q>> pq;
                        // distance EXACTE aux segments des passes pour les cases voisines
                        // (arrondir aux cases donnait jusqu'à 0,18 mm d'erreur : faux trous)
                        auto segment = [&](const QPointF &a, const QPointF &b) {
                            const int i0 = qMax(0, int(std::floor((qMin(a.x(), b.x()) - gx0) / res)) - 2);
                            const int i1 = qMin(nx - 1, int(std::ceil((qMax(a.x(), b.x()) - gx0) / res)) + 2);
                            const int j0 = qMax(0, int(std::floor((qMin(a.y(), b.y()) - gy0) / res)) - 2);
                            const int j1 = qMin(ny - 1, int(std::ceil((qMax(a.y(), b.y()) - gy0) / res)) + 2);
                            const double vx = b.x() - a.x(), vy = b.y() - a.y(), L2 = vx * vx + vy * vy;
                            for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
                                const double x = gx0 + i * res, y = gy0 + j * res;
                                const double t = L2 > 1e-12 ? qBound(0.0, ((x - a.x()) * vx + (y - a.y()) * vy) / L2, 1.0) : 0.0;
                                const float d = float(std::hypot(x - a.x() - t * vx, y - a.y() - t * vy));
                                const int k = j * nx + i;
                                if (d < C[k]) { C[k] = d; pq.push({d, k}); }
                            }
                        };
                        for (const Passe &ps : passes) {
                            for (int i = 0; i + 1 < ps.p.size(); ++i) segment(ps.p[i], ps.p[i + 1]);
                            if (ps.ferme && ps.p.size() > 2) segment(ps.p.last(), ps.p.first());
                        }
                        static const int W[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
                        while (!pq.empty()) {
                            const auto [dk, k] = pq.top(); pq.pop();
                            if (dk > C[k]) continue;
                            const int i = k % nx, j = k / nx;
                            for (const auto &v : W) {
                                const int i2 = i + v[0], j2 = j + v[1];
                                if (i2 < 0 || j2 < 0 || i2 >= nx || j2 >= ny) continue;
                                const int k2 = j2 * nx + i2;
                                const float nd = dk + float(res * ((v[0] && v[1]) ? 1.41421356 : 1.0));
                                if (nd < C[k2]) { C[k2] = nd; pq.push({nd, k2}); }
                            }
                        }
                        auto Cval = [&](double x, double y) -> double {
                            const double fx = (x - gx0) / res, fy = (y - gy0) / res;
                            const int a = int(std::floor(fx)), b = int(std::floor(fy));
                            if (a < 0 || b < 0 || a + 1 >= nx || b + 1 >= ny) return 0;
                            const double u = fx - a, v = fy - b;
                            return (1 - u) * (1 - v) * C[b * nx + a] + u * (1 - v) * C[b * nx + a + 1]
                                 + (1 - u) * v * C[(b + 1) * nx + a] + u * v * C[(b + 1) * nx + a + 1];
                        };
                        const double seuilTrou = 0.6 * pasB;
                        QVector<Passe> brut, rempl;
                        for (double L = pasB; L < dMaxZ; L += pasB) isolignes(L, -1, brut);
                        for (const Passe &ps : brut) {
                            const QVector<QPointF> q = reech(ps.p, ps.ferme);
                            QVector<QPointF> run;
                            auto finir = [&]() {
                                if (run.size() >= 2 && longueurP(run, false) >= 1.5) { Passe r2; r2.niv = -1; r2.ferme = false; r2.p = run; rempl << r2; }
                                run.clear();
                            };
                            const int n = q.size();
                            for (int i = 0; i < n + (ps.ferme ? 1 : 0); ++i) {
                                const QPointF &pt = q[i % n];
                                if (Cval(pt.x(), pt.y()) > seuilTrou) run << pt; else finir();
                            }
                            finir();
                        }
                        if (!rempl.isEmpty())
                            out << comment(QString("--- Remplissage des coutures : %1 morceaux (ecart > %2 mm entre passes) ---")
                                           .arg(rempl.size()).arg(fc(seuilTrou)), blkId);
                        QVector<char> faitR(rempl.size(), 0);
                        for (int nR = 0; nR < rempl.size() && !Progression::annuler; ++nR) {
                            int best = -1; bool inv = false; double dB = 1e30;
                            for (int i = 0; i < rempl.size(); ++i) {
                                if (faitR[i]) continue;
                                const double d0 = posOk ? std::hypot(rempl[i].p.first().x() - px, rempl[i].p.first().y() - py) : 0.0;
                                const double d1 = posOk ? std::hypot(rempl[i].p.last().x() - px, rempl[i].p.last().y() - py) : 0.0;
                                if (d0 < dB) { dB = d0; best = i; inv = false; }
                                if (d1 < dB) { dB = d1; best = i; inv = true; }
                            }
                            if (best < 0) break;
                            faitR[best] = 1;
                            QVector<QPointF> q = rempl[best].p;
                            if (inv) std::reverse(q.begin(), q.end());
                            emettre(q, false);          // pas d'entrée de côté : elle traverserait la surface finie
                        }
                    }
                }

                for (int iv = 0; motifBal == 0 && iv < niveaux.size(); ++iv) {
                const double Lniv = niveaux[iv];
                const bool finale = std::isnan(Lniv);
                const double Lprec = iv == 0 ? pl.brutMax[2] + 1.0 : niveaux[iv - 1];
                if (niveaux.size() > 1)
                    out << comment(finale ? QString("--- balayage : passe finale sur la surface ---")
                                          : QString("--- balayage en profondeur : couche Z%1 ---").arg(fc(Lniv - oz)), blkId);
                int ligne = 0;
                bool sensPlus = true;
                for (double uu = u0; uu <= u1 + 1e-9; uu += pasB, ++ligne) {
                    Progression::phase = 3; Progression::nbEtapes = int((u1 - u0) / pasB) + 1; Progression::etape = ligne + 1;
                    if (Progression::annuler) break;
                    QVector<QVector<QPointF>> morceaux;   // (w, z)
                    QVector<QPointF> cur;
                    const int nPts = int((w1 - w0) / pech) + 1;
                    for (int i = 0; i <= nPts; ++i) {
                        const double w = w0 + i * pech;
                        const QPointF xy = XY(w, uu);
                        const double x = xy.x(), y = xy.y();
                        const double t = Tval(x, y);
                        if (!pointValide(x, y) || (!finale && t >= Lprec - 1e-4)) { if (cur.size() >= 2) morceaux << cur; cur.clear(); continue; }
                        cur << QPointF(w, finale ? qMax(t, zMin) : qMax(qMax(t, Lniv), zMin));
                    }
                    if (cur.size() >= 2) morceaux << cur;
                    // Sortie / entrée en PROLONGEANT la surface (coupure par la zone)
                    {
                        const double Lx = qMin(r, 4.0);
                        const int nx2 = qMax(1, int(Lx / pech));
                        auto prolonger = [&](QVector<QPointF> &m, bool debut) {
                            if (m.size() < 3) return;
                            const int nn = int(m.size());
                            const QPointF a = debut ? m[0] : m[nn - 1];
                            const int k = qMin(nn - 1, 5);
                            const QPointF b = debut ? m[k] : m[nn - 1 - k];
                            const double dwv = a.x() - b.x();
                            if (std::fabs(dwv) < 1e-9) return;
                            const double pente = (a.y() - b.y()) / dwv;
                            const double sgn = dwv > 0 ? 1.0 : -1.0;
                            {
                                const QPointF xy = XY(a.x() + sgn * pech, uu);
                                if (Tval(xy.x(), xy.y()) <= VIDE + 1) return;
                            }
                            QVector<QPointF> ext;
                            for (int i = 1; i <= nx2; ++i) {
                                const double w = a.x() + sgn * i * pech;
                                if (w < w0 || w > w1) break;
                                const QPointF xy = XY(w, uu);
                                const double z = a.y() + pente * i * pech;
                                const double t = Tval(xy.x(), xy.y());
                                if (t > VIDE + 1 && t > z - 0.002) break;
                                if (z < zMin) break;
                                ext << QPointF(w, z);
                            }
                            if (debut) { std::reverse(ext.begin(), ext.end()); m = ext + m; }
                            else m += ext;
                        };
                        for (auto &m : morceaux) { prolonger(m, true); prolonger(m, false); }
                    }
                    // sens de la ligne : aller-retour, ou toujours le même (avalant = vers −w
                    // quand on avance vers +u en M3 : matière non finie à droite)
                    bool versPlus;
                    if (sensBal == 0) { versPlus = sensPlus; sensPlus = !sensPlus; }
                    else versPlus = (sensBal == 2);
                    if (!versPlus) {
                        std::reverse(morceaux.begin(), morceaux.end());
                        for (auto &m : morceaux) std::reverse(m.begin(), m.end());
                    }
                    for (QVector<QPointF> m : morceaux) {
                        const bool inv = m.first().x() > m.last().x();
                        if (inv) std::reverse(m.begin(), m.end());
                        QVector<bool> garde(m.size(), false); garde.first() = garde.last() = true;
                        dp(m, 0, m.size() - 1, garde);
                        QVector<QPointF> sq;
                        for (int i = 0; i < m.size(); ++i) if (garde[i]) sq << m[i];
                        if (inv) std::reverse(sq.begin(), sq.end());
                        const QPointF d0 = XY(sq.first().x(), uu);
                        // aller-retour : la ligne voisine est à « écart » -> on glisse sur la surface
                        allerA(d0.x(), d0.y(), sq.first().y(), sensBal == 0 ? 2.5 * pasB + 0.2 : 0.0);
                        for (int i = 1; i < sq.size(); ++i) {
                            const QPointF q = XY(sq[i].x(), uu);
                            out << line(GCodeLine::Linear, "G1 X" + fc(q.x() - ox) + " Y" + fc(q.y() - oy) + " Z" + fz(sq[i].y() - oz)
                                                           + (i == 1 ? " " + FFin : QString()), "", blkId);
                            px = q.x(); py = q.y(); pz = sq[i].y(); fAMettre = false;
                        }
                    }
                }
                }   // niveaux
            }
            if (posOk) out << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "Fin finition", blkId);
            // ── Passes de dégrossissage sur le même chemin ──
            //  Là où l'ébauche a laissé plus qu'une passe (coins où la grosse
            //  fraise ne rentre pas), la finition prendrait tout d'un coup : on
            //  repasse d'abord sur le même chemin, remonté, une passe à la fois
            //  (jamais plus bas que la finition : aucun risque pour la pièce).
            bool degrossi = false;
            if (matUtile) {
                static const QRegularExpression reP("([XYZ])(-?\\d*\\.?\\d+)");
                const double ap = qMax(1.0, passeFin);         // pas fin (0,1) : 1 mm de profondeur reste léger
                struct Pt { double x, y, z, zm; bool g1; };
                QVector<Pt> pts;
                int iMouv = -1;
                {
                    double x = 0, y = 0, z = 1e3;
                    for (int i = iTeteFin; i < out.size(); ++i) {
                        const QString c = out[i].code;
                        if (!c.startsWith("G1") && !c.startsWith("G0")) continue;
                        if (iMouv < 0 && c.startsWith("G0 X")) iMouv = i;
                        auto it = reP.globalMatch(c);
                        bool aXY = false;
                        while (it.hasNext()) {
                            const auto m = it.next();
                            const double v = m.captured(2).toDouble();
                            if (m.captured(1) == "X") { x = v; aXY = true; } else if (m.captured(1) == "Y") { y = v; aXY = true; } else z = v;
                        }
                        if (!c.startsWith("G1") || !aXY) { pts << Pt{x, y, z, -1e30, false}; continue; }
                        pts << Pt{x, y, z, zMat(x + ox, y + oy) - oz, true};
                    }
                }
                double eMax = 0;
                for (const Pt &p : pts) if (p.g1) eMax = qMax(eMax, p.zm - p.z);
                const int K = qMin(40, int(std::ceil((eMax - 0.05) / ap)) - 1);
                if (iMouv >= 0 && K >= 1) {
                    QVector<GCodeLine> pre;
                    pre << comment(QString("--- Degrossissage sur le chemin de finition : %1 passe(s) de %2 mm la ou il reste jusqu'a %3 mm ---")
                                   .arg(K).arg(fc(ap), fc(eMax)), blkId);
                    double qx = 0, qy = 0; bool aQ = false;
                    for (int k = 1; k <= K; ++k) {
                        // points qui coupent à cette passe (plus une marge d'un point)
                        const int n = pts.size();
                        QVector<char> coupe(n, 0);
                        for (int i = 0; i < n; ++i)
                            if (pts[i].g1 && pts[i].zm - pts[i].z > k * ap + 0.05) coupe[i] = 1;
                        QVector<char> garde = coupe;
                        for (int i = 0; i < n; ++i) if (coupe[i]) { if (i > 0 && pts[i - 1].g1) garde[i - 1] = 1; if (i + 1 < n && pts[i + 1].g1) garde[i + 1] = 1; }
                        int i = 0;
                        while (i < n) {
                            if (!garde[i]) { ++i; continue; }
                            int j = i; while (j < n && garde[j] && pts[j].g1) ++j;
                            if (j - i >= 2) {
                                auto zk = [&](const Pt &p) { return qMax(p.z, p.zm - k * ap); };
                                const Pt &a = pts[i];
                                const double zs = aQ ? qMax(qMax(zk(a), zSurvol(qx + ox, qy + oy, a.x + ox, a.y + oy) - oz) + dApp, zk(a) + dApp)
                                                     : zSecu;
                                pre << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, zs)), "", blkId);
                                pre << line(GCodeLine::Rapid, "G0 X" + fc(a.x) + " Y" + fc(a.y), "", blkId);
                                pre << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, qMax(zk(a), a.zm) + dApp)), "", blkId);
                                pre << line(GCodeLine::Linear, "G1 Z" + fc(zk(a)) + " " + FpFin, "", blkId);
                                for (int q = i + 1; q < j; ++q)
                                    pre << line(GCodeLine::Linear, "G1 X" + fc(pts[q].x) + " Y" + fc(pts[q].y) + " Z" + fc(zk(pts[q]))
                                                                   + (q == i + 1 ? " " + FFin : QString()), "", blkId);
                                const Pt &b = pts[j - 1];
                                pre << line(GCodeLine::Rapid, "G0 Z" + fc(qMin(zSecu, qMax(zk(b), b.zm) + dApp)), "", blkId);
                                qx = b.x; qy = b.y; aQ = true;
                            }
                            i = j;
                        }
                    }
                    pre << line(GCodeLine::Rapid, "G0 Z" + fc(zSecu), "Fin degrossissage", blkId);
                    QVector<GCodeLine> tout;
                    tout.reserve(out.size() + pre.size());
                    tout << out.mid(0, iMouv) << pre << out.mid(iMouv);
                    out = tout;
                    degrossi = true;
                }
            }
            // Matière non ébauchée sous la finition (talon, zone hors ébauche...) : on le dit
            if (matUtile && !degrossi) {
                static const QRegularExpression reM("([XYZ])(-?\\d*\\.?\\d+)");
                double x = 0, y = 0, z = 1e3, eMax = 0;
                int nTrop = 0;
                double bx0 = 1e30, by0 = 1e30, bx1 = -1e30, by1 = -1e30;
                for (int i = iTeteFin; i < out.size(); ++i) {
                    const QString c = out[i].code;
                    if (!c.startsWith("G1") && !c.startsWith("G0")) continue;
                    auto it = reM.globalMatch(c);
                    while (it.hasNext()) {
                        const auto m = it.next();
                        const double v = m.captured(2).toDouble();
                        if (m.captured(1) == "X") x = v; else if (m.captured(1) == "Y") y = v; else z = v;
                    }
                    if (!c.startsWith("G1")) continue;
                    const double e = zMat(x + ox, y + oy) - (z + oz);
                    if (e > seuilMat) {
                        ++nTrop; eMax = qMax(eMax, e);
                        bx0 = qMin(bx0, x); by0 = qMin(by0, y); bx1 = qMax(bx1, x); by1 = qMax(by1, y);
                    }
                }
                if (nTrop > 0)
                    out.insert(iTeteFin, comment(QString("!! ATTENTION : matiere non ebauchee sous la finition, jusqu'a %1 mm "
                                                         "(X%2..%3 Y%4..%5) - ajouter une ebauche ou une reprise")
                                                 .arg(fc(eMax), fc(bx0), fc(bx1), fc(by0), fc(by1)), blkId));
            }
        }
    }
    out << emitRetrait(m_sautBride, blkId);
    return out;
}
