#pragma execution_character_set("utf-8")
#include "ateliervcp.h"
#include "editionpage.h"
#include "elementspage.h"
#include "boutonvcp.h"
#include "cataloguevcp.h"
#include "blocvcp.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QMenu>
#include <QMessageBox>
#include <QEvent>
#include <QSet>
#include <QTimer>
#include <QPainter>
#include <QElapsedTimer>
#include <QDebug>

std::function<bool(int)> AtelierVcp::voyant;
std::function<void(const QString &)> AtelierVcp::ouvrir;

AtelierVcp::AtelierVcp(QWidget *parent, const QString &cle) : QDialog(parent, Qt::Window), m_cle(cle)
{
    setWindowTitle(parPage() ? Disposition::nomPage(cle) : QString::fromUtf8("Mon VCP — atelier"));
    setStyleSheet("AtelierVcp{background:#1B2127;}"
                  "QLabel#titreAt{color:#FF9A2E;font-size:15pt;font-weight:bold;}"
                  "QLabel#infoAt{color:#C9D2D9;}"
                  "QPushButton#barre{background:#2E3943;color:#E6EBE6;border:1px solid #4A5763;border-radius:6px;"
                  "padding:8px 16px;font-size:11pt;font-weight:bold;}"
                  "QPushButton#barre:hover{border-color:#FF9A2E;}"
                  "QPushButton#vertAt{background:#A6CE39;color:#1E2A0A;border-radius:6px;padding:8px 16px;font-size:11pt;font-weight:bold;}");
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(10, 8, 10, 10);
    v->setSpacing(6);
    auto *h = new QHBoxLayout;
    auto *t = new QLabel(QString::fromUtf8("MON VCP"), this);
    t->setObjectName("titreAt");
    h->addWidget(t);
    m_info = new QLabel(QString::fromUtf8("Modifie le VCP (liste des boutons), Enregistrer, puis « Poser dans la page… »"), this);
    m_info->setObjectName("infoAt");
    h->addWidget(m_info, 1);
    // 27/12/2026 : retrouver les VCP de chaque page depuis l'atelier
    auto *choix = new QComboBox(this);
    choix->setFocusPolicy(Qt::NoFocus);
    choix->setStyleSheet("QComboBox{background:#2E3943;color:#E6EBE6;border:1px solid #4A5763;border-radius:6px;"
                         "padding:7px 12px;font-size:11pt;font-weight:bold;min-width:260px;}"
                         "QComboBox:hover{border-color:#FF9A2E;}"
                         "QComboBox QAbstractItemView{background:#2E3943;color:#E6EBE6;selection-background-color:#FF9A2E;}");
    choix->setToolTip(QString::fromUtf8("Choisir le VCP à modifier : le VCP commun ou celui d'une page"));
    choix->addItem(QString::fromUtf8("VCP commun (toutes les pages)"), QStringLiteral("monvcp"));
    for (const char *pg : {"manuel", "execution", "mdi"}) {
        const QString k = QStringLiteral("monvcp@") + QString::fromLatin1(pg);
        QString n = Disposition::nomPage(k);
        if (!Disposition::existe(k)) n += QString::fromUtf8("  (commun pour l'instant)");
        choix->addItem(n, k);
    }
    choix->setCurrentIndex(qMax(0, choix->findData(m_cle)));
    connect(choix, &QComboBox::activated, this, [this, choix](int i) {
        const QString k = choix->itemData(i).toString();
        if (k == m_cle) return;
        choix->setCurrentIndex(qMax(0, choix->findData(m_cle)));   // revient si on annule
        changerVcp(k);
    });
    h->addWidget(choix);
    // 27/12/2026 : copier ce VCP vers une autre page (ex. Exécution → Mode manuel)
    auto *bCopie = new QPushButton(QString::fromUtf8("Copier vers…"), this);
    bCopie->setObjectName("barre");
    bCopie->setFocusPolicy(Qt::NoFocus);
    bCopie->setToolTip(QString::fromUtf8("Copie ce VCP (tel qu'il est à l'écran) vers le VCP commun ou celui d'une autre page"));
    auto *menuCopie = new QMenu(bCopie);
    for (int i = 0; i < choix->count(); ++i) {
        const QString k = choix->itemData(i).toString();
        if (k == m_cle) continue;
        menuCopie->addAction(k == QLatin1String("monvcp") ? QString::fromUtf8("VCP commun (toutes les pages)")
                                                          : Disposition::nomPage(k),
                             this, [this, k, choix]{
            copierVers(k);
            const int j = choix->findData(k);         // la page a maintenant son VCP
            if (j >= 0 && Disposition::existe(k)) choix->setItemText(j, k == QLatin1String("monvcp")
                    ? QString::fromUtf8("VCP commun (toutes les pages)") : Disposition::nomPage(k));
        });
    }
    bCopie->setMenu(menuCopie);
    h->addWidget(bCopie);
    auto *bImp = new QPushButton(QString::fromUtf8("Repartir du VCP de CNC12"), this);
    bImp->setObjectName("barre");
    bImp->setToolTip(QString::fromUtf8("Remplace Mon VCP par le VCP complet de CNC12 (peau active)"));
    auto *bInj = new QPushButton(QString::fromUtf8("Poser dans la page…"), this);
    bInj->setObjectName("vertAt");
    auto *menu = new QMenu(bInj);
    for (const char *pg : {"manuel", "execution", "mdi"}) {
        const QString page = QString::fromLatin1(pg);
        menu->addAction(Disposition::nomPage(page), this, [this, page]{ injecter(page); });
    }
    bInj->setMenu(menu);
    auto *bFermer = new QPushButton(QString::fromUtf8("Fermer"), this);
    bFermer->setObjectName("barre");
    // 27/12/2026 : VCP propre à une page : pas de « Poser » ; retour possible au VCP commun
    auto *bCommun = new QPushButton(QString::fromUtf8("Revenir au VCP commun"), this);
    bCommun->setObjectName("barre");
    bCommun->setToolTip(QString::fromUtf8("Supprime le VCP propre à cette page : elle reprend le VCP de toutes les pages"));
    for (auto *b : {bImp, bInj, bCommun, bFermer}) { b->setFocusPolicy(Qt::NoFocus); h->addWidget(b); }
    bInj->setVisible(!parPage());
    bCommun->setVisible(parPage());
    if (parPage()) {
        t->setText(Disposition::nomPage(cle).toUpper());
        m_info->setText(QString::fromUtf8("Ce VCP ne vaut que pour cette page. Modifie les boutons, Enregistrer, puis Fermer"));
    }
    connect(bCommun, &QPushButton::clicked, this, [this] {
        if (QMessageBox::question(this, windowTitle(),
                QString::fromUtf8("Supprimer le VCP propre à cette page ?\nElle reprendra le VCP commun (celui de l'atelier de Configuration).")) != QMessageBox::Yes)
            return;
        Disposition::supprimer(m_cle);
        BlocVcpElt::nouvelleVersion();
        emit dispositionChangee();
        close();
    });
    connect(bImp, &QPushButton::clicked, this, [this]{ importerCnc12(); });
    connect(bFermer, &QPushButton::clicked, this, [this]{ close(); });
    v->addLayout(h);

    m_corps = new QWidget(this);
    m_corps->setStyleSheet("background:#1B2127;");
    v->addWidget(m_corps, 1);
    m_toile = new QWidget(m_corps);
    m_toile->setStyleSheet("background:#0F1418;border:2px solid #3A4651;border-radius:6px;");
    m_grille = new GrilleElements(m_corps);
    m_grille->setStyleSheet("background:transparent;");
    m_corps->installEventFilter(this);

    appliquerDisposition(Disposition::charger(m_cle));
    resize(1500, 950);
    QTimer::singleShot(0, this, [this]{ placerToile(); ouvrirEdition(); });
    auto *tm = new QTimer(this);
    connect(tm, &QTimer::timeout, this, [this]{ majEtats(); });
    tm->start(400);
}

AtelierVcp::~AtelierVcp()
{
    delete m_edition;
    m_edition = nullptr;
}

bool AtelierVcp::eventFilter(QObject *o, QEvent *e)
{
    if (o == m_corps && e->type() == QEvent::Resize) placerToile();
    return QDialog::eventFilter(o, e);
}

// La grille a les proportions du VCP de CNC12 (6 colonnes × 14 lignes de
// cases presque carrées), à droite du panneau d'édition
// passer au VCP d'une autre page (ou au commun) : nouvelle fenêtre d'atelier sur cette clé
void AtelierVcp::changerVcp(const QString &cle)
{
    if (!ouvrir) return;
    if (m_edition && m_edition->aDesModifs()) {
        const auto r = QMessageBox::question(this, windowTitle(),
            QString::fromUtf8("Des modifications ne sont pas enregistrées.\nLes abandonner et ouvrir %1 ?")
                .arg(Disposition::nomPage(cle == QLatin1String("monvcp") ? QStringLiteral("monvcp") : cle)));
        if (r != QMessageBox::Yes) return;
    }
    const auto f = ouvrir;
    QTimer::singleShot(0, parentWidget(), [f, cle]{ f(cle); });
    close();
}

void AtelierVcp::copierVers(const QString &cle)
{
    const QString nom = cle == QLatin1String("monvcp") ? QString::fromUtf8("le VCP commun (toutes les pages)")
                                                        : QString::fromUtf8("le ") + Disposition::nomPage(cle);
    const bool existe = cle == QLatin1String("monvcp") || Disposition::existe(cle);
    QString q = QString::fromUtf8("Copier ce VCP vers %1 ?").arg(nom);
    if (existe) q += QString::fromUtf8("\n\nCe qui y est déjà sera remplacé.");
    if (QMessageBox::question(this, windowTitle(), q) != QMessageBox::Yes) return;
    // ce qui est à l'écran, même pas encore enregistré ici
    const QVector<PlacementElt> p = m_edition ? m_edition->placements() : Disposition::charger(m_cle);
    if (!Disposition::enregistrer(cle, p, true)) {
        QMessageBox::warning(this, windowTitle(), QString::fromUtf8("Copie impossible (disposition.json non écrit)."));
        return;
    }
    BlocVcpElt::nouvelleVersion();
    emit dispositionChangee();
    QMessageBox::information(this, windowTitle(),
        QString::fromUtf8("C'est copié. Choisis-le dans la liste en haut pour le retoucher."));
}

void AtelierVcp::placerToile()
{
    const int gauche = 340;                      // place du panneau d'édition (320 px), à gauche ou à droite
    const int lib = qMax(100, m_corps->width() - 2 * gauche);
    const int ht = m_corps->height() - 12;
    const int la = qMin(lib, int(ht * 0.47));
    const QRect r(gauche + (lib - la) / 2, 6, la, ht);
    m_toile->setGeometry(r.adjusted(-6, -6, 6, 6));
    m_grille->setGeometry(r);
    m_toile->lower();
}

QWidget *AtelierVcp::creerElement(const QString &id)
{
    if (QWidget *c = creerElementCommun(id)) return c;
    if (Disposition::estVcp(id)) {
        const BoutonVcpDef *d = CatalogueVcp::instance().bouton(Disposition::nomVcp(id));
        if (!d) return nullptr;
        return new BoutonVcp(*d);                // dans l'atelier : pour voir, rien n'est envoyé à CNC12
    }
    // boutons EazySmartNC : l'image du vrai bouton (il reste sur sa page)
    if (const DefElement *d = Disposition::definition(id)) return new ProxyFixe(id, d->nom, false);
    return nullptr;
}

// Bouton ajouté depuis la liste : la taille d'une case du VCP de CNC12 et la
// forme du vrai bouton (carré pour Centroid, rectangle pour les nôtres)
bool AtelierVcp::tailleAjout(const QString &id, int &w, int &h)
{
    if (id == "cadre" || id.startsWith("cadre:") || id.startsWith("etiquette")) return false;
    const double cw = double(m_grille->width()) / Disposition::COLS;    // pixels d'une case
    const double ch = double(m_grille->height()) / Disposition::ROWS;
    if (cw <= 0 || ch <= 0) return false;
    double rapport = 1.0;                                   // largeur / hauteur du bouton
    if (!Disposition::estVcp(id)) {
        QWidget *s = BlocVcpElt::sourceFixe ? BlocVcpElt::sourceFixe(id) : nullptr;
        if (s) { const QSize n = BlocVcpElt::tailleCompacte(s); rapport = double(n.width()) / n.height(); }
    }
    const double cote = m_grille->height() / 14.0;         // une case du VCP de CNC12 (14 lignes)
    double pw = cote * rapport, ph = cote;
    const double maxW = m_grille->width() - 4.0;
    if (pw > maxW) { ph *= maxW / pw; pw = maxW; }         // très large (barre d'avance…) : toute la largeur
    w = qBound(2, qRound(pw / cw), Disposition::COLS);
    h = qBound(1, qRound(ph / ch), Disposition::ROWS);
    return true;
}

// témoins, image MPG filaire / sans fil, aperçus des boutons EazySmartNC
void AtelierVcp::majEtats()
{
    for (const QString &id : std::as_const(m_dynamiques)) {
        QWidget *w = m_grille->element(id);
        if (!w) continue;
        if (auto *b = dynamic_cast<BoutonVcp *>(w)) {
            if (!voyant) continue;
            if (b->def().voyant >= 0) b->setVoyant(voyant(b->def().voyant));
            // pas de <switch> dans l'atelier : chaque bouton garde son image, comme dans
            // la liste (sinon « Manivelle sans fil » s'affichait en MPG filaire)
        }
    }
}

void AtelierVcp::appliquerDisposition(const QVector<PlacementElt> &p)
{
    QSet<QString> voulus;
    for (const PlacementElt &e : p) voulus.insert(e.id);
    for (const QString &id : std::as_const(m_dynamiques)) {
        if (voulus.contains(id)) continue;
        if (QWidget *w = m_grille->element(id)) { m_grille->retirer(id); w->hide(); w->deleteLater(); }
    }
    m_dynamiques.removeIf([&](const QString &id) { return !voulus.contains(id); });
    for (const PlacementElt &e : p) {
        if (m_grille->element(e.id)) continue;
        if (QWidget *w = creerElement(e.id)) { m_grille->ajouter(e.id, w); m_dynamiques << e.id; }
    }
    m_grille->appliquer(p);
}

void AtelierVcp::ouvrirEdition()
{
    if (m_edition) return;
    m_edition = new EditionPage(this);
    connect(m_edition, &EditionPage::termine, this, [this](bool enregistre) {
        m_edition->hide();
        m_edition->deleteLater();
        m_edition = nullptr;
        appliquerDisposition(Disposition::charger(m_cle));
        if (enregistre) {
            BlocVcpElt::nouvelleVersion();          // les pages qui ont le bloc se mettent à jour
            emit dispositionChangee();
        }
        m_info->setText(enregistre ? (parPage() ? QString::fromUtf8("VCP de la page enregistré — Fermer pour revenir à la page")
                                                : QString::fromUtf8("Mon VCP enregistré — les pages qui l'ont sont à jour. « Poser dans la page… » pour l'ajouter ailleurs"))
                                   : QString::fromUtf8("Modifications annulées"));
        QTimer::singleShot(0, this, [this]{ ouvrirEdition(); });   // on reste dans l'atelier
    });
}

void AtelierVcp::importerCnc12()
{
    if (QMessageBox::question(this, QString::fromUtf8("Mon VCP"),
            QString::fromUtf8("Remplacer Mon VCP par le VCP complet de CNC12 (peau active) ?\n\n"
                              "Les changements faits dans Mon VCP sont perdus.")) != QMessageBox::Yes) return;
    QString raison;
    int nb = 0;
    const QVector<PlacementElt> p = Disposition::vcpCnc12Complet(QRect(0, 0, Disposition::COLS, Disposition::ROWS), &raison, &nb);
    if (p.isEmpty()) { QMessageBox::information(this, QString::fromUtf8("Mon VCP"), raison); return; }
    delete m_edition;                            // l'éditeur garde sa propre copie : on le refait
    m_edition = nullptr;
    Disposition::enregistrer(m_cle, p, true);
    BlocVcpElt::nouvelleVersion();
    emit dispositionChangee();
    appliquerDisposition(p);
    m_info->setText(QString::fromUtf8("VCP de CNC12 repris : %1 boutons").arg(nb));
    ouvrirEdition();
}

void AtelierVcp::injecter(const QString &page)
{
    QVector<PlacementElt> pl = Disposition::charger(page);
    bool aBloc = false;
    for (const PlacementElt &e : pl) if (e.id == "monvcp") aBloc = true;
    const QString q = aBloc
        ? QString::fromUtf8("La page %1 a déjà Mon VCP. Le reposer à la place de son pupitre ?").arg(Disposition::nomPage(page))
        : Disposition::questionMonVcp(page, pl);
    if (QMessageBox::question(this, QString::fromUtf8("Mon VCP"),
            q + QString::fromUtf8("\n\nC'est le dernier Mon VCP enregistré qui est posé (pense à Enregistrer avant).\n"
                                  "Ensuite, la page s'ouvre pour le placer."))
        != QMessageBox::Yes) return;
    QString raison;
    if (!Disposition::injecterMonVcp(page, pl, &raison)) {
        QMessageBox::information(this, QString::fromUtf8("Mon VCP"), raison);
        return;
    }
    Disposition::enregistrer(page, pl, false);
    emit dispositionChangee();
    emit placerDansPage(page);                   // la page s'ouvre en édition pour placer le bloc
    close();
}
