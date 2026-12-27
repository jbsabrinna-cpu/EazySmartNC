#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Mode édition de la page Exécution, directement sur la vraie page
//  (Configuration → Disposition → « Modifier la page »).
//
//  Un calque transparent couvre la page : grille, contour et nom de
//  chaque élément, poignées sur l'élément choisi. On glisse pour
//  déplacer, on tire un bord ou un coin pour étirer (accroché à la
//  grille). Les boutons de la page ne réagissent pas pendant l'édition.
//  Un panneau sur le côté (déplaçable à gauche / à droite) : palette,
//  position, options (texte, mode de cote, police), couleurs.
// ═══════════════════════════════════════════════════════════════
#include <QPointer>
#include <QWidget>
#include <QFrame>
#include <QIcon>
#include <QHash>
#include <QTimer>
#include <QStringList>
#include "disposition.h"
#include <functional>

class QListWidget;
class QLineEdit;
class QLabel;
class QSpinBox;
class QPushButton;
class QComboBox;
class QFormLayout;
class EditionPage;

class CalqueEdition : public QWidget
{
    Q_OBJECT
public:
    CalqueEdition(EditionPage *ed, GrilleElements *grille);
    void groupeUneFois(int cadre, const PlacementElt &avant);   // après un changement au chiffre près
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void keyPressEvent(QKeyEvent *e) override;
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dragMoveEvent(QDragMoveEvent *e) override;
    void dropEvent(QDropEvent *e) override;
private:
    int poignee(const QRect &r, const QPoint &p) const;
    int elementSous(const QPoint &pos) const;
    void prendreEnfants(int cadre);          // éléments entièrement dans le cadre (ils le suivent)
    void bougerEnfants(const PlacementElt &cadreAvant, const PlacementElt &cadreApres);
    QVector<int> m_enfants;
    QVector<PlacementElt> m_enfantsAvant;
    // Bordure commune : les éléments de chaque côté de la limite tirée bougent ensemble
    struct Membre { int idx; PlacementElt av; bool cote; QVector<int> enf; QVector<PlacementElt> enfAv; };
    struct Lien { bool actif = false; int ligne = 0; QVector<Membre> m; };
    Lien m_lienX, m_lienY;
    bool estLibre(int i) const;              // pas posé dans un cadre
    void prendreLien(int s, bool horiz, int ligne);
    int bornerLien(const Lien &l, bool horiz, int v) const;
    void appliquerLien(const Lien &l, bool horiz, int v);
    static void echelle(QVector<PlacementElt> &pl, const QVector<int> &enf, const QVector<PlacementElt> &enfAv,
                        const PlacementElt &a, const PlacementElt &n);
    EditionPage *m_ed;
    GrilleElements *m_grille;
    int m_mode = 0;                          // 0 rien, -1 déplacer, sinon bits g d h b
    int m_survol = -1;
    QPoint m_case0;
    PlacementElt m_avant;
};

class EditionPage : public QFrame
{
    Q_OBJECT
public:
    explicit EditionPage(HoteDisposition *hote);
    ~EditionPage() override;

    QVector<PlacementElt> &placements() { return m_p; }
    int choisi() const { return m_sel; }
    // glisser un élément de la liste sur la page (26/12/2026)
    QWidget *liste() const;
    QString idListeChoisi() const;
    void ajouterId(const QString &idListe, const QPoint &caseVoulue = QPoint(-1, -1));
    void choisir(int i);
    void modifie();                          // placements changés : la page se redessine
    bool aDesModifs() const;                 // 27/12/2026 : différent de ce qui est enregistré
    void retirerChoisi();
    bool chevauche(int i) const;
    bool sombre() const;
signals:
    void termine(bool enregistre);
protected:
    bool eventFilter(QObject *o, QEvent *e) override;
private:
    void placerPanneau();
    void remplirPalette();
    void ajouterChoisi();
    void majProprietes();
    void choisirCouleur(int quoi);
    void setOption(const QString &cle, const QString &valeur);
    QString option(const QString &cle) const;
    void finir(bool enregistrer);

    HoteDisposition *m_hote;
    QWidget *m_page;                         // la page (hôte)
    QPointer<CalqueEdition> m_calque;
    QVector<PlacementElt> m_p;
    int m_sel = -1;
    bool m_aDroite = true, m_maj = false;
    // panneau déplaçable / réductible
    void reduire(bool r);
    QLabel *m_titre = nullptr;
    QPushButton *m_bReduire = nullptr;
    bool m_reduit = false, m_libre = false, m_glisse = false;
    QPoint m_posLibre, m_decalage;
    QList<QPointer<QWidget>> m_caches;

    QListWidget *m_palette = nullptr;
    QStringList m_iconesAFaire;                // dessins de la liste encore à faire
    QTimer *m_tIcones = nullptr;
    QLineEdit *m_filtre = nullptr, *m_texte = nullptr;
    QLabel *m_lblNom = nullptr, *m_lblAlerte = nullptr;
    QSpinBox *m_sx = nullptr, *m_sy = nullptr, *m_sw = nullptr, *m_sh = nullptr, *m_police = nullptr;
    QComboBox *m_mode = nullptr, *m_style = nullptr, *m_align = nullptr, *m_styleVcp = nullptr;
    QWidget *m_lTexte = nullptr, *m_lMode = nullptr, *m_lStyle = nullptr, *m_lAlign = nullptr, *m_lPolice = nullptr, *m_lStyleVcp = nullptr;
    QPushButton *m_bCoul[3] = {nullptr, nullptr, nullptr};
    QPushButton *m_bDefaut = nullptr, *m_bCote = nullptr, *m_bVcpPage = nullptr;
public:
    // 27/12/2026 : ouvrir l'atelier sur le VCP propre à une page (posé par la fenêtre principale)
    static std::function<void(const QString &cle)> ouvrirVcpPage;   // atelier sur ce VCP
    QString nomPage() const;
private:
    QComboBox *m_modeCoul = nullptr;
};
