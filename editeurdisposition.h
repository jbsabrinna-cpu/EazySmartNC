#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Éditeur de disposition (Configuration → Disposition)
//
//  À gauche la palette : cadres d'EazySmartNC et boutons VCP de
//  Centroid (lus sur le PC). Au centre la page en miniature : on
//  glisse un élément, on l'étire par ses bords / coins, il s'accroche
//  à la grille. À droite : position, taille et couleurs de l'élément
//  choisi (mode clair et mode sombre). Verrouiller fige la disposition.
// ═══════════════════════════════════════════════════════════════
#include <QWidget>
#include "disposition.h"

class QListWidget;
class QListWidgetItem;
class QLabel;
class QSpinBox;
class QPushButton;
class QLineEdit;
class QRadioButton;
class EditeurDisposition;

// ── Miniature de la page ───────────────────────────────────────
class ToileDisposition : public QWidget
{
    Q_OBJECT
public:
    explicit ToileDisposition(QWidget *parent = nullptr);
    void setPlacements(const QVector<PlacementElt> &p) { m_p = p; m_sel = -1; update(); emit selection(-1); }
    QVector<PlacementElt> &placements() { return m_p; }
    int choisi() const { return m_sel; }
    void choisir(int i) { m_sel = i; update(); emit selection(i); }
    void setVerrou(bool v) { m_verrou = v; update(); }
    void setModeSombre(bool s) { m_sombre = s; update(); }
    bool chevauche(int i) const;
signals:
    void selection(int index);
    void modifie();
    void supprimer();                        // touche Suppr
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    QSize sizeHint() const override { return {960, 460}; }
private:
    QRectF zone() const;                     // page dessinée (proportions de l'écran)
    QRectF rectCase(const PlacementElt &e) const;
    QPoint caseSous(const QPointF &p) const;
    int poignee(const QRectF &r, const QPointF &p) const;   // 0 aucune, bits 1 g, 2 d, 4 h, 8 b
    QVector<PlacementElt> m_p;
    int m_sel = -1;
    bool m_verrou = false, m_sombre = false;
    // glisser / étirer
    int m_mode = 0;                          // 0 rien, -1 déplacer, sinon bits de poignée
    QPoint m_case0;
    PlacementElt m_avant;
};

class EditeurDisposition : public QWidget
{
    Q_OBJECT
public:
    explicit EditeurDisposition(QWidget *parent = nullptr);
    void recharger();                        // relit disposition.json (machine active)
    void ajouterChoisi();                    // élément choisi dans la palette -> sur la page
    void retirerChoisi();
    void origine();                          // disposition d'origine (non enregistrée)
    void basculerVerrou();
    bool enregistrer();
    bool verrou() const { return m_verrou; }
    bool modifie() const { return m_modifie; }
signals:
    void enregistre();                       // la page Exécution doit se relire
    void etatChange();                       // softkeys (verrou, modifié)
private:
    void remplirPalette();
    void majProprietes();
    void choisirCouleur(int quoi);           // 0 cadre, 1 fond, 2 texte
    void verifierLisibilite();
    void setModifie(bool m);
    ToileDisposition *m_toile = nullptr;
    QListWidget *m_palette = nullptr;
    QLineEdit *m_filtre = nullptr;
    QLabel *m_lblNom = nullptr, *m_lblVerrou = nullptr, *m_lblAlerte = nullptr, *m_lblInfo = nullptr;
    QSpinBox *m_sx = nullptr, *m_sy = nullptr, *m_sw = nullptr, *m_sh = nullptr;
    QPushButton *m_bCoul[3] = {nullptr, nullptr, nullptr};
    QPushButton *m_bDefaut = nullptr;
    QRadioButton *m_rbClair = nullptr, *m_rbSombre = nullptr;
    bool m_verrou = true, m_modifie = false, m_maj = false;
};
