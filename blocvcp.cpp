#pragma execution_character_set("utf-8")
#include "blocvcp.h"
#include "boutonvcp.h"
#include "cataloguevcp.h"
#include "theme.h"
#include <QPainter>
#include <QMouseEvent>
#include <QTimer>
#include <QApplication>
#include <QPointer>
#include <QAbstractButton>
#include <QLabel>
#include <QProgressBar>
#include <QDateTime>
#include <QSettings>
#include <algorithm>
#include <QElapsedTimer>
#include <QLayout>
#include <QDebug>

int BlocVcpElt::s_version = 1;
std::function<QWidget *(const QString &)> BlocVcpElt::sourceFixe;

// ── Aperçu / relais d'un bouton EazySmartNC ─────────────────────
ProxyFixe::ProxyFixe(const QString &id, const QString &nom, bool actif, QWidget *parent)
    : QWidget(parent), m_id(id), m_nom(nom), m_actif(actif)
{
    // témoins, valeurs : l'image suit le vrai bouton, redessinée seulement
    // quand son état change (le dessin d'un bouton coûte jusqu'à 0,5 s)
    auto *t = new QTimer(this);
    connect(t, &QTimer::timeout, this, [this]{
        if (!isVisible()) return;
        QWidget *s = BlocVcpElt::sourceFixe ? BlocVcpElt::sourceFixe(m_id) : nullptr;
        const QString e = s ? BlocVcpElt::empreinte(s) : QString();
        if ((e != m_empreinte || size() != m_tailleImage) && QDateTime::currentMSecsSinceEpoch() >= m_prochain) rafraichir();
    });
    t->start(400);
    QTimer::singleShot(0, this, [this]{ rafraichir(); });
}

QHash<QString, QPixmap> &BlocVcpElt::cacheListe()
{
    static QHash<QString, QPixmap> c;
    return c;
}

QPixmap BlocVcpElt::vignette(const QString &cle, const QSize &maxi)
{
    // empreinte = contenu enregistré du VCP : la vignette n'est refaite que s'il a changé
    QString emp;
    const QVector<PlacementElt> p = Disposition::charger(cle);
    for (const PlacementElt &e : p) emp += QString("%1,%2,%3,%4,%5,%6;").arg(e.id).arg(e.x).arg(e.y).arg(e.w).arg(e.h).arg(e.options);
    emp += QString::number(Theme::sombre());
    static QHash<QString, QPair<QString, QPixmap>> cache;
    const QString k = cle + QString("|%1x%2").arg(maxi.width()).arg(maxi.height());
    auto it = cache.find(k);
    if (it != cache.end() && it->first == emp) return it->second;
    QRectF b;
    for (const PlacementElt &e : p) { const QRectF r(e.x, e.y, e.w, e.h); b = b.isNull() ? r : b.united(r); }
    if (b.isEmpty()) return QPixmap();
    const double rapport = (b.width() * RAPPORT_TOILE / Disposition::COLS) / (b.height() / double(Disposition::ROWS));
    const int H = 640, W = qMax(20, qRound(H * rapport));
    BlocVcpElt bloc(cle);
    bloc.setAttribute(Qt::WA_DontShowOnScreen);
    bloc.resize(W, H);
    bloc.show();
    bloc.placer();
    for (QWidget *w : bloc.findChildren<QWidget *>()) if (auto *pf = dynamic_cast<ProxyFixe *>(w)) pf->rafraichir();
    QPixmap grand(W, H);
    grand.fill(QColor("#0F1418"));
    bloc.render(&grand, QPoint(), QRegion(), QWidget::DrawChildren);
    bloc.hide();
    const QPixmap px = grand.scaled(maxi, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    cache.insert(k, qMakePair(emp, px));
    return px;
}

QString BlocVcpElt::empreinte(QWidget *s)
{
    QString e = QString::number(s->isEnabled()) + s->styleSheet();
    QList<QWidget *> l = s->findChildren<QWidget *>();
    l.prepend(s);
    for (QWidget *w : std::as_const(l)) {
        if (auto *b = qobject_cast<QAbstractButton *>(w))
            e += QString("|b%1%2%3%4").arg(b->text()).arg(b->isChecked()).arg(b->isEnabled()).arg(b->icon().cacheKey());
        else if (auto *lb = qobject_cast<QLabel *>(w)) e += "|l" + lb->text();
        else if (auto *pb = qobject_cast<QProgressBar *>(w)) e += QString("|p%1").arg(pb->value());
        if (w != s) e += w->styleSheet();
        e += QString::number(w->property("allume").toBool());
    }
    return e;
}

void ProxyFixe::rafraichir()
{
    QWidget *s = BlocVcpElt::sourceFixe ? BlocVcpElt::sourceFixe(m_id) : nullptr;
    QElapsedTimer tm; tm.start();
    m_image = (s && width() > 2 && height() > 2)
                  ? BlocVcpElt::apercu(s, size()) : QPixmap();
    // un dessin lent (valeur qui change pendant l'usinage…) : espacé, pour ne
    // jamais faire ramer EazySmartNC
    m_prochain = QDateTime::currentMSecsSinceEpoch() + qMax<qint64>(0, tm.elapsed() * 8);
    m_empreinte = s ? BlocVcpElt::empreinte(s) : QString();
    m_tailleImage = size();
    update();
}

namespace {
// Retient la taille d'un bouton affiché (QSettings, d'une séance à l'autre)
class MemoTaille : public QObject
{
public:
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if ((e->type() == QEvent::Resize || e->type() == QEvent::Show) && o->isWidgetType()) {
            auto *w = static_cast<QWidget *>(o);
            if (w->isVisible() && w->width() >= 30 && w->height() >= 20) {
                QSettings s("EazyNC", "EazyNC");
                s.setValue("apercu/" + w->property("idApercu").toString(), w->size());
            }
        }
        return false;
    }
};
}

void BlocVcpElt::suivreTailles(const QStringList &ids)
{
    static MemoTaille *memo = new MemoTaille(qApp);
    for (const QString &id : ids) {
        QWidget *w = sourceFixe ? sourceFixe(id) : nullptr;
        if (!w) continue;
        w->setProperty("idApercu", id);
        w->installEventFilter(memo);
        if (w->isVisible() && w->width() >= 30 && w->height() >= 20)
            QSettings("EazyNC", "EazyNC").setValue("apercu/" + id, w->size());
    }
}

QSize BlocVcpElt::tailleNaturelle(QWidget *s)
{
    if (s->isVisible() && s->width() >= 30 && s->height() >= 20) return s->size();
    const QString id = s->property("idApercu").toString();
    const QSize m = id.isEmpty() ? QSize() : QSettings("EazyNC", "EazyNC").value("apercu/" + id).toSize();
    if (m.isValid() && m.width() >= 30) return m;          // taille vue la dernière fois
    QSize base = s->size();
    if (base.width() < 30 || base.height() < 20)
        base = s->sizeHint().expandedTo(s->minimumSize()).expandedTo(QSize(90, 40));
    return base;
}

QSize BlocVcpElt::tailleCompacte(QWidget *s)
{
    // Sur nos pages, les boutons sont souvent étirés en longues barres : pour un
    // VCP on garde leur hauteur mais une largeur de bouton (au plus 1,8 × haut)
    const QSize n = tailleNaturelle(s);
    const int h = qBound(36, n.height(), 90);
    const int w = qBound(int(h * 0.8), n.width(), int(h * 1.8));
    return QSize(w, h);
}

QPixmap BlocVcpElt::apercu(QWidget *s, const QSize &taille)
{
    const qreal dpr = 2.0;                              // net même agrandi
    QPixmap px(taille * dpr);
    px.setDevicePixelRatio(dpr);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const QWidget::RenderFlags fl = QWidget::DrawWindowBackground | QWidget::DrawChildren | QWidget::IgnoreMask;
    // Le bouton se dessine à une taille « naturelle » (la sienne, ou celle qu'il
    // demande si elle est périmée parce qu'il est caché), agrandie à celle de
    // l'aperçu : textes et dessins vectoriels nets, proportions du bouton
    QSize base = tailleNaturelle(s);
    if (!s->isVisible() && taille.height() > 0) {
        // caché : on le redessine directement à la forme voulue (le texte se
        // replace au lieu d'être écrasé), à une hauteur de bouton normale
        const int hb = qBound(36, base.height(), 90);
        base = QSize(qMax(20, qRound(hb * double(taille.width()) / taille.height())), hb);
    }
    const QSize avant = s->size();
    const bool changer = !s->isVisible() && base != avant;
    if (changer) s->resize(base);                 // caché : sans effet à l'écran
    p.scale(double(taille.width()) / base.width(), double(taille.height()) / base.height());
    s->render(&p, QPoint(), QRegion(), fl);
    if (changer) s->resize(avant);
    p.end();
    return px;
}

void ProxyFixe::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    if (!m_image.isNull()) {
        // l'image remplit la case : le cadre d'édition colle à la forme du bouton
        p.drawPixmap(rect(), m_image);
        return;
    }
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor("#8C9AA7"));
    p.setBrush(QColor("#E8ECEF"));
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
    p.setPen(QColor("#1C232A"));
    QFont f = font(); f.setBold(true); f.setPointSize(9); p.setFont(f);
    p.drawText(rect().adjusted(3, 3, -3, -3), Qt::AlignCenter | Qt::TextWordWrap, m_nom);
}

void ProxyFixe::transmettre(QEvent::Type t, const QPointF &rel)
{
    if (!m_actif || !BlocVcpElt::sourceFixe) return;
    if (t == QEvent::MouseButtonPress) {
        QWidget *s = BlocVcpElt::sourceFixe(m_id);
        if (!s || !s->isEnabled()) return;
        // 26/12/2026 : le vrai bouton est souvent caché, et rangé dans un conteneur
        // (avant, l'appui allait au conteneur : x1/x10/x100 et lièvre/tortue ne
        // réagissaient pas). Caché, on lui donne la forme de l'aperçu, on cherche
        // l'enfant sous le point cliqué (même endroit relatif : tortue ou lièvre,
        // INC ou CONT) et c'est lui qui reçoit l'appui puis le relâché.
        if (!s->isVisible() && height() > 0) {
            const int hb = qBound(36, BlocVcpElt::tailleNaturelle(s).height(), 90);
            const QSize base(qMax(20, qRound(hb * double(width()) / height())), hb);
            if (s->size() != base) {
                m_source = s; m_tailleAvant = s->size();
                s->resize(base);
                if (s->layout()) s->layout()->activate();
            }
        }
        QPointF p(rel.x() * s->width(), rel.y() * s->height());
        QWidget *c = s;
        for (QWidget *e = s->childAt(p.toPoint()); e; e = c->childAt(p.toPoint())) {
            p = e->mapFrom(c, p);
            c = e;
            if (qobject_cast<QAbstractButton *>(c)) break;
        }
        if (!c->isEnabled()) return;
        m_cible = c;
        m_ptCible = p;
    }
    if (!m_cible) return;
    QMouseEvent ev(t, m_ptCible, m_cible->mapToGlobal(m_ptCible), Qt::LeftButton,
                   t == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(m_cible, &ev);
    if (t == QEvent::MouseButtonRelease) {
        m_cible = nullptr;
        if (m_source && !m_source->isVisible()) {
            m_source->resize(m_tailleAvant);
            if (m_source->layout()) m_source->layout()->activate();
        }
        m_source = nullptr;
    }
    QTimer::singleShot(80, this, [this]{ rafraichir(); });
}

void ProxyFixe::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton && width() > 0 && height() > 0)
        transmettre(QEvent::MouseButtonPress, QPointF(e->position().x() / width(), e->position().y() / height()));
}

void ProxyFixe::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) transmettre(QEvent::MouseButtonRelease, QPointF());
}

// ── Bloc Mon VCP ────────────────────────────────────────────────
BlocVcpElt::BlocVcpElt(const QString &cle, QWidget *parent) : QWidget(parent), m_cle(cle)
{
    setAttribute(Qt::WA_TranslucentBackground);
    m_version = s_version;
    const QVector<PlacementElt> p = Disposition::charger(cle);
    const int m = Theme::sombre() ? 1 : 0;
    for (const PlacementElt &e : p) {
        const QRectF r(e.x, e.y, e.w, e.h);
        m_boite = m_boite.isNull() ? r : m_boite.united(r);
    }
    QList<Piece> fonds, autres;
    for (const PlacementElt &e : p) {
        QWidget *w = creerElementCommun(e.id);
        if (!w && Disposition::estVcp(e.id)) {
            if (const BoutonVcpDef *d = CatalogueVcp::instance().bouton(Disposition::nomVcp(e.id))) {
                auto *bt = new BoutonVcp(*d);
                connect(bt, &BoutonVcp::evenement, this, &BlocVcpElt::evenement);
                connect(bt, &BoutonVcp::macro, this, &BlocVcpElt::macro);
                m_boutons << bt;
                w = bt;
            }
        }
        if (!w) if (const DefElement *d = Disposition::definition(e.id)) w = new ProxyFixe(e.id, d->nom, true);
        if (!w) continue;
        w->setParent(this);
        const DefElement *d = Disposition::definition(e.id);
        if (auto *el = dynamic_cast<ElementPage *>(w)) {
            el->setCouleursElt(e.cadre[m], e.fond[m], e.texte[m]);
            QHash<QString, QString> o = d ? lireOptions(d->optionsDefaut) : QHash<QString, QString>();
            const QHash<QString, QString> o2 = lireOptions(e.options);
            for (auto it = o2.begin(); it != o2.end(); ++it) o.insert(it.key(), it.value());
            el->setOptionsElt(o);
        }
        const bool fond = d && d->fond;
        (fond ? fonds : autres) << Piece{ w, QRectF(e.x, e.y, e.w, e.h), fond };
    }
    // cadres derrière, les plus grands d'abord
    std::stable_sort(fonds.begin(), fonds.end(), [](const Piece &a, const Piece &b) {
        return a.r.width() * a.r.height() > b.r.width() * b.r.height(); });
    m_pieces = fonds + autres;
    for (const Piece &pc : std::as_const(m_pieces)) { pc.w->raise(); pc.w->show(); }
}

void BlocVcpElt::setUsinageEnCours(bool enCours)
{
    for (BoutonVcp *b : std::as_const(m_boutons)) b->setUsinageEnCours(enCours);
}

void BlocVcpElt::resizeEvent(QResizeEvent *)
{
    placer();
}

// Mon VCP dans le rectangle du bloc, proportions gardées, centré
void BlocVcpElt::placer()
{
    if (m_boite.isEmpty() || width() < 4 || height() < 4) return;
    // taille en pixels d'une case de la toile de l'atelier (hauteur = 1)
    const double cw = RAPPORT_TOILE / Disposition::COLS, ch = 1.0 / Disposition::ROWS;
    const double bw = m_boite.width() * cw, bh = m_boite.height() * ch;
    const double k = qMin(width() / bw, height() / bh);
    const double ox = (width() - bw * k) / 2.0, oy = (height() - bh * k) / 2.0;
    for (const Piece &pc : std::as_const(m_pieces)) {
        QRectF r((pc.r.x() - m_boite.x()) * cw * k + ox, (pc.r.y() - m_boite.y()) * ch * k + oy,
                 pc.r.width() * cw * k, pc.r.height() * ch * k);
        if (!pc.fond) r.adjust(1.5, 1.5, -1.5, -1.5);   // petit jour entre les boutons
        pc.w->setGeometry(r.toAlignedRect());
    }
}
