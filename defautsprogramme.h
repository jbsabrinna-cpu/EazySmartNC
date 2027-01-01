#pragma once
// ═══════════════════════════════════════════════════════════════
//  defautsprogramme.h — réglages par défaut des nouveaux programmes
//  (Configuration > Programmes). Chaque nouveau BLK FORM part de ces
//  valeurs ; les programmes déjà faits gardent les leurs.
//  Enregistrés sur le PC de l'utilisateur (QSettings EazyNC).
// ═══════════════════════════════════════════════════════════════
#include <QJsonObject>
#include <QSettings>

namespace DefautsProgramme {

inline QVariant lire(const QString &cle, const QVariant &defaut)
{ return QSettings("EazyNC", "EazyNC").value("defautsProgramme/" + cle, defaut); }

inline double zApproche()         { return lire("zApproche", 2.0).toDouble(); }
inline double zSautBride()        { return lire("zSautBride", 50.0).toDouble(); }
inline bool   zSautBrideInc()     { return lire("zSautBrideInc", false).toBool(); }
inline bool   zSautBrideMachine() { return lire("zSautBrideMachine", false).toBool(); }
inline double zLiaison()          { return lire("zLiaison", 5.0).toDouble(); }
inline bool   m25RetourOrigine()  { return lire("m25RetourOrigine", true).toBool(); }

inline void enregistrer(const QString &cle, const QVariant &v) { QSettings("EazyNC", "EazyNC").setValue("defautsProgramme/" + cle, v); }

// Martyr (01/01/2027) : profondeurs comme programmées ou limitées sous le
// brut, et plaque dessinée en simulation (place sur la table, repère machine)
inline QJsonObject martyr()
{
    QJsonObject o;
    o["martyrMode"]    = lire("martyrMode", "programme").toString();
    o["martyr"]        = lire("martyr", 0.3).toDouble();
    o["martyrVoir"]    = lire("martyrVoir", false).toBool();
    o["martyrEp"]      = lire("martyrEp", 10.0).toDouble();
    o["martyrCourses"] = lire("martyrCourses", true).toBool();
    o["martyrX"]       = lire("martyrX", 0.0).toDouble();
    o["martyrY"]       = lire("martyrY", 0.0).toDouble();
    o["martyrL"]       = lire("martyrL", 600.0).toDouble();
    o["martyrW"]       = lire("martyrW", -400.0).toDouble();
    return o;
}

// Données d'un BLK FORM neuf : seulement ces clés, le reste garde ses
// valeurs par défaut habituelles (dimensions du brut, origine…).
inline QJsonObject blkForm()
{
    QJsonObject o;
    o["zApproche"]         = zApproche();
    o["zSautBride"]        = zSautBride();
    o["zSautBrideInc"]     = zSautBrideInc();
    o["zSautBrideMachine"] = zSautBrideMachine();
    o["zLiaison"]          = zLiaison();
    o["m25RetourOrigine"]  = m25RetourOrigine();
    const QJsonObject m = martyr();
    for (auto it = m.begin(); it != m.end(); ++it) o[it.key()] = it.value();
    return o;
}

} // namespace DefautsProgramme
