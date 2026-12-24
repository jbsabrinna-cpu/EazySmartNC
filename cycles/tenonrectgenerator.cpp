#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  tenonrectgenerator.cpp — cycle TENON RECTANGULAIRE (voir le .h)
//
//  Repère local : origine au centre du tenon fini, u le long de la
//  longueur, v le long de la largeur (avant rotation).
//  Une boucle à la distance e du tenon fini (e = matière laissée sur
//  le flanc) : centre outil sur le rectangle L + 2(R+e) × W + 2(R+e),
//  angles arrondis au rayon rc + R + e, départ au milieu du côté v−.
//  Avalant en M3 : sens horaire (G2) ; opposition : symétrie en u (G3).
// ═══════════════════════════════════════════════════════════════
#include "tenonrectgenerator.h"
#include "pocherectgenerator.h"
#include "../tooldatabase.h"
#include <QtMath>
#include <QPointF>
#include <cmath>

QVector<GCodeLine> TenonRectGenerator::generate(int blkId)
{
    const PocheData &d = m_d;
    QVector<GCodeLine> out;
    out << comment(QString("BLOC %1 - TENON RECTANGULAIRE").arg(blkId), blkId);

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

    // ── Géométrie ──
    const double L = d.longueur, W = d.largeur;
    const double BL = d.tenBrutL, BW = d.tenBrutW;
    if (L <= 1e-6 || W <= 1e-6) { out << comment("ERREUR : longueur ou largeur du tenon nulle", blkId); return out; }
    if (BL <= 1e-6 || BW <= 1e-6) { out << comment("ERREUR : cotes du brut du tenon nulles", blkId); return out; }
    if (BL < L - 1e-6 || BW < W - 1e-6) { out << comment("ERREUR : brut plus petit que le tenon", blkId); return out; }
    const bool chanfrein = d.tenAngleType == 1 && d.rayonAngle > 1e-6;
    double ra = qMax(0.0, d.rayonAngle);                            // rayon ou côté du chanfrein
    if (ra > qMin(L, W) / 2 + 1e-9) {
        out << comment(chanfrein ? "ATTENTION chanfrein trop grand : ramene a la demi-largeur"
                                 : "ATTENTION rayon d'angle trop grand : ramene a la demi-largeur", blkId);
        ra = qMin(L, W) / 2;
    }
    const double rc = chanfrein ? 0.0 : ra;                          // rayon des angles du tenon
    const double ch = chanfrein ? ra : 0.0;                          // côté du chanfrein (45°)
    const double dx = (BL - L) / 2, dy = (BW - W) / 2;               // matière de chaque côté
    const double sLat = qMax(0.0, d.surepLat);
    const double eFin = d.surepFinLat;                               // + laisse, − enlève plus
    // distance du tenon au coin du brut (le tour extérieur doit l'atteindre)
    const double dCoinBrut = chanfrein ? (dx + dy + ch) / std::sqrt(2.0)
                                       : std::hypot(dx + rc, dy + rc) - rc;
    const double dCoin = qMax(qMax(dx, dy), dCoinBrut);
    const double pas = qMax(0.05, 2.0 * R * qBound(1, d.recouvrement, 100) / 100.0);
    const int nTours = qMax(1, int(std::ceil((dCoin - sLat) / pas - 1e-9)));
    const double eDehors = sLat + (nTours - 1) * pas;                // 1er tour (le plus loin)
    const double app = qMax(0.0, d.tenApprocheLat);
    const bool avalant = ((d.modeFraisage == 0) == d.brocheCW);      // M3 : avalant = sens horaire
    const double re = d.rayonEntreeSortie > 1e-6 ? d.rayonEntreeSortie : qMax(R, 2.0);

    // ── Contour du tenon : polygone convexe Q (sens horaire) + rayon rc ──
    //  Un tour à la distance e = côtés de Q décalés de rc + R + e, reliés
    //  par des arcs centrés sur les sommets de Q.
    struct Sommet { double u, v; };
    struct Cote   { double nu, nv; };                                // normale extérieure
    QVector<Sommet> Q; QVector<Cote> N;
    const double hx = L / 2 - rc, hy = W / 2 - rc;
    const double s2 = 1.0 / std::sqrt(2.0);
    if (!chanfrein) {
        Q = { {-hx, -hy}, {-hx, hy}, {hx, hy}, {hx, -hy} };
        N = { {-1, 0}, {0, 1}, {1, 0}, {0, -1} };                    // gauche, haut, droite, bas
    } else {
        const double a = L / 2, b = W / 2;
        Q = { {-a, -b + ch}, {-a, b - ch}, {-a + ch, b}, {a - ch, b},
              {a, b - ch}, {a, -b + ch}, {a - ch, -b}, {-a + ch, -b} };
        N = { {-1, 0}, {-s2, s2}, {0, 1}, {s2, s2}, {1, 0}, {s2, -s2}, {0, -1}, {-s2, -s2} };
    }
    const int nQ = Q.size();
    // Position d'approche (pavé : 7 8 9 / 4 6 / 1 2 3) → départ sur le tour
    //  coté = milieu d'un côté de Q ; sommet = point de l'arc sur la bissectrice
    const int appPos = (d.tenApproche >= 1 && d.tenApproche <= 9 && d.tenApproche != 5) ? d.tenApproche : 2;
    bool surSommet = false; int idx = 0;
    if (!chanfrein) {
        switch (appPos) {
        case 4: idx = 0; break; case 8: idx = 1; break; case 6: idx = 2; break; case 2: idx = 3; break;
        case 1: surSommet = true; idx = 0; break; case 7: surSommet = true; idx = 1; break;
        case 9: surSommet = true; idx = 2; break; case 3: surSommet = true; idx = 3; break;
        }
    } else {
        switch (appPos) {
        case 4: idx = 0; break; case 7: idx = 1; break; case 8: idx = 2; break; case 9: idx = 3; break;
        case 6: idx = 4; break; case 3: idx = 5; break; case 2: idx = 6; break; case 1: idx = 7; break;
        }
    }
    // direction extérieure au point de départ
    double du = 0, dv = 0;
    if (surSommet) {
        const Cote &n0 = N[(idx + nQ - 1) % nQ], &n1 = N[idx];
        du = n0.nu + n1.nu; dv = n0.nv + n1.nv;
        const double l = std::hypot(du, dv); du /= l; dv /= l;
    } else { du = N[idx].nu; dv = N[idx].nv; }
    // point de départ d'un tour à la distance e (repère local)
    auto depart = [&](double e) -> Sommet {
        const double o = rc + R + e;
        if (surSommet) return { Q[idx].u + o * du, Q[idx].v + o * dv };
        const Sommet &a = Q[idx], &b = Q[(idx + 1) % nQ];
        return { (a.u + b.u) / 2 + o * du, (a.v + b.v) / 2 + o * dv };
    };
    // point de descente : hors du brut, à « approche latérale » (sur la droite de départ)
    auto pointDescente = [&]() -> Sommet {
        const Sommet s0 = depart(eDehors);
        // avancer depuis s0 vers l'extérieur jusqu'à dégager le brut de R + app
        double tMin = 0.0;
        for (double tt = 0.0; tt < 10000.0; tt += 0.05) {
            const double pu = s0.u + tt * du, pv = s0.v + tt * dv;
            const double ex = std::fabs(pu) - BL / 2, ey = std::fabs(pv) - BW / 2;  // distance au rectangle brut
            const double dist = (ex > 0 && ey > 0) ? std::hypot(ex, ey) : qMax(ex, ey);
            if (dist >= R + app - 1e-9) { tMin = tt; break; }
        }
        return { s0.u + tMin * du, s0.v + tMin * dv };
    };
    out << emitToolBlock(d.toolRef, d.toolByName, d.spindleVal, d.spindleByVc, 0.0, d.brocheCW, d.fonctionM1, d.fonctionM2, blkId);
    out << blank();
    out << comment(QString("=== TENON %1 x %2  %3%4  brut %5 x %6  prof.%7  angle %8 ===")
                   .arg(fc(L), fc(W), chanfrein ? QString("CH") : QString("R"), fc(ra),
                        fc(BL), fc(BW), fc(d.profondeur), fc(d.posAngulaire)), blkId);
    if (dCoin - sLat < 1e-6)
        out << comment("ATTENTION brut = tenon : rien a ebaucher", blkId);

    const QVector<QPointF> positions = PocheRectGenerator::positions(d);
    const double th = qDegreesToRadians(d.posAngulaire);
    const double cs = std::cos(th), sn = std::sin(th);

    for (int posIdx = 0; posIdx < positions.size(); ++posIdx) {
        const QPointF &ref = positions[posIdx];
        double zDep = 0.0;
        if      (d.positionMode == 0) zDep = d.posZ;
        else if (d.positionMode == 1) zDep = d.ligneP2X;
        else if (d.positionMode == 2) zDep = d.grilleOZ;
        else if (d.positionMode == 3) zDep = d.cercleZ;
        else if (d.positionMode == 4 && posIdx < d.tableauPts.size()) zDep = d.tableauPts[posIdx].z;

        // Point de référence → centre du tenon (avant rotation), comme la poche
        double cu = 0, cv = 0;                                       // centre − référence
        switch (d.positionPoche) {
        case 1: cu =  L / 2; cv =  W / 2; break;
        case 2:              cv =  W / 2; break;
        case 3: cu = -L / 2; cv =  W / 2; break;
        case 4: cu =  L / 2;              break;
        case 6: cu = -L / 2;              break;
        case 7: cu =  L / 2; cv = -W / 2; break;
        case 8:              cv = -W / 2; break;
        case 9: cu = -L / 2; cv = -W / 2; break;
        default: break;
        }
        // local (u, v) depuis le centre → machine, rotation autour de la référence
        auto G = [&](double u, double v) {
            const double a = cu + u, b = cv + v;
            return QPointF(ref.x() + a * cs - b * sn, ref.y() + a * sn + b * cs);
        };

        const double zSurf = zDep, zFond = zDep - qMax(0.0, d.profondeur);
        const double zEb = zFond + qMax(0.0, d.surepProf);
        const double zFondFin = zFond + d.surepFinProf;
        const double zHaut = zSurf + d.approche;

        double pu = 0, pv = 0;                                       // position courante (local)
        auto xy = [&](double u, double v) { const QPointF p = G(u, v); return "X" + fc(p.x()) + " Y" + fc(p.y()); };
        auto g0 = [&](double u, double v, const QString &cmt = QString()) {
            out << line(GCodeLine::Rapid, "G0 " + xy(u, v), cmt, blkId); pu = u; pv = v; };
        auto g0z = [&](double z, const QString &cmt = QString()) { out << line(GCodeLine::Rapid, "G0 Z" + fc(z), cmt, blkId); };
        QString fAttente;                                            // avance à écrire au prochain mouvement
        auto g1 = [&](double u, double v, const QString &f0 = QString(), const QString &cmt = QString()) {
            if (std::hypot(u - pu, v - pv) < 1e-6) { if (!f0.isEmpty()) fAttente = f0; return; }
            const QString f = f0.isEmpty() ? fAttente : f0; fAttente.clear();
            out << line(GCodeLine::Linear, "G1 " + xy(u, v) + (f.isEmpty() ? QString() : " " + f), cmt, blkId);
            pu = u; pv = v; };
        auto g1z = [&](double z, const QString &f, const QString &cmt = QString()) {
            out << line(GCodeLine::Linear, "G1 Z" + fc(z) + " " + f, cmt, blkId); };
        // arc de la position courante vers (u,v), centre (uc,vc) ; ccw = G3 (dans le repère machine)
        auto arc = [&](double u, double v, double uc, double vc, bool ccw,
                       const QString &f0 = QString(), const QString &cmt = QString()) {
            if (std::hypot(u - pu, v - pv) < 1e-6) { if (!f0.isEmpty()) fAttente = f0; return; }
            if (std::hypot(pu - uc, pv - vc) < 1e-6) { g1(u, v, f0, cmt); return; }
            const QString f = f0.isEmpty() ? fAttente : f0; fAttente.clear();
            const QPointF p0 = G(pu, pv), pc = G(uc, vc);
            QString code = QString(ccw ? "G3 " : "G2 ") + xy(u, v)
                         + " I" + fc(pc.x() - p0.x()) + " J" + fc(pc.y() - p0.y());
            if (!f.isEmpty()) code += " " + f;
            out << line(GCodeLine::Arc, code, cmt, blkId);
            pu = u; pv = v; };
        // descente hors matière depuis la position courante
        auto descendre = [&](double z, const QString &cmt) {
            if (d.descenteMode == 4) g0z(z, cmt + " (F-rapide)");
            else g1z(z, fDesc, cmt);
        };
        // NB : chaque mouvement qui suit une descente reçoit son avance
        // (tour() et niveau() la passent au 1er mouvement réel).
        // Un tour complet à la distance e, depuis / jusqu'au point de départ.
        //  Avalant : sens horaire (G2) ; opposition : même chemin parcouru à l'envers (G3).
        auto tour = [&](double e, const QString &f, const QString &cmt) {
            const double o = rc + R + e;
            // éléments du tour en sens horaire, en partant du point de départ
            struct El { bool arc; double u, v, cu, cv; };            // fin + centre (arc)
            QVector<El> els;
            const Sommet s0 = depart(e);
            auto A = [&](int i) { return Sommet{ Q[i].u + o * N[i].nu, Q[i].v + o * N[i].nv }; };               // début côté i
            auto B = [&](int i) { const Sommet &q = Q[(i + 1) % nQ]; return Sommet{ q.u + o * N[i].nu, q.v + o * N[i].nv }; }; // fin côté i
            if (!surSommet) {
                for (int k = 0; k < nQ; ++k) {
                    const int i = (idx + k) % nQ, j = (i + 1) % nQ;
                    const Sommet b = B(i), a = A(j);
                    els.append({false, b.u, b.v, 0, 0});
                    els.append({true, a.u, a.v, Q[j].u, Q[j].v});
                }
                els.append({false, s0.u, s0.v, 0, 0});
            } else {
                // départ au milieu de l'arc du sommet idx : fin de cet arc, puis côtés
                const Sommet a = A(idx);
                els.append({true, a.u, a.v, Q[idx].u, Q[idx].v});
                for (int k = 0; k < nQ; ++k) {
                    const int i = (idx + k) % nQ, j = (i + 1) % nQ;
                    const Sommet b = B(i);
                    els.append({false, b.u, b.v, 0, 0});
                    if (j != idx) { const Sommet aj = A(j); els.append({true, aj.u, aj.v, Q[j].u, Q[j].v}); }
                }
                els.append({true, s0.u, s0.v, Q[idx].u, Q[idx].v});
            }
            g1(s0.u, s0.v, f, cmt);
            if (avalant) {
                for (const El &x : els) {
                    if (x.arc) arc(x.u, x.v, x.cu, x.cv, false);
                    else       g1(x.u, x.v);
                }
            } else {                                                 // même chemin à l'envers
                for (int k = els.size() - 1; k >= 0; --k) {
                    const El &x = els[k];
                    const Sommet fin = k > 0 ? Sommet{els[k - 1].u, els[k - 1].v} : s0;
                    if (x.arc) arc(fin.u, fin.v, x.cu, x.cv, true);
                    else       g1(fin.u, fin.v);
                }
            }
        };
        const Sommet D = pointDescente();
        // Tours de l'extérieur vers le tenon jusqu'à la distance eDernier
        auto niveau = [&](double eDernier, const QString &f) {
            for (int k = nTours - 1; k >= 0; --k) {
                const double e = eDernier + k * pas;
                tour(e, f, k == nTours - 1 ? QString("Tours autour du tenon") : QString());
            }
            g1(D.u, D.v, f, "Sortie hors matiere");
        };

        out << planPosition(out, posIdx, d.sautBride, d.zEntre, blkId);
        g0(D.u, D.v, "Hors du brut (position d'approche)");
        g0z(zHaut, "Z approche");
        bool enBas = false;

        // ── Ébauche ──
        const bool eb = d.modeUsin != 2, fin = d.modeUsin != 1;
        if (eb && dCoin - sLat > 1e-6) {
            out << blank();
            out << comment("-- Ebauche --", blkId);
            double z = zSurf; int garde = 0;
            while (z > zEb + 1e-6 && garde++ < 1000) {
                const double zN = qMax(z - qMax(0.05, d.profPasse), zEb);
                out << comment("Passe Z" + fc(zN), blkId);
                g1(D.u, D.v, fTrav);
                descendre(zN, "Descente hors matiere");
                niveau(sLat, fTrav);
                z = zN;
            }
            enBas = true;
        }
        // ── Finition fond ──
        if (fin && d.surepProf > 1e-6 && dCoin - sLat > 1e-6) {
            out << blank();
            out << comment("-- Finition fond --", blkId);
            if (!enBas) g0z(qMin(zHaut, zEb + d.approche), "Z approche au-dessus du fond ebauche");
            descendre(zFondFin, "Descente hors matiere");
            niveau(sLat, fFin);
            enBas = true;
        }
        // ── Finition flancs : un tour au profil fini, entrée / sortie en arc ──
        if (fin && (sLat > 1e-6 || d.modeUsin == 2 || std::fabs(eFin) > 1e-9)) {
            out << blank();
            out << comment("-- Finition flancs --", blkId);
            const Sommet sF = depart(eFin);
            // sens de marche au départ (tangente), selon avalant / opposition
            const double tu = avalant ? dv : -dv, tv = avalant ? -du : du;   // horaire : n tourné de −90°
            const Sommet cE = { sF.u + re * du, sF.v + re * dv };      // centre des arcs d'entrée / sortie
            const Sommet pIn  = { cE.u - re * tu, cE.v - re * tv };
            const Sommet pOut = { cE.u + re * tu, cE.v + re * tv };
            const bool ccwEntree = avalant;                          // arc d'entrée de sens opposé au tour
            const double passeF = d.passeFinition > 1e-6 ? d.passeFinition : qMax(0.05, d.profPasse);
            if (enBas) g0z(zHaut, "Z approche");
            g0(pIn.u, pIn.v, "Depart arc d'entree");
            double z = zSurf; int garde = 0; bool premier = true;
            while (z > zFondFin + 1e-6 && garde++ < 1000) {
                const double zN = qMax(z - passeF, zFondFin);
                out << comment("Finition flancs Z" + fc(zN), blkId);
                if (premier) g0z(qMin(zHaut, zN + d.approche), "Z approche au-dessus de la passe");
                else g1(pIn.u, pIn.v, fTrav, "Depart arc d'entree");
                descendre(zN, "Descente (zone ebauchee)");
                arc(sF.u, sF.v, cE.u, cE.v, ccwEntree, fFin, "Arc d'entree tangent");
                tour(eFin, QString(), QString());
                arc(pOut.u, pOut.v, cE.u, cE.v, ccwEntree, QString(), "Arc de sortie");
                premier = false;
                z = zN;
            }
        }
        g0z(d.sautBride, "Fin tenon");
    }
    out << emitRetrait(d.sautBride, blkId);
    return out;
}
