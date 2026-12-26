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
    if (!m_def.svgOn.isEmpty()) majIcone();          // RESET : image « déclenché » / normale
    else update();
}

void BoutonVcp::setBascule(bool on)
{
    if (m_def.memBascule < 0 || int(on) == m_bascule) return;
    m_bascule = on ? 1 : 0;
    majIcone();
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
    // Voyant : triangle dans le coin, dessiné dans paintEvent (comme le VCP de CNC12)
    const QString cadre   = m_cadre.isEmpty() ? QStringLiteral("#B7C2CC") : m_cadre;
    const QString fond    = m_fond.isEmpty()  ? QStringLiteral("#FFFFFF") : m_fond;
    const QString texte   = m_texte.isEmpty() ? QStringLiteral("#1C232A") : m_texte;
    // style EazySmartNC : texte en gros (jogs « X+ »), taille selon le bouton
    const int px = m_texteEazy ? qBound(10, int(qMin(height() * 0.38, width() * 0.9 / qMax(2, int(m_def.libelle.size())))), 40) : 12;
    if (m_nu && !m_texteEazy) {
        // comme dans CNC12 : l'image du bouton seule (elle a sa forme et ses couleurs)
        setStyleSheet(QString("QPushButton{background:transparent;color:%1;border:none;padding:0px;font-size:%2px;font-weight:bold;}"
                              "QPushButton:pressed{background:rgba(0,0,0,40);border-radius:4px;}"
                              "QPushButton:disabled{color:#9AA5AF;}").arg(texte).arg(px));
        return;
    }
    setStyleSheet(QString(
        "QPushButton{background:%1;color:%2;border:%3;border-radius:6px;font-size:%4px;font-weight:bold;padding:2px;}"
        "QPushButton:pressed{background:#EEF6DC;}"
        "QPushButton:disabled{background:#E4E8EC;color:#9AA5AF;}")
        .arg(fond, texte, "1px solid " + cadre)
        .arg(px));
}

void BoutonVcp::setOptionsElt(const QHash<QString, QString> &o)
{
    const bool eazy = o.value("style") == "eazy";
    const bool nu = o.value("nu") == "1";
    if (eazy == m_texteEazy && nu == m_nu) return;
    m_texteEazy = eazy;
    m_nu = nu;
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
    QString image = (m_allume && !m_def.svgOn.isEmpty()) ? m_def.svgOn
                  : (!m_allume && !m_def.svgOff.isEmpty()) ? m_def.svgOff : m_def.svg;
    if (m_bascule == 1 && !m_def.svgBasculeOn.isEmpty()) image = m_def.svgBasculeOn;
    if (m_bascule == 0 && !m_def.svgBasculeOff.isEmpty()) image = m_def.svgBasculeOff;
    QSvgRenderer r(image);
    if (!r.isValid()) { setText(m_def.libelle); return; }
    const int c = qMax(8, qMin(width(), height()) - 8);
    QSize s = r.defaultSize();
    if (s.isEmpty()) s = QSize(c, c);
    // sans cadre : l'image remplit toute la case, le cadre d'édition colle à la
    // forme du bouton (on étire le bouton lui-même)
    if (m_nu) s = QSize(qMax(8, width() - 2), qMax(8, height() - 2));
    else s.scale(c, c, Qt::KeepAspectRatio);
    m_tailleIcone = s;
    QPixmap px(s * devicePixelRatioF());
    px.setDevicePixelRatio(devicePixelRatioF());
    px.fill(Qt::transparent);
    QPainter p(&px);
    r.render(&p, QRectF(QPointF(0, 0), QSizeF(s)));
    p.end();
    setIcon(QIcon(px));
    setIconSize(s);
}

// 26/12/2026 : témoin comme sur le VCP de CNC12 : un triangle dans le coin haut
// gauche, rouge vif allumé, rouge sombre éteint (avant : bord épais, peu visible)
void BoutonVcp::paintEvent(QPaintEvent *e)
{
    QPushButton::paintEvent(e);
    if (m_def.voyant < 0 || !m_def.svgOn.isEmpty()) return;   // voyant par image : pas de triangle
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal c = qBound(8.0, qMin(width(), height()) * 0.24, 22.0);
    // sans cadre : le triangle va dans le coin de l'image (centrée dans la case)
    QPointF o(2, 2);
    if (m_nu && !m_texteEazy && m_tailleIcone.isValid())
        o = QPointF((width() - m_tailleIcone.width()) / 2.0 + 1, (height() - m_tailleIcone.height()) / 2.0 + 1);
    QPolygonF tri;
    tri << o << o + QPointF(c, 0) << o + QPointF(0, c);
    p.setPen(Qt::NoPen);
    p.setBrush(m_allume ? QColor("#FF1E1E") : QColor("#6E1F1F"));
    p.drawPolygon(tri);
}

void BoutonVcp::resizeEvent(QResizeEvent *e)
{
    QPushButton::resizeEvent(e);
    if (m_texteEazy) majStyle();
    majIcone();
}
