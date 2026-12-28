#pragma once
// ─────────────────────────────────────────────────────────────────────
//  PLC EazySmartNC (26/12/2026) : proposé au premier lancement, et dans
//  Configuration > CNC12. On coche les fonctions voulues, puis on installe
//  le PLC (installeur du dossier « plc » de la version : sauvegarde du PLC
//  en place, câblage du Wizard gardé, compilation, coupure de la carte).
//
//  Le PLC EazyNC contient toutes les fonctions, mais chacune dort tant
//  qu'EazySmartNC ne la demande pas : les cases décochées, EazySmartNC
//  n'envoie rien et CNC12 garde son fonctionnement d'origine.
//
//  28/12/2026 : PLC OBLIGATOIRE pour piloter la machine. Avec le PLC
//  d'origine, un Départ cycle de la manivelle, du pupitre ou du VCP de
//  CNC12 lance le programme chargé dans CNC12, même sur la page MDI
//  (vu sur la machine de Jb : changement d'outil d'OP1 parti de la page
//  MDI). Sans le PLC EazySmartNC à jour : Installer, Hors ligne ou Quitter.
//  « Départ cycle protégé » est toujours en marche (case grisée).
//  Deux PLC : « sécurité » (Départ protégé, broche MDI, Stop ; installé au
//  démarrage) et « complet » (+ jog par le PLC et manivelle 3D ROT ; au
//  choix dans Configuration). Sans EazySmartNC (plus de battement depuis
//  2 s), les deux se comportent comme le PLC d'origine de CNC12.
// ─────────────────────────────────────────────────────────────────────
#include <QDialog>

class QCheckBox;
class QLabel;

class PlcInstall : public QDialog
{
    Q_OBJECT
public:
    // obligatoire = démarrage sans le PLC à jour : boutons Quitter / Hors ligne / Installer
    explicit PlcInstall(bool obligatoire, QWidget *parent = nullptr);
    enum Choix { Quitter, HorsLigne, Installe, Garde };
    Choix choix() const { return m_choix; }

    // Fonctions choisies (lues souvent : gardées en mémoire)
    static bool jogPlc();          // jog, x1/x10/x100, manivelle tournée 3D ROT
    static bool feuVert();         // Départ cycle réservé à la page Exécution (toujours vrai)
    static bool stopManivelle();   // Stop hors EazySmartNC pendant un programme : pause + choix
    static bool brocheMdi();       // broche gardée après une ligne MDI (M3 / M4)

    static QString dossierPlc();   // dossier « plc » (installeur), vide si absent
    static bool cnc12Present();    // C:\cncm avec mpucomp.exe et acorn_mill_plc.src
    static bool plcEazyInstalle(); // plc.map de CNC12 contient le bloc EazyNC avec le Départ protégé
    static bool plcRotInstalle();  // PLC complet : en plus, le jog par le PLC et la manivelle 3D ROT
    static bool obligatoire();     // CNC12 fraisage / Router sans le PLC EazySmartNC à jour

    // 28/12/2026 : report d'origine de la machine, demandé avant tout (sauvegarde
    // dans « Sauvegarde machine » à côté d'EazySmartNC, avec une copie des fichiers
    // de CNC12). Sans report : EazySmartNC seulement hors ligne.
    static bool reportFourni();
    static QString dossierSauvegarde();
    // Fenêtre « report d'origine » : true = report donné et sauvegardé,
    // false = Hors ligne (*horsLigne = true) ou Quitter (*horsLigne = false)
    static bool demanderReport(bool *horsLigne);
    static bool sauvegarderReport(const QString &zip, QString *erreur);

    bool aLanceInstalleur() const { return m_lance; }

private:
    void enregistrer();
    void installer();
    QCheckBox *m_cbJog, *m_cbFeu, *m_cbStop, *m_cbBroche;
    QLabel *m_etat;
    bool m_lance = false;
    bool m_obligatoire = false;
    Choix m_choix = Quitter;
};
