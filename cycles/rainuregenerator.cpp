#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  rainuregenerator.cpp — cycle RAINURE droite (voir le .h)
//
//  Repère local : u le long de l'axe de la rainure (gauche → droite
//  avant rotation), v en travers, origine au centre de la rainure.
//  Demi-longueur a = L/2, demi-largeur b = W/2, centres des arrondis
//  en u = ±c avec c = a − b.
//  Le centre outil reste dans une « bande » de demi-largeur
//  e = b − R − surép. ; les boucles / la passe en U sont écrites
//  pour l'avalant en M3 (intérieur parcouru en sens trigo, G3) et
//  retournées (symétrie en v, G2) en opposition.
// ═══════════════════════════════════════════════════════════════
#include "rainuregenerator.h"
#include "pocherectgenerator.h"
#include "../tooldatabase.h"
#include <QtMath>
#include <QPointF>
#include <cmath>

QVector<GCodeLine> RainureGenerator::generate(int blkId)
{
    const PocheData &d = m_d;
    QVector<GCodeLine> out;
    out << comment(QString("BLOC %1 - RAINURE").arg(blkId), blkId);

    // ── Outil ──
    double rOutil = 0.0, S = d.spindleVal, angleRampe = 15.0; int nbDents = 1;
    {
        QString t = d.toolRef.trimmed();
        if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
        bool ok = false; const int ti = t.toInt(&ok);
        if (ok && ti > 0)
            if (const ToolData *td = ToolDatabase::instance().toolByT(ti)) {
                nbDents = qMax(td->nbDents, 1);
                if (td->angleRampe > 0.01) angleRampe = td->angleRampe;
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
    const QString fPend = d.pendulVal > 1e-6 ? avanceStr(d.pendulVal, d.pendulMode, S, nbDents) : fDesc;
    const QString fFin  = d.avanceFinition > 0 ? avanceStr(d.avanceFinition, d.avanceFinMode, S, nbDents) : fTrav;
    const double tanA = std::tan(qDegreesToRadians(qBound(0.5, angleRampe, 89.0)));

    // ── Géométrie ──
    const int mode = qBound(0, d.rainMode, 2);
    const double s = (d.rainCoteOuvert == 0) ? -1.0 : 1.0;          // bout ouvert (mode 1)
    const double L = d.longueur, W = d.largeur;
    if (L <= 1e-6 || W <= 1e-6) { out << comment("ERREUR : longueur ou largeur nulle", blkId); return out; }
    if (mode == 0 && L < W - 1e-9) { out << comment("ERREUR : rainure fermee plus courte que sa largeur", blkId); return out; }
    if (mode == 1 && L < W / 2 - 1e-9) { out << comment("ERREUR : rainure ouverte plus courte que le rayon du fond", blkId); return out; }
    if (W < 2 * R - 1e-6) { out << comment("ERREUR : rainure plus etroite que l'outil", blkId); return out; }
    const double a = L / 2, b = W / 2;
    const double c = (mode == 0) ? qMax(0.0, a - b) : a - b;     // centre de l'arrondi (signé si ouverte)
    const double sLat = qMax(0.0, d.surepLat);
    double eEb = b - R - sLat;
    if (eEb < -1e-6) out << comment("ATTENTION surep. laterale > jeu outil/rainure : ebauche sur l'axe", blkId);
    eEb = qMax(0.0, eEb);
    const double eFin = qMax(0.0, b - R - d.surepFinLat);
    const double app  = qMax(0.0, d.rainApprocheLat);
    const double uOut = a + R + app;                                 // centre outil hors matière
    const double pas  = qMax(0.05, 2.0 * R * qBound(1, d.recouvrement, 200) / 100.0);
    const bool avalant = ((d.modeFraisage == 0) == d.brocheCW);      // M3 : avalant = intérieur en G3
    const double m = avalant ? 1.0 : -1.0;                           // symétrie en v pour l'opposition

    static const char *nomsMode[] = {"fermee", "ouverte d'un cote", "ouverte des deux cotes"};
    out << emitToolBlock(d.toolRef, d.toolByName, d.spindleVal, d.spindleByVc, 0.0, d.brocheCW, d.fonctionM1, d.fonctionM2, blkId);
    out << blank();
    out << comment(QString("=== RAINURE %1 x %2  prof.%3  %4%5  ref %6  angle %7 ===")
                   .arg(fc(L), fc(W), fc(d.profondeur), nomsMode[mode],
                        mode == 1 ? (s < 0 ? QString(" (gauche)") : QString(" (droite)")) : QString(),
                        QString::number(qBound(1, d.rainRef, 5)), fc(d.posAngulaire)), blkId);

    const QVector<QPointF> positions = PocheRectGenerator::positions(d);
    const double th = qDegreesToRadians(d.posAngulaire);
    const double cs = std::cos(th), sn = std::sin(th);
    // point de référence → centre de la rainure (en u)
    const double cRef = (mode == 2) ? a : c;
    double uRef = 0.0;
    switch (qBound(1, d.rainRef, 5)) {
    case 1: uRef = -a; break;   case 2: uRef = -cRef; break;
    case 4: uRef =  cRef; break; case 5: uRef =  a; break;
    default: break;
    }

    for (int posIdx = 0; posIdx < positions.size(); ++posIdx) {
        const QPointF &ref = positions[posIdx];
        double zDep = 0.0;
        if      (d.positionMode == 0) zDep = d.posZ;
        else if (d.positionMode == 1) zDep = d.ligneP2X;
        else if (d.positionMode == 2) zDep = d.grilleOZ;
        else if (d.positionMode == 3) zDep = d.cercleZ;
        else if (d.positionMode == 4 && posIdx < d.tableauPts.size()) zDep = d.tableauPts[posIdx].z;

        // centre = référence − (uRef) le long de l'axe tourné
        const QPointF O(ref.x() - uRef * cs, ref.y() - uRef * sn);
        auto G = [&](double u, double v) { return QPointF(O.x() + u * cs - v * sn, O.y() + u * sn + v * cs); };

        const double zSurf = zDep, zFond = zDep - qMax(0.0, d.profondeur);
        const double zEb = zFond + qMax(0.0, d.surepProf);
        const double zFondFin = zFond + d.surepFinProf;
        const double zHaut = zSurf + d.approche;

        double cu = 0, cv = 0;                                       // position courante (repère local)
        bool enHaut = true;
        auto xy = [&](double u, double v) { const QPointF p = G(u, v); return "X" + fc(p.x()) + " Y" + fc(p.y()); };
        auto g0 = [&](double u, double v, const QString &cmt = QString()) {
            out << line(GCodeLine::Rapid, "G0 " + xy(u, v), cmt, blkId); cu = u; cv = v; };
        auto g0z = [&](double z, const QString &cmt = QString()) { out << line(GCodeLine::Rapid, "G0 Z" + fc(z), cmt, blkId); };
        auto g1 = [&](double u, double v, const QString &f = QString(), const QString &cmt = QString()) {
            if (std::hypot(u - cu, v - cv) < 1e-6) return;
            out << line(GCodeLine::Linear, "G1 " + xy(u, v) + (f.isEmpty() ? QString() : " " + f), cmt, blkId);
            cu = u; cv = v; };
        auto g1z = [&](double z, const QString &f, const QString &cmt = QString()) {
            out << line(GCodeLine::Linear, "G1 Z" + fc(z) + " " + f, cmt, blkId); };
        auto g1uz = [&](double u, double v, double z, const QString &f, const QString &cmt = QString()) {
            out << line(GCodeLine::Linear, "G1 " + xy(u, v) + " Z" + fc(z) + " " + f, cmt, blkId); cu = u; cv = v; };
        // arc de la position courante vers (u,v), centre (uc,vc) ; ccw = G3
        auto arc = [&](double u, double v, double uc, double vc, bool ccw,
                       const QString &f = QString(), const QString &cmt = QString(), double z = qQNaN()) {
            const double r0 = std::hypot(cu - uc, cv - vc);
            if (r0 < 1e-4) { g1(u, v, f, cmt); return; }
            if (std::hypot(u - cu, v - cv) < 1e-6 && std::isnan(z)) return;
            const QPointF p0 = G(cu, cv), pc = G(uc, vc);
            QString code = QString(ccw ? "G3 " : "G2 ") + xy(u, v);
            if (!std::isnan(z)) code += " Z" + fc(z);
            code += " I" + fc(pc.x() - p0.x()) + " J" + fc(pc.y() - p0.y());
            if (!f.isEmpty()) code += " " + f;
            out << line(GCodeLine::Arc, code, cmt, blkId);
            cu = u; cv = v; };
        auto monter = [&]{ g0z(zHaut); enHaut = true; };
        // Niveau déjà usiné : la descente part du Z approche au-dessus de
        // lui (comme un Z I+approche), plus du dessus du brut
        double zDejaUsine = zSurf;
        // descente hors matière (rainures ouvertes)
        auto entrer = [&](double u, double v, double z) {
            if (!enHaut) g0z(zHaut);
            g0(u, v);
            g0z(qMin(zHaut, zDejaUsine + d.approche), "Z approche au-dessus de la passe");
            if (d.descenteMode == 4) g0z(z, "Descente hors matiere (F-rapide)");
            else g1z(z, fDesc, "Descente hors matiere");
            enHaut = false;
        };

        // ══ RAINURE FERMÉE ══════════════════════════════════════
        // Descente : rampe le long de l'axe (hélice si trop courte).
        // Sortie : outil sur l'axe, au bout se (−1 / +1).
        double se = -1.0;
        auto descenteFermee = [&](double zA, double zN, double e, bool depuisHaut) {
            const bool rampeOk = (2 * c >= qMax(0.5 * R, 1.0));
            const double rh = qMin(e, 0.45 * R);
            if (d.modePlongee == 2 || (!rampeOk && rh < 0.05)) {     // directe
                if (!rampeOk && d.modePlongee != 2)
                    out << comment("ATTENTION rainure trop courte et trop etroite : plongee directe", blkId);
                if (depuisHaut) { g0(-c, 0, "Pos. plongee"); g0z(zA); } else g1(-c, 0, fTrav);
                g1z(zN, fDesc, "Plongee directe");
                g1(c, 0, fTrav, "Axe");
                se = 1.0;
            } else if (rampeOk) {                                     // rampe pendulaire sur l'axe
                if (depuisHaut) { g0(-c, 0, "Pos. rampe"); g0z(zA); } else g1(-c, 0, fTrav);
                const double dzA = 2 * c * tanA;
                double z = zA, sens = 1.0; int garde = 0;
                while (z > zN + 1e-6 && garde++ < 2000) {
                    z = qMax(z - dzA, zN);
                    g1uz(sens * c, 0, z, fPend, "Rampe");
                    sens = -sens;
                }
                g1(-cu, 0, fTrav, "Axe au fond");                    // passe à plat sur toute la longueur
                se = cu > 0 ? 1.0 : -1.0;
            } else {                                                  // hélice (rainure presque ronde)
                if (depuisHaut) { g0(rh, 0, "Pos. helice"); g0z(zA); } else g1(rh, 0, fTrav);
                const double dzT = qMax(1e-3, 2 * M_PI * rh * tanA);
                double z = zA; int garde = 0;
                while (z > zN + 1e-6 && garde++ < 2000) {
                    z = qMax(z - dzT, zN);
                    arc(rh, 0, 0, 0, true, fPend, "Helice", z);
                }
                arc(rh, 0, 0, 0, true, fTrav, "Tour a plat", zN);
                g1(0, 0, fTrav);
                se = -1.0; g1(-c, 0); g1(c, 0); se = 1.0;
            }
        };
        // Boucles concentriques (stade) jusqu'à la demi-largeur e, depuis l'axe au bout se
        auto bouclesFermee = [&](double e, const QString &f) {
            if (e < 1e-3) return;
            const int n = qMax(1, int(std::ceil(e / pas - 1e-9)));
            for (int k = 1; k <= n; ++k) {
                const double w = e * k / n;
                g1(se * c, m * se * w, f, k == 1 ? QString("Boucle") : QString());
                g1(-se * c, m * se * w);
                arc(-se * c, -m * se * w, -se * c, 0, avalant);
                g1(se * c, -m * se * w);
                arc(se * c, m * se * w, se * c, 0, avalant);
            }
            g1(se * c, 0, f, "Retour axe");
        };

        // ══ RAINURE OUVERTE D'UN CÔTÉ ═══════════════════════════
        auto passeU = [&](double e, const QString &f) {               // outil dehors, au départ du U
            g1(-s * c, m * s * e, f, "Passe en U");
            arc(-s * c, -m * s * e, -s * c, 0, avalant);
            g1(s * uOut, -m * s * e);
        };
        auto niveauOuvert1 = [&](double z, double e, const QString &f) {
            const int mm = qMax(1, int(std::ceil(2 * e / pas - 1e-9)));
            auto uFond = [&](double v) { return -s * (c + std::sqrt(qMax(0.0, e * e - v * v))); };
            if (mm >= 2) {
                bool dehors = true;
                for (int k = 1; k < mm; ++k) {
                    const double v = m * s * (-e + 2 * e * k / mm);   // du côté de la sortie du U vers son entrée
                    if (k == 1) { entrer(s * uOut, v, z); g1(uFond(v), v, f, "Lignes"); dehors = false; continue; }
                    if (dehors) { g1(s * uOut, v); g1(uFond(v), v); dehors = false; }
                    else        { g1(uFond(v), v); g1(s * uOut, v); dehors = true; }
                }
                if (!dehors) g1(s * uOut, cv);                       // ressort par la ligne usinée
                g1(s * uOut, m * s * e);                              // dehors, au départ du U
            } else {
                entrer(s * uOut, m * s * e, z);
            }
            passeU(e, f);
            monter();
        };

        // ══ RAINURE OUVERTE DES DEUX CÔTÉS ══════════════════════
        auto niveauOuvert2 = [&](double z, double e, const QString &f) {
            int mm = (e < 1e-3) ? 0 : qMax(1, int(std::ceil(2 * e / pas - 1e-9)));
            if (mm > 0 && mm % 2 == 0) ++mm;                          // nb de lignes pair : flancs en avalant
            for (int k = 0; k <= mm; ++k) {
                const double v = mm == 0 ? 0.0 : m * (-e + 2 * e * k / mm);
                const double u0 = (k % 2 == 0) ? -uOut : uOut;
                if (k == 0) entrer(u0, v, z); else g1(u0, v);
                g1(-u0, v, f, k == 0 ? QString("Lignes traversantes") : QString());
            }
            monter();
        };

        out << planPosition(out, posIdx, d.sautBride, d.zEntre, blkId);

        // ── Ébauche ──
        const bool eb = d.modeUsin != 2, fin = d.modeUsin != 1;
        if (eb) {
            out << blank();
            out << comment("-- Ebauche --", blkId);
            double z = zSurf; bool premier = true; int garde = 0;
            while (z > zEb + 1e-6 && garde++ < 1000) {
                const double zN = qMax(z - qMax(0.05, d.profPasse), zEb);
                out << comment("Passe Z" + fc(zN), blkId);
                zDejaUsine = z;
                if (mode == 0) {
                    descenteFermee(premier ? zHaut : z, zN, eEb, premier);
                    bouclesFermee(eEb, fTrav);
                } else if (mode == 1) niveauOuvert1(zN, eEb, fTrav);
                else                  niveauOuvert2(zN, eEb, fTrav);
                premier = false;
                z = zN;
            }
            if (mode == 0) g0z(d.sautBride, "Saut de bride");
        }
        // ── Finition fond ──
        if (fin && d.surepProf > 1e-6) {
            out << blank();
            out << comment("-- Finition fond --", blkId);
            if (mode == 0) {
                descenteFermee(zEb + d.approche, zFondFin, eEb, true);
                bouclesFermee(eEb, fFin);
                g0z(d.sautBride, "Saut de bride");
            } else {
                zDejaUsine = zEb;
                if (mode == 1) niveauOuvert1(zFondFin, eEb, fFin);
                else           niveauOuvert2(zFondFin, eEb, fFin);
            }
        }
        // ── Finition flancs ──
        if (fin && (sLat > 1e-6 || d.modeUsin == 2)) {
            out << blank();
            out << comment("-- Finition flancs --", blkId);
            const double passeF = d.passeFinition > 1e-6 ? d.passeFinition : qMax(0.05, d.profPasse);
            double z = zSurf; int garde = 0;
            while (z > zFondFin + 1e-6 && garde++ < 1000) {
                const double zN = qMax(z - passeF, zFondFin);
                out << comment("Finition flancs Z" + fc(zN), blkId);
                zDejaUsine = z;
                if (mode == 0) {
                    const double e = eFin;
                    g0(0, 0, "Centre rainure");
                    g0z(qMin(zHaut, zN + d.approche));
                    g1z(zN, fDesc, "Plongee (zone ebauchee)");
                    if (e < 0.02) { g1(-c, 0, fFin); g1(c, 0); g1(0, 0); }
                    else {
                        arc(0, -m * e, 0, -m * e / 2, avalant, fFin, "Arc entree tangentiel");
                        g1(c, -m * e);
                        arc(c, m * e, c, 0, avalant);
                        g1(-c, m * e);
                        arc(-c, -m * e, -c, 0, avalant);
                        g1(0, -m * e);
                        arc(e / 2, -m * e / 2, 0, -m * e / 2, avalant, QString(), "Arc sortie");
                    }
                    // entre deux niveaux : Z approche au-dessus de la passe (rainure
                    // déjà ébauchée), plus au-dessus du brut
                    g0z(qMin(zHaut, zN + d.approche), "Z approche au-dessus de la passe");
                } else if (mode == 1) {
                    entrer(s * uOut, m * s * eFin, zN);
                    passeU(eFin, fFin);
                    monter();
                } else {
                    entrer(-uOut, -m * eFin, zN);
                    g1(uOut, -m * eFin, fFin, "Flanc");
                    g1(uOut, m * eFin);
                    g1(-uOut, m * eFin, QString(), "Flanc");
                    monter();
                }
                z = zN;
            }
        }
        g0z(d.sautBride, "Fin rainure");
    }
    out << emitRetrait(d.sautBride, blkId);
    return out;
}
