#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Atelier « Mon VCP » (Configuration → Disposition, 26/12/2026)
//
//  On part du VCP complet de CNC12 (fond, zones de couleur, logo,
//  réglage d'avance, RESET, boutons sans petit cadre), on le modifie
//  avec l'éditeur des pages (liste de tous les boutons à gauche :
//  Centroid et EazySmartNC), on l'enregistre (« Mon VCP »), puis on
//  l'injecte à la place du pupitre d'une page (Mode manuel, Exécution,
//  MDI) : copie indépendante, encore modifiable dans la page.
// ═══════════════════════════════════════════════════════════════
#include <QDialog>
#include <QStringList>
#include <functional>
#include "disposition.h"

class EditionPage;
class QLabel;
class QListWidget;
class QPushButton;

class AtelierVcp : public QDialog, public HoteDisposition
{
    Q_OBJECT
public:
    // cle « monvcp » : VCP commun ; « monvcp@manuel »… : VCP propre à une page
    explicit AtelierVcp(QWidget *parent = nullptr, const QString &cle = QStringLiteral("monvcp"));
    ~AtelierVcp() override;

    // HoteDisposition
    QWidget *hoteWidget() override { return m_corps; }
    GrilleElements *grille() const override { return m_grille; }
    void appliquerDisposition(const QVector<PlacementElt> &p) override;
    QString nomPageDisposition() const override { return m_cle; }
    bool tailleAjout(const QString &id, int &w, int &h) override;

    // posé par la fenêtre principale : voyants / mémoires PLC (témoins,
    // image MPG filaire ou sans fil)
    static std::function<bool(int)> voyant;          // n < 0 : mémoire PLC -n
    // posé par la fenêtre principale : ouvre l'atelier sur une clé (« monvcp » ou « monvcp@page »)
    static std::function<void(const QString &)> ouvrir;

signals:
    void dispositionChangee();             // une page a reçu Mon VCP
    void placerDansPage(const QString &page);   // ouvrir la page en édition pour placer le bloc

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    QWidget *creerElement(const QString &id);
    void ouvrirEdition();
    void placerToile();
    void importerCnc12();
    void injecter(const QString &page);
    void changerVcp(const QString &cle);
    // 27/12/2026 : bibliothèque de VCP (vignettes à gauche)
    void majTitre();
    void remplirVignettes();
    void selectionner(const QString &cle);
    bool abandonnerModifs();
    void creerVcp(const QVector<PlacementElt> &p, const QString &nomPropose);
    void nouveauVcp();
    void dupliquerVcp();
    void renommerVcp();
    void supprimerVcp();
    QListWidget *m_vignettes = nullptr;
    QLabel *m_titre = nullptr;
    QPushButton *m_bImp = nullptr;
    QPushButton *m_bDupliquer = nullptr, *m_bRenommer = nullptr, *m_bSupprimer = nullptr;
    QString m_cle;
    QWidget *m_corps = nullptr;
    QWidget *m_toile = nullptr;            // fond sombre autour de la grille
    GrilleElements *m_grille = nullptr;
    QStringList m_dynamiques;
    EditionPage *m_edition = nullptr;
    QLabel *m_info = nullptr;
    void majEtats();
};
