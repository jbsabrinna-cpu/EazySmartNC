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
#include <algorithm>
#include <QElapsedTimer>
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
    m_image = (s && s->width() > 4 && s->height() > 4 && width() > 2 && height() > 2)
                  ? BlocVcpElt::apercu(s, size()) : QPixmap();
    // un dessin lent (valeur qui change pendant l'usinage…) : espacé, pour ne
    // jamais faire ramer EazySmartNC
    m_prochain = QDateTime::currentMSecsSinceEpoch() + qMax<qint64>(0, tm.elapsed() * 8);
    m_empreinte = s ? BlocVcpElt::empreinte(s) : QString();
    m_tailleImage = size();
    update();
}

QPixmap BlocVcpElt::apercu(QWidget *s, const QSize &taille)
{
    QElapsedTimer tm; tm.start();
    const qreal dpr = 2.0;                              // net même agrandi
    QPixmap px(taille * dpr);
    px.setDevicePixelRatio(dpr);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    // le bouton se dessine à sa taille, agrandi à celle de l'aperçu (tracés
    // vectoriels : net)
    p.scale(double(taille.width()) / s->width(), double(taille.height()) / s->height());
    s->render(&p, QPoint(), QRegion(), QWidget::DrawChildren);
    p.end();
    if (tm.elapsed() > 50) qDebug().noquote() << "[APERCU] lent" << s->metaObject()->className() << tm.elapsed() << "ms";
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

void ProxyFixe::transmettre(QEvent::Type t)
{
    if (!m_actif || !BlocVcpElt::sourceFixe) return;
    QWidget *s = BlocVcpElt::sourceFixe(m_id);
    if (!s || !s->isEnabled()) return;
    // le vrai bouton peut être caché (pupitre sur une autre page) : on lui
    // envoie l'appui au centre, comme un clic de souris
    const QPointF c(s->width() / 2.0, s->height() / 2.0);
    QMouseEvent ev(t, c, s->mapToGlobal(c), Qt::LeftButton,
                   t == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(s, &ev);
    QTimer::singleShot(80, this, [this]{ rafraichir(); });
}

void ProxyFixe::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) transmettre(QEvent::MouseButtonPress);
}

void ProxyFixe::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) transmettre(QEvent::MouseButtonRelease);
}

// ── Bloc Mon VCP ────────────────────────────────────────────────
BlocVcpElt::BlocVcpElt(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
    m_version = s_version;
    const QVector<PlacementElt> p = Disposition::charger("monvcp");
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
