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
#include <QWidget>
#include <QFrame>
#include "disposition.h"

class ExecutionPage;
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
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void keyPressEvent(QKeyEvent *e) override;
private:
    int poignee(const QRect &r, const QPoint &p) const;
    int elementSous(const QPoint &pos) const;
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
    explicit EditionPage(ExecutionPage *page);
    ~EditionPage() override;

    QVector<PlacementElt> &placements() { return m_p; }
    int choisi() const { return m_sel; }
    void choisir(int i);
    void modifie();                          // placements changés : la page se redessine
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

    ExecutionPage *m_page;
    CalqueEdition *m_calque = nullptr;
    QVector<PlacementElt> m_p;
    int m_sel = -1;
    bool m_aDroite = true, m_maj = false;

    QListWidget *m_palette = nullptr;
    QLineEdit *m_filtre = nullptr, *m_texte = nullptr;
    QLabel *m_lblNom = nullptr, *m_lblAlerte = nullptr;
    QSpinBox *m_sx = nullptr, *m_sy = nullptr, *m_sw = nullptr, *m_sh = nullptr, *m_police = nullptr;
    QComboBox *m_mode = nullptr, *m_style = nullptr, *m_align = nullptr;
    QWidget *m_lTexte = nullptr, *m_lMode = nullptr, *m_lStyle = nullptr, *m_lAlign = nullptr, *m_lPolice = nullptr;
    QPushButton *m_bCoul[3] = {nullptr, nullptr, nullptr};
    QPushButton *m_bDefaut = nullptr, *m_bCote = nullptr;
    QComboBox *m_modeCoul = nullptr;
};
