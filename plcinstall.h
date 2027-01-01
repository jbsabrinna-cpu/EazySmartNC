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
#include <QTimer>

class QStackedWidget;
class QPlainTextEdit;
class QPushButton;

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
    // 30/12/2026 (Jb) : vitesses du jog CONTINU (touche tenue) voulues par
    // l'utilisateur pour x1 / x10 / x100 (i = 0, 1, 2), en mm/min ; 0 = valeur
    // prise dans la config CNC12. Le pas du jog pas à pas et de la manivelle
    // reste celui du Wizard (paramètre 40).
    static double jogContinu(int i);
    static void   setJogContinu(int i, double mmMin);
    static int    versionJog();    // change à chaque réglage (renvoi au PLC)

    static QString dossierPlc();   // dossier « plc » (installeur), vide si absent
    static bool cnc12Present();    // C:\cncm avec mpucomp.exe et acorn_mill_plc.src
    static bool plcEazyInstalle(); // plc.map de CNC12 contient le bloc EazyNC avec le Départ protégé
    static bool plcCompletAncien(); // PLC complet d'avant le 30/12/2026 (sans le pas du paramètre 40)
    static bool plcRotInstalle();  // PLC complet : en plus, le jog par le PLC et la manivelle 3D ROT
    static bool obligatoire();     // CNC12 fraisage / Router sans le PLC EazySmartNC à jour

    // 28/12/2026 : report d'origine de la machine, demandé avant tout (sauvegarde
    // dans « Sauvegarde machine » à côté d'EazySmartNC, avec une copie des fichiers
    // de CNC12). Sans report : EazySmartNC seulement hors ligne.
    static bool reportFourni();
    // Fraisage ou Router : demandé seulement si les deux sont installés (false = Hors ligne / Quitter)
    static bool choisirCnc12(bool *horsLigne);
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

// Assistant pas à pas : préparation, fermer CNC12, installation, couper la
// carte 30 s, la rallumer, terminé (28/12/2026)
class PlcAssistant : public QDialog
{
    Q_OBJECT
public:
    // demarrage = premier lancement (EazySmartNC continue ensuite) ; sinon Configuration (il se ferme)
    PlcAssistant(bool complet, bool demarrage, QWidget *parent = nullptr);
    bool reussi() const { return m_reussi; }
private:
    void allerA(int i);
    void majBoutons();
    void installerPlc();
    void journal(const QString &t);
    bool m_complet;
    bool m_reussi = false, m_enCours = false;
    int m_reste = 0;
    QLabel *m_titre, *m_etatCnc = nullptr, *m_etatInst = nullptr, *m_compte = nullptr;
    QStackedWidget *m_pages;
    QPlainTextEdit *m_journal = nullptr;
    QPushButton *m_bSuivant, *m_bAnnuler, *m_bCoupee = nullptr;
    QCheckBox *m_cbForcer = nullptr;
    QTimer m_minuteur, m_veille;
};
