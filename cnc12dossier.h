#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Dossier de CNC12 : C:\cncm (fraisage), C:\cncr (Router), C:\cnct (tour)
//  28/12/2026 : avant, EazyNC écrivait C:/cncm en dur partout. Sur CNC12
//  Router (C:\cncr, cncr.exe, cncrcfg.xml) ni la liaison ni le VCP ne
//  marchaient. Tout passe maintenant par ce module.
//
//  Ordre de choix du dossier :
//    1. celui choisi par l'utilisateur (Configuration > Liaison), s'il
//       contient bien un CNC12 ;
//    2. le CNC12 qui tourne (cncm.exe / cncr.exe / cnct.exe) ;
//    3. le premier dossier qui existe parmi C:\cncm, C:\cncr, C:\cnct ;
//    4. C:\cncm par défaut (PC sans CNC12 : rien ne sera trouvé).
//  Le préfixe (cncm, cncr, cnct) est déduit du programme présent dans le
//  dossier ; il donne les noms des fichiers (cncmcfg.xml, cncm.prm.xml…).
// ═══════════════════════════════════════════════════════════════
#include <QString>
#include <QStringList>

namespace Cnc12 {

enum class Version { Inconnue, Fraisage, Router, Tour };

QString dossier();             // "C:/cncm" (barres /, sans / final)
QString dossierNatif();        // "C:\cncm" pour les messages
QString chemin(const QString &relatif);   // dossier() + "/" + relatif
QString prefixe();             // "cncm", "cncr" ou "cnct"
QString nomExe();              // "cncm.exe"…
QString exe();                 // chemin complet du programme CNC12
QString fichierCfg();          // chemin de cncmcfg.xml / cncrcfg.xml…
QString fichierPrm();          // chemin de cncm.prm.xml / cncr.prm.xml…
Version version();
bool estRouter();
bool estFraisage();
bool present();                // le programme CNC12 existe dans le dossier
QString nomVersion();          // "CNC12 fraisage", "CNC12 Router"…

// Réglage de l'utilisateur ("" = automatique)
QString dossierChoisi();
void definirDossier(const QString &d);   // pris au prochain démarrage
// Préfixe du CNC12 contenu dans un dossier ("" si aucun)
QString prefixeDe(const QString &d);
// Le nom de programme est-il celui d'un CNC12 (cncm.exe, cncr.exe, cnct.exe) ?
bool estExeCnc12(const QString &nomFichier);

} // namespace Cnc12
