#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Bouton VCP de Centroid posé sur une page (éditeur de disposition)
//  Icône SVG de CNC12 + nom, voyant du PLC (couleurs allumé / éteint),
//  appui maintenu pour les jogs, macro lancée au clic (park…).
// ═══════════════════════════════════════════════════════════════
#include <QPushButton>
#include "cataloguevcp.h"

class BoutonVcp : public QPushButton
{
    Q_OBJECT
public:
    explicit BoutonVcp(const BoutonVcpDef &def, QWidget *parent = nullptr);
    const BoutonVcpDef &def() const { return m_def; }
    void setVoyant(bool allume);
    void setUsinageEnCours(bool enCours);     // jogs grisés pendant l'usinage
    void setCouleurs(const QString &cadre, const QString &fond, const QString &texte);
signals:
    void evenement(int code, bool appui, bool jogAxe);
    void macro(const QString &chemin);
protected:
    void resizeEvent(QResizeEvent *e) override;
private:
    void majStyle();
    void majIcone();
    BoutonVcpDef m_def;
    bool m_allume = false;
    QString m_cadre, m_fond, m_texte;
};
