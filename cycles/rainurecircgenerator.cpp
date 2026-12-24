#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  rainurecircgenerator.cpp — cycle RAINURE CIRCULAIRE (voir le .h)
//
//  Repère : centre du cercle C, rayon primitif Rp, angles en degrés.
//  L'arc de la rainure va de a0 à a1 (a0 < a1 après remise dans le
//  sens trigo). Centres des arrondis E0 = P(Rp, a0), E1 = P(Rp, a1).
//  Le centre outil reste dans la bande Rp ± e, e = b − R − surép.
//  Boucle « avalant » (M3, sens trigo autour de l'intérieur) depuis
//  le bord extérieur en a0 :
//    extérieur a0→a1 (G3 autour de C), arrondi E1 (G3) vers l'intérieur,
//    intérieur a1→a0 (G2 autour de C), arrondi E0 (G3) vers l'extérieur.
//  En opposition : le même parcours à l'envers.
// ═══════════════════════════════════════════════════════════════
#include "rainurecircgenerator.h"
#include "pocherectgenerator.h"
#include "../tooldatabase.h"
#include <QtMath>
#include <QPointF>
#include <cmath>

QVector<GCodeLine> RainureCircGenerator::generate(int blkId)
{
    const PocheData &d = m_d;
    QVector<GCodeLine> out;
    out << comment(QString("BLOC %1 - RAINURE CIRCULAIRE").arg(blkId), blkId);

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
    const double Rp = d.longueur / 2.0, W = d.largeur, b = W / 2.0;
    const double ouv = d.rcOuverture;
    if (Rp <= 1e-6 || W <= 1e-6) { out << comment("ERREUR : diametre primitif ou largeur nul", blkId); return out; }
    if (Rp < b - 1e-9) { out << comment("ERREUR : rayon primitif plus petit que la demi-largeur", blkId); return out; }
    if (std::fabs(ouv) < 1e-6) { out << comment("ERREUR : angle d'ouverture nul", blkId); return out; }
    // les deux arrondis ne doivent pas se toucher (rainure qui se referme)
    const double angMax = 360.0 - 2.0 * qRadiansToDegrees(std::asin(qMin(1.0, b / Rp)));
    if (std::fabs(ouv) > angMax + 1e-6) {
        out << comment(QString("ERREUR : angle d'ouverture trop grand (max %1 deg)").arg(fc(angMax)), blkId); return out; }
    if (W < 2 * R - 1e-6) { out << comment("ERREUR : rainure plus etroite que l'outil", blkId); return out; }
    const double sLat = qMax(0.0, d.surepLat);
    double eEb = b - R - sLat;
    if (eEb < -1e-6) out << comment("ATTENTION surep. laterale > jeu outil/rainure : ebauche sur l'axe", blkId);
    eEb = qMax(0.0, eEb);
    const double eFin = qMax(0.0, b - R - d.surepFinLat);
    const double pas  = qMax(0.05, 2.0 * R * qBound(1, d.recouvrement, 200) / 100.0);
    const bool avalant = ((d.modeFraisage == 0) == d.brocheCW);      // M3 : avalant = intérieur en sens trigo
    const int nbUsin = qMax(1, d.rcNombre);
    const int ref = qBound(0, d.rcRef, 3);

    out << emitToolBlock(d.toolRef, d.toolByName, d.spindleVal, d.spindleByVc, 0.0, d.brocheCW, d.fonctionM1, d.fonctionM2, blkId);
    out << blank();
    out << comment(QString("=== RAINURE CIRC. D%1 larg.%2  depart %3  ouverture %4  prof.%5  ref %6 ===")
                   .arg(fc(2 * Rp), fc(W), fc(d.posAngulaire), fc(ouv), fc(d.profondeur), QString::number(ref)), blkId);
    if (nbUsin > 1)
        out << comment(QString("%1 rainures, increment %2 deg").arg(nbUsin).arg(fc(d.rcIncrement)), blkId);

    const QVector<QPointF> positions = PocheRectGenerator::positions(d);

    for (int posIdx = 0; posIdx < positions.size(); ++posIdx) {
        const QPointF &pRef = positions[posIdx];
        double zDep = 0.0;
        if      (d.positionMode == 0) zDep = d.posZ;
        else if (d.positionMode == 1) zDep = d.ligneP2X;
        else if (d.positionMode == 2) zDep = d.grilleOZ;
        else if (d.positionMode == 3) zDep = d.cercleZ;
        else if (d.positionMode == 4 && posIdx < d.tableauPts.size()) zDep = d.tableauPts[posIdx].z;

        // centre du cercle depuis le point programmé (sur la 1re rainure)
        double aRef = d.posAngulaire;
        if (ref == 2) aRef += ouv / 2.0; else if (ref == 3) aRef += ouv;
        const double ar = qDegreesToRadians(aRef);
        const QPointF C = (ref == 0) ? pRef : QPointF(pRef.x() - Rp * std::cos(ar), pRef.y() - Rp * std::sin(ar));

        const double zSurf = zDep, zFond = zDep - qMax(0.0, d.profondeur);
        const double zEb = zFond + qMax(0.0, d.surepProf);
        const double zFondFin = zFond + d.surepFinProf;
        const double zHaut = zSurf + d.approche;

        double cx = 0, cy = 0;
        auto P = [&](double r, double aDeg) {
            const double a = qDegreesToRadians(aDeg);
            return QPointF(C.x() + r * std::cos(a), C.y() + r * std::sin(a)); };
        auto xy = [&](const QPointF &p) { return "X" + fc(p.x()) + " Y" + fc(p.y()); };
        auto g0 = [&](const QPointF &p, const QString &cmt = QString()) {
            out << line(GCodeLine::Rapid, "G0 " + xy(p), cmt, blkId); cx = p.x(); cy = p.y(); };
        auto g0z = [&](double z, const QString &cmt = QString()) { out << line(GCodeLine::Rapid, "G0 Z" + fc(z), cmt, blkId); };
        auto g1 = [&](const QPointF &p, const QString &f = QString(), const QString &cmt = QString()) {
            if (std::hypot(p.x() - cx, p.y() - cy) < 1e-6) return;
            out << line(GCodeLine::Linear, "G1 " + xy(p) + (f.isEmpty() ? QString() : " " + f), cmt, blkId);
            cx = p.x(); cy = p.y(); };
        auto g1z = [&](double z, const QString &f, const QString &cmt = QString()) {
            out << line(GCodeLine::Linear, "G1 Z" + fc(z) + " " + f, cmt, blkId); };
        // arc de la position courante vers p, centre pc ; ccw = G3 ; z = hélice
        auto arc = [&](const QPointF &p, const QPointF &pc, bool ccw,
                       const QString &f = QString(), const QString &cmt = QString(), double z = qQNaN()) {
            const double r0 = std::hypot(cx - pc.x(), cy - pc.y());
            if (r0 < 1e-4) { g1(p, f, cmt); return; }
            if (std::hypot(p.x() - cx, p.y() - cy) < 1e-6 && std::isnan(z)) return;
            QString code = QString(ccw ? "G3 " : "G2 ") + xy(p);
            if (!std::isnan(z)) code += " Z" + fc(z);
            code += " I" + fc(pc.x() - cx) + " J" + fc(pc.y() - cy);
            if (!f.isEmpty()) code += " " + f;
            out << line(GCodeLine::Arc, code, cmt, blkId);
            cx = p.x(); cy = p.y(); };

        for (int k = 0; k < nbUsin; ++k) {
            // arc de cette rainure, remis dans le sens trigo
            double a0 = d.posAngulaire + k * d.rcIncrement, a1 = a0 + ouv;
            if (a1 < a0) std::swap(a0, a1);
            const double am = (a0 + a1) / 2.0;
            const QPointF E0 = P(Rp, a0), E1 = P(Rp, a1);
            const double lArc = Rp * qDegreesToRadians(a1 - a0);
            if (nbUsin > 1) { out << blank(); out << comment(QString("Rainure %1/%2  %3 -> %4 deg").arg(k + 1).arg(nbUsin).arg(fc(std::fmod(std::fmod(a0, 360.0) + 360.0, 360.0)), fc(std::fmod(std::fmod(a0, 360.0) + 360.0, 360.0) + (a1 - a0))), blkId); }

            // Boucle depuis le bord extérieur à l'angle aD (rayon Rp + w), retour au même point
            auto boucle = [&](double w, double aD, const QString &f, const QString &cmt) {
                if (w < 1e-3) {                                  // sur l'axe : aller-retour
                    arc(P(Rp, a1), C, true, f, cmt); arc(P(Rp, a0), C, false); arc(P(Rp, aD), C, true); return; }
                if (avalant) {
                    arc(P(Rp + w, a1), C, true, f, cmt);
                    arc(P(Rp - w, a1), E1, true);
                    arc(P(Rp - w, a0), C, false);
                    arc(P(Rp + w, a0), E0, true);
                    arc(P(Rp + w, aD), C, true);
                } else {
                    arc(P(Rp + w, a0), C, false, f, cmt);
                    arc(P(Rp - w, a0), E0, false);
                    arc(P(Rp - w, a1), C, true);
                    arc(P(Rp + w, a1), E1, false);
                    arc(P(Rp + w, aD), C, false);
                }
            };

            // Descente au niveau zN (outil sur l'axe), sortie sur l'axe en a0
            auto descente = [&](double zA, double zN, double e, bool depuisHaut) {
                const bool rampeOk = (lArc >= qMax(0.5 * R, 1.0));
                const double rh = qMin(e, 0.45 * R);
                if (d.modePlongee == 2 || (!rampeOk && rh < 0.05)) {      // directe
                    if (!rampeOk && d.modePlongee != 2)
                        out << comment("ATTENTION rainure trop courte et trop etroite : plongee directe", blkId);
                    if (depuisHaut) { g0(E0, "Pos. plongee"); g0z(zA); } else g1(E0, fTrav);
                    g1z(zN, fDesc, "Plongee directe");
                } else if (rampeOk) {                                      // rampe pendulaire sur l'arc
                    if (depuisHaut) { g0(E0, "Pos. rampe"); g0z(zA); } else g1(E0, fTrav);
                    const double dzA = qMax(1e-3, lArc * tanA);
                    double z = zA; bool versFin = true; int garde = 0;
                    while (z > zN + 1e-6 && garde++ < 2000) {
                        z = qMax(z - dzA, zN);
                        arc(versFin ? E1 : E0, C, versFin, fPend, "Rampe", z);
                        versFin = !versFin;
                    }
                    if (!versFin) { arc(E0, C, false, fTrav, "Axe au fond"); return; }   // passe à plat faite, en a0
                } else {                                                   // hélice dans l'arrondi de départ
                    const QPointF h0(E0.x() + rh, E0.y());
                    if (depuisHaut) { g0(h0, "Pos. helice"); g0z(zA); } else g1(h0, fTrav);
                    const double dzT = qMax(1e-3, 2 * M_PI * rh * tanA);
                    double z = zA; int garde = 0;
                    while (z > zN + 1e-6 && garde++ < 2000) {
                        z = qMax(z - dzT, zN);
                        arc(h0, E0, true, fPend, "Helice", z);
                    }
                    arc(h0, E0, true, fTrav, "Tour a plat", zN);
                    g1(E0, fTrav);
                }
                arc(E1, C, true, fTrav, "Axe");                            // passe à plat sur l'axe
                arc(E0, C, false, fTrav);
            };
            // Boucles concentriques jusqu'à e, depuis l'axe en a0
            auto boucles = [&](double e, const QString &f) {
                if (e < 1e-3) return;
                const int n = qMax(1, int(std::ceil(e / pas - 1e-9)));
                for (int i = 1; i <= n; ++i) {
                    const double w = e * i / n;
                    g1(P(Rp + w, a0), f, i == 1 ? QString("Boucle") : QString());
                    boucle(w, a0, f, QString());
                }
                g1(E0, f, "Retour axe");
            };

            out << planPosition(out, posIdx * nbUsin + k, d.sautBride, d.zEntre, blkId);

            // ── Ébauche ──
            const bool eb = d.modeUsin != 2, fin = d.modeUsin != 1;
            if (eb) {
                out << blank();
                out << comment("-- Ebauche --", blkId);
                double z = zSurf; bool premier = true; int garde = 0;
                while (z > zEb + 1e-6 && garde++ < 1000) {
                    const double zN = qMax(z - qMax(0.05, d.profPasse), zEb);
                    out << comment("Passe Z" + fc(zN), blkId);
                    descente(premier ? zHaut : z, zN, eEb, premier);
                    boucles(eEb, fTrav);
                    premier = false;
                    z = zN;
                }
                g0z(d.sautBride, "Saut de bride");
            }
            // ── Finition fond ──
            if (fin && d.surepProf > 1e-6) {
                out << blank();
                out << comment("-- Finition fond --", blkId);
                descente(zEb + d.approche, zFondFin, eEb, true);
                boucles(eEb, fFin);
                g0z(d.sautBride, "Saut de bride");
            }
            // ── Finition flancs ──
            if (fin && (sLat > 1e-6 || d.modeUsin == 2)) {
                out << blank();
                out << comment("-- Finition flancs --", blkId);
                const double passeF = d.passeFinition > 1e-6 ? d.passeFinition : qMax(0.05, d.profPasse);
                const QPointF A = P(Rp, am);
                bool premier = true;
                double z = zSurf; int garde = 0;
                while (z > zFondFin + 1e-6 && garde++ < 1000) {
                    const double zN = qMax(z - passeF, zFondFin);
                    out << comment("Finition flancs Z" + fc(zN), blkId);
                    if (premier) { g0(A, "Milieu rainure"); premier = false; }
                    g0z(qMin(zHaut, zN + d.approche));
                    g1z(zN, fDesc, "Plongee (zone ebauchee)");
                    const double e = eFin;
                    if (e < 0.02) boucle(0, am, fFin, "Axe");
                    else {
                        // entrée tangentielle : demi-cercle de rayon e/2 vers le bord extérieur
                        const QPointF M = P(Rp + e / 2, am);
                        arc(P(Rp + e, am), M, avalant, fFin, "Arc entree tangentiel");
                        boucle(e, am, fFin, QString());
                        // sortie : quart de cercle vers l'intérieur de la rainure
                        const double t = qDegreesToRadians(am) + (avalant ? M_PI / 2 : -M_PI / 2);
                        arc(QPointF(M.x() + e / 2 * std::cos(t), M.y() + e / 2 * std::sin(t)), M, avalant, QString(), "Arc sortie");
                    }
                    g0z(qMin(zHaut, zN + d.approche), "Z approche au-dessus de la passe");
                    g1(A, fTrav);
                    z = zN;
                }
            }
            g0z(d.sautBride, nbUsin > 1 && k + 1 < nbUsin ? QString("Rainure suivante") : QString("Fin rainure circ."));
        }
    }
    out << emitRetrait(d.sautBride, blkId);
    return out;
}
