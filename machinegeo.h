// machinegeo.h
// ─────────────────────────────────────────────────────────────────
//  Géométrie de la machine pour les vues 3D (Simulation, Exécution) :
//   - table (réglages EazyNC, QSettings « machine/… »)
//   - courses machine et position du palpeur d'outil (lues dans CNC12)
//   - décalage machine → pièce de l'outil en broche (DRO pièce − DRO machine)
//  Une seule instance partagée : MachineGeo::i().
// ─────────────────────────────────────────────────────────────────
#pragma once

#include <QVector3D>
#include <QSettings>
#include <cmath>

struct MachineGeo
{
    // ── Réglages (table, palpeur) ──
    double tableL  = 1200.0;   // longueur en X
    double tableW  = 1200.0;   // largeur en Y
    double tableEp = 19.0;     // épaisseur
    bool   tablePosAuto = true;   // coin de la table = coin X− / Y+ des courses
    double tableX0 = 0.0;      // X machine du bord X− de la table
    double tableY0 = 0.0;      // Y machine du bord Y+ de la table
    double palpD   = 30.0;     // diamètre du palpeur d'outil
    double palpH   = 50.0;     // hauteur du palpeur au-dessus de la table
    bool   afficher = true;    // table / courses / palpeur visibles

    // ── Lu dans CNC12 ──
    bool   prisOrigine = false;   // POM faites (sinon les positions machine ne veulent rien dire)
    bool   coursesOk = false;
    double cMin[3] = {0, 0, 0}, cMax[3] = {0, 0, 0};   // courses (repère machine)
    bool   palpOk = false;
    double palpX = 0.0, palpY = 0.0;                    // point de référence 3 (G30 P3)

    // ── Décalage machine → pièce (pièce = machine + off), outil en broche ──
    bool      offOk = false;
    QVector3D off;

    int version = 0;           // change à chaque mise à jour (les vues recalculent)

    static MachineGeo &i() { static MachineGeo g; static bool lu = false; if (!lu) { lu = true; g.charger(); } return g; }

    double coinX() const { return (tablePosAuto && coursesOk) ? cMin[0] : tableX0; }
    double coinY() const { return (tablePosAuto && coursesOk) ? cMax[1] : tableY0; }
    bool   valide() const { return offOk && prisOrigine; }

    void charger()
    {
        QSettings s("EazyNC", "EazyNC");
        tableL  = s.value("machine/tableL", 1200.0).toDouble();
        tableW  = s.value("machine/tableW", 1200.0).toDouble();
        tableEp = s.value("machine/tableEp", 19.0).toDouble();
        tablePosAuto = s.value("machine/tablePosAuto", true).toBool();
        tableX0 = s.value("machine/tableX0", 0.0).toDouble();
        tableY0 = s.value("machine/tableY0", 0.0).toDouble();
        palpD   = s.value("machine/palpD", 30.0).toDouble();
        palpH   = s.value("machine/palpH", 50.0).toDouble();
        afficher = s.value("machine/afficher", true).toBool();
        ++version;
    }
    void enregistrer() const
    {
        QSettings s("EazyNC", "EazyNC");
        s.setValue("machine/tableL", tableL);
        s.setValue("machine/tableW", tableW);
        s.setValue("machine/tableEp", tableEp);
        s.setValue("machine/tablePosAuto", tablePosAuto);
        s.setValue("machine/tableX0", tableX0);
        s.setValue("machine/tableY0", tableY0);
        s.setValue("machine/palpD", palpD);
        s.setValue("machine/palpH", palpH);
        s.setValue("machine/afficher", afficher);
    }
    // nouveau décalage : seulement s'il a vraiment bougé (évite de tout recalculer)
    void setOffset(const QVector3D &o)
    {
        if (offOk && (o - off).length() < 0.01f) return;
        off = o; offOk = true; ++version;
    }
};
