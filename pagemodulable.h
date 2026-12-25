#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  PageModulable — page faite d'éléments posés sur une grille
//  (Mode manuel, MDI), réglable dans Configuration → Disposition
//  comme la page Exécution.
//
//  La fenêtre principale fournit les éléments « fixes » (cotes,
//  boutons du pupitre…) avec ajouterFixe(). La page crée elle-même
//  les étiquettes, les cadres et les boutons VCP de Centroid.
//  Un même élément fixe peut appartenir à deux pages (le pupitre est
//  sur Manuel et sur MDI) : la page affichée le reprend (prendreFixes).
// ═══════════════════════════════════════════════════════════════
#include <QWidget>
#include <QHash>
#include <QPointer>
#include <functional>
#include "disposition.h"
#include "elementspage.h"

class BoutonVcp;
class EditionPage;
class QLabel;

class PageModulable : public QWidget, public HoteDisposition
{
    Q_OBJECT
public:
    PageModulable(const QString &nom, QWidget *parent = nullptr);
    ~PageModulable() override;

    // HoteDisposition
    QWidget *hoteWidget() override { return this; }
    GrilleElements *grille() const override { return m_grille; }
    void appliquerDisposition(const QVector<PlacementElt> &p) override;
    QString nomPageDisposition() const override { return m_nom; }

    void ajouterFixe(const QString &id, QWidget *w);
    void rechargerDisposition();
    void prendreFixes();                     // reprend les éléments partagés (pupitre)
    void entrerEdition();
    bool enEdition() const { return m_edition != nullptr; }
    void majVoyantsVcp(const std::function<bool(int)> &voyant);
    void setUsinageEnCours(bool enCours);

signals:
    void boutonVcp(int code, bool appui, bool jogAxe);
    void macroVcp(const QString &macro);
    void editionTerminee(bool enregistre);

protected:
    void showEvent(QShowEvent *e) override;

private:
    QWidget *creerElement(const QString &id);
    QString m_nom;
    GrilleElements *m_grille = nullptr;
    QHash<QString, QWidget *> m_fixes;
    QStringList m_dynamiques;
    QVector<BoutonVcp *> m_vcp;
    EditionPage *m_edition = nullptr;
    bool m_enCours = false;
    static QList<PageModulable *> &toutes();
};

// ── Conteneur d'un ou plusieurs widgets existants (boutons, listes…) ──
//    fond / cadre en option, couleur de texte ignorée
class ConteneurElt : public QWidget, public ElementPage
{
public:
    explicit ConteneurElt(QWidget *contenu = nullptr, QWidget *parent = nullptr);
    void ajouter(QWidget *w, int etirement = 1);
    void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) override;
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QString m_cadre, m_fond;
};

// Police d'un QLabel qui suit sa taille : hauteur × rapport, réduite pour que
// l'échantillon tienne en largeur. Le style du label ne doit pas fixer font-size.
void policeAutoLabel(QLabel *l, double rapport, const QString &echantillon);
