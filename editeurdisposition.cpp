#pragma execution_character_set("utf-8")
#include "editeurdisposition.h"
#include "cataloguevcp.h"
#include "theme.h"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QSvgRenderer>
#include <QListWidget>
#include <QLineEdit>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>
#include <QRadioButton>
#include <QButtonGroup>
#include <QColorDialog>
#include <QMessageBox>
#include <QBoxLayout>
#include <QGridLayout>
#include <QHash>
#include <QSet>
#include <cmath>

static const double RAPPORT_PAGE = 1904.0 / 900.0;   // page Exécution sur un écran 1920 × 1080

namespace {
QString defFond(const PlacementElt &e, bool s)  { return Disposition::estVcp(e.id) ? (s ? "#2E3943" : "#FFFFFF") : (s ? "#232B32" : "#F7F8F7"); }
QString defCadre(const PlacementElt &e, bool)   { return Disposition::estVcp(e.id) ? "#B7C2CC" : "#A6CE39"; }
QString defTexte(const PlacementElt &, bool s)  { return s ? "#E6EBE6" : "#1E241E"; }

double luminance(const QColor &c)
{
    auto lin = [](double v) { v /= 255.0; return v <= 0.03928 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * lin(c.red()) + 0.7152 * lin(c.green()) + 0.0722 * lin(c.blue());
}
double contraste(const QColor &a, const QColor &b)
{
    double la = luminance(a), lb = luminance(b);
    if (la < lb) std::swap(la, lb);
    return (la + 0.05) / (lb + 0.05);
}
QPixmap iconeVcp(const QString &nom, int taille)
{
    static QHash<QString, QPixmap> cache;
    const QString cle = nom + "@" + QString::number(taille);
    if (cache.contains(cle)) return cache.value(cle);
    QPixmap px;
    const BoutonVcpDef *d = CatalogueVcp::instance().bouton(nom);
    if (d && !d->svg.isEmpty()) {
        QSvgRenderer r(d->svg);
        if (r.isValid()) {
            QSize s = r.defaultSize(); if (s.isEmpty()) s = QSize(taille, taille);
            s.scale(taille, taille, Qt::KeepAspectRatio);
            px = QPixmap(s); px.fill(Qt::transparent);
            QPainter p(&px); r.render(&p); p.end();
        }
    }
    cache.insert(cle, px);
    return px;
}
} // namespace

// ═══════════════════════════════════════════════════════════════
//  Miniature
// ═══════════════════════════════════════════════════════════════
ToileDisposition::ToileDisposition(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(480, 240);
}

QRectF ToileDisposition::zone() const
{
    QRectF r = QRectF(rect()).adjusted(8, 8, -8, -8);
    if (r.width() / r.height() > RAPPORT_PAGE) {
        const double w = r.height() * RAPPORT_PAGE;
        r.setLeft(r.left() + (r.width() - w) / 2); r.setWidth(w);
    } else {
        const double h = r.width() / RAPPORT_PAGE;
        r.setTop(r.top() + (r.height() - h) / 2); r.setHeight(h);
    }
    return r;
}

QRectF ToileDisposition::rectCase(const PlacementElt &e) const
{
    const QRectF z = zone();
    const double cw = z.width() / Disposition::COLS, ch = z.height() / Disposition::ROWS;
    return QRectF(z.left() + e.x * cw, z.top() + e.y * ch, e.w * cw, e.h * ch).adjusted(1.5, 1.5, -1.5, -1.5);
}

QPoint ToileDisposition::caseSous(const QPointF &p) const
{
    const QRectF z = zone();
    return QPoint(int(std::floor((p.x() - z.left()) / (z.width() / Disposition::COLS))),
                  int(std::floor((p.y() - z.top()) / (z.height() / Disposition::ROWS))));
}

int ToileDisposition::poignee(const QRectF &r, const QPointF &p) const
{
    const double m = 7;
    if (!r.adjusted(-m, -m, m, m).contains(p)) return 0;
    int b = 0;
    if (std::abs(p.x() - r.left())   < m) b |= 1;
    if (std::abs(p.x() - r.right())  < m) b |= 2;
    if (std::abs(p.y() - r.top())    < m) b |= 4;
    if (std::abs(p.y() - r.bottom()) < m) b |= 8;
    return b;
}

bool ToileDisposition::chevauche(int i) const
{
    if (i < 0 || i >= m_p.size()) return false;
    const QRect a(m_p[i].x, m_p[i].y, m_p[i].w, m_p[i].h);
    for (int j = 0; j < m_p.size(); ++j)
        if (j != i && a.intersects(QRect(m_p[j].x, m_p[j].y, m_p[j].w, m_p[j].h))) return true;
    return false;
}

void ToileDisposition::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF z = zone();
    const int m = m_sombre ? 1 : 0;
    p.fillRect(rect(), m_sombre ? QColor("#141A20") : QColor("#C9D1D8"));
    p.fillRect(z, m_sombre ? QColor("#1B2127") : QColor("#E4E6E4"));
    // grille
    p.setPen(QPen(m_sombre ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 22), 1));
    const double cw = z.width() / Disposition::COLS, ch = z.height() / Disposition::ROWS;
    for (int c = 1; c < Disposition::COLS; ++c) p.drawLine(QPointF(z.left() + c * cw, z.top()), QPointF(z.left() + c * cw, z.bottom()));
    for (int r = 1; r < Disposition::ROWS; ++r) p.drawLine(QPointF(z.left(), z.top() + r * ch), QPointF(z.right(), z.top() + r * ch));

    for (int i = 0; i < m_p.size(); ++i) {
        const PlacementElt &e = m_p[i];
        const QRectF r = rectCase(e);
        const DefElement *d = Disposition::definition(e.id);
        const QColor fond(e.fond[m].isEmpty() ? defFond(e, m_sombre) : e.fond[m]);
        const QColor cadre(e.cadre[m].isEmpty() ? defCadre(e, m_sombre) : e.cadre[m]);
        const QColor texte(e.texte[m].isEmpty() ? defTexte(e, m_sombre) : e.texte[m]);
        p.setBrush(fond);
        p.setPen(QPen(chevauche(i) ? QColor("#E53935") : cadre, chevauche(i) ? 2 : 1.2, chevauche(i) ? Qt::DashLine : Qt::SolidLine));
        p.drawRoundedRect(r, 4, 4);
        // vue 3D : fond sombre comme dans la page
        if (e.id == "vue3d") { p.setBrush(QColor("#121512")); p.drawRoundedRect(r.adjusted(3, 3, -3, -3), 3, 3); }
        p.setPen(e.id == "vue3d" ? QColor("#E6EBE6") : texte);
        QFont f = font(); f.setPointSizeF(8.5); f.setBold(true); p.setFont(f);
        QString nom = d ? d->nom : e.id;
        if (d && d->obligatoire) nom += QString::fromUtf8("  🔒");
        if (Disposition::estVcp(e.id)) {
            const int t = int(qMin(r.width(), r.height() - 14) - 6);
            const QPixmap ic = t > 8 ? iconeVcp(Disposition::nomVcp(e.id), t) : QPixmap();
            if (!ic.isNull()) {
                p.drawPixmap(QPointF(r.center().x() - ic.width() / 2.0, r.top() + 3), ic);
                f.setPointSizeF(7); p.setFont(f);
                p.drawText(r.adjusted(2, 0, -2, -2), Qt::AlignHCenter | Qt::AlignBottom | Qt::TextWordWrap, nom);
            } else p.drawText(r.adjusted(3, 3, -3, -3), Qt::AlignCenter | Qt::TextWordWrap, nom);
        } else {
            p.drawText(r.adjusted(6, 4, -4, -4), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, nom.toUpper());
        }
        if (i == m_sel) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor("#FF9A2E"), 2.5));
            p.drawRoundedRect(r, 4, 4);
            if (!m_verrou) {
                p.setBrush(QColor("#FF9A2E")); p.setPen(Qt::NoPen);
                for (QPointF c : {r.topLeft(), r.topRight(), r.bottomLeft(), r.bottomRight()})
                    p.drawRect(QRectF(c - QPointF(4, 4), QSizeF(8, 8)));
            }
        }
    }
    if (m_verrou) {
        p.setPen(Qt::NoPen); p.setBrush(QColor(0, 0, 0, 40)); p.drawRect(z);
    }
}

void ToileDisposition::mousePressEvent(QMouseEvent *e)
{
    setFocus();
    const QPointF pos = e->position();
    // l'élément choisi d'abord (pour ses poignées), puis du dessus vers le dessous
    if (m_sel >= 0 && !m_verrou) {
        const int b = poignee(rectCase(m_p[m_sel]), pos);
        if (b) { m_mode = b; m_case0 = caseSous(pos); m_avant = m_p[m_sel]; return; }
    }
    for (int i = m_p.size() - 1; i >= 0; --i) {
        if (!rectCase(m_p[i]).contains(pos)) continue;
        choisir(i);
        if (!m_verrou) { m_mode = -1; m_case0 = caseSous(pos); m_avant = m_p[i]; }
        return;
    }
    choisir(-1);
}

void ToileDisposition::mouseMoveEvent(QMouseEvent *e)
{
    const QPointF pos = e->position();
    if (!m_mode || m_sel < 0) {
        int b = 0;
        if (m_sel >= 0 && !m_verrou) b = poignee(rectCase(m_p[m_sel]), pos);
        const bool fdiag = ((b & 1) && (b & 4)) || ((b & 2) && (b & 8));
        if ((b & 3) && (b & 12)) setCursor(fdiag ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
        else if (b & 3) setCursor(Qt::SizeHorCursor);
        else if (b & 12) setCursor(Qt::SizeVerCursor);
        else unsetCursor();
        return;
    }
    const QPoint c = caseSous(pos);
    const int dx = c.x() - m_case0.x(), dy = c.y() - m_case0.y();
    PlacementElt n = m_avant;
    const DefElement *d = Disposition::definition(n.id);
    const int mw = d ? d->minW : 1, mh = d ? d->minH : 1;
    using namespace Disposition;
    if (m_mode == -1) {
        n.x = qBound(0, m_avant.x + dx, COLS - n.w);
        n.y = qBound(0, m_avant.y + dy, ROWS - n.h);
    } else {
        int x0 = m_avant.x, y0 = m_avant.y, x1 = m_avant.x + m_avant.w, y1 = m_avant.y + m_avant.h;
        if (m_mode & 1) x0 = qBound(0, x0 + dx, x1 - mw);
        if (m_mode & 2) x1 = qBound(x0 + mw, x1 + dx, COLS);
        if (m_mode & 4) y0 = qBound(0, y0 + dy, y1 - mh);
        if (m_mode & 8) y1 = qBound(y0 + mh, y1 + dy, ROWS);
        n.x = x0; n.y = y0; n.w = x1 - x0; n.h = y1 - y0;
    }
    PlacementElt &cur = m_p[m_sel];
    if (n.x != cur.x || n.y != cur.y || n.w != cur.w || n.h != cur.h) {
        cur = n;
        update();
        emit modifie();
    }
}

void ToileDisposition::mouseReleaseEvent(QMouseEvent *)
{
    m_mode = 0;
}

void ToileDisposition::keyPressEvent(QKeyEvent *e)
{
    if (m_sel < 0 || m_verrou) { QWidget::keyPressEvent(e); return; }
    PlacementElt &c = m_p[m_sel];
    using namespace Disposition;
    switch (e->key()) {
    case Qt::Key_Delete: emit supprimer(); return;
    case Qt::Key_Left:  c.x = qMax(0, c.x - 1); break;
    case Qt::Key_Right: c.x = qMin(COLS - c.w, c.x + 1); break;
    case Qt::Key_Up:    c.y = qMax(0, c.y - 1); break;
    case Qt::Key_Down:  c.y = qMin(ROWS - c.h, c.y + 1); break;
    default: QWidget::keyPressEvent(e); return;
    }
    update();
    emit modifie();
}

// ═══════════════════════════════════════════════════════════════
//  Éditeur
// ═══════════════════════════════════════════════════════════════
EditeurDisposition::EditeurDisposition(QWidget *parent) : QWidget(parent)
{
    auto *h = new QHBoxLayout(this);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(8);

    // ── Palette ──
    auto *gauche = new QWidget(this);
    gauche->setObjectName("panneau");
    gauche->setFixedWidth(250);
    auto *gv = new QVBoxLayout(gauche);
    gv->setContentsMargins(8, 8, 8, 8);
    auto *lp = new QLabel(QString::fromUtf8("Éléments"), gauche); lp->setObjectName("sousTitre");
    gv->addWidget(lp);
    m_filtre = new QLineEdit(gauche);
    m_filtre->setPlaceholderText(QString::fromUtf8("Chercher un bouton…"));
    m_filtre->setClearButtonEnabled(true);
    gv->addWidget(m_filtre);
    m_palette = new QListWidget(gauche);
    m_palette->setIconSize(QSize(28, 28));
    gv->addWidget(m_palette, 1);
    auto *np = new QLabel(QString::fromUtf8("Double-clic ou « Ajouter » : l'élément est posé sur la page. "
                                            "Les boutons viennent de CNC12 (C:\\cncm\\resources\\vcp)."), gauche);
    np->setWordWrap(true); np->setObjectName("note");
    gv->addWidget(np);
    connect(m_filtre, &QLineEdit::textChanged, this, [this]{ remplirPalette(); });
    connect(m_palette, &QListWidget::itemDoubleClicked, this, [this]{ ajouterChoisi(); });
    h->addWidget(gauche);

    // ── Miniature ──
    auto *centre = new QWidget(this);
    centre->setObjectName("panneau");
    auto *cv = new QVBoxLayout(centre);
    cv->setContentsMargins(8, 8, 8, 8);
    auto *entete = new QHBoxLayout;
    auto *lt = new QLabel(QString::fromUtf8("Page Exécution"), centre); lt->setObjectName("titre");
    entete->addWidget(lt);
    entete->addStretch(1);
    m_lblVerrou = new QLabel(centre);
    m_lblVerrou->setObjectName("badge");
    entete->addWidget(m_lblVerrou);
    cv->addLayout(entete);
    m_toile = new ToileDisposition(centre);
    cv->addWidget(m_toile, 1);
    m_lblInfo = new QLabel(QString::fromUtf8("Glisser pour déplacer, tirer un bord ou un coin pour étirer (accroché à la grille). "
                                             "Flèches : déplacer d'une case. Suppr : retirer. 🔒 = obligatoire."), centre);
    m_lblInfo->setWordWrap(true); m_lblInfo->setObjectName("note");
    cv->addWidget(m_lblInfo);
    h->addWidget(centre, 1);
    connect(m_toile, &ToileDisposition::selection, this, [this]{ majProprietes(); });
    connect(m_toile, &ToileDisposition::modifie, this, [this]{ setModifie(true); majProprietes(); });
    connect(m_toile, &ToileDisposition::supprimer, this, [this]{ retirerChoisi(); });

    // ── Propriétés ──
    auto *droite = new QWidget(this);
    droite->setObjectName("panneau");
    droite->setFixedWidth(250);
    auto *dv = new QVBoxLayout(droite);
    dv->setContentsMargins(10, 8, 10, 8);
    dv->setSpacing(6);
    m_lblNom = new QLabel(QString::fromUtf8("Aucun élément choisi"), droite);
    m_lblNom->setObjectName("sousTitre");
    m_lblNom->setWordWrap(true);
    dv->addWidget(m_lblNom);
    auto *g = new QGridLayout;
    auto spin = [&](int ligne, int col, const QString &t, QSpinBox *&s, int max) {
        g->addWidget(new QLabel(t, droite), ligne, col * 2);
        s = new QSpinBox(droite);
        s->setRange(col == 1 ? 1 : 0, max);
        g->addWidget(s, ligne, col * 2 + 1);
        connect(s, qOverload<int>(&QSpinBox::valueChanged), this, [this]{
            if (m_maj) return;
            const int i = m_toile->choisi();
            if (i < 0) return;
            PlacementElt &e = m_toile->placements()[i];
            using namespace Disposition;
            e.x = qBound(0, m_sx->value(), COLS - 1);
            e.y = qBound(0, m_sy->value(), ROWS - 1);
            e.w = qBound(1, m_sw->value(), COLS - e.x);
            e.h = qBound(1, m_sh->value(), ROWS - e.y);
            m_toile->update();
            setModifie(true);
            majProprietes();
        });
    };
    spin(0, 0, "X", m_sx, Disposition::COLS - 1);
    spin(0, 1, "Larg.", m_sw, Disposition::COLS);
    spin(1, 0, "Y", m_sy, Disposition::ROWS - 1);
    spin(1, 1, "Haut.", m_sh, Disposition::ROWS);
    dv->addLayout(g);

    auto *lc = new QLabel(QString::fromUtf8("Couleurs"), droite); lc->setObjectName("sousTitre");
    dv->addWidget(lc);
    auto *hm = new QHBoxLayout;
    m_rbClair = new QRadioButton(QString::fromUtf8("Mode clair"), droite);
    m_rbSombre = new QRadioButton(QString::fromUtf8("Mode sombre"), droite);
    auto *grp = new QButtonGroup(this);
    grp->addButton(m_rbClair); grp->addButton(m_rbSombre);
    (Theme::sombre() ? m_rbSombre : m_rbClair)->setChecked(true);
    m_toile->setModeSombre(Theme::sombre());
    hm->addWidget(m_rbClair); hm->addWidget(m_rbSombre);
    dv->addLayout(hm);
    connect(m_rbSombre, &QRadioButton::toggled, this, [this](bool s){ m_toile->setModeSombre(s); majProprietes(); });
    const char *noms[3] = {"Cadre", "Fond", "Texte"};
    for (int k = 0; k < 3; ++k) {
        m_bCoul[k] = new QPushButton(QString::fromUtf8(noms[k]), droite);
        m_bCoul[k]->setFocusPolicy(Qt::NoFocus);
        connect(m_bCoul[k], &QPushButton::clicked, this, [this, k]{ choisirCouleur(k); });
        dv->addWidget(m_bCoul[k]);
    }
    m_bDefaut = new QPushButton(QString::fromUtf8("Couleurs d'origine"), droite);
    m_bDefaut->setFocusPolicy(Qt::NoFocus);
    connect(m_bDefaut, &QPushButton::clicked, this, [this]{
        const int i = m_toile->choisi();
        if (i < 0) return;
        const int m = m_rbSombre->isChecked() ? 1 : 0;
        PlacementElt &e = m_toile->placements()[i];
        e.cadre[m].clear(); e.fond[m].clear(); e.texte[m].clear();
        m_toile->update(); setModifie(true); majProprietes();
    });
    dv->addWidget(m_bDefaut);
    m_lblAlerte = new QLabel(droite);
    m_lblAlerte->setWordWrap(true);
    m_lblAlerte->setStyleSheet("color:#C62828;font-weight:bold;");
    dv->addWidget(m_lblAlerte);
    dv->addStretch(1);
    h->addWidget(droite);

    recharger();
}

void EditeurDisposition::recharger()
{
    bool v = true;
    m_toile->setPlacements(Disposition::charger("execution", &v));
    m_verrou = v;
    m_toile->setVerrou(m_verrou);
    setModifie(false);
    remplirPalette();
    majProprietes();
}

void EditeurDisposition::remplirPalette()
{
    m_palette->clear();
    QSet<QString> poses;
    for (const PlacementElt &e : m_toile->placements()) poses.insert(e.id);
    auto entete = [this](const QString &t) {
        auto *it = new QListWidgetItem(t, m_palette);
        it->setFlags(Qt::NoItemFlags);
        QFont f = it->font(); f.setBold(true); it->setFont(f);
    };
    const QString filtre = m_filtre->text().trimmed();
    entete(QString::fromUtf8("— Cadres EazySmartNC —"));
    for (const DefElement &d : Disposition::elementsExecution()) {
        if (!filtre.isEmpty() && !d.nom.contains(filtre, Qt::CaseInsensitive)) continue;
        auto *it = new QListWidgetItem(d.nom + (poses.contains(d.id) ? QString::fromUtf8("  (posé)") : QString()), m_palette);
        it->setData(Qt::UserRole, d.id);
        if (poses.contains(d.id)) it->setFlags(Qt::ItemIsEnabled);
    }
    const QVector<BoutonVcpDef> &vcp = CatalogueVcp::instance().boutons();
    entete(QString::fromUtf8("— Boutons Centroid (%1) —").arg(vcp.size()));
    if (vcp.isEmpty()) {
        auto *it = new QListWidgetItem(QString::fromUtf8("CNC12 introuvable sur ce PC"), m_palette);
        it->setFlags(Qt::NoItemFlags);
    }
    for (const BoutonVcpDef &b : vcp) {
        if (!filtre.isEmpty() && !b.libelle.contains(filtre, Qt::CaseInsensitive) && !b.nom.contains(filtre, Qt::CaseInsensitive)) continue;
        const QString id = "vcp:" + b.nom;
        auto *it = new QListWidgetItem(b.libelle + (poses.contains(id) ? QString::fromUtf8("  (posé)") : QString()), m_palette);
        if (!b.svg.isEmpty()) it->setIcon(QIcon(b.svg));
        it->setData(Qt::UserRole, id);
        it->setToolTip(b.nom);
        if (poses.contains(id)) it->setFlags(Qt::ItemIsEnabled);
    }
    m_palette->setEnabled(!m_verrou);
    m_filtre->setEnabled(!m_verrou);
}

void EditeurDisposition::ajouterChoisi()
{
    if (m_verrou) return;
    QListWidgetItem *it = m_palette->currentItem();
    if (!it || !(it->flags() & Qt::ItemIsSelectable)) return;
    const QString id = it->data(Qt::UserRole).toString();
    const DefElement *d = Disposition::definition(id);
    if (!d) return;
    QVector<PlacementElt> &p = m_toile->placements();
    for (const PlacementElt &e : p) if (e.id == id) return;
    PlacementElt n;
    n.id = id;
    n.w = Disposition::estVcp(id) ? 3 : qMax(d->minW, d->minW * 3 / 2);
    n.h = Disposition::estVcp(id) ? 3 : qMax(d->minH, d->minH * 3 / 2);
    // première place libre (de haut en bas, de gauche à droite)
    bool trouve = false;
    using namespace Disposition;
    for (int y = 0; y + n.h <= ROWS && !trouve; ++y)
        for (int x = 0; x + n.w <= COLS && !trouve; ++x) {
            const QRect r(x, y, n.w, n.h);
            bool libre = true;
            for (const PlacementElt &e : p) if (r.intersects(QRect(e.x, e.y, e.w, e.h))) { libre = false; break; }
            if (libre) { n.x = x; n.y = y; trouve = true; }
        }
    p << n;
    m_toile->choisir(p.size() - 1);
    setModifie(true);
    remplirPalette();
    if (!trouve) m_lblAlerte->setText(QString::fromUtf8("Plus de place libre : l'élément est posé en haut à gauche, par-dessus les autres. Déplace-le."));
}

void EditeurDisposition::retirerChoisi()
{
    if (m_verrou) return;
    const int i = m_toile->choisi();
    if (i < 0) return;
    QVector<PlacementElt> &p = m_toile->placements();
    const DefElement *d = Disposition::definition(p[i].id);
    if (d && d->obligatoire) {
        QMessageBox::information(this, QString::fromUtf8("Disposition"),
            QString::fromUtf8("« %1 » est obligatoire sur la page Exécution (sécurité) : on peut le déplacer ou l'étirer, pas le retirer.").arg(d->nom));
        return;
    }
    p.remove(i);
    m_toile->choisir(-1);
    m_toile->update();
    setModifie(true);
    remplirPalette();
}

void EditeurDisposition::origine()
{
    if (m_verrou) return;
    m_toile->setPlacements(Disposition::defautExecution());
    setModifie(true);
    remplirPalette();
}

void EditeurDisposition::basculerVerrou()
{
    m_verrou = !m_verrou;
    m_toile->setVerrou(m_verrou);
    remplirPalette();
    majProprietes();
    setModifie(true);
}

bool EditeurDisposition::enregistrer()
{
    for (int i = 0; i < m_toile->placements().size(); ++i)
        if (m_toile->chevauche(i)) {
            if (QMessageBox::question(this, QString::fromUtf8("Disposition"),
                    QString::fromUtf8("Des éléments se chevauchent (bord rouge). Enregistrer quand même ?")) != QMessageBox::Yes)
                return false;
            break;
        }
    if (!Disposition::enregistrer("execution", m_toile->placements(), m_verrou)) {
        QMessageBox::warning(this, QString::fromUtf8("Disposition"),
                             QString::fromUtf8("Impossible d'écrire %1").arg(Disposition::fichier()));
        return false;
    }
    setModifie(false);
    emit enregistre();
    return true;
}

void EditeurDisposition::setModifie(bool m)
{
    m_modifie = m;
    m_lblVerrou->setText(QString::fromUtf8(m_verrou ? "🔒 Verrouillée" : "🔓 Modifiable")
                         + (m ? QString::fromUtf8("  •  non enregistrée") : QString()));
    emit etatChange();
}

void EditeurDisposition::majProprietes()
{
    m_maj = true;
    const int i = m_toile->choisi();
    const bool ok = i >= 0 && i < m_toile->placements().size();
    for (QWidget *w : std::initializer_list<QWidget *>{m_sx, m_sy, m_sw, m_sh, m_bCoul[0], m_bCoul[1], m_bCoul[2], m_bDefaut})
        w->setEnabled(ok && !m_verrou);
    m_lblAlerte->clear();
    if (!ok) {
        m_lblNom->setText(QString::fromUtf8("Aucun élément choisi"));
        for (QPushButton *b : m_bCoul) b->setStyleSheet(QString());
        for (QSpinBox *s : {m_sx, m_sy, m_sw, m_sh}) s->setValue(0);
        m_maj = false;
        return;
    }
    const PlacementElt &e = m_toile->placements()[i];
    const DefElement *d = Disposition::definition(e.id);
    m_lblNom->setText((d ? d->nom : e.id) + (d && d->obligatoire ? QString::fromUtf8("  🔒 obligatoire") : QString()));
    m_sx->setValue(e.x); m_sy->setValue(e.y); m_sw->setValue(e.w); m_sh->setValue(e.h);
    const bool s = m_rbSombre->isChecked();
    const int m = s ? 1 : 0;
    const QString c[3] = { e.cadre[m].isEmpty() ? defCadre(e, s) : e.cadre[m],
                           e.fond[m].isEmpty()  ? defFond(e, s)  : e.fond[m],
                           e.texte[m].isEmpty() ? defTexte(e, s) : e.texte[m] };
    for (int k = 0; k < 3; ++k) {
        const QColor col(c[k]);
        m_bCoul[k]->setStyleSheet(QString("QPushButton{background:%1;color:%2;border:1px solid #7A8691;border-radius:4px;padding:5px;}")
                                  .arg(c[k], luminance(col) > 0.4 ? "#000" : "#FFF"));
    }
    verifierLisibilite();
    if (m_toile->chevauche(i))
        m_lblAlerte->setText(m_lblAlerte->text() + (m_lblAlerte->text().isEmpty() ? "" : "\n")
                             + QString::fromUtf8("Cet élément en chevauche un autre."));
    m_maj = false;
}

void EditeurDisposition::verifierLisibilite()
{
    const int i = m_toile->choisi();
    if (i < 0) return;
    const PlacementElt &e = m_toile->placements()[i];
    const bool s = m_rbSombre->isChecked();
    const int m = s ? 1 : 0;
    const QColor fond(e.fond[m].isEmpty() ? defFond(e, s) : e.fond[m]);
    const QColor texte(e.texte[m].isEmpty() ? defTexte(e, s) : e.texte[m]);
    if (contraste(fond, texte) < 3.0)
        m_lblAlerte->setText(QString::fromUtf8("Texte peu lisible sur ce fond : choisis des couleurs plus contrastées."));
}

void EditeurDisposition::choisirCouleur(int quoi)
{
    const int i = m_toile->choisi();
    if (i < 0 || m_verrou) return;
    PlacementElt &e = m_toile->placements()[i];
    const bool s = m_rbSombre->isChecked();
    const int m = s ? 1 : 0;
    QString *cible = quoi == 0 ? &e.cadre[m] : quoi == 1 ? &e.fond[m] : &e.texte[m];
    const QString actuel = !cible->isEmpty() ? *cible : quoi == 0 ? defCadre(e, s) : quoi == 1 ? defFond(e, s) : defTexte(e, s);
    const QColor c = QColorDialog::getColor(QColor(actuel), this, QString::fromUtf8("Couleur"));
    if (!c.isValid()) return;
    *cible = c.name();
    m_toile->update();
    setModifie(true);
    majProprietes();
}
