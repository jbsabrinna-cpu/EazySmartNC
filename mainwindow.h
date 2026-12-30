#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QVector>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QHash>
#include <QStringList>
#include <functional>
#include <QPair>
#include <QDateTime>
#include <QElapsedTimer>
class PageModulable;
class QPushButton;
class QFrame;
#include "centroidbridgewrapper.h"
#include "centroidstatewrapper.h"
#include "vcpcontroller.h"
#include "uniteditor.h"
#include "programmepage.h"     // BlockData
#include "gcodeengine.h"       // GCodeLine
#include "simulationpage.h"    // SimulationPage
#include "filebrowserpage.h"

QT_BEGIN_NAMESPACE
class ZoneImd;
class MdiEditor;
class Sim3DWidget;
class QToolButton;
class QPushButton;
namespace Ui { class EazyNC_MainWindow; }
QT_END_NAMESPACE

class ExecutionPage;
class StockAlphaSoftkey;
class ConfigPage;
class QToolButton;

class MpgTourne;
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    SimulationPage *simPage() const { return m_simPage; }

private slots:
    void updateDisplay();
    void switchPage(int index);
    void enterSelectionMode();
    void exitSelectionMode();
    void onGCodeReady(const QVector<BlockData> &blocks,
                      const QVector<GCodeLine> &gcode,
                      const QString &name);
    void onUnitEditorSoftkeyContext(UnitEditor::SoftkeyContext ctx,
                                    QStringList labels,
                                    int activeIndex,
                                    QString activeValue);

protected:
    void closeEvent(QCloseEvent *e) override;

private:
    // Methode ordinaire (pas un slot — std::function incompatible avec MOC)
    void openToolTableDialog(bool byName,
                             std::function<void(const ToolData&)> callback);

    Ui::EazyNC_MainWindow *ui;

    VcpController         *vcp    = nullptr;
    CentroidBridgeWrapper *bridge = nullptr;
    CentroidStateWrapper   state;

    QTimer *timer = nullptr;

    // Pages injectees en C++
    ProgrammePage   *m_programmePage   = nullptr;
    ExecutionPage   *m_executionPage   = nullptr;
    SimulationPage  *m_simPage         = nullptr;
    FileBrowserPage *m_fileBrowserPage = nullptr;

    // Page softkeys contextuelle (UnitEditor)
    QWidget     *m_ctxSoftkeyPage      = nullptr;
    QHBoxLayout *m_ctxSoftkeyLayout    = nullptr;
    int          m_ctxSoftkeyPageIndex = -1;

    // Etat courant
    int  m_currentPage    = 0;
    void reglagesMachine();      // table + palpeur d'outil (vues 3D)
    int  m_simSkPage      = 0;     // page softkeys Simulation (0 ou 1)
    bool m_simStockOpaque = false; // etat brut plein/transparent
    bool m_cncPerdu = false;       // connexion CNC12 perdue en cours de route
    StockAlphaSoftkey *m_skStockAlpha = nullptr; // softkey custom −/+ opacite brut
    // m_stockTransparent supprimé — mode plein unique
    int  m_previousPage   = 0;
    int  m_progSkPage     = 0;     // 0=insertion 1=edition 2=selection
    int  m_selReturnPage  = 0;     // barre a retrouver en quittant la selection
    void showProgPage(int subPage);

    // Navigation hierarchique des cycles
    void setupProgSoftkeys();
    void showCycleNav(int pageIdx);

    // Pages dynamiques cycle navigation
    QVector<int> m_navHistory;     // pile de navigation pour le <

    // Indices des pages dans softkeyStack
    int m_skIdx_main      = -1;
    int m_skIdx_familles  = -1;
    int m_skIdx_percage   = -1;
    int m_skIdx_filetage   = -1;
    int m_skIdx_poches    = -1;
    int m_skIdx_contour   = -1;
    int m_skIdx_3d        = -1;   // famille Usinage 3D
    int m_skIdx_surfacage = -1;
    int m_skIdx_transfo   = -1;

    bool modeInc   = false;
    bool modeRapid = false;
    bool modeMan   = false;
    bool modeMPG   = false;
    int  jogStep   = 1;

    // ── Page Mode manuel (mise en page refaite en C++) ──────
    void construirePageManuel();
    void construirePageMdi();                  // MDI : même thème que le Mode manuel
    void rechargerDispositions();              // Exécution, Manuel, MDI
    bool commandeEnCours();                    // CNC12 exécute une commande (MDI, origines, POM), pas un programme
    void alerte(const QString &texte);         // bandeau rouge en gros (et dans les messages)
    QPushButton *m_bandeauAlerte = nullptr;
    QTimer *m_minuteurAlerte = nullptr;
    QString m_jobNiveau0;                      // fichier exécuté par CNC12 au niveau 0
    int m_pageJob = 3;                         // page d'où la commande en cours est partie
    // Reprise au point d'arrêt (« Aborder à nouveau le contour » de la TNC)
    // 0 = rien ; 2 = programme arrêté par Dégagement manuel, en attente d'« Aborder la position »
    int m_repriseEtat = 0;
    QString m_repriseTexte, m_repriseSource, m_repriseResume;
    int m_repriseLigne = 0;
    // 28/12/2026 : choix de la pause / reprise dans une barre de softkeys (comme la TNC)
    QWidget *m_skReprise = nullptr;
    QToolButton *m_skStopInterne = nullptr, *m_skDegagement = nullptr, *m_skAborder = nullptr, *m_skAbandon = nullptr;
    // 29/12/2026 (Jb) : reprise par CNC12 (TOOL CHECK puis « Reprendre le cycle »)
    QToolButton *m_skContinuer = nullptr, *m_skReprendre = nullptr;
    bool m_repriseCnc = false;          // TOOL CHECK fait : CNC12 attend Départ pour reprendre
    int m_repriseCncAppuis = 0;         // 1er Départ : CNC12 cherche la ligne ; 2e : il revient et repart
    int m_repriseCncLigne = 0;          // ligne notée par CNC12 (cncm.job.xml)
    double m_repriseCncCible[3] = {0, 0, 0};
    bool m_repriseCncCibleOk = false, m_repriseCncApprox = false;
    qint64 m_repriseCncJobMtime = 0;
    void degagementCnc12(bool envoyer = true);
    bool validerQuestionM2xx(const char *source);   // question CNC12 ouverte : Départ = Continuer / Valider   // false : TOOL CHECK déjà fait ailleurs
    qint64 m_abandonT = 0;
    qint64 m_repriseCncRetourT = 0;     // 2e Départ envoyé : CNC12 revient au point (cadre affiché)
    qint64 m_repriseCncArriveT = 0;     // point atteint pendant ce retour              // programme interrompu (NO_JOB_RUNNING) : TOOL CHECK ?
    void reprendreCycleCnc();
    void lireRepriseCnc();
    int m_skIdxReprise = -1;
    bool m_skRepriseVoulue = false;
    qint64 m_aborderArretDepuis = 0;           // cadre Aborder : programme « pas en cours » depuis (ms)
    QLabel *m_aborderBroche = nullptr;         // cadre Aborder : broche (sens, S demandé, S réel)
    double m_aborderS = 0.0;
    int m_aborderSens = 0;                     // 3 = M3, 4 = M4, 0 = arrêtée
    QPoint placeCadreLibre(const QSize &taille);
    // 28/12/2026 : abordage axe par axe (softkeys X / Y / Z ou Départ cycle = ordre inverse du dégagement)
    double m_arretMachine[3] = {0, 0, 0};      // position machine au Dégagement manuel
    QVector<int> m_ordreDepart;                // ordre dans lequel les axes ont quitté le point d'arrêt
    int m_axeChoisi = -1;                      // axe choisi par softkey (-1 = ordre auto)
    int m_axeEnCours = -1;                     // axe envoyé (déplacement MDI)
    bool m_axeParti = false;                   // la commande de cet axe a démarré dans CNC12
    qint64 m_axeEnvoiT = 0;
    bool m_abordAuto = false;                  // Départ cycle sans axe choisi : les axes s'enchaînent
    qint64 m_brocheAbordT = 0;                 // broche relancée pendant l'abordage (ms)
    bool m_aborderPouces = false;
    bool m_aborderFini = false;                // position abordée, programme de reprise chargé
    qint64 m_brocheRelaisT = 0;   // départ du programme de reprise : broche MDI gardée jusqu'au M3
    QLabel *m_aborderLignes[4] = {nullptr, nullptr, nullptr, nullptr};
    QToolButton *m_skAxe[3] = {nullptr, nullptr, nullptr};
    void preparerCadreAborder();
    QVector<int> ordreAbordage() const;
    bool axeAborde(int k, const double piece[3]) const;
    void aborderAxe();
    void finaliserAbordage();
    // Cadre « Aborder la position » : les axes à aborder disparaissent un par un
    struct AxeAborder { QString nom; double cible; int type; QLabel *lbl; qint64 valide = 0; };   // type 0 = machine X, 1 = machine Y, 2 = pièce Z, 3 = Z haut machine
    QString texteAxeAborder(const AxeAborder &ax, const double mach[3], const double piece[3], bool courant) const;
    QFrame *m_cadreAborder = nullptr;
    QLabel *m_aborderTitre = nullptr;
    QLabel *m_aborderEtat = nullptr;
    QVector<AxeAborder> m_aborderAxes;
    double m_aborderCible[3] = {0, 0, 0}, m_aborderCibleMachine[3] = {0, 0, 0};
    // 27/12/2026 : suivi de la reprise dans le journal (point d'arrêt, abordage,
    // passage de l'outil au point d'arrêt pendant la reprise)
    double m_repriseArret[3] = {0, 0, 0};
    QTimer *m_suiviReprise = nullptr;
    void suivreReprise();
    bool m_aborderSansZ = false;
    int  m_aborderEtape = -1;                  // -1 : cadre fermé ; 0..n : axes ; n : position abordée
    bool m_aborderParti = false;               // le programme de reprise a démarré
    void majCadreAborder();
    void majReprise();
    void degagementManuel();
    void aborderPosition();
    static bool estFichierReprise(const QString &chemin);
    static QString programmeOrigine(const QString &reprise);
    bool repriseInterdite();             // programme de reprise périmé chargé dans CNC12
    void retourProgrammeOrigine(const QString &raison);
    bool repriseBloqueDepart();                // Départ cycle refusé pendant le dégagement
    // Stop (Cycle Cancel, le nôtre ou celui de Centroid posé sur nos pages) pendant
    // un programme : pause + broche arrêtée, puis STOP INTERNE ou DÉGAGEMENT MANUEL
    bool m_stopPause = false, m_brocheAvantStop = false;
    bool m_brocheVue = false;
    bool m_aborderVuAuPoint = false;           // abordage : outil passé au-dessus du point d'arrêt (X / Y)
    bool m_arretExtAvant = false;              // MEM1016 au tour d'avant (front montant seulement)                  // broche en marche avant la dernière pause (programme)
    void arretExterne();                       // Stop de la manivelle / clavier changé en pause par le PLC
    bool m_departAttente = false;              // Départ demandé, on attend la broche
    qint64 m_stopT = 0;
    // Feu vert du Départ cycle donné au PLC (SV_SKINNING_DATA_W_13 / 14 / 15) :
    // le Départ appartient à la page en cours d'EazySmartNC
    int m_vie = 0, m_feuVertEcrit = -1;
    qint64 m_passeDroit = 0;                   // Départ envoyé par EazySmartNC : autorisé jusqu'à cette heure
    bool m_refusVu = false;
    qint64 m_brocheOffDepuis = 0;              // broche MDI gardée mais éteinte depuis…
    int m_brocheSeqVu = 0;                     // dernier M3 / M4 vu (demande neuve -> coupure d'un tour au PLC)
    void majFeuVert();                        // heure du stop (le voyant Feed Hold met un peu de temps)
    void arretProgramme();
    bool departApresStop();                    // Départ cycle après notre stop : broche d'abord
    void placerPupitre(bool mdi);              // le pupitre suit la page Manuel / MDI
    void ajouterMessageCnc(const QString &msg);
    void majCouleursPupitre(bool forcer = false);
    QLabel      *m_lblMsgDernier = nullptr;
    // Mode manuel : broche et avance en grand, avec la barre du pourcentage
    QLabel       *m_grosS = nullptr, *m_grosF = nullptr, *m_pctS = nullptr, *m_pctF = nullptr;
    QProgressBar *m_barS = nullptr, *m_barF = nullptr;
    QLabel       *m_grosS2 = nullptr, *m_grosF2 = nullptr, *m_pctS2 = nullptr, *m_pctF2 = nullptr;   // page MDI
    QProgressBar *m_barS2 = nullptr, *m_barF2 = nullptr;
    void majGrosBrocheAvance();    // dernier message CNC12 (bandeau)
    QStringList  m_histMsg;                    // historique « hh:mm:ss  texte »
    QString      m_dernierMsg;
    QString      m_demande;                    // bouton demandé : "reset", "start", "hold" ou vide
    int          m_sensBroche = 0;             // 3 = M3, 4 = M4, 0 = arrêt (dernier clic)
    QHash<QWidget*, QString> m_styleBtn;       // dernier style posé (évite de reposer à chaque tic)
    ZoneImd *m_zoneImd = nullptr;
    // DRO rapides (~40 lectures/s) + vue 3D de la page Manuel
    QTimer      *m_droTimer = nullptr;
    Sim3DWidget *m_simManuel = nullptr;
    bool         m_vueManuelAJour = false;
    double       m_dtg[3] = {0, 0, 0};
    int          m_axeOrigine = -1;          // bouton d'axe en orange (origine en cours)
    void refreshDroRapide();
    void chargerVueManuel();
    void majBoutonsAxes();
    void appliquerTheme();              // mode clair / sombre (theme.h)
    double m_dureeAffMoy = 0, m_dureeAffMax = 0;   // durée de updateDisplay (ms)
    bool   m_msgParEvenements = false;           // CNC12 envoie ses messages (plus besoin de les relire)
    QToolButton *m_btnTheme = nullptr;
    // Page Configuration (bouton en haut des pages)
    ConfigPage *m_configPage = nullptr;
    QToolButton *m_btnConfig = nullptr;
    int m_idxConfig = -1, m_skIdxConfig = -1;
    void ouvrirConfiguration(int rubrique = -1);        // IMD caché + origines (centre bas)

    // Setup
    void setupNavigation();
    void showSaveOverlay();
    void setupVcp();
    void setupMdi();
    void setupDroButtons();
    void setupSoftkeys();
    void sendCommand(const QString &cmd);

    // ── Bouton Configuration (softkey mode manuel) ────────
    QToolButton *m_configButton = nullptr;
    QFrame      *m_cadrePom = nullptr;         // « points de référence machine perdus »
    bool         m_cadrePomFerme = false;
    bool         m_cncEnStop = false;          // CNC12 en arrêt (SV_STOP) : RESET à faire
    bool         m_pomRequise = false;         // CNC12 éteint / non référencé : POM à faire
    bool         m_pomLancee = false, m_pomVueEnCours = false, m_pomVuNonFaites = false;      // « Plus tard » : plus affiché jusqu'aux prochaines POM
    void majCadrePom(bool pomFaites);
    void majBoutonsCadrePom();
    QWidget     *m_colVcp = nullptr;           // (ancien) pupitre en colonne
    PageModulable *m_pageManuel = nullptr;     // pages Mode manuel / MDI en éléments (Configuration → Disposition)
    PageModulable *m_pageMdi = nullptr;
    QHash<QString, QWidget *> m_pupitre;       // éléments du pupitre, partagés Manuel / MDI
    QStringList m_pupitreIds;
    QBoxLayout  *m_racineManuel = nullptr;
    QBoxLayout  *m_racineMdi = nullptr;
    QPushButton *m_btnPom = nullptr;           // POM (= RESET HOME CNC12)
    // Boutons doubles du pupitre : la moitié du mode actif est allumée
    QPushButton *m_btnInc = nullptr, *m_btnCont = nullptr;      // INC | CONT
    QPushButton *m_btnLent = nullptr, *m_btnRapide = nullptr;   // (plus utilisés)
    QWidget *m_btnLentRapide = nullptr;   // carré coupé en diagonale : tortue / lièvre, au centre de la croix
    QWidget *m_dlgM2xx = nullptr;              // fenêtre des messages M200/M224... de CNC12
    QPushButton *m_dlgM2xxOk = nullptr;        // son bouton Continuer / Valider (Départ de la manivelle = clic)
    void afficherQuestionM2xx(int codeM, const QString &texte, bool attend);
    void fermerQuestionM2xx();
    QToolButton *m_skGenerer = nullptr;        // softkey « Générer G-code »
    void chargerDansCnc12(const QString &path, std::function<void(bool)> fini);
    void verifierProgrammeCnc12();              // garde-fou : CNC12 doit avoir le programme affiché
    static bool memeProgramme(const QString &nc, const QString &enc);   // .nc d'une page = ce .enc ?
    QElapsedTimer m_gardeEssai;                 // dernier essai de chargement du garde-fou
    QString       m_gardeCible;
    QPair<QString, QDateTime> m_dernierEnvoi;   // dernier .nc chargé dans CNC12 (chemin, date)
    int  m_ticsAffichage = 0;
    void setupConfigButton();

    // Reapplique les textes traduits (effet immediat changement langue)
    void retranslateUi();

    // Navigation
    void updateTabStyles(int activeIndex);

    QLabel *m_saveOverlay = nullptr;
    QLabel *m_lblOrigineActive = nullptr;   // « G55 · Bride plaque » au-dessus du DRO
    void majOrigineActive();
    // Jog X/Y qui suit la rotation de base (3D ROT, Mode Manuel actif)
    bool jogTourne(int axe, int signe);         // true = pris en charge (pas de jog CNC12)
    void jogAxe(int axe, int signe, bool presse);
    // Jog tourné par le PLC (MPG piloté par le PLC, bloc EazyNC du PLC)
    bool plcRotActif();
    void limitesDynamiquesPlc();
    void avertirPlcModifie();
    bool m_rejeuMsgLog = false;              // messages relus de msg_log.txt (historique)
    bool m_plcRotDemande = false;            // EazyNC a demandé le mode tourné au PLC
    void jogPlc(int axe, int signe, bool presse);
    void ticJogPlc();
    double m_plcJogCrans[3] = { 0, 0, 0 };   // crans cumulés envoyés (FW4/5/6)
    QTimer *m_plcJogTimer = nullptr;
    int    m_plcJogAxe = -1, m_plcJogSigne = 0;
    double m_plcJogU[3] = { 0, 0, 0 }, m_plcJogDep[3] = { 0, 0, 0 };
    double m_plcJogEnvoye = 0.0, m_plcJogMax = 0.0, m_plcJogV = 0.0, m_plcJogBase = 0.0, m_plcJogMmCran = 0.001;
    QElapsedTimer m_plcJogT;
    bool m_jogParVcp[3][2] = {};               // décision prise à l'appui, gardée pour le relâché
    bool m_jogContinu = false;                 // jog tourné continu en cours (arrêt au relâché)
    void arreterJogContinu();
    QElapsedTimer m_jogEnvoi;                  // envoi du dernier jog continu
    bool m_jogDemarre = false;                 // CNC12 a commencé à exécuter (événement)
    bool m_jogRelacheAvantEnvoi = false;       // relâché pendant la préparation du jog
    int    m_cacheWcs = 0;                     // origine active (relue chaque seconde)
    double m_cacheAngle = 0.0;                 // son angle CSR
    int  m_skIdxPalpage = -1;       // softkeys du palpage dans softkeyStack
    MdiEditor *m_mdi = nullptr;     // programme MDI façon $MDI de la TNC
    // M3 / M4 : broche en AUTO confirmée (#61058) avant d'envoyer `suite`
    int  etatBrocheAuto() const;
    void avecBrocheAuto(const QString &cmd, std::function<void()> suite);
    void verifBrocheAuto(const QString &cmd, std::function<void()> suite, int essai);
    int  m_skIdxMdi = -1;           // ses softkeys dans softkeyStack
    bool m_palpageVisible = false;
    MpgTourne *m_mpgTourne = nullptr;   // manivelle tournée (3D ROT)
    bool m_mpgVerifie = false;
    bool m_cnc12LanceParEazy = false;   // 30/12/2026 : CNC12 démarré par EazySmartNC (il gère lui-même MpgClient)
    void ouvrirOrigines();

    // Rafraichissements
    void refreshIncCont();
    void refreshLentRapide();
    void refreshManAuto();
    void refreshJogSteps();
    void refreshWorkDro();
    void refreshMachineDro();
    void refreshDTG();
    void refreshTool();
    void refreshFeedrate();
    void refreshFeedOverride();
    void refreshSpindle();
    void refreshMessages();
};

#endif // MAINWINDOW_H
