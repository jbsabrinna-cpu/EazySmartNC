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
    return o;
}

} // namespace DefautsProgramme
