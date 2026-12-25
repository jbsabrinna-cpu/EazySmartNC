#pragma execution_character_set("utf-8")
#include "boutonvcp.h"
#include <QSvgRenderer>
#include <QPainter>
#include <QPixmap>
#include <QResizeEvent>

BoutonVcp::BoutonVcp(const BoutonVcpDef &def, QWidget *parent) : QPushButton(parent), m_def(def)
{
    setFocusPolicy(Qt::NoFocus);
    setToolTip(def.libelle);
    if (def.svg.isEmpty()) setText(def.libelle);
    if (def.evenement >= 0) {
        // appui / relâche : un jog avance tant qu'on appuie
        connect(this, &QPushButton::pressed,  this, [this]{ emit evenement(m_def.evenement, true, m_def.estJog()); });
        connect(this, &QPushButton::released, this, [this]{ emit evenement(m_def.evenement, false, m_def.estJog()); });
    } else if (!def.macro.isEmpty()) {
        connect(this, &QPushButton::clicked, this, [this]{ emit macro(m_def.macro); });
    }
    majStyle();
}

void BoutonVcp::setVoyant(bool allume)
{
    if (allume == m_allume) return;
    m_allume = allume;
    majStyle();
}

void BoutonVcp::setUsinageEnCours(bool enCours)
{
    if (m_def.estJog()) setEnabled(!enCours);
}

void BoutonVcp::setCouleurs(const QString &cadre, const QString &fond, const QString &texte)
{
    m_cadre = cadre; m_fond = fond; m_texte = texte;
    majStyle();
}

void BoutonVcp::majStyle()
{
    // Voyant : bord épais de la couleur « allumé » de CNC12 ; éteint : bord fin
    const QString bordOn  = m_def.couleurOn.isEmpty()  ? QStringLiteral("#A6CE39") : m_def.couleurOn;
    const QString cadre   = m_cadre.isEmpty() ? QStringLiteral("#B7C2CC") : m_cadre;
    const QString fond    = m_fond.isEmpty()  ? QStringLiteral("#FFFFFF") : m_fond;
    const QString texte   = m_texte.isEmpty() ? QStringLiteral("#1C232A") : m_texte;
    // style EazySmartNC : texte en gros (jogs « X+ »), taille selon le bouton
    const int px = m_texteEazy ? qBound(10, int(qMin(height() * 0.38, width() * 0.9 / qMax(2, int(m_def.libelle.size())))), 40) : 12;
    setStyleSheet(QString(
        "QPushButton{background:%1;color:%2;border:%3;border-radius:6px;font-size:%4px;font-weight:bold;padding:2px;}"
        "QPushButton:pressed{background:#EEF6DC;}"
        "QPushButton:disabled{background:#E4E8EC;color:#9AA5AF;}")
        .arg(fond, texte, (m_def.voyant >= 0 && m_allume) ? "3px solid " + bordOn : "1px solid " + cadre)
        .arg(px));
}

void BoutonVcp::setOptionsElt(const QHash<QString, QString> &o)
{
    const bool eazy = o.value("style") == "eazy";
    if (eazy == m_texteEazy) return;
    m_texteEazy = eazy;
    majStyle();
    majIcone();
}

void BoutonVcp::majIcone()
{
    if (m_texteEazy || m_def.svg.isEmpty()) {           // texte : X+, Y−… police selon la taille
        setIcon(QIcon());
        setText(m_def.libelle);
        return;
    }
    setText(QString());
    QSvgRenderer r(m_def.svg);
    if (!r.isValid()) { setText(m_def.libelle); return; }
    const int c = qMax(8, qMin(width(), height()) - 8);
    QSize s = r.defaultSize();
    if (s.isEmpty()) s = QSize(c, c);
    s.scale(c, c, Qt::KeepAspectRatio);
    QPixmap px(s * devicePixelRatioF());
    px.setDevicePixelRatio(devicePixelRatioF());
    px.fill(Qt::transparent);
    QPainter p(&px);
    r.render(&p, QRectF(QPointF(0, 0), QSizeF(s)));
    p.end();
    setIcon(QIcon(px));
    setIconSize(s);
}

void BoutonVcp::resizeEvent(QResizeEvent *e)
{
    QPushButton::resizeEvent(e);
    if (m_texteEazy) majStyle();
    majIcone();
}
