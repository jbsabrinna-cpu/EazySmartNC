#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  ExecutionPage — page Exécution
//
//  Gauche  : position (machine / pièce / reste), outil + F / S,
//            pupitre (départ cycle, arrêt avance, stop).
//  Centre  : programme en BLOCS EazyNC (fait / en cours / à venir,
//            opérations des blocs 3D) ou en G-CODE, avancement + temps.
//  Droite  : vue 3D en direct (matière usinée jusqu'à la ligne en cours).
//  Disposition réglable (Configuration → Disposition, voir disposition.h) :
//  ci-dessus la disposition d'origine ; on peut y poser des boutons VCP.
// ═══════════════════════════════════════════════════════════════
#include <QWidget>
#include <qnumeric.h>
#include <QVector>
#include <QElapsedTimer>
#include <QIcon>
#include <functional>
#include "gcodeengine.h"
#include "programmepage.h"
#include "disposition.h"

class QLabel;
class QPushButton;
class QListWidget;
class QShowEvent;
class QListView;
class QStringListModel;
class QFrame;
class QStackedWidget;
class QProgressBar;
class Sim3DWidget;
class GrilleElements;
class BoutonVcp;
class TexteElt;
class EditionPage;
class DroAxeElt;

class ExecutionPage : public QWidget, public HoteDisposition
{
    Q_OBJECT
public:
    Sim3DWidget *vue3D() const { return m_sim; }   // compte rendu des alertes machine
    QWidget *vue3d() const;   // vue 3D en direct (cadre « Aborder la position » dans son coin)
    explicit ExecutionPage(QWidget *parent = nullptr);

    // Chargement : depuis la page Programme (blocs connus) ou un .nc du gestionnaire
    void offerProgram(const QVector<BlockData> &blocks, const QVector<GCodeLine> &gcode, const QString &name);
    void loadRawFile(const QString &path);

    // Mises à jour (minuterie de la fenêtre principale)
    void updateDro(double wx, double wy, double wz, double mx, double my, double mz,
                   double dtgx, double dtgy, double dtgz);
    void updateSpindle(int rpm, int spindleOvr);
    void updateFeed(double feed_mmmin, int feedOvr);
    void updateTool(int tNum, int hNum, const QString &nom = QString(), double longueurH = qQNaN());
    void setOrigineRot(const QString &icone, const QString &texte);   // 29/12/2026 : icône 3D ROT + origine active
    void updateMessages(const QString &msg);
    void setCouleursMessage(const QString &fond, const QString &texte);   // 29/12/2026 : couleurs CNC12
    void setLigneCourante(int ligne, bool enCours);      // ligne du .nc exécutée (1 = première)
    const QVector<GCodeLine> &lignes() const { return m_lignes; }
    int  ligneCourante() const { return m_ligne; }

    QString currentNcPath() const { return m_ncPath; }
    // Reprise au point d'arrêt : ligne lue par CNC12 et positions affichées
    void positionsArret(double mach[3], double piece[3], double reste[3]) const {
        for (int a = 0; a < 3; ++a) { mach[a] = m_val[0][a]; piece[a] = m_val[1][a]; reste[a] = m_val[2][a]; }
    }
    // Bloc choisi d'un clic dans la liste (-1 = aucun) ; nom affiché
    int     blocChoisi() const { return m_choix; }
    QString nomBlocChoisi() const;
    // Programme partiel : le bloc choisi seul, ou de ce bloc jusqu'à la fin.
    // Mêmes trajectoires que le programme complet (découpé dedans), en-tête et
    // fin de programme remis, changement d'outil remis s'il avait été retiré.
    // Écrit à côté du .nc complet ; renvoie son chemin (vide + err sinon).
    QString fabriquerPartiel(bool seul, QString *err);
    void    setNcPath(const QString &p) { m_ncPath = p; m_perime.clear(); emit programmeChange(); }
    // Programme ouvert dans la page Programme mais G-code pas (re)généré :
    // on affiche son nom, on vide les lignes, et le garde-fou NE charge RIEN.
    void    attendreGeneration(const QString &ncPrevu, const QString &raison);
    void    setPerime(const QString &raison) { m_perime = raison; emit programmeChange(); }
    QString perime() const { return m_perime; }
    void    setInfoCnc12(const QString &txt);
    void    setAlerteCnc12(const QString &txt);         // bandeau rouge : CNC12 n'a pas ce programme           // « chargé dans CNC12 ✓ », erreur…

    // Touches du bas
    void basculerBlocsGcode();
    void basculerAgrandir3D();
    void montrerMessages();
    // Disposition réglée dans Configuration (relue après « Enregistrer »)
    void rechargerDisposition();
    void appliquerDisposition(const QVector<PlacementElt> &p) override;   // aussi pendant l'édition
    GrilleElements *grille() const override { return m_grille; }
    QWidget *hoteWidget() override { return this; }
    QString nomPageDisposition() const override { return "execution"; }
    void entrerEdition();                                // mode édition sur la vraie page
    bool enEdition() const { return m_edition != nullptr; }
    void majVoyantsVcp(const std::function<bool(int)> &voyant);   // voyants des boutons VCP posés
    void allerALigne(int ligne);                         // fait défiler le G-code
    void chercherLigne(int ligne);                       // passe en vue G-code sur cette ligne

signals:
    void requestOpenFile();
    void lignesChargees();                               // nouveau programme (vue 3D de la page Manuel)
    void programmeChange();                              // programme affiché changé -> garde-fou CNC12 tout de suite
    void cycleStartRequested();
    void feedHoldRequested();
    void cycleStopRequested();
    void resetRequested();
    void boutonVcp(int code, bool appui, bool jogAxe);                // bouton VCP de Centroid posé sur la page
    void macroVcp(const QString &macro);
    void editionTerminee(bool enregistre);

private:
    void construire();
    void majPositions();
    void chargerLignes(const QVector<GCodeLine> &lignes);   // G-code + 3D + découpage en blocs
    void majBlocs();
    void choisirVue(int v);                               // 0 blocs, 1 G-code

    // Position
    DroAxeElt *m_dro[3] = {nullptr, nullptr, nullptr};
    TexteElt *m_titrePos = nullptr;
    QPushButton *m_seg[3] = {nullptr, nullptr, nullptr};
    int m_modePos = 1;                                    // 0 machine, 1 pièce, 2 reste
    double m_val[3][3] = {};                              // [mode][axe]
    // Outil
    TexteElt *m_lblOutil = nullptr, *m_lblF = nullptr, *m_lblS = nullptr;
    QProgressBar *m_barS = nullptr;
    QProgressBar *m_barF = nullptr;
    int m_feedOvr = 100;
    // Programme
    QPushButton *m_bBlocs = nullptr, *m_bGcode = nullptr;
    TexteElt *m_lblProg = nullptr;
    QLabel *m_lblAlerteCnc = nullptr;
    QString m_perime;                                    // non vide : le .nc ne correspond pas au programme ouvert
    QStackedWidget *m_pile = nullptr;
    QListWidget *m_listeBlocs = nullptr;
    QListWidget *m_sommaire = nullptr;      // sommaire (chapitres, blocs, annotations) sous le pupitre
    QVector<int> m_sommaireEtat;            // état affiché par section (-1 = jamais dessiné)
    void remplirSommaire();
    QListView *m_listeGcode = nullptr;
    QStringListModel *m_modeleGcode = nullptr;
    struct Ligne { QFrame *f = nullptr; QLabel *st = nullptr; QProgressBar *pb = nullptr; int etat = -1; };
    QVector<Ligne> m_rangs;
    QVector<float> m_tCumul;                              // temps estimé cumulé (s) à chaque ligne
    QProgressBar *m_barProg = nullptr;
    TexteElt *m_lblPct = nullptr, *m_lblTemps = nullptr;
    // Vue 3D
    GrilleElements *m_grille = nullptr;
    QVector<BoutonVcp *> m_vcp;                           // boutons VCP de Centroid posés sur la page
    QStringList m_dynamiques;                             // éléments créés à la demande (étiquettes, cadres, VCP)
    QWidget *creerElement(const QString &id);
    EditionPage *m_edition = nullptr;
    Sim3DWidget *m_sim = nullptr;
    QPushButton *m_chMat = nullptr, *m_chOutil = nullptr, *m_chParc = nullptr;
    TexteElt *m_lblMsg = nullptr;
    QLabel *m_lblPrep = nullptr;
    bool m_simCharge = false;                             // vue 3D construite pour ce programme
    void construire3D();
protected:
    void showEvent(QShowEvent *e) override;
private:

    struct Section { QString nom, detail; QIcon icone; int debut = 0, fin = 0; bool ebauche = false, op = false, titre = false; QString note; int num = 0; };
    QVector<Section> m_sections;                          // blocs (et opérations 3D) avec leurs lignes
    QVector<BlockData> m_blocks;
    QVector<GCodeLine> m_lignes;
    QString m_ncPath, m_nomProg, m_infoCnc;
    QStringList m_messages;
    int  m_ligne = 0;
    bool m_enCours = false;
    QElapsedTimer m_chrono, m_dernier3D;
    QElapsedTimer m_suivi, m_suiviOk;      // matière qui suit la position réelle de la fraise
    qint64 m_tempsAvant = 0;                              // temps cumulé des périodes précédentes
    int    m_choix = -1;                                  // section choisie (exécuter ce bloc / à partir de)
};
