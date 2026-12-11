#pragma execution_character_set("utf-8")
#include "surfacagegenerator.h"
#include "pocherectgenerator.h"
#include "../tooldatabase.h"
#include <QtMath>
#include <QPointF>
#include <cmath>

namespace {
enum { LIM_XM = 1, LIM_XP = 2, LIM_YM = 4, LIM_YP = 8 };
}

QVector<GCodeLine> SurfacageGenerator::generate(int blkId)
{
    const PocheData &d = m_d;
    QVector<GCodeLine> out;
    out << comment(QString("BLOC %1 - SURFACAGE").arg(blkId), blkId);

    // ── Outil ──
    double rOutil = 0.0, S = d.spindleVal; int nbDents = 1;
    {
        QString t = d.toolRef.trimmed();
        if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
        bool ok = false; const int ti = t.toInt(&ok);
        if (ok && ti > 0)
            if (const ToolData *td = ToolDatabase::instance().toolByT(ti)) {
                nbDents = qMax(td->nbDents, 1);
                if (td->Routil > 0) {
                    rOutil = td->Routil;
                    if (d.spindleByVc && d.spindleVal > 0) S = BlockGenerator::limiterS((d.spindleVal * 1000.0) / (M_PI * 2.0 * rOutil));
                }
            }
    }
    if (rOutil < 0.1) { out << comment(QString("ERREUR : outil T%1 absent de la table").arg(d.toolRef), blkId); return out; }
    const double R = qMax(rOutil + d.DR, 0.01);
    S = qMax(S, 0.0);
    const QString fTrav = avanceStr(d.avanceVal, d.avanceMode, S, nbDents);
    const QString fDesc = avanceStr(d.descenteVal > 0 ? d.descenteVal : d.avanceVal,
                                    d.descenteVal > 0 ? d.descenteMode : d.avanceMode, S, nbDents);
    const QString fFin  = d.avanceFinition > 0 ? avanceStr(d.avanceFinition, d.avanceFinMode, S, nbDents) : fTrav;

    const double L = d.longueur, W = d.largeur;
    if (std::fabs(L) < 1e-6 || std::fabs(W) < 1e-6) { out << comment("ERREUR : 1er ou 2e cote nul", blkId); return out; }
    const int lim = d.surfLimites & 15;
    const bool wXm = lim & LIM_XM, wXp = lim & LIM_XP, wYm = lim & LIM_YM, wYp = lim & LIM_YP;
    if (wXm + wXp + wYm + wYp > 3) { out << comment("ERREUR : 4 parois = une poche (il faut au moins un cote libre)", blkId); return out; }
    int strat = qBound(0, d.surfStrategie, 4);
    if (strat == 3) strat = 2;     // ancien mode 3 (supprimé) -> un sens, retour dehors
    const double app = qMax(0.0, d.surfApprocheLat);
    const double pas = qMax(0.05, 2.0 * R * qBound(1, d.recouvrement, 200) / 100.0);
    const bool avalant = d.modeFraisage == 0;
    static const char *nomsStrat[] = {"aller-retour, changement de ligne dehors", "aller-retour, changement de ligne en bord",
                                      "un sens, retour dehors", "un sens, fin de ligne en bord (descente hors matiere)", "escargot"};

    out << emitToolBlock(d.toolRef, d.toolByName, d.spindleVal, d.spindleByVc, 0.0, d.brocheCW, d.fonctionM1, d.fonctionM2, blkId);
    out << blank();
    QString lims;
    if (wXm) lims += " X-"; if (wXp) lims += " X+"; if (wYm) lims += " Y-"; if (wYp) lims += " Y+";
    out << comment(QString("=== SURFACAGE %1 x %2  prof.%3  pas %4  %5%6 ===")
                   .arg(fc(L), fc(W), fc(d.profondeur), fc(pas), nomsStrat[strat],
                        lims.isEmpty() ? QString("  sans paroi") : "  parois" + lims), blkId);

    const QVector<QPointF> positions = PocheRectGenerator::positions(d);
    for (int posIdx = 0; posIdx < positions.size(); ++posIdx) {
        const QPointF &ref = positions[posIdx];
        double zDep = 0.0;
        if      (d.positionMode == 0) zDep = d.posZ;
        else if (d.positionMode == 1) zDep = d.ligneP2X;
        else if (d.positionMode == 2) zDep = d.grilleOZ;
        else if (d.positionMode == 3) zDep = d.cercleZ;
        else if (d.positionMode == 4 && posIdx < d.tableauPts.size()) zDep = d.tableauPts[posIdx].z;

        const double xa = qMin(ref.x(), ref.x() + L), xb = qMax(ref.x(), ref.x() + L);
        const double ya = qMin(ref.y(), ref.y() + W), yb = qMax(ref.y(), ref.y() + W);
        const double zSurf = zDep, zFond = zDep - qMax(0.0, d.profondeur);
        const double zHaut = zSurf + d.approche;            // au-dessus du brut : rapides sans risque

        out << line(GCodeLine::Rapid, "G0 Z" + fc(d.sautBride), "Plan saut bride", blkId);
        bool enHaut = true;                                  // outil au saut de bride / zHaut

        // aller en un point DEHORS (côté libre) puis descendre au niveau z
        auto entrer = [&](double x, double y, double z) {
            if (!enHaut) out << line(GCodeLine::Rapid, "G0 Z" + fc(zHaut), "", blkId);
            out << line(GCodeLine::Rapid, "G0 X" + fc(x) + " Y" + fc(y), "", blkId);
            out << line(GCodeLine::Rapid, "G0 Z" + fc(zHaut), "", blkId);
            if (d.descenteMode == 4) out << line(GCodeLine::Rapid, "G0 Z" + fc(z), "Descente hors matiere (F-rapide)", blkId);
            else out << line(GCodeLine::Linear, "G1 Z" + fc(z) + " " + fDesc, "Descente hors matiere", blkId);
            enHaut = false;
        };
        auto g1 = [&](double x, double y, const QString &fd = QString()) {
            out << line(GCodeLine::Linear, "G1 X" + fc(x) + " Y" + fc(y) + (fd.isEmpty() ? QString() : " " + fd), "", blkId);
        };
        auto monter = [&]{ out << line(GCodeLine::Rapid, "G0 Z" + fc(zHaut), "", blkId); enHaut = true; };

        // ── Un niveau : surface balayée à z, parois à rayon + s ──
        auto niveau = [&](double z, double s, const QString &fC) {
            // limites du centre outil
            const double cXm = wXm ? xa + R + s : xa - R - app;     // dehors si libre
            const double cXp = wXp ? xb - R - s : xb + R + app;
            const double cYm = wYm ? ya + R + s : ya - R - app;
            const double cYp = wYp ? yb - R - s : yb + R + app;
            const double bXm = wXm ? cXm : xa, bXp = wXp ? cXp : xb;  // « en bord » : centre sur le bord
            const double bYm = wYm ? cYm : ya, bYp = wYp ? cYp : yb;
            if (cXm > cXp + 1e-9 || cYm > cYp + 1e-9) {
                out << comment("!! surface trop etroite pour l'outil entre les parois", blkId);
                return;
            }
            if (strat == 4) {                                // ── escargot ──
                double u0 = bXm, u1 = bXp, v0 = bYm, v1 = bYp;
                // départ dehors du côté libre (X− de préférence)
                double ex, ey;
                if (!wXm)      { ex = cXm; ey = v0; }
                else if (!wXp) { ex = cXp; ey = v0; }
                else if (!wYm) { ex = u0; ey = cYm; }
                else           { ex = u0; ey = cYp; }
                entrer(ex, ey, z);
                // tours rectangulaires de l'extérieur vers le centre
                //  avalant (matière vers l'intérieur à droite) : sens horaire
                QVector<QPointF> P;
                double a0 = u0, a1 = u1, b0 = v0, b1 = v1;
                for (int g = 0; g < 5000; ++g) {
                    if (avalant) P << QPointF(a0, b0) << QPointF(a0, b1) << QPointF(a1, b1) << QPointF(a1, b0);
                    else         P << QPointF(a0, b0) << QPointF(a1, b0) << QPointF(a1, b1) << QPointF(a0, b1);
                    const double na0 = a0 + pas, na1 = a1 - pas, nb0 = b0 + pas, nb1 = b1 - pas;
                    if (na0 > na1 || nb0 > nb1) {
                        // reste au centre : une ligne dans la plus grande longueur
                        const double ca0 = na0 > na1 ? (a0 + a1) / 2 : na0, ca1 = na0 > na1 ? (a0 + a1) / 2 : na1;
                        const double cb0 = nb0 > nb1 ? (b0 + b1) / 2 : nb0, cb1 = nb0 > nb1 ? (b0 + b1) / 2 : nb1;
                        if (avalant) P << QPointF(ca0, b0); else P << QPointF(a0, cb0);
                        P << QPointF(ca0, cb0) << QPointF(ca1, cb1);
                        break;
                    }
                    if (avalant) P << QPointF(na0, b0); else P << QPointF(a0, nb0);
                    a0 = na0; a1 = na1; b0 = nb0; b1 = nb1;
                }
                QPointF der(ex, ey);
                bool premier = true;
                for (const QPointF &q : P) {
                    if (std::hypot(q.x() - der.x(), q.y() - der.y()) < 1e-6) continue;
                    g1(q.x(), q.y(), premier ? fC : QString());
                    premier = false; der = q;
                }
                monter();
                return;
            }
            // ── lignes : le long de X, sauf si X− et X+ sont deux parois ──
            const bool selonX = !(wXm && wXp);
            // repère local : u le long des lignes, v d'une ligne à l'autre
            const double uLibreA = selonX ? cXm : cYm, uLibreB = selonX ? cXp : cYp;     // bouts « dehors »
            const double uBordA  = selonX ? bXm : bYm, uBordB  = selonX ? bXp : bYp;     // bouts « en bord »
            const bool   paroiA  = selonX ? wXm : wYm, paroiB = selonX ? wXp : wYp;
            const double vLo = selonX ? bYm : bXm, vHi = selonX ? bYp : bXp;
            auto XY = [&](double u, double v) { return selonX ? QPointF(u, v) : QPointF(v, u); };
            // nombre de lignes : écart constant <= pas
            const int n = (vHi - vLo) < 1e-9 ? 1 : int(std::ceil((vHi - vLo) / pas - 1e-9)) + 1;
            const double dv = n > 1 ? (vHi - vLo) / (n - 1) : 0.0;
            // sens de départ : on entre par un côté libre
            bool versB = !paroiA ? true : false;            // ligne de A vers B si A est libre
            // un sens (2, 3) : sens et ordre des lignes choisis pour l'avalant
            //  matière (lignes suivantes) à droite du déplacement = avalant
            bool montant = true;                             // lignes de vLo vers vHi
            {
                const QPointF t = XY(versB ? 1 : -1, 0) - XY(0, 0);       // direction de coupe
                const QPointF sv = XY(0, 1) - XY(0, 0);                    // direction des lignes suivantes (montant)
                const double dr = t.y() * sv.x() - t.x() * sv.y();        // droite(t) · sv
                const bool matADroite = dr > 0;
                montant = (matADroite == avalant);
            }
            const bool unSens = (strat == 2 || strat == 3);
            const bool dehors = (strat == 0 || strat == 2);
            auto bout = [&](bool cotéB, bool entree) {
                // centre à l'extrémité de la ligne : paroi -> à rayon ; libre -> dehors ou en bord
                if (cotéB) return paroiB ? uLibreB : ((dehors || entree) ? uLibreB : uBordB);
                return paroiA ? uLibreA : ((dehors || entree) ? uLibreA : uBordA);
            };
            bool sensB = versB;
            for (int i = 0; i < n; ++i) {
                const int k = montant ? i : n - 1 - i;
                const double v = vLo + k * dv;
                const bool premiere = (i == 0), derniere = (i == n - 1);
                const double uDep = bout(!sensB, premiere || unSens);
                const double uFin = bout(sensB, derniere && !unSens);
                if (premiere || unSens) {
                    const QPointF p = XY(uDep, v);
                    entrer(p.x(), p.y(), z);
                } else {
                    // changement de ligne (aller-retour) : au bout où l'on est
                    const QPointF p = XY(uDep, v);
                    g1(p.x(), p.y());
                }
                const QPointF q = XY(uFin, v);
                g1(q.x(), q.y(), (premiere || unSens) ? fC : QString());
                if (unSens) monter();
                else sensB = !sensB;
            }
            if (!unSens) monter();
        };

        // ── Passe le long des parois (finition) ──
        auto parois = [&](double z, const QString &fC) {
            if (!(wXm || wXp || wYm || wYp)) return;
            const double xL = wXm ? xa + R : xa - R - app, xR = wXp ? xb - R : xb + R + app;
            const double yB = wYm ? ya + R : ya - R - app, yT = wYp ? yb - R : yb + R + app;
            // côtés dans le sens trigo : bas (Y−), droite (X+), haut (Y+), gauche (X−)
            const QPointF c[4] = {QPointF(xL, yB), QPointF(xR, yB), QPointF(xR, yT), QPointF(xL, yT)};
            const bool paroi[4] = {wYm, wXp, wYp, wXm};
            int libre = 0; while (paroi[libre]) ++libre;
            const double rc = qMax(0.0, d.rayonAngle - R);      // rayon d'angle : centre outil
            for (int k = 1; k <= 4; ++k) {
                const int sd = (libre + k) % 4;
                if (!paroi[sd]) continue;
                // suite de parois qui commence ici
                const int prev = (sd + 3) % 4;
                if (paroi[prev] && k != 1) continue;
                QVector<QPointF> pts;
                int s2 = sd, nb = 0;
                pts << c[s2];
                while (paroi[s2] && nb < 4) {
                    const QPointF a = c[s2], b = c[(s2 + 1) % 4];
                    const int nx = (s2 + 1) % 4;
                    if (paroi[nx] && rc > 1e-6) {            // coin entre deux parois : arc
                        const QPointF ab = b - a, bc = c[(s2 + 2) % 4] - b;
                        const double lab = std::hypot(ab.x(), ab.y()), lbc = std::hypot(bc.x(), bc.y());
                        const double r = qMin(rc, qMin(lab, lbc) / 2);
                        const QPointF ua = ab / lab, ub = bc / lbc;
                        const QPointF p0 = b - ua * r, p1 = b + ub * r, ctr = p0 + ub * r;
                        const double a0 = std::atan2(p0.y() - ctr.y(), p0.x() - ctr.x());
                        for (int j = 0; j <= 12; ++j) {
                            const double t = a0 + (M_PI / 2) * j / 12.0;
                            pts << QPointF(ctr.x() + r * std::cos(t), ctr.y() + r * std::sin(t));
                        }
                        Q_UNUSED(p1);
                    } else pts << b;
                    s2 = nx; ++nb;
                }
                if (!avalant) std::reverse(pts.begin(), pts.end());   // trigo = avalant le long des parois
                entrer(pts.first().x(), pts.first().y(), z);
                for (int j = 1; j < pts.size(); ++j) g1(pts[j].x(), pts[j].y(), j == 1 ? fC : QString());
                monter();
            }
        };

        // ── Niveaux en Z ──
        const double zEb = zFond + qMax(0.0, d.surepProf);
        const bool eb = d.modeUsin != 2, fin = d.modeUsin != 1;
        if (eb) {
            out << comment("-- Ebauche --", blkId);
            double z = zSurf; int garde = 0;
            while (z > zEb + 1e-6 && garde++ < 1000) {
                z = qMax(z - qMax(0.05, d.profPasse), zEb);
                out << comment("Passe Z" + fc(z), blkId);
                niveau(z, qMax(0.0, d.surepLat), fTrav);
            }
        }
        if (fin) {
            // fond : déjà au Z final par l'ébauche si pas de surépaisseur de fond
            if (!(eb && d.surepProf <= 1e-9)) {
                out << comment("-- Finition fond --", blkId);
                niveau(zFond, 0.0, fFin);
            }
            if (wXm || wXp || wYm || wYp) {
                out << comment("-- Finition parois --", blkId);
                double z = zSurf; int garde = 0;
                while (z > zFond + 1e-6 && garde++ < 1000) {
                    z = qMax(z - qMax(0.05, d.profPasse), zFond);
                    parois(z, fFin);
                }
            }
        }
        out << line(GCodeLine::Rapid, "G0 Z" + fc(d.sautBride), "Fin surfacage", blkId);
    }
    out << emitRetrait(d.sautBride, blkId);
    return out;
}
