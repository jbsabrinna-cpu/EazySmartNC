#pragma execution_character_set("utf-8")
#include "pagemodulable.h"
#include "boutonvcp.h"
#include "blocvcp.h"
#include "cataloguevcp.h"
#include "editionpage.h"
#include "theme.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QSet>
#include <QEvent>
#include <QFontMetricsF>
#include <QRegularExpression>

QList<PageModulable *> &PageModulable::toutes()
{
    static QList<PageModulable *> l;
    return l;
}

PageModulable::PageModulable(const QString &nom, QWidget *parent) : QWidget(parent), m_nom(nom)
{
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    m_grille = new GrilleElements(this);
    v->addWidget(m_grille);
    // conteneurs et leurs sous-panneaux : sans fond (le fond est celui du cadre posé)
    setStyleSheet("*[conteneur=\"true\"]{background:transparent;border:none;}");
    toutes() << this;
}

PageModulable::~PageModulable() { toutes().removeAll(this); }

void PageModulable::ajouterFixe(const QString &id, QWidget *w)
{
    if (!w) return;
    m_fixes.insert(id, w);
    // élément partagé déjà posé sur une autre page : il y reste jusqu'à ce que
    // cette page-ci s'affiche
    if (w->parentWidget() && w->parentWidget()->inherits("GrilleElements") && w->parentWidget() != m_grille)
        return;
    m_grille->ajouter(id, w);
}

void PageModulable::prendreFixes()
{
    bool change = false;
    for (auto it = m_fixes.cbegin(); it != m_fixes.cend(); ++it) {
        QWidget *w = it.value();
        if (m_grille->element(it.key()) == w && w->parentWidget() == m_grille) continue;
        for (PageModulable *autre : toutes())
            if (autre != this && autre->m_grille->element(it.key()) == w) {
                autre->m_grille->retirer(it.key());
                // l'autre page se replace sans lui à son prochain affichage
            }
        m_grille->ajouter(it.key(), w);
        change = true;
    }
    if (change) m_grille->appliquer(m_grille->placements());
}

void PageModulable::showEvent(QShowEvent *e)
{
    prendreFixes();
    QWidget::showEvent(e);
}

void PageModulable::rechargerDisposition()
{
    appliquerDisposition(Disposition::charger(m_nom));
}

QWidget *PageModulable::creerElement(const QString &id)
{
    if (QWidget *c = creerElementCommun(id)) return c;      // étiquette, cadre, image, valeur PLC
    if (Disposition::estBlocVcp(id)) {                        // bloc VCP : ses boutons Centroid comme les autres
        auto *bl = new BlocVcpElt(Disposition::cleBloc(id));
        connect(bl, &BlocVcpElt::evenement, this, &PageModulable::boutonVcp);
        connect(bl, &BlocVcpElt::macro, this, &PageModulable::macroVcp);
        bl->setUsinageEnCours(m_enCours);
        m_vcp << bl->boutons();
        return bl;
    }
    if (Disposition::estVcp(id)) {
        const BoutonVcpDef *d = CatalogueVcp::instance().bouton(Disposition::nomVcp(id));
        if (!d) return nullptr;                              // pas de CNC12 sur ce PC
        auto *bt = new BoutonVcp(*d);
        bt->setUsinageEnCours(m_enCours);
        connect(bt, &BoutonVcp::evenement, this, &PageModulable::boutonVcp);
        connect(bt, &BoutonVcp::macro, this, &PageModulable::macroVcp);
        m_vcp << bt;
        return bt;
    }
    return nullptr;
}

void PageModulable::appliquerDisposition(const QVector<PlacementElt> &p)
{
    prendreFixes();
    QSet<QString> voulus;
    for (const PlacementElt &e : p) voulus.insert(e.id);
    for (const QString &id : m_grille->ids())                // un VCP réenregistré : ses blocs sont refaits
        if (auto *bl = qobject_cast<BlocVcpElt *>(m_grille->element(id)); bl && bl->perime()) voulus.remove(id);
    for (const QString &id : std::as_const(m_dynamiques)) {
        if (voulus.contains(id)) continue;
        if (QWidget *w = m_grille->element(id)) {
            m_grille->retirer(id);
            if (auto *bt = qobject_cast<BoutonVcp *>(w)) m_vcp.removeAll(bt);
            if (auto *bl = qobject_cast<BlocVcpElt *>(w)) for (BoutonVcp *bt : bl->boutons()) m_vcp.removeAll(bt);
            w->hide();
            w->deleteLater();
        }
    }
    m_dynamiques.removeIf([&](const QString &id) { return !voulus.contains(id); });
    for (const PlacementElt &e : p) {
        if (m_grille->element(e.id)) continue;
        if (QWidget *w = creerElement(e.id)) {
            m_grille->ajouter(e.id, w);
            m_dynamiques << e.id;
        }
    }
    m_grille->appliquer(p);
}

void PageModulable::majVoyantsVcp(const std::function<bool(int)> &voyant)
{
    for (BoutonVcp *b : std::as_const(m_vcp))
    {
        if (b->def().voyant >= 0) b->setVoyant(voyant(b->def().voyant));
        if (b->def().memBascule >= 0) b->setBascule(voyant(-b->def().memBascule));   // < 0 : mémoire PLC
    }
}

void PageModulable::setUsinageEnCours(bool enCours)
{
    if (enCours == m_enCours) return;
    m_enCours = enCours;
    for (BoutonVcp *b : std::as_const(m_vcp)) b->setUsinageEnCours(enCours);
}

void PageModulable::entrerEdition()
{
    if (m_edition) return;
    prendreFixes();
    m_grille->setSeul(QString());
    m_edition = new EditionPage(this);
    connect(m_edition, &EditionPage::termine, this, [this](bool enregistre) {
        m_edition->hide();
        m_edition->deleteLater();
        m_edition = nullptr;
        rechargerDisposition();
        emit editionTerminee(enregistre);
    });
}

// ═══════════════════════════════════════════════════════════════
ConteneurElt::ConteneurElt(QWidget *contenu, QWidget *parent) : QWidget(parent)
{
    setProperty("conteneur", true);
    setAutoFillBackground(false);
    auto *h = new QHBoxLayout(this);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(0);
    if (contenu) ajouter(contenu);
}

void ConteneurElt::ajouter(QWidget *w, int etirement)
{
    w->setParent(this);
    // la grille décide de la taille : pas de taille mini héritée de l'ancienne page
    w->setMinimumSize(0, 0);
    w->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    if (QByteArray(w->metaObject()->className()) == "QWidget") { w->setProperty("conteneur", true); w->setAutoFillBackground(false); }
    static_cast<QHBoxLayout *>(layout())->addWidget(w, etirement);
    w->show();
}

void ConteneurElt::setCouleursElt(const QString &cadre, const QString &fond, const QString &texte)
{
    Q_UNUSED(texte);
    m_cadre = cadre; m_fond = fond;
    update();
}

void ConteneurElt::paintEvent(QPaintEvent *)
{
    if (m_cadre.isEmpty() && m_fond.isEmpty()) return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(m_fond.isEmpty() ? QBrush(Qt::NoBrush) : QBrush(QColor(m_fond)));
    p.setPen(m_cadre.isEmpty() ? QPen(Qt::NoPen) : QPen(QColor(m_cadre), 1.5));
    p.drawRoundedRect(QRectF(rect()).adjusted(0.75, 0.75, -0.75, -0.75), 6, 6);
}

// ═══════════════════════════════════════════════════════════════
namespace {
class FiltrePolice : public QObject
{
public:
    FiltrePolice(QLabel *l, double r, const QString &e) : QObject(l), m_l(l), m_r(r), m_e(e) {}
    int m_px = 0;
    bool eventFilter(QObject *o, QEvent *ev) override
    {
        if (o != m_l) return false;
        if (ev->type() == QEvent::Resize || ev->type() == QEvent::Show) ajuster();
        else if (ev->type() == QEvent::StyleChange && !m_l->styleSheet().contains("font-size:")) {
            m_px = 0; ajuster();                         // style reposé (changement de thème)
        }
        return false;
    }
    void ajuster()
    {
        const QRect r = m_l->contentsRect();
        if (r.height() < 4 || r.width() < 4) return;
        QFont f = m_l->font();
        int px = qMax(8, int(r.height() * m_r));
        f.setPixelSize(px);
        const double marge = 14;                         // padding des styles
        while (px > 8 && QFontMetricsF(f).horizontalAdvance(m_e) > r.width() - marge) { --px; f.setPixelSize(px); }
        if (px == m_px) return;
        m_px = px;
        // la feuille de style du label garde le dernier mot : on y met la taille
        QString st = m_l->styleSheet();
        static const QRegularExpression re("\\s*QLabel\\{font-size:\\d+px;\\}$");
        st.remove(re);
        m_l->setStyleSheet(st + QString(" QLabel{font-size:%1px;}").arg(px));
    }
private:
    QLabel *m_l; double m_r; QString m_e;
};
}

void policeAutoLabel(QLabel *l, double rapport, const QString &echantillon)
{
    auto *f = new FiltrePolice(l, rapport, echantillon);
    l->installEventFilter(f);
    f->ajuster();
}
