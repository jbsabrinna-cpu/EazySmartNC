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
// ─────────────────────────────────────────────────────────────────────
#include <QDialog>

class QCheckBox;
class QLabel;

class PlcInstall : public QDialog
{
    Q_OBJECT
public:
    explicit PlcInstall(bool premierLancement, QWidget *parent = nullptr);

    // Fonctions choisies (lues souvent : gardées en mémoire)
    static bool jogPlc();          // jog, x1/x10/x100, manivelle tournée 3D ROT
    static bool feuVert();         // Départ cycle réservé à la page Exécution
    static bool stopManivelle();   // Stop hors EazySmartNC pendant un programme : pause + choix
    static bool brocheMdi();       // broche gardée après une ligne MDI (M3 / M4)

    static QString dossierPlc();   // dossier « plc » (installeur), vide si absent
    static bool cnc12Present();    // C:\cncm avec mpucomp.exe et acorn_mill_plc.src
    static bool plcEazyInstalle(); // plc.map de CNC12 contient le bloc EazyNC
    static bool aProposer();       // premier lancement : la fenêtre doit s'ouvrir

    bool aLanceInstalleur() const { return m_lance; }

private:
    void enregistrer();
    void installer();
    QCheckBox *m_cbJog, *m_cbFeu, *m_cbStop, *m_cbBroche, *m_cbPlusDemander = nullptr;
    QLabel *m_etat;
    bool m_lance = false;
};
