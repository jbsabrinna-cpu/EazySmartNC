#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  fraisagefiletgenerator.cpp — voir l'en-tête
// ═══════════════════════════════════════════════════════════════
#include <cmath>
#include "fraisagefiletgenerator.h"
#include "fraisagetrougenerator.h"
#include "../tooldatabase.h"
#include <QtMath>

QVector<GCodeLine> FraisageFiletGenerator::generate(int blkId)
{
    const FraisageTrouData &d = m_d;
    QVector<GCodeLine> out;
    const QString nomCycle = m_ext ? QString::fromUtf8("FRAISAGE DE FILET EXTERIEUR")
                                   : QString::fromUtf8("FRAISAGE DE FILET INTERIEUR");
    out << comment(QString("BLOC %1 - %2").arg(blkId).arg(nomCycle), blkId);

    // ── Outil : rayon (+ DR d'usure) et dents ─────────────────
    double R = 0.0, S = d.spindleVal;
    int nbDents = 1;
    {
        QString tRef = d.toolRef.trimmed();
        if (tRef.startsWith('T', Qt::CaseInsensitive)) tRef = tRef.mid(1);
        bool ok = false;
        const int ti = tRef.toInt(&ok);
        if (ok && ti > 0)
            if (const ToolData *td = ToolDatabase::instance().toolByT(ti)) {
                nbDents = qMax(td->nbDents, 1);
                if (td->Routil > 0) {
                    R = td->Routil + td->DR;
                    if (d.spindleByVc && d.spindleVal > 0)
                        S = BlockGenerator::limiterS(d.spindleVal * 1000.0 / (M_PI * 2.0 * td->Routil));
                }
            }
    }
    S = qMax(S, 0.0);

    const double D = d.diametreFini, pas = std::fabs(d.filPas), prof = std::fabs(d.profondeur);
    if (D <= 0 || pas <= 0 || prof <= 0) {
        out << comment(QString::fromUtf8("ERREUR : Ø nominal, pas ou profondeur nul — rien d'usiné"), blkId);
        return out;
    }
    if (R <= 0) {
        out << comment(QString::fromUtf8("ERREUR : rayon de la fraise à fileter inconnu (tableau d'outils) — rien d'usiné"), blkId);
        return out;
    }
    const double rp = m_ext ? D / 2.0 + R : D / 2.0 - R;   // rayon de la trajectoire (centre outil)
    if (rp < 0.05) {
        out << comment(QString::fromUtf8("ERREUR : fraise trop grosse pour ce filetage (Ø%1 ≥ Ø%2) — rien d'usiné")
                           .arg(fc(2 * R), fc(D)), blkId);
        return out;
    }

    // ── Sens : avalant / opposition, pas à droite / à gauche ─────
    const bool avalant = (d.modeFraisage == 0);
    const bool g3 = m_ext ? !avalant : avalant;            // sens de l'hélice vu de dessus
    const QString gArc = g3 ? "G3" : "G2";
    const bool monte = (g3 != d.filGauche);                // pas à droite : G3 monte, G2 descend
    const double sg = monte ? 1.0 : -1.0;

    // ── Avances ────────────────────────────────────────────────
    const QString fFil  = avanceStr(d.avanceVal,   d.avanceMode,   S, nbDents);
    const QString fDesc = avanceStr(d.descenteVal, d.descenteMode, S, nbDents);
    const QString fApp  = d.filAvApproche > 1e-6 ? "F" + fc(d.filAvApproche) : fFil;
    const QString fCh   = d.filChAvance   > 1e-6 ? "F" + fc(d.filChAvance)   : fFil;

    // ── Tours : (Z pointe au début, nombre de tours) ─────────────
    //  Z de la pointe de la fraise = Z de son filet le plus bas.
    struct Tour { double z0; int n; };
    QVector<Tour> tours;
    const int mode = d.filNbFilets <= 1 ? 1 : 2;           // 1 filet : hélice continue ; sinon tours décalés
    if (mode == 1) {                                        // hélice continue (fraise à 1 filet)
        const int n = qMax(1, int(std::ceil(prof / pas - 1e-9)));
        tours << Tour{ monte ? 0.0 : n * pas, n };
    } else if (mode == 0) {                                 // un seul tour (fraise aussi longue que le filetage)
        tours << Tour{ monte ? 0.0 : pas, 1 };
    } else {                                                // plusieurs tours décalés de n filets
        const double dec = qMax(1, d.filNbFilets) * pas;
        const int np = qMax(1, int(std::ceil(prof / dec - 1e-9)));
        for (int k = 0; k < np; ++k) {
            const int kk = monte ? k : np - 1 - k;
            tours << Tour{ kk * dec + (monte ? 0.0 : pas), 1 };
        }
    }

    out << emitToolBlock(d.toolRef, d.toolByName, d.spindleVal, d.spindleByVc, 0.0,
                         d.brocheCW, d.fonctionM1, d.fonctionM2, blkId);

    const QVector<FraisageTrouGenerator::PositionPt> positions = FraisageTrouGenerator::computePositionsZ(d);
    if (positions.size() > 1) {
        double zMax = positions.first().z + d.approche;
        for (const auto &p : positions) zMax = qMax(zMax, p.z + d.approche);
        if (d.zLiaison < zMax - 1e-3)
            out << comment(QString::fromUtf8("ALERTE : Z liaison (%1) trop bas pour ce motif — mettre au moins %2")
                               .arg(fc(d.zLiaison), fc(zMax)), blkId);
    }

    const QString nomFil = d.filNom.trimmed().isEmpty()
        ? QString::fromUtf8("Ø%1 pas %2").arg(fc(D), fc(pas)) : d.filNom.trimmed();
    const double ra = qMax(R, 2.0);                         // rayon des arcs d'entrée (extérieur)

    auto motZ = [](double z, double zAvant) {
        return std::fabs(z - zAvant) > 1e-6 ? " Z" + fc(z) : QString();
    };
    for (int i = 0; i < positions.size(); ++i) {
        const double cx = positions[i].x, cy = positions[i].y;
        const double zS = positions[i].z, zB = zS - prof, zApp = zS + d.approche;
        out << blank();
        out << comment(QString::fromUtf8("=== %1 %2 %3  prof.%4  %5 ===")
                           .arg(m_ext ? "FILET EXT." : "FILET INT.", nomFil,
                                d.filGauche ? QString::fromUtf8("à gauche") : QString::fromUtf8("à droite"),
                                fc(prof), avalant ? "avalant" : "opposition"), blkId);
        // Point de départ dans le plan : centre (intérieur) ou dehors (extérieur)
        const double xDep = m_ext ? cx + rp + 2 * ra : cx;
        out << line(GCodeLine::Rapid, "G0 Z" + fc(i == 0 ? d.sautBride : d.zLiaison),
                    i == 0 ? "Plan saut de bride" : "Plan liaison", blkId);
        if (d.avanceLiaison > 1e-6 && i > 0)
            out << line(GCodeLine::Linear, QString("G1 X%1 Y%2 F%3").arg(fc(xDep), fc(cy), fc(d.avanceLiaison)),
                        m_ext ? QString::fromUtf8("Départ à l'extérieur du tenon") : QString::fromUtf8("Centre du trou"), blkId);
        else
            out << line(GCodeLine::Rapid, QString("G0 X%1 Y%2").arg(fc(xDep), fc(cy)),
                        m_ext ? QString::fromUtf8("Départ à l'extérieur du tenon") : QString::fromUtf8("Centre du trou"), blkId);
        out << line(GCodeLine::Rapid, "G0 Z" + fc(zApp), "Z approche", blkId);

        // ── Chanfrein en tête (extérieur) ─────────────────────
        if (m_ext && d.filChProf > 1e-6) {
            const double rch = qMax(0.05, rp - d.filChDecal);
            const double xP = cx + rch;
            out << comment(QString::fromUtf8("Chanfrein en tête : prof. %1  décalage %2").arg(fc(d.filChProf), fc(d.filChDecal)), blkId);
            out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(zS - d.filChProf), fDesc), "Descente chanfrein", blkId);
            const QString gIn = g3 ? "G2" : "G3";            // l'entrée tourne à l'opposé de l'hélice
            out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0 %5").arg(gIn, fc(xP), fc(cy), fc((xP - xDep) / 2), fApp),
                        QString::fromUtf8("Entrée en demi-cercle"), blkId);
            out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0 %5").arg(gArc, fc(xP), fc(cy), fc(cx - xP), fCh),
                        QString::fromUtf8("Tour de chanfrein"), blkId);
            out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0").arg(gIn, fc(xDep), fc(cy), fc((xDep - xP) / 2)),
                        QString::fromUtf8("Sortie en demi-cercle"), blkId);
        }

        // ── Tours de filetage ──────────────────────────────────
        const double xP = cx + rp;
        for (int k = 0; k < tours.size(); ++k) {
            const double zH0 = zB + tours[k].z0;                     // début de l'hélice
            const double zA  = qMax(zB, zH0 - sg * pas / 2);         // début de l'arc d'entrée (jamais sous le fond)
            out << line(GCodeLine::Linear, QString("G1 Z%1 %2").arg(fc(zA), fDesc),
                        k == 0 ? QString::fromUtf8("Descente") : QString::fromUtf8("Passe suivante"), blkId);
            // Entrée en demi-cercle, en hélice d'un demi-pas
            if (m_ext) {
                const QString gIn = g3 ? "G2" : "G3";
                out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0%5 %6")
                                .arg(gIn, fc(xP), fc(cy), fc((xP - xDep) / 2), motZ(zH0, zA), fApp),
                            QString::fromUtf8("Entrée en demi-cercle"), blkId);
            } else {
                out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0%5 %6")
                                .arg(gArc, fc(xP), fc(cy), fc(rp / 2), motZ(zH0, zA), fApp),
                            QString::fromUtf8("Entrée en demi-cercle"), blkId);
            }
            // Hélice : un tour par ligne
            double z = zH0;
            for (int t = 0; t < tours[k].n; ++t) {
                z += sg * pas;
                out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0 Z%5%6")
                                .arg(gArc, fc(xP), fc(cy), fc(cx - xP), fc(z), t == 0 ? " " + fFil : QString()),
                            QString::fromUtf8("Hélice Z→%1").arg(fc(z)), blkId);
            }
            // Sortie en demi-cercle
            const double zSort = qMax(zB, z + sg * pas / 2);
            if (m_ext) {
                const QString gIn = g3 ? "G2" : "G3";
                out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0%5")
                                .arg(gIn, fc(xDep), fc(cy), fc((xDep - xP) / 2), motZ(zSort, z)),
                            QString::fromUtf8("Sortie en demi-cercle"), blkId);
            } else {
                out << line(GCodeLine::Arc, QString("%1 X%2 Y%3 I%4 J0%5")
                                .arg(gArc, fc(cx), fc(cy), fc(-rp / 2), motZ(zSort, z)),
                            QString::fromUtf8("Sortie en demi-cercle (retour au centre)"), blkId);
            }
        }
        out << line(GCodeLine::Rapid, "G0 Z" + fc(zApp), "Remontée", blkId);
    }

    out << emitRetrait(d.sautBride, blkId);
    return out;
}
