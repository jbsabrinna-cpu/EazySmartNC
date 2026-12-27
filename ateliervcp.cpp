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
#include <algorithm>
#include <QGridLayout>
#include <QLineEdit>
#include <QInputDialog>
#include <QListWidget>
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
    setStyleSheet("AtelierVcp{background:#1B2127;}"
                  "QLabel#titreAt{color:#FF9A2E;font-size:15pt;font-weight:bold;}"
                  "QLabel#infoAt{color:#C9D2D9;}"
                  "QLabel#titreBiblio{color:#FF9A2E;font-size:12pt;font-weight:bold;}"
                  "QPushButton#barre{background:#2E3943;color:#E6EBE6;border:1px solid #4A5763;border-radius:6px;"
                  "padding:8px 16px;font-size:11pt;font-weight:bold;}"
                  "QPushButton#barre:hover{border-color:#FF9A2E;}"
                  "QPushButton#petit{background:#2E3943;color:#E6EBE6;border:1px solid #4A5763;border-radius:6px;"
                  "padding:6px 6px;font-size:10pt;font-weight:bold;}"
                  "QPushButton#petit:hover{border-color:#FF9A2E;}"
                  "QPushButton#petit:disabled{color:#5B6874;border-color:#36414B;}"
                  "QPushButton#vertAt{background:#A6CE39;color:#1E2A0A;border-radius:6px;padding:8px 16px;font-size:11pt;font-weight:bold;}"
                  "QListWidget#vignettes{background:#141A1F;border:1px solid #3A4651;border-radius:6px;color:#E6EBE6;"
                  "font-size:10pt;font-weight:bold;outline:0;}"
                  "QListWidget#vignettes::item{border:2px solid transparent;border-radius:6px;padding:6px;margin:4px;}"
                  "QListWidget#vignettes::item:hover{border-color:#4A5763;}"
                  "QListWidget#vignettes::item:selected{background:#2A3540;border-color:#FF9A2E;color:#FF9A2E;}");
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(10, 8, 10, 10);
    v->setSpacing(6);
    auto *h = new QHBoxLayout;
    m_titre = new QLabel(this);
    m_titre->setObjectName("titreAt");
    h->addWidget(m_titre);
    m_info = new QLabel(this);
    m_info->setObjectName("infoAt");
    h->addWidget(m_info, 1);
    auto *bImp = m_bImp = new QPushButton(QString::fromUtf8("Repartir du VCP de CNC12"), this);
    bImp->setObjectName("barre");
    bImp->setToolTip(QString::fromUtf8("Remplace ce VCP par le VCP complet de CNC12 (peau active)"));
    auto *bInj = new QPushButton(QString::fromUtf8("Poser dans la page…"), this);
    bInj->setObjectName("vertAt");
    bInj->setToolTip(QString::fromUtf8("Met ce VCP à la place du pupitre d'une page. On peut aussi le poser où on veut "
                                       "depuis la modification d'une page (rubrique « Mes VCP » de la liste)."));
    auto *menu = new QMenu(bInj);
    for (const char *pg : {"manuel", "execution", "mdi"}) {
        const QString page = QString::fromLatin1(pg);
        menu->addAction(Disposition::nomPage(page), this, [this, page]{ injecter(page); });
    }
    bInj->setMenu(menu);
    auto *bFermer = new QPushButton(QString::fromUtf8("Fermer"), this);
    bFermer->setObjectName("barre");
    for (auto *b : {bImp, bInj, bFermer}) { b->setFocusPolicy(Qt::NoFocus); h->addWidget(b); }
    connect(bImp, &QPushButton::clicked, this, [this]{ importerCnc12(); });
    connect(bFermer, &QPushButton::clicked, this, [this]{ close(); });
    v->addLayout(h);

    // 27/12/2026 : à gauche, les VCP de la bibliothèque en vignettes ; un clic l'ouvre en grand
    auto *corps = new QHBoxLayout;
    corps->setSpacing(8);
    auto *gauche = new QWidget(this);
    gauche->setFixedWidth(250);
    auto *vg = new QVBoxLayout(gauche);
    vg->setContentsMargins(0, 0, 0, 0);
    vg->setSpacing(6);
    auto *tb = new QLabel(QString::fromUtf8("MES VCP"), gauche);
    tb->setObjectName("titreBiblio");
    tb->setMinimumHeight(24);
    vg->addWidget(tb);
    m_vignettes = new QListWidget(gauche);
    m_vignettes->setObjectName("vignettes");
    m_vignettes->setViewMode(QListView::IconMode);
    m_vignettes->setFlow(QListView::LeftToRight);
    m_vignettes->setWrapping(true);
    m_vignettes->setResizeMode(QListView::Adjust);
    m_vignettes->setMovement(QListView::Static);
    m_vignettes->setIconSize(QSize(200, 230));
    m_vignettes->setGridSize(QSize(222, 280));
    m_vignettes->setWordWrap(true);
    m_vignettes->setFocusPolicy(Qt::NoFocus);
    m_vignettes->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    vg->addWidget(m_vignettes, 1);
    auto *grille = new QGridLayout;
    grille->setSpacing(4);
    auto *bNouveau = new QPushButton(QString::fromUtf8("+ Nouveau VCP"), gauche);
    m_bDupliquer = new QPushButton(QString::fromUtf8("Dupliquer"), gauche);
    m_bRenommer = new QPushButton(QString::fromUtf8("Renommer"), gauche);
    m_bSupprimer = new QPushButton(QString::fromUtf8("Supprimer"), gauche);
    for (auto *b : {bNouveau, m_bDupliquer, m_bRenommer, m_bSupprimer}) { b->setObjectName("petit"); b->setFocusPolicy(Qt::NoFocus); }
    bNouveau->setToolTip(QString::fromUtf8("Nouveau VCP : à partir du VCP de CNC12, ou vide"));
    m_bDupliquer->setToolTip(QString::fromUtf8("Copie de ce VCP (tel qu'il est à l'écran), pour en faire une variante"));
    grille->addWidget(bNouveau, 0, 0, 1, 2);
    grille->addWidget(m_bDupliquer, 1, 0);
    grille->addWidget(m_bRenommer, 1, 1);
    grille->addWidget(m_bSupprimer, 2, 0, 1, 2);
    vg->addLayout(grille);
    corps->addWidget(gauche);
    connect(bNouveau, &QPushButton::clicked, this, [this]{ nouveauVcp(); });
    connect(m_bDupliquer, &QPushButton::clicked, this, [this]{ dupliquerVcp(); });
    connect(m_bRenommer, &QPushButton::clicked, this, [this]{ renommerVcp(); });
    connect(m_bSupprimer, &QPushButton::clicked, this, [this]{ supprimerVcp(); });
    connect(m_vignettes, &QListWidget::itemClicked, this, [this](QListWidgetItem *it) {
        if (it) changerVcp(it->data(Qt::UserRole).toString());
    });

    m_corps = new QWidget(this);
    m_corps->setStyleSheet("background:#1B2127;");
    corps->addWidget(m_corps, 1);
    v->addLayout(corps, 1);
    m_toile = new QWidget(m_corps);
    m_toile->setStyleSheet("background:#0F1418;border:2px solid #3A4651;border-radius:6px;");
    m_grille = new GrilleElements(m_corps);
    m_grille->setStyleSheet("background:transparent;");
    m_corps->installEventFilter(this);

    majTitre();
    appliquerDisposition(Disposition::charger(m_cle));
    resize(1500, 950);
    QTimer::singleShot(0, this, [this]{ placerToile(); ouvrirEdition(); });
    QTimer::singleShot(150, this, [this]{ remplirVignettes(); });   // après l'affichage (dessins)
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
void AtelierVcp::majTitre()
{
    const QString nom = Disposition::nomVcpBiblio(m_cle);
    setWindowTitle(nom + QString::fromUtf8(" — atelier"));
    m_titre->setText(nom.toUpper());
    const QStringList pages = Disposition::pagesAvecVcp(m_cle);
    QStringList noms;
    for (const QString &p : pages) noms << Disposition::nomPage(p);
    m_info->setText(noms.isEmpty()
        ? QString::fromUtf8("Pas encore posé sur une page. Modifie les boutons, Enregistrer, puis « Poser dans la page… »")
        : QString::fromUtf8("Posé sur : %1. Enregistrer met ces pages à jour.").arg(noms.join(", ")));
    const bool origine = Disposition::estVcpOrigine(m_cle);
    if (m_bSupprimer) m_bSupprimer->setEnabled(m_cle != QLatin1String("monvcp") && !origine);
    if (m_bRenommer) m_bRenommer->setEnabled(!origine);
    if (m_bImp) m_bImp->setVisible(!origine);
    if (origine)
        m_info->setText(QString::fromUtf8("Le VCP de CNC12 tel qu'il est (lecture seule). « Dupliquer » pour en faire un VCP à modifier")
                        + (noms.isEmpty() ? QString() : QString::fromUtf8(" — posé sur : %1").arg(noms.join(", "))));
}

// vignettes de la bibliothèque : dessinées une par une (chacune prend un instant)
void AtelierVcp::remplirVignettes()
{
    m_vignettes->clear();
    const QStringList l = Disposition::bibliothequeVcp();
    for (const QString &cle : l) {
        auto *it = new QListWidgetItem(Disposition::nomVcpBiblio(cle), m_vignettes);
        it->setData(Qt::UserRole, cle);
        it->setTextAlignment(Qt::AlignHCenter | Qt::AlignTop);
        it->setToolTip(Disposition::nomVcpBiblio(cle));
        it->setSizeHint(QSize(214, 272));               // taille fixe : l'image arrive après
        { QPixmap vide(m_vignettes->iconSize()); vide.fill(Qt::transparent); it->setIcon(QIcon(vide)); }
        if (cle == m_cle) it->setSelected(true);
    }
    QStringList aFaire = l;
    auto *t = new QTimer(this);
    t->setInterval(20);
    connect(t, &QTimer::timeout, this, [this, t, aFaire]() mutable {
        if (aFaire.isEmpty()) { t->stop(); t->deleteLater(); return; }
        const QString cle = aFaire.takeFirst();
        const QPixmap px = BlocVcpElt::vignette(cle, m_vignettes->iconSize());
        for (int i = 0; i < m_vignettes->count(); ++i)
            if (m_vignettes->item(i)->data(Qt::UserRole).toString() == cle && !px.isNull()) {
                // fond sombre à la taille de l'icône : toutes les vignettes alignées
                QPixmap cadre(m_vignettes->iconSize());
                cadre.fill(Qt::transparent);
                QPainter pt(&cadre);
                pt.drawPixmap((cadre.width() - px.width()) / 2, (cadre.height() - px.height()) / 2, px);
                pt.end();
                m_vignettes->item(i)->setIcon(QIcon(cadre));
            }
    });
    t->start();
}

void AtelierVcp::selectionner(const QString &cle)
{
    for (int i = 0; i < m_vignettes->count(); ++i)
        m_vignettes->item(i)->setSelected(m_vignettes->item(i)->data(Qt::UserRole).toString() == cle);
}

bool AtelierVcp::abandonnerModifs()
{
    if (!m_edition || !m_edition->aDesModifs()) return true;
    return QMessageBox::question(this, windowTitle(),
        QString::fromUtf8("Des modifications de %1 ne sont pas enregistrées.\nLes abandonner ?")
            .arg(Disposition::nomVcpBiblio(m_cle))) == QMessageBox::Yes;
}

// ouvrir un autre VCP en grand, dans la même fenêtre
void AtelierVcp::changerVcp(const QString &cle)
{
    if (cle == m_cle) return;
    if (!abandonnerModifs()) { selectionner(m_cle); return; }
    if (m_edition) { m_edition->hide(); m_edition->deleteLater(); m_edition = nullptr; }
    m_cle = cle;
    majTitre();
    appliquerDisposition(Disposition::charger(m_cle));
    placerToile();
    selectionner(m_cle);
    QTimer::singleShot(0, this, [this]{ ouvrirEdition(); });
}

// nouveau VCP enregistré sous une nouvelle clé, avec un nom ; puis ouvert en grand
void AtelierVcp::creerVcp(const QVector<PlacementElt> &p, const QString &nomPropose)
{
    bool ok = false;
    const QString nom = QInputDialog::getText(this, QString::fromUtf8("Nouveau VCP"), QString::fromUtf8("Nom du VCP :"),
                                              QLineEdit::Normal, nomPropose, &ok).trimmed();
    if (!ok || nom.isEmpty()) return;
    const QString cle = Disposition::nouvelleCleVcp();
    if (!Disposition::enregistrer(cle, p, true)) {
        QMessageBox::warning(this, windowTitle(), QString::fromUtf8("Impossible d'écrire disposition.json."));
        return;
    }
    Disposition::renommerVcp(cle, nom);
    if (m_edition) { m_edition->hide(); m_edition->deleteLater(); m_edition = nullptr; }
    m_cle = cle;
    majTitre();
    appliquerDisposition(Disposition::charger(m_cle));
    placerToile();
    remplirVignettes();
    QTimer::singleShot(0, this, [this]{ ouvrirEdition(); });
    emit dispositionChangee();
}

void AtelierVcp::nouveauVcp()
{
    if (!abandonnerModifs()) return;
    QMessageBox q(QMessageBox::Question, QString::fromUtf8("Nouveau VCP"),
                  QString::fromUtf8("Le nouveau VCP part de quoi ?"), QMessageBox::Cancel, this);
    auto *bCnc = q.addButton(QString::fromUtf8("Du VCP de CNC12"), QMessageBox::AcceptRole);
    auto *bVide = q.addButton(QString::fromUtf8("D'un VCP vide"), QMessageBox::AcceptRole);
    q.exec();
    QVector<PlacementElt> p;
    if (q.clickedButton() == bCnc) {
        QString raison;
        p = Disposition::vcpCnc12Complet(QRect(0, 0, Disposition::COLS, Disposition::ROWS), &raison);
        if (p.isEmpty()) { QMessageBox::information(this, windowTitle(), raison); return; }
    } else if (q.clickedButton() == bVide) {
        PlacementElt c;                                  // un fond pour commencer (on ajoute les boutons dessus)
        c.id = "cadre:1";
        c.x = 0; c.y = 0; c.w = Disposition::COLS; c.h = Disposition::ROWS / 3;
        p << c;
    } else return;
    creerVcp(p, QString::fromUtf8("VCP %1").arg(Disposition::bibliothequeVcp().size() + 1));
}

void AtelierVcp::dupliquerVcp()
{
    // ce qui est à l'écran, même pas encore enregistré
    const QVector<PlacementElt> p = m_edition ? m_edition->placements() : Disposition::charger(m_cle);
    creerVcp(p, Disposition::nomVcpBiblio(m_cle) + QString::fromUtf8(" (copie)"));
}

void AtelierVcp::renommerVcp()
{
    bool ok = false;
    const QString nom = QInputDialog::getText(this, QString::fromUtf8("Renommer"), QString::fromUtf8("Nom du VCP :"),
                                              QLineEdit::Normal, Disposition::nomVcpBiblio(m_cle), &ok).trimmed();
    if (!ok || nom.isEmpty()) return;
    Disposition::renommerVcp(m_cle, nom);
    majTitre();
    for (int i = 0; i < m_vignettes->count(); ++i)
        if (m_vignettes->item(i)->data(Qt::UserRole).toString() == m_cle) m_vignettes->item(i)->setText(nom);
    emit dispositionChangee();
}

void AtelierVcp::supprimerVcp()
{
    if (m_cle == QLatin1String("monvcp")) return;
    const QStringList pages = Disposition::pagesAvecVcp(m_cle);
    QStringList noms;
    for (const QString &pg : pages) noms << Disposition::nomPage(pg);
    QString q = QString::fromUtf8("Supprimer le VCP « %1 » ?").arg(Disposition::nomVcpBiblio(m_cle));
    if (!noms.isEmpty()) q += QString::fromUtf8("\n\nIl est posé sur : %1. Il sera retiré de ces pages.").arg(noms.join(", "));
    if (QMessageBox::question(this, windowTitle(), q) != QMessageBox::Yes) return;
    const QString id = Disposition::idBloc(m_cle);
    for (const QString &pg : pages) {
        bool verrou = true;
        QVector<PlacementElt> pl = Disposition::charger(pg, &verrou);
        pl.erase(std::remove_if(pl.begin(), pl.end(), [&](const PlacementElt &e) { return e.id == id; }), pl.end());
        Disposition::enregistrer(pg, pl, verrou);
    }
    if (m_edition) { m_edition->hide(); m_edition->deleteLater(); m_edition = nullptr; }
    Disposition::supprimer(m_cle);
    BlocVcpElt::nouvelleVersion();
    emit dispositionChangee();
    m_cle = QStringLiteral("monvcp");
    majTitre();
    appliquerDisposition(Disposition::charger(m_cle));
    placerToile();
    remplirVignettes();
    QTimer::singleShot(0, this, [this]{ ouvrirEdition(); });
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
    if (Disposition::estVcpOrigine(m_cle)) return;      // VCP d'origine : lecture seule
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
        majTitre();
        if (enregistre) remplirVignettes();             // la vignette suit
        m_info->setText(enregistre ? QString::fromUtf8("%1 enregistré — les pages qui l'ont sont à jour").arg(Disposition::nomVcpBiblio(m_cle))
                                   : QString::fromUtf8("Modifications annulées"));
        QTimer::singleShot(0, this, [this]{ ouvrirEdition(); });   // on reste dans l'atelier
    });
}

void AtelierVcp::importerCnc12()
{
    const QString nom = Disposition::nomVcpBiblio(m_cle);
    if (QMessageBox::question(this, nom,
            QString::fromUtf8("Remplacer « %1 » par le VCP complet de CNC12 (peau active) ?\n\n"
                              "Les changements faits dans ce VCP sont perdus.").arg(nom)) != QMessageBox::Yes) return;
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
    remplirVignettes();
    ouvrirEdition();
}

void AtelierVcp::injecter(const QString &page)
{
    QVector<PlacementElt> pl = Disposition::charger(page);
    const QString nom = Disposition::nomVcpBiblio(m_cle), id = Disposition::idBloc(m_cle);
    bool aBloc = false;
    for (const PlacementElt &e : pl) if (e.id == id) aBloc = true;
    const QString q = aBloc
        ? QString::fromUtf8("La page %1 a déjà « %2 ». Le reposer à la place de son pupitre ?").arg(Disposition::nomPage(page), nom)
        : Disposition::questionMonVcp(page, pl).replace(QString::fromUtf8("Mon VCP"), QString::fromUtf8("« %1 »").arg(nom));
    if (QMessageBox::question(this, nom,
            q + QString::fromUtf8("\n\nC'est la dernière version enregistrée qui est posée (pense à Enregistrer avant).\n"
                                  "Ensuite, la page s'ouvre pour le placer."))
        != QMessageBox::Yes) return;
    QString raison;
    if (!Disposition::injecterMonVcp(page, pl, &raison, m_cle)) {
        QMessageBox::information(this, nom, raison);
        return;
    }
    Disposition::enregistrer(page, pl, false);
    emit dispositionChangee();
    emit placerDansPage(page);                   // la page s'ouvre en édition pour placer le bloc
    close();
}
