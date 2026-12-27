#pragma execution_character_set("utf-8")
#include "editionpage.h"
#include "blocvcp.h"
#include <QTimer>
#include <QDropEvent>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QElapsedTimer>
#include <QDebug>
#include "elementspage.h"
#include "cataloguevcp.h"
#include "theme.h"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QListWidget>
#include <QLineEdit>
#include <QLabel>
#include <QSpinBox>
#include <QPushButton>
#include <QComboBox>
#include <QColorDialog>
#include <QMessageBox>
#include <QBoxLayout>
#include <QFormLayout>
#include <QSet>
#include <cmath>

namespace {
const QSet<QString> &typesTexte()
{
    static const QSet<QString> s = {"titre_pos", "outil_nom", "avance", "vitesse", "pourcent",
                                    "temps", "nom_prog", "message", "etiquette"};
    return s;
}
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
}

// ═══════════════════════════════════════════════════════════════
//  Calque
// ═══════════════════════════════════════════════════════════════
CalqueEdition::CalqueEdition(EditionPage *ed, GrilleElements *grille)
    : QWidget(grille), m_ed(ed), m_grille(grille)
{
    setAcceptDrops(true);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setGeometry(grille->rect());
    show();
    raise();
    setFocus();
}

// Élément sous la souris : le plus petit qui contient le point (comme l'empilement
// de la page, où les petits sont devant) ; un cadre seulement s'il n'y a rien d'autre.
int CalqueEdition::elementSous(const QPoint &pos) const
{
    const QVector<PlacementElt> &pl = m_ed->placements();
    int best = -1, bestFond = -1;
    for (int i = 0; i < pl.size(); ++i) {
        if (!m_grille->rectCase(pl[i]).contains(pos)) continue;
        const DefElement *d = Disposition::definition(pl[i].id);
        int &b = (d && d->fond) ? bestFond : best;
        if (b < 0 || pl[i].w * pl[i].h < pl[b].w * pl[b].h) b = i;
    }
    return best >= 0 ? best : bestFond;
}

int CalqueEdition::poignee(const QRect &r, const QPoint &p) const
{
    const int m = 6;
    if (!r.adjusted(-m, -m, m, m).contains(p)) return 0;
    int b = 0;
    if (std::abs(p.x() - r.left())   < m) b |= 1;
    if (std::abs(p.x() - r.right())  < m) b |= 2;
    if (std::abs(p.y() - r.top())    < m) b |= 4;
    if (std::abs(p.y() - r.bottom()) < m) b |= 8;
    return b;
}

void CalqueEdition::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    // grille
    const QSizeF c = m_grille->tailleCase();
    p.setPen(QPen(QColor(0, 120, 255, 28), 1));
    for (int x = 0; x <= Disposition::COLS; x += 2) {
        const int px = qRound(6 + x * c.width());
        p.drawLine(px, 0, px, height());
    }
    for (int y = 0; y <= Disposition::ROWS; y += 2) {
        const int py = qRound(6 + y * c.height());
        p.drawLine(0, py, width(), py);
    }
    // contour et nom de chaque élément
    QFont f = font(); f.setPixelSize(10); f.setBold(true); p.setFont(f);
    const QVector<PlacementElt> &pl = m_ed->placements();
    for (int i = 0; i < pl.size(); ++i) {
        const QRect r = m_grille->rectCase(pl[i]);
        const DefElement *d = Disposition::definition(pl[i].id);
        const bool rouge = m_ed->chevauche(i);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(rouge ? QColor("#E53935") : QColor(0, 120, 255, 140), 1, Qt::DashLine));
        p.drawRect(r.adjusted(0, 0, -1, -1));
        if (i != m_ed->choisi() && i != m_survol) continue;     // le nom : élément choisi ou survolé
        QString nom = Disposition::estBlocVcp(pl[i].id) ? Disposition::nomVcpBiblio(Disposition::cleBloc(pl[i].id))
                                                        : (d ? d->nom : pl[i].id);
        if (d && d->obligatoire) nom += QString::fromUtf8(" 🔒");
        const QRect rn(r.left() + 2, r.top() + 2, qMin(r.width() - 4, p.fontMetrics().horizontalAdvance(nom) + 8), 14);
        p.fillRect(rn, QColor(0, 90, 200, 170));
        p.setPen(Qt::white);
        p.drawText(rn.adjusted(4, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(nom, Qt::ElideRight, rn.width() - 6));
    }
    const int s = m_ed->choisi();
    if (s >= 0 && s < pl.size()) {
        const QRect r = m_grille->rectCase(pl[s]);
        p.setPen(QPen(QColor("#FF9A2E"), 3));
        p.setBrush(QColor(255, 154, 46, 30));
        p.drawRect(r.adjusted(0, 0, -1, -1));
        p.setBrush(QColor("#FF9A2E")); p.setPen(Qt::NoPen);
        for (QPoint q : {r.topLeft(), r.topRight(), r.bottomLeft(), r.bottomRight(),
                         QPoint(r.center().x(), r.top()), QPoint(r.center().x(), r.bottom()),
                         QPoint(r.left(), r.center().y()), QPoint(r.right(), r.center().y())})
            p.drawRect(QRect(q - QPoint(5, 5), QSize(10, 10)));
    }
}

// Taille mini d'un cadre : assez pour que rien de ce qu'il contient ne passe sous sa taille mini
static int minGroupe(const PlacementElt &av, const QVector<PlacementElt> &enfAv, bool horiz)
{
    const DefElement *d = Disposition::definition(av.id);
    int mn = d ? (horiz ? d->minW : d->minH) : 1;
    const int tot = horiz ? av.w : av.h;
    for (const PlacementElt &e : enfAv) {
        const DefElement *de = Disposition::definition(e.id);
        const int me = de ? (horiz ? de->minW : de->minH) : 1, te = horiz ? e.w : e.h;
        if (te > 0 && me > te) continue;                 // déjà plus petit que son mini : on ne bloque pas
        if (te > 0) mn = qMax(mn, int(std::ceil(double(tot) * me / te - 1e-9)));
    }
    return qMin(mn, tot);
}

// Glisser un élément de la liste du panneau sur la page
void CalqueEdition::dragEnterEvent(QDragEnterEvent *e)
{
    if (e->source() == m_ed->liste() && !m_ed->idListeChoisi().isEmpty()) e->acceptProposedAction();
}

void CalqueEdition::dragMoveEvent(QDragMoveEvent *e)
{
    if (e->source() == m_ed->liste()) e->acceptProposedAction();
}

void CalqueEdition::dropEvent(QDropEvent *e)
{
    if (e->source() != m_ed->liste()) return;
    const QString id = m_ed->idListeChoisi();
    if (id.isEmpty()) return;
    e->acceptProposedAction();
    m_ed->ajouterId(id, m_grille->caseSous(e->position().toPoint()));
}

void CalqueEdition::mousePressEvent(QMouseEvent *e)
{
    setFocus();
    const QPoint pos = e->position().toPoint();
    QVector<PlacementElt> &pl = m_ed->placements();
    const int s = m_ed->choisi();
    if (s >= 0 && s < pl.size()) {
        const int b = poignee(m_grille->rectCase(pl[s]), pos);
        if (b) {
            m_mode = b; m_case0 = m_grille->caseSous(pos); m_avant = pl[s]; prendreEnfants(s);
            m_lienX = Lien(); m_lienY = Lien();
            if (estLibre(s)) {
                if (b & 1) prendreLien(s, true, m_avant.x);
                if (b & 2) prendreLien(s, true, m_avant.x + m_avant.w);
                if (b & 4) prendreLien(s, false, m_avant.y);
                if (b & 8) prendreLien(s, false, m_avant.y + m_avant.h);
            }
            return;
        }
    }
    const int trouve = elementSous(pos);
    m_ed->choisir(trouve);
    if (trouve >= 0) { m_mode = -1; m_case0 = m_grille->caseSous(pos); m_avant = pl[trouve]; m_survol = -1; prendreEnfants(trouve); }
}

void CalqueEdition::mouseMoveEvent(QMouseEvent *e)
{
    const QPoint pos = e->position().toPoint();
    QVector<PlacementElt> &pl = m_ed->placements();
    const int s = m_ed->choisi();
    if (!m_mode || s < 0 || s >= pl.size()) {
        const int sv = elementSous(pos);
        if (sv != m_survol) { m_survol = sv; update(); }
        int b = (s >= 0 && s < pl.size()) ? poignee(m_grille->rectCase(pl[s]), pos) : 0;
        const bool fdiag = ((b & 1) && (b & 4)) || ((b & 2) && (b & 8));
        if ((b & 3) && (b & 12)) setCursor(fdiag ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
        else if (b & 3) setCursor(Qt::SizeHorCursor);
        else if (b & 12) setCursor(Qt::SizeVerCursor);
        else unsetCursor();
        return;
    }
    const QPoint c = m_grille->caseSous(pos);
    const int dx = c.x() - m_case0.x(), dy = c.y() - m_case0.y();
    PlacementElt n = m_avant;
    const int mw = minGroupe(n, m_enfantsAvant, true), mh = minGroupe(n, m_enfantsAvant, false);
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
        // 27/12/2026 : bloc Mon VCP : il garde les proportions du VCP. Le cadre
        // d'édition suit la forme du VCP (avant, des marges vides apparaissaient
        // autour quand on l'étirait dans un seul sens).
        if (Disposition::estBlocVcp(n.id)) {
            static QString cleVue; static QRectF boite;
            const QString cle = Disposition::cleBloc(n.id);
            if (cle != cleVue || boite.isNull()) { cleVue = cle; boite = Disposition::boiteVcp(cle); }
            const QSizeF tc = m_grille->tailleCase();
            if (!boite.isEmpty() && tc.width() > 0 && tc.height() > 0) {
                // largeur / hauteur du VCP en pixels (toile de l'atelier : 0,47 de large pour 1 de haut)
                const double R = (boite.width() * BlocVcpElt::RAPPORT_TOILE / COLS) / (boite.height() / double(ROWS));
                const bool horiz = m_mode & 3, vert = m_mode & 12;
                int w = x1 - x0, h = y1 - y0;
                if (horiz) h = qMax(mh, qRound(w * tc.width() / R / tc.height()));
                else if (vert) w = qMax(mw, qRound(h * tc.height() * R / tc.width()));
                // dans la page : si ça déborde, on réduit les deux en gardant la forme
                const int maxW = (m_mode & 1) ? x1 : COLS - x0, maxH = (m_mode & 4) ? y1 : ROWS - y0;
                if (w > maxW) { w = maxW; h = qMax(mh, qRound(w * tc.width() / R / tc.height())); }
                if (h > maxH) { h = maxH; w = qMax(mw, qRound(h * tc.height() * R / tc.width())); }
                if (m_mode & 1) x0 = x1 - w; else x1 = x0 + w;
                if (m_mode & 4) y0 = y1 - h; else y1 = y0 + h;
            }
        }
        // limite partagée : bornée pour que chaque voisin garde sa taille mini
        if (m_lienX.actif) {
            int &v = (m_mode & 1) ? x0 : x1;
            v = bornerLien(m_lienX, true, v);
            appliquerLien(m_lienX, true, v);
        }
        if (m_lienY.actif) {
            int &v = (m_mode & 4) ? y0 : y1;
            v = bornerLien(m_lienY, false, v);
            appliquerLien(m_lienY, false, v);
        }
        n.x = x0; n.y = y0; n.w = x1 - x0; n.h = y1 - y0;
    }
    PlacementElt &cur = pl[s];
    if (n.x != cur.x || n.y != cur.y || n.w != cur.w || n.h != cur.h) {
        cur.x = n.x; cur.y = n.y; cur.w = n.w; cur.h = n.h;
        bougerEnfants(m_avant, cur);
        m_ed->modifie();
    }
}

void CalqueEdition::mouseReleaseEvent(QMouseEvent *)
{
    m_mode = 0; m_enfants.clear(); m_enfantsAvant.clear();
    m_lienX = Lien(); m_lienY = Lien();
}

bool CalqueEdition::estLibre(int i) const
{
    const QVector<PlacementElt> &pl = m_ed->placements();
    const QRect r(pl[i].x, pl[i].y, pl[i].w, pl[i].h);
    for (int j = 0; j < pl.size(); ++j) {
        if (j == i) continue;
        const DefElement *d = Disposition::definition(pl[j].id);
        if (d && d->fond && QRect(pl[j].x, pl[j].y, pl[j].w, pl[j].h).contains(r)) return false;
    }
    return true;
}

// Cherche tout ce qui touche la limite (de proche en proche le long de la ligne) :
// d'un côté ça grandit, de l'autre ça rétrécit, comme un séparateur.
void CalqueEdition::prendreLien(int s, bool horiz, int ligne)
{
    const QVector<PlacementElt> &pl = m_ed->placements();
    const int lim = horiz ? Disposition::COLS : Disposition::ROWS;
    if (ligne <= 0 || ligne >= lim) return;
    auto a0 = [&](const PlacementElt &e) { return horiz ? e.y : e.x; };
    auto a1 = [&](const PlacementElt &e) { return horiz ? e.y + e.h : e.x + e.w; };
    auto debut = [&](const PlacementElt &e) { return horiz ? e.x : e.y; };
    auto fin = [&](const PlacementElt &e) { return horiz ? e.x + e.w : e.y + e.h; };
    QVector<bool> pris(pl.size(), false);
    pris[s] = true;
    int seg0 = a0(pl[s]), seg1 = a1(pl[s]);
    QVector<int> liste{ s };
    for (bool encore = true; encore; ) {
        encore = false;
        for (int i = 0; i < pl.size(); ++i) {
            if (pris[i] || m_enfants.contains(i)) continue;
            if (fin(pl[i]) != ligne && debut(pl[i]) != ligne) continue;
            if (a1(pl[i]) <= seg0 || a0(pl[i]) >= seg1) continue;
            if (!estLibre(i)) continue;
            pris[i] = true; liste << i; encore = true;
            seg0 = qMin(seg0, a0(pl[i])); seg1 = qMax(seg1, a1(pl[i]));
        }
    }
    if (liste.size() < 2) return;
    Lien l; l.actif = true; l.ligne = ligne;
    for (int i : liste) {
        if (i == s) continue;                 // l'élément tiré est géré à part
        Membre m; m.idx = i; m.av = pl[i]; m.cote = (fin(pl[i]) == ligne);
        const DefElement *d = Disposition::definition(pl[i].id);
        if (d && d->fond) {
            const QRect rc(pl[i].x, pl[i].y, pl[i].w, pl[i].h);
            for (int k = 0; k < pl.size(); ++k)
                if (k != i && rc.contains(QRect(pl[k].x, pl[k].y, pl[k].w, pl[k].h))) { m.enf << k; m.enfAv << pl[k]; }
        }
        l.m << m;
    }
    (horiz ? m_lienX : m_lienY) = l;
}

int CalqueEdition::bornerLien(const Lien &l, bool horiz, int v) const
{
    int lo = 0, hi = horiz ? Disposition::COLS : Disposition::ROWS;
    for (const Membre &m : l.m) {
        const int mn = minGroupe(m.av, m.enfAv, horiz);
        if (m.cote) lo = qMax(lo, (horiz ? m.av.x : m.av.y) + mn);
        else        hi = qMin(hi, (horiz ? m.av.x + m.av.w : m.av.y + m.av.h) - mn);
    }
    return lo > hi ? l.ligne : qBound(lo, v, hi);
}

void CalqueEdition::appliquerLien(const Lien &l, bool horiz, int v)
{
    QVector<PlacementElt> &pl = m_ed->placements();
    for (const Membre &m : l.m) {
        PlacementElt n = m.av;
        if (horiz) { if (m.cote) n.w = v - n.x; else { n.w = n.x + n.w - v; n.x = v; } }
        else       { if (m.cote) n.h = v - n.y; else { n.h = n.y + n.h - v; n.y = v; } }
        PlacementElt &e = pl[m.idx];
        e.x = n.x; e.y = n.y; e.w = n.w; e.h = n.h;
        echelle(pl, m.enf, m.enfAv, m.av, n);
    }
}

// Un cadre est un groupe : ce qui est entièrement dedans le suit quand on le
// déplace, et grandit / rétrécit avec lui quand on l'étire.
void CalqueEdition::prendreEnfants(int cadre)
{
    m_enfants.clear();
    m_enfantsAvant.clear();
    const QVector<PlacementElt> &pl = m_ed->placements();
    const DefElement *d = Disposition::definition(pl[cadre].id);
    if (!d || !d->fond) return;
    const QRect rc(pl[cadre].x, pl[cadre].y, pl[cadre].w, pl[cadre].h);
    for (int i = 0; i < pl.size(); ++i) {
        if (i == cadre) continue;
        if (rc.contains(QRect(pl[i].x, pl[i].y, pl[i].w, pl[i].h))) {
            m_enfants << i;
            m_enfantsAvant << pl[i];
        }
    }
}

void CalqueEdition::groupeUneFois(int cadre, const PlacementElt &avant)
{
    QVector<PlacementElt> &pl = m_ed->placements();
    const PlacementElt apres = pl[cadre];
    pl[cadre] = avant;                     // les enfants se cherchent dans l'ancien rectangle
    prendreEnfants(cadre);
    pl[cadre] = apres;
    bougerEnfants(avant, apres);
    m_enfants.clear(); m_enfantsAvant.clear();
}

void CalqueEdition::bougerEnfants(const PlacementElt &a, const PlacementElt &n)
{
    echelle(m_ed->placements(), m_enfants, m_enfantsAvant, a, n);
}

void CalqueEdition::echelle(QVector<PlacementElt> &pl, const QVector<int> &enf, const QVector<PlacementElt> &enfAv,
                            const PlacementElt &a, const PlacementElt &n)
{
    if (enf.isEmpty() || a.w <= 0 || a.h <= 0) return;
    const double sx = double(n.w) / a.w, sy = double(n.h) / a.h;
    for (int k = 0; k < enf.size(); ++k) {
        const PlacementElt &e0 = enfAv[k];
        PlacementElt &e = pl[enf[k]];
        const DefElement *d = Disposition::definition(e.id);
        const int mw = d ? d->minW : 1, mh = d ? d->minH : 1;
        // bords gauche/haut et droit/bas mis à l'échelle : les écarts entre éléments restent proportionnels
        const int x0 = n.x + qRound((e0.x - a.x) * sx), x1 = n.x + qRound((e0.x + e0.w - a.x) * sx);
        const int y0 = n.y + qRound((e0.y - a.y) * sy), y1 = n.y + qRound((e0.y + e0.h - a.y) * sy);
        e.x = qBound(0, x0, Disposition::COLS - 1);
        e.y = qBound(0, y0, Disposition::ROWS - 1);
        e.w = qBound(qMin(mw, Disposition::COLS - e.x), x1 - x0, Disposition::COLS - e.x);
        e.h = qBound(qMin(mh, Disposition::ROWS - e.y), y1 - y0, Disposition::ROWS - e.y);
    }
}

void CalqueEdition::keyPressEvent(QKeyEvent *e)
{
    QVector<PlacementElt> &pl = m_ed->placements();
    const int s = m_ed->choisi();
    if (s < 0 || s >= pl.size()) { QWidget::keyPressEvent(e); return; }
    if (e->key() == Qt::Key_Delete) { m_ed->retirerChoisi(); return; }
    prendreEnfants(s);
    const PlacementElt avant = pl[s];
    PlacementElt &c = pl[s];
    using namespace Disposition;
    switch (e->key()) {
    case Qt::Key_Left:  c.x = qMax(0, c.x - 1); break;
    case Qt::Key_Right: c.x = qMin(COLS - c.w, c.x + 1); break;
    case Qt::Key_Up:    c.y = qMax(0, c.y - 1); break;
    case Qt::Key_Down:  c.y = qMin(ROWS - c.h, c.y + 1); break;
    default: QWidget::keyPressEvent(e); m_enfants.clear(); return;
    }
    // le groupe ne sort pas de la page : un enfant au bord bloque le déplacement
    bougerEnfants(avant, c);
    m_enfants.clear(); m_enfantsAvant.clear();
    m_ed->modifie();
}

// ═══════════════════════════════════════════════════════════════
//  Panneau
// ═══════════════════════════════════════════════════════════════
EditionPage::EditionPage(HoteDisposition *hote) : QFrame(hote->hoteWidget()), m_hote(hote), m_page(hote->hoteWidget())
{
    m_p = hote->grille()->placements();
    setObjectName("panneauEdition");
    setStyleSheet(
        "#panneauEdition{background:#232B32;border:2px solid #FF9A2E;border-radius:8px;}"
        "#panneauEdition QLabel{color:#E6EBE6;background:transparent;}"
        "#panneauEdition QLabel#titreEd{font-size:11pt;font-weight:bold;color:#FF9A2E;}"
        "#panneauEdition QLabel#sousEd{font-weight:bold;color:#A6CE39;}"
        "#panneauEdition QListWidget{background:#1B2127;color:#E6EBE6;border:1px solid #3A4651;}"
        "#panneauEdition QLineEdit,#panneauEdition QSpinBox,#panneauEdition QComboBox{background:#141A20;color:#E6EBE6;border:1px solid #3A4651;padding:2px;}"
        "#panneauEdition QRadioButton{color:#E6EBE6;background:transparent;spacing:4px;}"
        "#panneauEdition QPushButton{background:#2E3943;color:#E6EBE6;border:1px solid #4A5763;border-radius:4px;padding:5px;}"
        "#panneauEdition QPushButton:disabled{color:#5B6B7A;}"
        "#panneauEdition QPushButton#vert{background:#A6CE39;color:#1E2A0A;font-weight:bold;}");
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(10, 8, 10, 8);
    v->setSpacing(5);

    auto *ht = new QHBoxLayout;
    auto *lt = new QLabel(QString::fromUtf8("Modifier la page ") + Disposition::nomPage(m_hote->nomPageDisposition()), this); lt->setObjectName("titreEd");
    ht->addWidget(lt, 1);
    // 25/12/2026 : le panneau se déplace (glisser son titre) et se réduit à sa
    // barre de titre, pour régler ce qui est dessous
    m_titre = lt;
    lt->setCursor(Qt::SizeAllCursor);
    lt->setToolTip(QString::fromUtf8("Glisser ici pour déplacer le panneau"));
    lt->installEventFilter(this);
    m_bReduire = new QPushButton(QString::fromUtf8("▁"), this);
    m_bReduire->setToolTip(QString::fromUtf8("Réduire / agrandir le panneau"));
    m_bReduire->setFocusPolicy(Qt::NoFocus);
    m_bReduire->setFixedWidth(34);
    connect(m_bReduire, &QPushButton::clicked, this, [this]{ reduire(!m_reduit); });
    ht->addWidget(m_bReduire);
    m_bCote = new QPushButton(QString::fromUtf8("◀ ▶"), this);
    m_bCote->setToolTip(QString::fromUtf8("Ranger le panneau contre un bord (gauche / droite)"));
    m_bCote->setFocusPolicy(Qt::NoFocus);
    connect(m_bCote, &QPushButton::clicked, this, [this]{
        if (m_libre) m_libre = false; else m_aDroite = !m_aDroite;
        placerPanneau();
    });
    ht->addWidget(m_bCote);
    v->addLayout(ht);

    // palette
    m_filtre = new QLineEdit(this);
    m_filtre->setPlaceholderText(QString::fromUtf8("Chercher un élément ou un bouton…"));
    m_filtre->setClearButtonEnabled(true);
    v->addWidget(m_filtre);
    m_palette = new QListWidget(this);
    m_palette->setDragEnabled(true);                // glisser un bouton de la liste sur la page
    m_palette->setDragDropMode(QAbstractItemView::DragOnly);
    m_palette->setDefaultDropAction(Qt::CopyAction);
    m_palette->setIconSize(QSize(22, 22));
    v->addWidget(m_palette, 1);
    connect(m_filtre, &QLineEdit::textChanged, this, [this]{ remplirPalette(); });
    connect(m_palette, &QListWidget::itemDoubleClicked, this, [this]{ ajouterChoisi(); });
    auto *ha = new QHBoxLayout;
    auto *bAj = new QPushButton(QString::fromUtf8("Ajouter"), this);
    auto *bRe = new QPushButton(QString::fromUtf8("Retirer"), this);
    for (auto *b : {bAj, bRe}) { b->setFocusPolicy(Qt::NoFocus); ha->addWidget(b); }
    connect(bAj, &QPushButton::clicked, this, [this]{ ajouterChoisi(); });
    connect(bRe, &QPushButton::clicked, this, [this]{ retirerChoisi(); });
    v->addLayout(ha);

    // propriétés
    m_lblNom = new QLabel(QString::fromUtf8("Clique sur un élément de la page"), this);
    m_lblNom->setObjectName("sousEd");
    m_lblNom->setWordWrap(true);
    v->addWidget(m_lblNom);
    auto *g = new QGridLayout;
    g->setHorizontalSpacing(4); g->setVerticalSpacing(3);
    auto spin = [&](int l, int c, const QString &t, QSpinBox *&s, int min, int max) {
        g->addWidget(new QLabel(t, this), l, c * 2);
        s = new QSpinBox(this); s->setRange(min, max);
        g->addWidget(s, l, c * 2 + 1);
        connect(s, qOverload<int>(&QSpinBox::valueChanged), this, [this]{
            if (m_maj || m_sel < 0) return;
            const PlacementElt avant = m_p[m_sel];
            PlacementElt &e = m_p[m_sel];
            using namespace Disposition;
            e.x = qBound(0, m_sx->value(), COLS - 1); e.y = qBound(0, m_sy->value(), ROWS - 1);
            e.w = qBound(1, m_sw->value(), COLS - e.x); e.h = qBound(1, m_sh->value(), ROWS - e.y);
            m_calque->groupeUneFois(m_sel, avant);       // un cadre emmène ce qu'il contient
            modifie();
        });
    };
    spin(0, 0, "X", m_sx, 0, Disposition::COLS - 1);
    spin(0, 1, "Larg.", m_sw, 1, Disposition::COLS);
    spin(1, 0, "Y", m_sy, 0, Disposition::ROWS - 1);
    spin(1, 1, "Haut.", m_sh, 1, Disposition::ROWS);
    v->addLayout(g);

    auto *form = new QFormLayout;
    form->setHorizontalSpacing(6); form->setVerticalSpacing(3);
    m_texte = new QLineEdit(this);
    connect(m_texte, &QLineEdit::textEdited, this, [this](const QString &t){ setOption("texte", t); });
    m_mode = new QComboBox(this);
    m_mode->addItem(QString::fromUtf8("Suit la bascule"), "bascule");
    m_mode->addItem(QString::fromUtf8("Pièce"), "piece");
    m_mode->addItem(QString::fromUtf8("Machine"), "machine");
    m_mode->addItem(QString::fromUtf8("Reste à parcourir"), "reste");
    connect(m_mode, qOverload<int>(&QComboBox::activated), this, [this]{ setOption("mode", m_mode->currentData().toString()); });
    m_style = new QComboBox(this);
    m_style->addItem(QString::fromUtf8("Page Exécution"), "");
    m_style->addItem(QString::fromUtf8("DRO manuel (cadre bleu)"), "manuel");
    connect(m_style, qOverload<int>(&QComboBox::activated), this, [this]{ setOption("style", m_style->currentData().toString()); });
    // bouton Centroid : même bouton (même jog CNC12), deux dessins
    m_styleVcp = new QComboBox(this);
    m_styleVcp->addItem(QString::fromUtf8("Image Centroid"), "");
    m_styleVcp->addItem(QString::fromUtf8("EazySmartNC (texte)"), "eazy");
    connect(m_styleVcp, qOverload<int>(&QComboBox::activated), this, [this]{ setOption("style", m_styleVcp->currentData().toString()); });
    m_align = new QComboBox(this);
    m_align->addItem(QString::fromUtf8("À gauche"), "");
    m_align->addItem(QString::fromUtf8("Au centre"), "c");
    m_align->addItem(QString::fromUtf8("À droite"), "d");
    connect(m_align, qOverload<int>(&QComboBox::activated), this, [this]{ setOption("align", m_align->currentData().toString()); });
    m_police = new QSpinBox(this);
    m_police->setRange(0, 200);
    m_police->setSpecialValueText(QString::fromUtf8("auto (suit le cadre)"));
    m_police->setSuffix(" px");
    connect(m_police, qOverload<int>(&QSpinBox::valueChanged), this, [this](int v){
        if (!m_maj) setOption("police", v > 0 ? QString::number(v) : QString());
    });
    auto ligne = [&](const QString &t, QWidget *w, QWidget *&lab) {
        auto *l = new QLabel(t, this); lab = l; form->addRow(l, w);
    };
    ligne(QString::fromUtf8("Texte"), m_texte, m_lTexte);
    ligne(QString::fromUtf8("Cote"), m_mode, m_lMode);
    ligne(QString::fromUtf8("Style"), m_style, m_lStyle);
    ligne(QString::fromUtf8("Dessin"), m_styleVcp, m_lStyleVcp);
    ligne(QString::fromUtf8("Alignement"), m_align, m_lAlign);
    ligne(QString::fromUtf8("Police"), m_police, m_lPolice);
    v->addLayout(form);

    auto *hm = new QHBoxLayout;
    hm->addWidget(new QLabel(QString::fromUtf8("Couleurs pour"), this));
    m_modeCoul = new QComboBox(this);
    m_modeCoul->addItem(QString::fromUtf8("le mode clair"));
    m_modeCoul->addItem(QString::fromUtf8("le mode sombre"));
    m_modeCoul->setCurrentIndex(Theme::sombre() ? 1 : 0);
    hm->addWidget(m_modeCoul, 1);
    v->addLayout(hm);
    connect(m_modeCoul, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]{ majProprietes(); });
    auto *hc = new QHBoxLayout;
    const char *noms[3] = {"Cadre", "Fond", "Texte"};
    for (int k = 0; k < 3; ++k) {
        m_bCoul[k] = new QPushButton(QString::fromUtf8(noms[k]), this);
        m_bCoul[k]->setFocusPolicy(Qt::NoFocus);
        connect(m_bCoul[k], &QPushButton::clicked, this, [this, k]{ choisirCouleur(k); });
        hc->addWidget(m_bCoul[k]);
    }
    v->addLayout(hc);
    m_bDefaut = new QPushButton(QString::fromUtf8("Couleurs d'origine"), this);
    m_bDefaut->setFocusPolicy(Qt::NoFocus);
    connect(m_bDefaut, &QPushButton::clicked, this, [this]{
        if (m_sel < 0) return;
        const int m = sombre() ? 1 : 0;
        m_p[m_sel].cadre[m].clear(); m_p[m_sel].fond[m].clear(); m_p[m_sel].texte[m].clear();
        modifie();
    });
    v->addWidget(m_bDefaut);
    // 27/12/2026 : bloc Mon VCP : ses boutons se règlent pour cette page seule
    m_bVcpPage = new QPushButton(QString::fromUtf8("🔓 Modifier ce VCP dans l'atelier…"), this);
    m_bVcpPage->setFocusPolicy(Qt::NoFocus);
    m_bVcpPage->setToolTip(QString::fromUtf8("Enregistre la page puis ouvre l'atelier sur ce VCP (déplacer, étirer, "
                                             "ajouter des boutons). Pour une variante propre à cette page : « Dupliquer » dans l'atelier."));
    m_bVcpPage->hide();
    connect(m_bVcpPage, &QPushButton::clicked, this, [this] {
        if (m_sel < 0 || m_sel >= m_p.size()) return;
        const QString cle = Disposition::cleBloc(m_p[m_sel].id);
        finir(true);                                     // le cadre du bloc reste où il est
        if (ouvrirVcpPage) QTimer::singleShot(0, [cle] { ouvrirVcpPage(cle); });
    });
    v->addWidget(m_bVcpPage);
    m_lblAlerte = new QLabel(this);
    m_lblAlerte->setWordWrap(true);
    m_lblAlerte->setStyleSheet("color:#FF7070;font-weight:bold;");
    v->addWidget(m_lblAlerte);

    // fin
    auto *hf = new QHBoxLayout;
    auto *bOr = new QPushButton(QString::fromUtf8("D'origine"), this);
    auto *bAn = new QPushButton(QString::fromUtf8("Annuler"), this);
    auto *bEn = new QPushButton(QString::fromUtf8("Enregistrer"), this);
    bEn->setObjectName("vert");
    bOr->setToolTip(QString::fromUtf8("Revenir à la disposition d'origine (pas encore enregistrée)"));
    bEn->setToolTip(QString::fromUtf8("Enregistrer et verrouiller la disposition"));
    for (auto *b : {bOr, bAn, bEn}) { b->setFocusPolicy(Qt::NoFocus); hf->addWidget(b); }
    connect(bOr, &QPushButton::clicked, this, [this]{
        m_p = Disposition::defaut(m_hote->nomPageDisposition()); m_sel = -1; modifie(); remplirPalette();
    });
    connect(bAn, &QPushButton::clicked, this, [this]{ finir(false); });
    connect(bEn, &QPushButton::clicked, this, [this]{ finir(true); });
    v->addLayout(hf);
    auto *aide = new QLabel(QString::fromUtf8("Glisser : déplacer · bords / coins : étirer · flèches : une case · Suppr : retirer"), this);
    aide->setWordWrap(true);
    aide->setStyleSheet("color:#8C9AA7;font-size:8pt;");
    v->addWidget(aide);

    m_calque = new CalqueEdition(this, hote->grille());
    connect(hote->grille(), &GrilleElements::placementsAppliques, this, [this]{ if (m_calque) { m_calque->raise(); m_calque->update(); } });
    hote->grille()->installEventFilter(this);
    m_page->installEventFilter(this);
    placerPanneau();
    remplirPalette();
    majProprietes();
    show();
    raise();
}

EditionPage::~EditionPage()
{
    delete m_calque;                 // tout de suite : il ne doit plus se peindre avec une page d'édition détruite
    m_calque = nullptr;
}

std::function<void(const QString &)> EditionPage::ouvrirVcpPage;
QString EditionPage::nomPage() const { return m_hote ? m_hote->nomPageDisposition() : QString(); }

bool EditionPage::sombre() const { return m_modeCoul && m_modeCoul->currentIndex() == 1; }

void EditionPage::reduire(bool r)
{
    if (r == m_reduit) return;
    m_reduit = r;
    if (r) {
        m_caches.clear();
        for (QWidget *w : findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly))
            if (w != m_titre && w != m_bReduire && w != m_bCote && w->isVisible()) { m_caches << w; w->hide(); }
    } else {
        for (QWidget *w : std::as_const(m_caches)) if (w) w->show();
        m_caches.clear();
    }
    m_bReduire->setText(r ? QString::fromUtf8("▢") : QString::fromUtf8("▁"));
    placerPanneau();
}

bool EditionPage::eventFilter(QObject *o, QEvent *e)
{
    if (o == m_titre) {
        auto *me = static_cast<QMouseEvent *>(e);
        if (e->type() == QEvent::MouseButtonPress && me->button() == Qt::LeftButton) {
            m_glisse = true;
            m_decalage = me->globalPosition().toPoint() - pos();
            return true;
        }
        if (e->type() == QEvent::MouseMove && m_glisse) {
            m_libre = true;
            m_posLibre = me->globalPosition().toPoint() - m_decalage;
            placerPanneau();
            return true;
        }
        if (e->type() == QEvent::MouseButtonRelease) { m_glisse = false; return true; }
        if (e->type() == QEvent::MouseButtonDblClick) { reduire(!m_reduit); return true; }
    }
    if (e->type() == QEvent::Resize) {
        if (o == m_hote->grille() && m_calque) m_calque->setGeometry(m_hote->grille()->rect());
        if (o == m_page) placerPanneau();
    }
    return QFrame::eventFilter(o, e);
}

void EditionPage::placerPanneau()
{
    const int w = 320;
    const int h = m_reduit ? 44 : m_page->height() - 16;
    if (m_libre) {
        // libre : là où on l'a posé, sans sortir de la page
        // ouvert : au moins 560 px de haut, pour que la liste reste lisible
        const int hLibre = m_reduit ? h
                         : qMin(h, qMax(560, m_page->height() - m_posLibre.y() - 8));
        const int x = qBound(0, m_posLibre.x(), qMax(0, m_page->width() - w));
        const int y = qBound(0, m_posLibre.y(), qMax(0, m_page->height() - hLibre - 4));
        setGeometry(x, y, w, hLibre);
    } else {
        setGeometry(m_aDroite ? m_page->width() - w - 8 : 8, 8, w, h);
    }
    raise();
}

bool EditionPage::chevauche(int i) const
{
    if (i < 0 || i >= m_p.size()) return false;
    const DefElement *di = Disposition::definition(m_p[i].id);
    if (di && di->superpose) return false;
    const QRect a(m_p[i].x, m_p[i].y, m_p[i].w, m_p[i].h);
    for (int j = 0; j < m_p.size(); ++j) {
        if (j == i) continue;
        const DefElement *dj = Disposition::definition(m_p[j].id);
        if (dj && dj->superpose) continue;
        if (a.intersects(QRect(m_p[j].x, m_p[j].y, m_p[j].w, m_p[j].h))) return true;
    }
    return false;
}

void EditionPage::choisir(int i)
{
    m_sel = i;
    majProprietes();
    if (m_calque) m_calque->update();
}

bool EditionPage::aDesModifs() const
{
    auto txt = [](const QVector<PlacementElt> &v) {
        QStringList l;
        for (const PlacementElt &e : v)
            l << QString("%1|%2,%3,%4,%5|%6|%7|%8|%9|%10|%11|%12").arg(e.id).arg(e.x).arg(e.y).arg(e.w).arg(e.h)
                     .arg(e.options, e.cadre[0], e.cadre[1], e.fond[0], e.fond[1], e.texte[0], e.texte[1]);
        return l.join('\n');
    };
    return txt(m_p) != txt(Disposition::charger(m_hote->nomPageDisposition()));
}

void EditionPage::modifie()
{
    m_hote->appliquerDisposition(m_p);
    majProprietes();
    if (m_calque) { m_calque->raise(); m_calque->update(); }
    raise();
}

void EditionPage::remplirPalette()
{
    m_palette->clear();
    m_palette->setIconSize(QSize(72, 44));
    QSet<QString> poses;
    for (const PlacementElt &e : m_p) poses.insert(e.id);
    auto entete = [this](const QString &t) {
        auto *it = new QListWidgetItem(t, m_palette);
        it->setFlags(Qt::NoItemFlags);
        QFont f = it->font(); f.setBold(true); it->setFont(f);
        it->setForeground(QColor("#A6CE39"));
    };
    const QString filtre = m_filtre->text().trimmed();
    entete(QString::fromUtf8("EazySmartNC"));
    for (const DefElement &d : Disposition::elements(m_hote->nomPageDisposition())) {
        if (!filtre.isEmpty() && !d.nom.contains(filtre, Qt::CaseInsensitive)) continue;
        if (d.id == "monvcp") continue;                   // 27/12/2026 : rubrique « Mes VCP » plus bas
        const bool pose = !d.multiple && poses.contains(d.id);
        auto *it = new QListWidgetItem(d.nom + (pose ? QString::fromUtf8("  ✓") : QString()), m_palette);
        it->setData(Qt::UserRole, d.id);
        // 26/12/2026 : le dessin de nos boutons dans la liste (image du vrai
        // bouton, faite une fois : la refaire à chaque changement faisait ramer)
        // les dessins manquants sont faits un par un après l'ouverture (avant :
        // tous d'un coup, jusqu'à 20 s de blocage) et gardés toute la session
        if (BlocVcpElt::cacheListe().contains(d.id)) {
            const QPixmap px = BlocVcpElt::cacheListe().value(d.id);
            if (!px.isNull()) it->setIcon(QIcon(px));
        } else if (!m_iconesAFaire.contains(d.id)) {
            m_iconesAFaire << d.id;
            if (!m_tIcones) {
                m_tIcones = new QTimer(this);
                m_tIcones->setInterval(30);
                connect(m_tIcones, &QTimer::timeout, this, [this]{
                    if (m_iconesAFaire.isEmpty()) { m_tIcones->stop(); return; }
                    const QString id = m_iconesAFaire.takeFirst();
                    QPixmap px;
                    if (QWidget *src = BlocVcpElt::sourceFixe ? BlocVcpElt::sourceFixe(id) : nullptr)
                        {
                            // dessin à une taille lisible (forme du vrai bouton)
                            const QSize nat = BlocVcpElt::tailleCompacte(src);
                            const double r = double(nat.width()) / nat.height();
                            const QSize t = r >= 1.0 ? QSize(qMin(240, int(80 * r)), 80 * qMin(240, int(80 * r)) / qMax(1, int(80 * r)))
                                                     : QSize(qMax(20, int(80 * r)), 80);
                            px = BlocVcpElt::apercu(src, t);
                        }
                    BlocVcpElt::cacheListe().insert(id, px);
                    if (px.isNull()) return;
                    for (int i = 0; i < m_palette->count(); ++i)
                        if (m_palette->item(i)->data(Qt::UserRole).toString() == id) m_palette->item(i)->setIcon(QIcon(px));
                });
            }
            m_tIcones->start();
        }
        if (pose) { it->setFlags(Qt::ItemIsEnabled); it->setForeground(QColor("#6C7D8D")); }
    }
    // 27/12/2026 : les VCP de la bibliothèque (atelier), avec leur vignette ; on en pose
    // autant qu'on veut, où on veut
    if (!Disposition::estPageVcp(m_hote->nomPageDisposition())) {
        entete(QString::fromUtf8("Mes VCP (atelier)"));
        for (const QString &cle : Disposition::bibliothequeVcp()) {
            const QString nom = Disposition::nomVcpBiblio(cle);
            if (!filtre.isEmpty() && !nom.contains(filtre, Qt::CaseInsensitive)) continue;
            const QString id = Disposition::idBloc(cle);
            const bool pose = poses.contains(id);
            auto *it = new QListWidgetItem(nom + (pose ? QString::fromUtf8("  ✓") : QString()), m_palette);
            it->setData(Qt::UserRole, id);
            const QPixmap px = BlocVcpElt::vignette(cle, QSize(72, 44));
            if (!px.isNull()) it->setIcon(QIcon(px));
            if (pose) { it->setFlags(Qt::ItemIsEnabled); it->setForeground(QColor("#6C7D8D")); }
        }
    }
    const QVector<BoutonVcpDef> &vcp = CatalogueVcp::instance().boutons();
    entete(QString::fromUtf8("Boutons Centroid (%1)").arg(vcp.size()));
    for (const BoutonVcpDef &b : vcp) {
        if (!filtre.isEmpty() && !b.libelle.contains(filtre, Qt::CaseInsensitive) && !b.nom.contains(filtre, Qt::CaseInsensitive)) continue;
        const QString id = "vcp:" + b.nom;
        const bool pose = poses.contains(id);
        auto *it = new QListWidgetItem(b.libelle + (pose ? QString::fromUtf8("  ✓") : QString()), m_palette);
        if (!b.svg.isEmpty()) it->setIcon(QIcon(b.svg));
        it->setData(Qt::UserRole, id);
        it->setToolTip(b.nom);
        if (pose) { it->setFlags(Qt::ItemIsEnabled); it->setForeground(QColor("#6C7D8D")); }
    }
}

QWidget *EditionPage::liste() const { return m_palette; }

QString EditionPage::idListeChoisi() const
{
    QListWidgetItem *it = m_palette->currentItem();
    if (!it || !(it->flags() & Qt::ItemIsSelectable)) return QString();
    return it->data(Qt::UserRole).toString();
}

void EditionPage::ajouterChoisi()
{
    const QString id = idListeChoisi();
    if (!id.isEmpty()) ajouterId(id);
}

void EditionPage::ajouterId(const QString &idListe, const QPoint &caseVoulue)
{
    QString id = idListe;
    const DefElement *d = Disposition::definition(id);
    if (!d) return;
    if (d->multiple) id = Disposition::nouvelId(d->id, m_p);
    else for (const PlacementElt &e : m_p) if (e.id == id) return;
    PlacementElt n;
    n.id = id;
    n.options = d->optionsDefaut;
    n.w = Disposition::estVcp(id) ? 5 : qMax(d->minW * 2, 4);
    n.h = Disposition::estVcp(id) ? 5 : qMax(d->minH * 2, 2);
    m_hote->tailleAjout(id, n.w, n.h);              // Mon VCP : la forme du vrai bouton
    if (Disposition::estBlocVcp(id)) {              // bloc VCP : ses proportions, 2/3 de la hauteur
        const QRectF b = Disposition::boiteVcp(Disposition::cleBloc(id));
        const QSizeF tc = m_hote->grille()->tailleCase();
        if (!b.isEmpty() && tc.width() > 0 && tc.height() > 0) {
            const double R = (b.width() * BlocVcpElt::RAPPORT_TOILE / Disposition::COLS) / (b.height() / double(Disposition::ROWS));
            n.h = Disposition::ROWS * 2 / 3;
            n.w = qBound(4, qRound(n.h * tc.height() * R / tc.width()), Disposition::COLS);
        }
    }
    // glissé sur la page : centré là où on l'a lâché ; sinon première place libre
    bool trouve = false;
    using namespace Disposition;
    if (caseVoulue.x() >= 0) {
        n.x = qBound(0, caseVoulue.x() - n.w / 2, COLS - n.w);
        n.y = qBound(0, caseVoulue.y() - n.h / 2, ROWS - n.h);
        trouve = true;
    }
    for (int y = 0; y + n.h <= ROWS && !trouve; ++y)
        for (int x = 0; x + n.w <= COLS && !trouve; ++x) {
            const QRect r(x, y, n.w, n.h);
            bool libre = true;
            for (const PlacementElt &e : m_p) {
                const DefElement *de = Disposition::definition(e.id);
                if ((!de || !de->superpose) && r.intersects(QRect(e.x, e.y, e.w, e.h))) { libre = false; break; }
            }
            if (libre) { n.x = x; n.y = y; trouve = true; }
        }
    if (d->fond) m_p.prepend(n); else m_p << n;          // un cadre se pose derrière
    m_sel = d->fond ? 0 : m_p.size() - 1;
    modifie();
    remplirPalette();
    if (!trouve) m_lblAlerte->setText(QString::fromUtf8("Pas de place libre : posé en haut à gauche. Fais de la place puis déplace-le."));
}

void EditionPage::retirerChoisi()
{
    if (m_sel < 0 || m_sel >= m_p.size()) return;
    const DefElement *d = Disposition::definition(m_p[m_sel].id);
    QVector<PlacementElt> sans = m_p;
    sans.remove(m_sel);
    // obligatoire, sauf si son équivalent Centroid est posé (Feed Hold, Cycle Cancel)
    // ou si on retire l'équivalent alors que l'original est là
    bool interdit = d && d->obligatoire && !Disposition::obligatoireRempli(sans, *d, m_hote->nomPageDisposition());
    for (const DefElement &o : Disposition::elements(m_hote->nomPageDisposition()))
        if (o.obligatoire && Disposition::equivalentVcp(o.id) == m_p[m_sel].id && !Disposition::obligatoireRempli(sans, o, m_hote->nomPageDisposition())) {
            interdit = true; d = &o;
        }
    if (interdit) {
        QMessageBox::information(this, QString::fromUtf8("Disposition"),
            QString::fromUtf8("« %1 » est obligatoire (sécurité) : on peut le déplacer ou l'étirer, pas le retirer. "
                              "On peut le remplacer par son bouton Centroid (Feed Hold, Cycle Cancel).").arg(d->nom));
        return;
    }
    m_p.remove(m_sel);
    m_sel = -1;
    modifie();
    remplirPalette();
}

QString EditionPage::option(const QString &cle) const
{
    if (m_sel < 0) return QString();
    QHash<QString, QString> o;
    if (const DefElement *d = Disposition::definition(m_p[m_sel].id)) o = lireOptions(d->optionsDefaut);
    const QHash<QString, QString> o2 = lireOptions(m_p[m_sel].options);
    for (auto i = o2.begin(); i != o2.end(); ++i) o.insert(i.key(), i.value());
    return o.value(cle);
}

void EditionPage::setOption(const QString &cle, const QString &valeur)
{
    if (m_sel < 0 || m_maj) return;
    QHash<QString, QString> o = lireOptions(m_p[m_sel].options);
    o.insert(cle, valeur);
    if (valeur.isEmpty()) o.remove(cle);
    m_p[m_sel].options = ecrireOptions(o);
    if (cle == "texte" && valeur.isEmpty()) {          // texte vide : on garde la clé pour ne pas reprendre « TITRE »
        o.insert("texte", " ");
        m_p[m_sel].options = ecrireOptions(o);
    }
    m_hote->appliquerDisposition(m_p);
    if (m_calque) { m_calque->raise(); m_calque->update(); }
}

void EditionPage::majProprietes()
{
    m_maj = true;
    const bool ok = m_sel >= 0 && m_sel < m_p.size();
    for (QWidget *w : std::initializer_list<QWidget *>{m_sx, m_sy, m_sw, m_sh, m_bCoul[0], m_bCoul[1], m_bCoul[2], m_bDefaut})
        w->setEnabled(ok);
    m_lblAlerte->clear();
    const QString b = ok ? Disposition::base(m_p[m_sel].id) : QString();
    // options : sur Exécution (éléments dessinés par EazySmartNC) ; sur Manuel / MDI,
    // seules les étiquettes en ont (les autres sont les éléments d'origine de la page)
    const bool exec = m_hote->nomPageDisposition() == "execution";
    const bool dro = exec && b.startsWith("dro_") && !b.startsWith("dro_origine");
    const bool texte = b == "etiquette" || (exec && typesTexte().contains(b));
    const bool police = texte || dro || (exec && b.startsWith("btn_"));
    const bool vcp = ok && Disposition::estVcp(m_p[m_sel].id);
    m_bVcpPage->setVisible(ok && Disposition::estBlocVcp(m_p[m_sel].id) && !Disposition::estPageVcp(m_hote->nomPageDisposition()));
    m_lTexte->setVisible(b == "etiquette"); m_texte->setVisible(b == "etiquette");
    m_lMode->setVisible(dro);  m_mode->setVisible(dro);
    m_lStyle->setVisible(dro); m_style->setVisible(dro);
    m_lStyleVcp->setVisible(vcp); m_styleVcp->setVisible(vcp);
    m_lAlign->setVisible(texte); m_align->setVisible(texte);
    m_lPolice->setVisible(police); m_police->setVisible(police);
    if (!ok) {
        m_lblNom->setText(QString::fromUtf8("Clique sur un élément de la page"));
        for (QPushButton *bt : m_bCoul) bt->setStyleSheet(QString());
        m_maj = false;
        return;
    }
    const PlacementElt &e = m_p[m_sel];
    const DefElement *d = Disposition::definition(e.id);
    const QString nomElt = Disposition::estBlocVcp(e.id) ? Disposition::nomVcpBiblio(Disposition::cleBloc(e.id))   // nom du VCP
                                                         : (d ? d->nom : e.id);
    m_lblNom->setText(nomElt + (d && d->obligatoire ? QString::fromUtf8("  🔒 obligatoire") : QString()));
    m_sx->setValue(e.x); m_sy->setValue(e.y); m_sw->setValue(e.w); m_sh->setValue(e.h);
    m_texte->setText(option("texte").trimmed());
    m_mode->setCurrentIndex(qMax(0, m_mode->findData(option("mode").isEmpty() ? "bascule" : option("mode"))));
    m_style->setCurrentIndex(qMax(0, m_style->findData(option("style"))));
    m_styleVcp->setCurrentIndex(qMax(0, m_styleVcp->findData(option("style"))));
    m_align->setCurrentIndex(qMax(0, m_align->findData(option("align"))));
    m_police->setValue(option("police").toInt());
    const int m = sombre() ? 1 : 0;
    const QString c[3] = {e.cadre[m], e.fond[m], e.texte[m]};
    const char *noms[3] = {"Cadre", "Fond", "Texte"};
    for (int k = 0; k < 3; ++k) {
        if (c[k].isEmpty()) { m_bCoul[k]->setStyleSheet(QString()); m_bCoul[k]->setText(QString::fromUtf8(noms[k])); continue; }
        m_bCoul[k]->setText(QString::fromUtf8(noms[k]));
        m_bCoul[k]->setStyleSheet(QString("QPushButton{background:%1;color:%2;border:1px solid #7A8691;border-radius:4px;padding:5px;}")
                                  .arg(c[k], luminance(QColor(c[k])) > 0.4 ? "#000" : "#FFF"));
    }
    // lisibilité : texte choisi sur fond choisi (ou fond clair par défaut)
    if (!e.texte[m].isEmpty() || !e.fond[m].isEmpty()) {
        const QColor fond(e.fond[m].isEmpty() ? (m ? "#232B32" : "#F7F8F7") : e.fond[m]);
        const QColor tx(e.texte[m].isEmpty() ? (m ? "#E6EBE6" : "#1E241E") : e.texte[m]);
        if (contraste(fond, tx) < 3.0)
            m_lblAlerte->setText(QString::fromUtf8("Texte peu lisible sur ce fond."));
    }
    if (chevauche(m_sel))
        m_lblAlerte->setText(m_lblAlerte->text() + (m_lblAlerte->text().isEmpty() ? "" : "\n")
                             + QString::fromUtf8("Chevauche un autre élément."));
    m_maj = false;
}

void EditionPage::choisirCouleur(int quoi)
{
    if (m_sel < 0) return;
    PlacementElt &e = m_p[m_sel];
    const int m = sombre() ? 1 : 0;
    QString *cible = quoi == 0 ? &e.cadre[m] : quoi == 1 ? &e.fond[m] : &e.texte[m];
    const QColor c = QColorDialog::getColor(cible->isEmpty() ? QColor("#FFFFFF") : QColor(*cible), this,
                                            QString::fromUtf8("Couleur"));
    if (!c.isValid()) return;
    *cible = c.name();
    modifie();
}

void EditionPage::finir(bool enregistrer)
{
    if (enregistrer) {
        for (int i = 0; i < m_p.size(); ++i)
            if (chevauche(i)) {
                if (QMessageBox::question(this, QString::fromUtf8("Disposition"),
                        QString::fromUtf8("Des éléments se chevauchent (contour rouge). Enregistrer quand même ?")) != QMessageBox::Yes)
                    return;
                break;
            }
        if (!Disposition::enregistrer(m_hote->nomPageDisposition(), m_p, true)) {
            QMessageBox::warning(this, QString::fromUtf8("Disposition"),
                                 QString::fromUtf8("Impossible d'écrire %1").arg(Disposition::fichier()));
            return;
        }
    }
    m_hote->grille()->removeEventFilter(this);
    m_page->removeEventFilter(this);
    emit termine(enregistrer);
}
