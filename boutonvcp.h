#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Bouton VCP de Centroid posé sur une page (éditeur de disposition)
//  Icône SVG de CNC12 + nom, voyant du PLC (couleurs allumé / éteint),
//  appui maintenu pour les jogs, macro lancée au clic (park…).
// ═══════════════════════════════════════════════════════════════
#include <QPushButton>
#include "cataloguevcp.h"
#include "elementspage.h"

class BoutonVcp : public QPushButton, public ElementPage
{
    Q_OBJECT
public:
    explicit BoutonVcp(const BoutonVcpDef &def, QWidget *parent = nullptr);
    const BoutonVcpDef &def() const { return m_def; }
    void setVoyant(bool allume);
    void setBascule(bool on);                 // mémoire du <switch> de CNC12 (MPG filaire / sans fil)
    void setUsinageEnCours(bool enCours);     // jogs grisés pendant l'usinage
    void setCouleurs(const QString &cadre, const QString &fond, const QString &texte);
    // ElementPage : couleurs et option « style » (image Centroid ou texte EazySmartNC)
    void setCouleursElt(const QString &c, const QString &f, const QString &t) override { setCouleurs(c, f, t); }
    void setOptionsElt(const QHash<QString, QString> &o) override;
signals:
    void evenement(int code, bool appui, bool jogAxe);
    void macro(const QString &chemin);
protected:
    void resizeEvent(QResizeEvent *e) override;
    void paintEvent(QPaintEvent *e) override;   // témoin façon CNC12 : triangle dans le coin
private:
    void majStyle();
    void majIcone();
    BoutonVcpDef m_def;
    bool m_allume = false;
    int m_bascule = -1;                       // -1 inconnu, 0 / 1
    QString m_cadre, m_fond, m_texte;
    bool m_texteEazy = false;            // style EazySmartNC : le nom en gros à la place de l'image
    bool m_nu = false;                   // option « nu=1 » (Mon VCP, VCP importé) : l'image seule, sans notre cadre
    QSize m_tailleIcone;
};
