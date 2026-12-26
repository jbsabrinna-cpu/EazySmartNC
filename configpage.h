// configpage.h
// ─────────────────────────────────────────────────────────────────
//  Page Configuration (bouton « Configuration » en haut des pages).
//  Menu à gauche, une rubrique par réglage :
//    Machine, Langue, Affichage, Liaison CNC12, Unités, Dossiers,
//    Programmes, Disposition (éditeur de la page Exécution).
//  Les softkeys du bas changent selon la rubrique (barre fournie par
//  softkeyBar(), rangée dans le softkeyStack de la fenêtre).
// ─────────────────────────────────────────────────────────────────
#pragma once

#include <QWidget>
#include <QVector>
#include <functional>
#include "machinemodel.h"

class QStackedWidget;
class QToolButton;
class QListWidget;
class QLabel;
class QDoubleSpinBox;
class QComboBox;
class QRadioButton;
class QCheckBox;
class QTabWidget;
class Sim3DWidget;

class ConfigPage : public QWidget
{
    Q_OBJECT
public:
    enum Rubrique { RMachine = 0, RLangue, RAffichage, RCnc12, RUnites, RDossiers, RProgrammes, RDisposition, NbRubriques };

    explicit ConfigPage(QWidget *parent = nullptr);

    QWidget *softkeyBar() const { return m_skBar; }
    Sim3DWidget *apercu() const { return m_apercu; }
    void ouvrir(Rubrique r);
    void appliquerTheme();
    void majInfos();                 // CNC12, dossiers, courses (à l'affichage de la page)

    // Fournis par la fenêtre principale
    std::function<bool(double &x, double &y, double &z)> positionMachine;   // false si inconnue
    std::function<QString()> infoCnc12;
    std::function<QString()> dossierProgrammes;
    std::function<QString()> fichierOutils;

protected:
    void hideEvent(QHideEvent *e) override;

signals:
    void machineChangee();           // machine active rechargée : redessiner les vues 3D
    void themeDemande(bool sombre);
    void dispositionChangee();       // disposition changée : la page Exécution se relit
    void modifierPage(const QString &page);   // ouvrir la page (execution, manuel, mdi) en mode édition
    void ouvrirMonVcp();             // atelier Mon VCP

private:
    // Aperçu 3D qui suit le formulaire avant « Enregistrer » (machine active, modèle simple)
    void majApercuDirect();
    void annulerApercuDirect();
    bool m_apercuModifie = false;
    bool m_chargementFormulaire = false;
    QWidget *construireMachine();
    QWidget *construireLangue();
    QWidget *construireAffichage();
    QWidget *construireCnc12();
    QWidget *construireUnites();
    QWidget *construireDossiers();
    QWidget *construireProgrammes();
    QWidget *construireDisposition();
    QLabel *m_lblDisp = nullptr;
    QComboBox *m_cbPageDisp = nullptr;
    QString pageDisp() const;
    void majDisposition();
    QWidget *titre(const QString &t, const QString &sousTitre = QString());
    void majSoftkeys();
    void setSk(int k, const QString &texte, std::function<void()> f);

    // Machine
    void remplirListe(const QString &selection = QString());
    void chargerFormulaire(const QString &nom);
    void lireFormulaire(MachineConfig &c) const;
    void enregistrerMachine();
    void nouvelleMachine();
    void dupliquerMachine();
    void renommerMachine();
    void rendreActive();
    void calerCentre();
    void ouvrirDossierMachine();
    void appliquerMachineActive();   // recharge le modèle + table / palpeur de MachineGeo
    QString nomSelection() const;
    QString dossierDe(const QString &nom) const { return MachineModel::racine() + "/" + nom; }

    Rubrique m_rub = RMachine;
    QVector<QToolButton*> m_menu;
    QStackedWidget *m_pages = nullptr;
    QWidget *m_skBar = nullptr;
    QVector<QToolButton*> m_sk;
    QVector<std::function<void()>> m_skFn;

    // Machine
    QListWidget *m_liste = nullptr;
    QTabWidget  *m_onglets = nullptr;
    QLabel *m_lblNom = nullptr, *m_lblSource = nullptr, *m_lblCourses = nullptr, *m_lblCalage = nullptr;
    QRadioButton *m_rbType[3] = {nullptr, nullptr, nullptr};
    QComboBox *m_cbMatiere = nullptr;
    QDoubleSpinBox *m_sL = nullptr, *m_sW = nullptr, *m_sEp = nullptr, *m_sTrouD = nullptr, *m_sPas = nullptr, *m_sDepart = nullptr;
    QDoubleSpinBox *m_sRainuresL = nullptr, *m_sUtileW = nullptr;
    QDoubleSpinBox *m_sNez = nullptr, *m_sBroche = nullptr, *m_sPalpD = nullptr, *m_sPalpH = nullptr;
    QDoubleSpinBox *m_sPalpX = nullptr, *m_sPalpY = nullptr;
    QCheckBox *m_cbPalp = nullptr;
    Sim3DWidget *m_apercu = nullptr;
    MachineConfig m_cfg;             // machine affichée dans le formulaire
    QString m_nomCfg;

    // Langue / affichage / infos
    QComboBox *m_cbLangue = nullptr;
    QLabel *m_lblLangue = nullptr;
    QRadioButton *m_rbClair = nullptr, *m_rbSombre = nullptr;
    QLabel *m_lblCnc12 = nullptr, *m_lblDossiers = nullptr;
};
