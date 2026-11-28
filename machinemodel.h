#pragma once
// ═════════════════════════════════════════════════════════════
//  Modèle 3D de la machine (vues 3D Manuel / Exécution / Simulation)
//
//  Dossier « machine » (à côté de l'exe ou dans un dossier parent) :
//    bati.ezm, portique.ezm, chariot.ezm, z.ezm  : pièces de l'assemblage
//        Fusion « montage final cnc », en mm, repère machine, origine =
//        centre du DESSUS de la table (X machine = -Y Fusion, Y = X Fusion)
//    machine.json : « nez » = nez de broche dans ce repère (état du modèle)
//    table.ezm, trous.ezm : table 1200×1200×19 (dessus à z = 0, centrée) et
//        taraudages M12 au pas de 100 (12 × 12), comme « table cnc.step »
//  Format .ezm : "EZM1", nbSommets, nbIndices, sommets (x y z nx ny nz,
//  float32), indices (uint32).
// ═════════════════════════════════════════════════════════════
#include <QVector>
#include <QVector3D>
#include <QString>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMutex>
#include <QDebug>
#include <atomic>

struct MachineModel
{
    enum Piece { Bati = 0, Portique, Chariot, AxeZ, Table, Trous, Chanfreins, NbPieces };
    struct Maillage { QVector<float> v; QVector<quint32> i; int pas = 6; };   // pas 9 : + couleur r g b

    Maillage pieces[NbPieces];
    QVector3D nez;                         // nez de broche (repère table)
    float nezHaut = 130.f;                 // nez de broche au-dessus de la table, Z machine = 0 (mesuré par Jb)
    QVector3D palpeurStep{-494.f, 279.f, 45.f};   // centre / dessus du palpeur dans la table STEP
    bool modeleOk = false;                 // pièces de la machine chargées
    bool tableOk = false;                  // table + trous chargés
    int version = 0;

    static MachineModel &i() { static MachineModel m; static bool fait = false; if (!fait) { fait = true; m.charger(); } return m; }
    bool pret() const { return modeleOk; }

    static QString dossier()
    {
        QDir d(QCoreApplication::applicationDirPath());
        for (int k = 0; k < 6; ++k) {
            if (QFileInfo::exists(d.filePath("machine/machine.json"))) return d.filePath("machine");
            if (!d.cdUp()) break;
        }
        return QString();
    }

    static bool lireEzm(const QString &f, Maillage &m)
    {
        QFile fi(f);
        if (!fi.open(QIODevice::ReadOnly)) return false;
        const QByteArray tete = fi.read(12);
        if (tete.size() < 12 || !(tete.startsWith("EZM1") || tete.startsWith("EZM2"))) return false;
        m.pas = tete.startsWith("EZM2") ? 9 : 6;                     // EZM2 : couleur par sommet
        quint32 nv = 0, ni = 0;
        memcpy(&nv, tete.constData() + 4, 4); memcpy(&ni, tete.constData() + 8, 4);
        m.v.resize(int(nv) * m.pas); m.i.resize(int(ni));
        const qint64 oct = qint64(nv) * m.pas * 4;
        if (fi.read(reinterpret_cast<char*>(m.v.data()), oct) != oct) return false;
        if (fi.read(reinterpret_cast<char*>(m.i.data()), qint64(ni) * 4) != qint64(ni) * 4) return false;
        return true;
    }
    static void ecrireEzm_inutilise(const QString &f, const Maillage &m)
    {
        QFile fo(f);
        if (!fo.open(QIODevice::WriteOnly)) return;
        const quint32 nv = quint32(m.v.size() / 6), ni = quint32(m.i.size());
        fo.write("EZM1", 4); fo.write(reinterpret_cast<const char*>(&nv), 4); fo.write(reinterpret_cast<const char*>(&ni), 4);
        fo.write(reinterpret_cast<const char*>(m.v.constData()), qint64(m.v.size()) * 4);
        fo.write(reinterpret_cast<const char*>(m.i.constData()), qint64(m.i.size()) * 4);
    }

    void charger()
    {
        const QString d = dossier();
        if (d.isEmpty()) { qDebug() << "[MACHINE3D] dossier machine introuvable"; return; }
        QFile j(d + "/machine.json");
        if (j.open(QIODevice::ReadOnly)) {
            const QJsonObject o = QJsonDocument::fromJson(j.readAll()).object();
            const QJsonArray n = o.value("nez").toArray();
            if (n.size() == 3) nez = QVector3D(float(n[0].toDouble()), float(n[1].toDouble()), float(n[2].toDouble()));
            const QJsonArray p = o.value("tablePalpeurStep").toArray();
            if (p.size() >= 2) palpeurStep = QVector3D(float(p[0].toDouble()), float(p[1].toDouble()), 45.f);
            nezHaut = float(o.value("nezHautTable").toDouble(130.0));
        }
        const char *noms[4] = {"bati", "portique", "chariot", "z"};
        bool ok = true;
        for (int k = 0; k < 4; ++k) ok = lireEzm(QString("%1/%2.ezm").arg(d, noms[k]), pieces[k]) && ok;
        modeleOk = ok;
        qDebug() << "[MACHINE3D] pièces" << (ok ? "chargées" : "manquantes") << "depuis" << d;
        // Table 1200 × 1200 × 19 (dessus à z = 0) et taraudages M12 au pas de 100
        tableOk = lireEzm(d + "/table.ezm", pieces[Table]) && lireEzm(d + "/trous.ezm", pieces[Trous]);
        lireEzm(d + "/chanfreins.ezm", pieces[Chanfreins]);       // bord clair des taraudages
        ++version;
    }
};
