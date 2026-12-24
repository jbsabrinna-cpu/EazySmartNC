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
    double rc = qMax(0.0, d.rayonAngle);
    if (rc > qMin(L, W) / 2 + 1e-9) {
        out << comment("ATTENTION rayon d'angle trop grand : ramene a la demi-largeur", blkId);
        rc = qMin(L, W) / 2;
    }
    const double hx = L / 2 - rc, hy = W / 2 - rc;                   // centres des arrondis
    const double dx = (BL - L) / 2, dy = (BW - W) / 2;               // matière de chaque côté
    const double sLat = qMax(0.0, d.surepLat);
    const double eFin = d.surepFinLat;                               // + laisse, − enlève plus
    // distance du tenon au coin du brut (le dernier tour doit l'atteindre)
    const double dCoin = qMax(qMax(dx, dy), std::hypot(dx + rc, dy + rc) - rc);
    const double pas = qMax(0.05, 2.0 * R * qBound(1, d.recouvrement, 100) / 100.0);
    const int nTours = qMax(1, int(std::ceil((dCoin - sLat) / pas - 1e-9)));
    const double eDehors = sLat + (nTours - 1) * pas;                // 1er tour (le plus loin)
    const double app = qMax(0.0, d.tenApprocheLat);
    const bool avalant = ((d.modeFraisage == 0) == d.brocheCW);      // M3 : avalant = sens horaire
    const double m = avalant ? 1.0 : -1.0;                           // symétrie en u pour l'opposition
    const double re = d.rayonEntreeSortie > 1e-6 ? d.rayonEntreeSortie : qMax(R, 2.0);

    out << emitToolBlock(d.toolRef, d.toolByName, d.spindleVal, d.spindleByVc, 0.0, d.brocheCW, d.fonctionM1, d.fonctionM2, blkId);
    out << blank();
    out << comment(QString("=== TENON %1 x %2  R%3  brut %4 x %5  prof.%6  angle %7 ===")
                   .arg(fc(L), fc(W), fc(rc), fc(BL), fc(BW), fc(d.profondeur), fc(d.posAngulaire)), blkId);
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
        auto vB = [&](double e) { return W / 2 + R + e; };            // côté v− d'une boucle
        // Un tour complet à la distance e, depuis / jusqu'à (0, −vB(e))
        auto tour = [&](double e, const QString &f, const QString &cmt) {
            const double A = L / 2 + R + e, B = vB(e), rr = rc + R + e;
            const bool ccw = !avalant;                               // avalant = G2
            g1(0, -B, f, cmt);
            g1(-m * hx, -B);
            arc(-m * (hx + rr), -hy, -m * hx, -hy, ccw);
            g1(-m * A, hy);
            arc(-m * hx, hy + rr, -m * hx, hy, ccw);
            g1(m * hx, B);
            arc(m * (hx + rr), hy, m * hx, hy, ccw);
            g1(m * A, -hy);
            arc(m * hx, -hy - rr, m * hx, -hy, ccw);
            g1(0, -B);
        };
        // point de descente : hors du brut, à « approche latérale »
        const double vS = -qMax(BW / 2 + R + app, vB(eDehors));
        // Tours de l'extérieur vers le tenon jusqu'à la distance eDernier
        auto niveau = [&](double eDernier, const QString &f) {
            for (int k = nTours - 1; k >= 0; --k) {
                const double e = qMax(eDernier, eDernier + k * pas);
                tour(e, f, k == nTours - 1 ? QString("Tours autour du tenon") : QString());
            }
            g1(0, vS, f, "Sortie hors matiere");
        };

        out << planPosition(out, posIdx, d.sautBride, d.zEntre, blkId);
        g0(0, vS, "Hors du brut");
        g0z(zHaut, "Z approche");
        bool enBas = false;                                           // outil sous le dessus, au point de descente

        // ── Ébauche ──
        const bool eb = d.modeUsin != 2, fin = d.modeUsin != 1;
        if (eb && dCoin - sLat > 1e-6) {
            out << blank();
            out << comment("-- Ebauche --", blkId);
            double z = zSurf; int garde = 0;
            while (z > zEb + 1e-6 && garde++ < 1000) {
                const double zN = qMax(z - qMax(0.05, d.profPasse), zEb);
                out << comment("Passe Z" + fc(zN), blkId);
                g1(0, vS, fTrav);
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
            const double Bf = vB(eFin);
            const bool ccwEntree = avalant;                          // arc d'entrée de sens opposé au tour
            const double passeF = d.passeFinition > 1e-6 ? d.passeFinition : qMax(0.05, d.profPasse);
            if (enBas) g0z(zHaut, "Z approche");
            g0(m * re, -(Bf + re), "Depart arc d'entree");
            double z = zSurf; int garde = 0; bool premier = true;
            while (z > zFondFin + 1e-6 && garde++ < 1000) {
                const double zN = qMax(z - passeF, zFondFin);
                out << comment("Finition flancs Z" + fc(zN), blkId);
                if (premier) g0z(qMin(zHaut, zN + d.approche), "Z approche au-dessus de la passe");
                else g1(m * re, -(Bf + re), fTrav, "Depart arc d'entree");
                descendre(zN, "Descente (zone ebauchee)");
                arc(0, -Bf, 0, -(Bf + re), ccwEntree, fFin, "Arc d'entree tangent");
                tour(eFin, QString(), QString());
                arc(-m * re, -(Bf + re), 0, -(Bf + re), ccwEntree, QString(), "Arc de sortie");
                premier = false;
                z = zN;
            }
        }
        g0z(d.sautBride, "Fin tenon");
    }
    out << emitRetrait(d.sautBride, blkId);
    return out;
}
