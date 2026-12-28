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
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QRegularExpression>
#include <cmath>
#include "cnc12dossier.h"
#include "unites.h"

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

    // 28/12/2026 : vitesse maxi de chaque axe (Max Rate de la config CNC12,
    // cncmcfg.xml), en mm/min ; 0 = inconnue. Relue si le fichier change.
    // Sert à prévenir quand un F du programme dépasse ce que la machine peut faire.
    static bool vitessesMaxi(double v[3])
    {
        static double cache[3] = {0, 0, 0};
        static QDateTime vu;
        static QString chemin;
        const QFileInfo fi(Cnc12::fichierCfg());
        const QDateTime m = fi.exists() ? fi.lastModified() : QDateTime();
        if (m != vu || chemin != fi.filePath()) {
            vu = m; chemin = fi.filePath();
            cache[0] = cache[1] = cache[2] = 0.0;
            QFile f(fi.filePath());
            if (f.open(QIODevice::ReadOnly)) {
                const QString t = QString::fromUtf8(f.readAll());
                static const QRegularExpression reAxe(R"(<v300_AxisInfo\b[^>]*>)");
                static const QRegularExpression reLab(R"x(v300_Label="([A-Z])")x");
                static const QRegularExpression reMax(R"x(v300_MaxRate="([0-9.]+)")x");
                const double k = Unites::uniteCnc12() == 20 ? 25.4 : 1.0;   // machine en pouces
                for (auto it = reAxe.globalMatch(t); it.hasNext(); ) {
                    const QString bal = it.next().captured(0);
                    const auto ml = reLab.match(bal), mm = reMax.match(bal);
                    if (!ml.hasMatch() || !mm.hasMatch()) continue;
                    const QString a = ml.captured(1);
                    const int i = a == "X" ? 0 : a == "Y" ? 1 : a == "Z" ? 2 : -1;
                    if (i >= 0 && cache[i] <= 0.0) cache[i] = mm.captured(1).toDouble() * k;
                }
            }
        }
        for (int i = 0; i < 3; ++i) v[i] = cache[i];
        return cache[0] > 0 || cache[1] > 0 || cache[2] > 0;
    }

    // 28/12/2026 : jog lent de l'axe Z (v300_SlowJog de la config CNC12), mm/min ;
    // sert à brider la descente Z de « Aborder la position ». 250 si inconnu.
    static double jogLentZ()
    {
        QFile f(Cnc12::fichierCfg());
        if (!f.open(QIODevice::ReadOnly)) return 250.0;
        const QString t = QString::fromUtf8(f.readAll());
        static const QRegularExpression reAxe(R"(<v300_AxisInfo\b[^>]*>)");
        static const QRegularExpression reLab(R"x(v300_Label="([A-Z])")x");
        static const QRegularExpression reLent(R"x(v300_SlowJog="([0-9.]+)")x");
        const double k = Unites::uniteCnc12() == 20 ? 25.4 : 1.0;
        for (auto it = reAxe.globalMatch(t); it.hasNext(); ) {
            const QString bal = it.next().captured(0);
            const auto ml = reLab.match(bal), mv = reLent.match(bal);
            if (ml.hasMatch() && ml.captured(1) == "Z" && mv.hasMatch() && mv.captured(1).toDouble() > 0)
                return mv.captured(1).toDouble() * k;
        }
        return 250.0;
    }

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
