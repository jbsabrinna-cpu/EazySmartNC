// configpage.cpp — page Configuration (voir configpage.h)
#include "cnc12dossier.h"
#include <QFileInfo>
#include <QFileDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QDir>
#include "diagnostic.h"
#include "configpage.h"
#include "machinegeo.h"
#include "sim3dwidget.h"
#include "theme.h"
#include "translator.h"
#include "mpgtourne.h"
#include "plcinstall.h"
#include "centroidbridgewrapper.h"
#include "majversion.h"
#include "sim3dwidget.h"
#include <QPushButton>

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QStackedWidget>
#include <QScrollArea>
#include <QToolButton>
#include <QListWidget>
#include <QLabel>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QRadioButton>
#include <QButtonGroup>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHideEvent>
#include <QCheckBox>
#include <QTabWidget>
#include "disposition.h"
#include <QInputDialog>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QPainter>
#include "defautsprogramme.h"
#include "spinsigne.h"
#include "unites.h"
#include "helpanimwidget.h"
#include <functional>
#include <QButtonGroup>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QComboBox>
#include <QCheckBox>
#include <QRegularExpression>
#include <QFont>
#include <QColor>

namespace {
QString U(const char *s) { return QString::fromUtf8(s); }

QDoubleSpinBox *spin(QWidget *p, double mn, double mx, int dec = 1, const QString &suf = " mm")
{
    auto *s = new QDoubleSpinBox(p);
    s->setRange(mn, mx); s->setDecimals(dec); s->setSuffix(suf);
    s->setMinimumWidth(150); s->setButtonSymbols(QAbstractSpinBox::NoButtons);
    s->setAlignment(Qt::AlignRight);
    return s;
}

// la croix : 4 flèches vers un rond = prendre la position actuelle (Position repos, M6)
QIcon iconeCroix()
{
    QPixmap pm(QSize(40, 40) * 2); pm.setDevicePixelRatio(2); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
    const QColor c(0x2B, 0x6C, 0xD4);
    p.setPen(QPen(c, 2.2)); p.setBrush(Qt::NoBrush);
    p.drawEllipse(QPointF(20, 20), 5.5, 5.5);
    p.setBrush(c);
    for (int k = 0; k < 4; ++k) {
        p.save(); p.translate(20, 20); p.rotate(90 * k);
        p.drawLine(QPointF(0, -18), QPointF(0, -9));
        QPolygonF fl; fl << QPointF(-4, -11.5) << QPointF(4, -11.5) << QPointF(0, -7.5);
        p.drawPolygon(fl);
        p.restore();
    }
    p.end();
    return QIcon(pm);
}

QLabel *note(QWidget *p, const QString &t)
{
    auto *l = new QLabel(t, p);
    l->setWordWrap(true); l->setObjectName("note");
    return l;
}

bool copierDossier(const QString &src, const QString &dst)
{
    QDir d(src);
    if (!QDir().mkpath(dst)) return false;
    for (const QString &f : d.entryList(QDir::Files))
        if (!QFile::copy(d.filePath(f), dst + "/" + f)) return false;
    return true;
}

bool nomValide(const QString &n)
{
    static const QRegularExpression interdit(R"([\\/:*?"<>|])");
    return !n.trimmed().isEmpty() && !n.contains(interdit) && !n.startsWith('.');
}
} // namespace

// ═════════════════════════════════════════════════════════════
ConfigPage::ConfigPage(QWidget *parent) : QWidget(parent)
{
    setObjectName("pageConfig");
    auto *h = new QHBoxLayout(this);
    h->setContentsMargins(8, 8, 8, 8);
    h->setSpacing(8);

    // ── Menu des rubriques ──
    auto *menu = new QWidget(this);
    menu->setObjectName("menuConfig");
    menu->setFixedWidth(210);
    auto *mv = new QVBoxLayout(menu);
    mv->setContentsMargins(8, 8, 8, 8);
    mv->setSpacing(6);
    auto *lt = new QLabel(U("Configuration"), menu);
    lt->setObjectName("titreMenu");
    mv->addWidget(lt);
    const QStringList noms = { U("Machine"), U("Langue"), U("Affichage"), U("Liaison CNC12"), U("Unités"), U("Dossiers"), U("Programmes"), U("Disposition") };
    for (int k = 0; k < noms.size(); ++k) {
        auto *b = new QToolButton(menu);
        b->setText(noms[k]);
        b->setCheckable(true);
        b->setAutoExclusive(true);
        b->setFocusPolicy(Qt::NoFocus);
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        b->setMinimumHeight(44);
        b->setObjectName("rubrique");
        connect(b, &QToolButton::clicked, this, [this, k]{ ouvrir(Rubrique(k)); });
        mv->addWidget(b);
        m_menu << b;
    }
    mv->addStretch(1);
    h->addWidget(menu);

    m_pages = new QStackedWidget(this);
    // 28/12/2026 : pages longues (Liaison, Programmes…) dans une zone qui défile :
    // leur hauteur ne doit jamais agrandir la fenêtre au-delà de l'écran
    // (vu chez Jb : fenêtre de 1125 px de haut sur un écran de 1080)
    auto defile = [](QWidget *page) -> QWidget * {
        auto *sa = new QScrollArea;
        sa->setWidget(page);
        sa->setWidgetResizable(true);
        sa->setFrameShape(QFrame::NoFrame);
        sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        sa->viewport()->setAutoFillBackground(false);
        sa->setStyleSheet("QScrollArea{background:transparent;border:none;}");
        return sa;
    };
    m_pages->addWidget(defile(construireMachine()));
    m_pages->addWidget(defile(construireLangue()));
    m_pages->addWidget(defile(construireAffichage()));
    m_pages->addWidget(defile(construireCnc12()));
    m_pages->addWidget(defile(construireUnites()));
    m_pages->addWidget(defile(construireDossiers()));
    m_pages->addWidget(defile(construireProgrammes()));
    m_pages->addWidget(construireDisposition());
    h->addWidget(m_pages, 1);

    // ── Softkeys (une rangée, textes selon la rubrique) ──
    m_skBar = new QWidget;
    auto *sk = new QHBoxLayout(m_skBar);
    sk->setContentsMargins(4, 0, 4, 0);
    sk->setSpacing(2);
    for (int k = 0; k < 8; ++k) {
        auto *b = new QToolButton(m_skBar);
        b->setProperty("softkey", true);
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        b->setFocusPolicy(Qt::NoFocus);
        b->setToolButtonStyle(Qt::ToolButtonTextOnly);
        connect(b, &QToolButton::clicked, this, [this, k]{ if (k < m_skFn.size() && m_skFn[k]) m_skFn[k](); });
        sk->addWidget(b, 1);
        m_sk << b;
    }
    m_skFn.resize(8);

    remplirListe(MachineModel::nomActif());
    ouvrir(RMachine);
    appliquerTheme();
}

QWidget *ConfigPage::titre(const QString &t, const QString &sousTitre)
{
    auto *w = new QWidget;
    w->setObjectName("transparent");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 4);
    v->setSpacing(2);
    auto *l = new QLabel(t, w); l->setObjectName("titre");
    v->addWidget(l);
    if (!sousTitre.isEmpty()) v->addWidget(note(w, sousTitre));
    return w;
}

void ConfigPage::ouvrir(Rubrique r)
{
    m_rub = r;
    m_pages->setCurrentIndex(int(r));
    for (int k = 0; k < m_menu.size(); ++k) m_menu[k]->setChecked(k == int(r));
    majInfos();
    if (r == RDisposition) majDisposition();
    majSoftkeys();
}

void ConfigPage::setSk(int k, const QString &texte, std::function<void()> f)
{
    if (k < 0 || k >= m_sk.size()) return;
    m_sk[k]->setText(texte);
    m_sk[k]->setEnabled(bool(f));
    m_skFn[k] = std::move(f);
}

void ConfigPage::majSoftkeys()
{
    for (int k = 0; k < m_sk.size(); ++k) setSk(k, QString(), nullptr);
    switch (m_rub) {
    case RMachine:
        setSk(0, U("Nouvelle\nmachine"), [this]{ nouvelleMachine(); });
        setSk(1, U("Dupliquer"), [this]{ dupliquerMachine(); });
        setSk(2, U("Renommer"), [this]{ renommerMachine(); });
        setSk(3, U("Rendre\nactive"), [this]{ rendreActive(); });
        setSk(5, U("Centre table =\nbroche actuelle"), [this]{ calerCentre(); });
        setSk(6, U("Ouvrir le\ndossier"), [this]{ ouvrirDossierMachine(); });
        setSk(7, U("Enregistrer"), [this]{ enregistrerMachine(); });
        break;
    case RLangue:
        setSk(7, U("Enregistrer"), [this]{
            const QString code = m_cbLangue->currentData().toString();
            QSettings().setValue("language", code);
            QSettings("EazyNC", "EazyNC").setValue("language", code);
            Translator::instance().setLanguage(code);
            m_lblLangue->setText(U("Langue enregistrée : elle s'appliquera complètement au prochain démarrage d'EazyNC."));
        });
        break;
    case RDossiers:
        setSk(0, U("Ouvrir\nprogrammes"), [this]{ if (dossierProgrammes) QDesktopServices::openUrl(QUrl::fromLocalFile(dossierProgrammes())); });
        setSk(1, U("Ouvrir\nmachines"), [] { QDir().mkpath(MachineModel::racine()); QDesktopServices::openUrl(QUrl::fromLocalFile(MachineModel::racine())); });
        setSk(2, U("Ouvrir\nlangues"), [] {
            const QString f = Translator::instance().filePath();
            if (!f.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(f).absolutePath()));
        });
        break;
    case RCnc12:
        setSk(7, U("Actualiser"), [this]{ majInfos(); });
        break;
    case RDisposition: {
        bool v = true;
        const QString pg = pageDisp();
        Disposition::charger(pg, &v);
        if (!v) setSk(0, U("Modifier la page\n") + Disposition::nomPage(pg), [this]{ emit modifierPage(pageDisp()); });
        // pupitre : celui du VCP de CNC12 ou le nôtre (page déverrouillée)
        auto changerPupitre = [this](bool vcp) {
            const QString p = pageDisp();
            bool vv = true;
            QVector<PlacementElt> pl = Disposition::charger(p, &vv);
            if (vcp && QMessageBox::question(this, U("Disposition"), Disposition::questionVcpCnc12(p, pl))
                           != QMessageBox::Yes) return;
            if (!vcp && QMessageBox::question(this, U("Disposition"),
                    U("Remplacer le VCP de CNC12 de la page %1 par notre pupitre EazySmartNC ?\n\n"
                      "Tous les boutons Centroid de la page sont retirés, notre pupitre est posé à leur place.")
                        .arg(Disposition::nomPage(p))) != QMessageBox::Yes) return;
            QString raison;
            const bool ok = vcp ? Disposition::pupitreVcpCnc12(p, pl, &raison) : Disposition::pupitreEazy(p, pl, &raison);
            if (!ok) { QMessageBox::information(this, U("Disposition"), raison); return; }
            Disposition::enregistrer(p, pl, false);
            majDisposition();
            emit dispositionChangee();
            QMessageBox::information(this, U("Disposition"),
                raison + U("\n\nTout reste modifiable avec « Modifier la page » : déplacer, agrandir, retirer des boutons."));
        };
        if (!v) {
            setSk(1, U("Pupitre du\nVCP CNC12"), [changerPupitre]{ changerPupitre(true); });
            setSk(2, U("Notre\npupitre"), [changerPupitre]{ changerPupitre(false); });
        }
        setSk(3, U("Disposition\nd'origine"), [this]{
            const QString p = pageDisp();
            if (QMessageBox::question(this, U("Disposition"),
                    U("Remettre la disposition d'origine de la page %1 ?").arg(Disposition::nomPage(p))) != QMessageBox::Yes) return;
            Disposition::effacer(p);
            majDisposition();
            emit dispositionChangee();
        });
        // 26/12/2026 : atelier « Mon VCP » (VCP de CNC12 complet, modifié, puis injecté dans une page)
        setSk(4, U("Mon VCP\n(atelier)"), [this]{ emit ouvrirMonVcp(); });
        setSk(5, v ? U("Déverrouiller") : U("Verrouiller"), [this]{
            bool vv = true;
            const QString p = pageDisp();
            const QVector<PlacementElt> pl = Disposition::charger(p, &vv);
            Disposition::enregistrer(p, pl, !vv);
            majDisposition();
        });
        break;
    }
    default: break;
    }
}

// ═════════════════════════════════════════════════════════════
//  MACHINE
// ═════════════════════════════════════════════════════════════
QWidget *ConfigPage::construireMachine()
{
    auto *w = new QWidget;
    auto *h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(8);

    // Liste des machines
    auto *gauche = new QWidget(w);
    gauche->setObjectName("panneau");
    gauche->setFixedWidth(230);
    auto *gv = new QVBoxLayout(gauche);
    gv->setContentsMargins(8, 8, 8, 8);
    auto *lm = new QLabel(U("Machines"), gauche); lm->setObjectName("sousTitre");
    gv->addWidget(lm);
    m_liste = new QListWidget(gauche);
    m_liste->setObjectName("listeMachines");
    gv->addWidget(m_liste, 1);
    gv->addWidget(note(gauche, U("Une machine = un dossier dans « machines ». La machine active (en vert) sert dans toutes les vues 3D.")));
    connect(m_liste, &QListWidget::currentRowChanged, this, [this](int) {
        const QString n = nomSelection();
        if (!n.isEmpty() && n != m_nomCfg) chargerFormulaire(n);
    });
    h->addWidget(gauche);

    // Réglages
    auto *centre = new QWidget(w);
    centre->setObjectName("panneau");
    auto *cv = new QVBoxLayout(centre);
    cv->setContentsMargins(10, 8, 10, 8);
    auto *entete = new QHBoxLayout;
    m_lblNom = new QLabel(centre); m_lblNom->setObjectName("titre");
    m_lblSource = new QLabel(centre); m_lblSource->setObjectName("badge");
    entete->addWidget(m_lblNom);
    entete->addWidget(m_lblSource);
    entete->addStretch(1);
    cv->addLayout(entete);

    m_onglets = new QTabWidget(centre);
    m_onglets->setDocumentMode(true);
    cv->addWidget(m_onglets, 1);

    // 1. Type
    {
        auto *p = new QWidget;
        p->setObjectName("transparent");
        auto *v = new QVBoxLayout(p);
        v->addWidget(note(p, U("Comment la machine bouge par rapport à la table :")));
        auto *grp = new QButtonGroup(p);
        const char *txt[3] = { "Portique mobile en Y (routeur, comme la machine de Jb)",
                               "Table mobile en Y, portique fixe",
                               "Fraiseuse : table en X et Y, tête fixe (col de cygne)" };
        for (int k = 0; k < 3; ++k) {
            m_rbType[k] = new QRadioButton(U(txt[k]), p);
            grp->addButton(m_rbType[k], k);
            v->addWidget(m_rbType[k]);
        }
        v->addSpacing(8);
        v->addWidget(note(p, U("Modèle 3D « Simple » : EazyNC dessine la machine en blocs d'après ces réglages. "
                               "Modèle « importé » : pièces tirées d'un assemblage CAO (fichiers .ezm du dossier). "
                               "L'import direct d'un assemblage STEP arrive dans une prochaine version.")));
        v->addStretch(1);
        m_onglets->addTab(p, U("1  Type"));
    }
    // 2. Courses (lues dans CNC12)
    {
        auto *p = new QWidget;
        p->setObjectName("transparent");
        auto *v = new QVBoxLayout(p);
        m_lblCourses = new QLabel(p);
        m_lblCourses->setWordWrap(true);
        v->addWidget(m_lblCourses);
        v->addWidget(note(p, U("Les courses sont les limites logicielles de CNC12 : elles se règlent dans CNC12, "
                               "EazyNC les lit après les prises d'origine machine (POM).")));
        v->addStretch(1);
        m_onglets->addTab(p, U("2  Courses"));
    }
    // 3. Table
    {
        auto *p = new QWidget;
        p->setObjectName("transparent");
        auto *f = new QFormLayout(p);
        f->setLabelAlignment(Qt::AlignRight);
        m_sL = spin(p, 50, 10000, 0); m_sW = spin(p, 50, 10000, 0); m_sEp = spin(p, 1, 500, 1);
        m_cbMatiere = new QComboBox(p);
        for (const char *m : {"acier", "rainures", "martyr", "alu"})
            m_cbMatiere->addItem(MachineConfig::nomsMatiere(m), QString(m));
        m_sTrouD = spin(p, 1, 100, 1); m_sPas = spin(p, 5, 1000, 1); m_sDepart = spin(p, 0, 1000, 1);
        m_sRainuresL = spin(p, 0, 10000, 0); m_sUtileW = spin(p, 0, 10000, 0);
        m_sRainuresL->setSpecialValueText(U("toute la table"));
        m_sUtileW->setSpecialValueText(U("toute la table"));
        f->addRow(U("Longueur en X"), m_sL);
        f->addRow(U("Largeur en Y"), m_sW);
        f->addRow(U("Épaisseur"), m_sEp);
        f->addRow(U("Matière / fixation"), m_cbMatiere);
        f->addRow(U("Ø taraudage / largeur rainure"), m_sTrouD);
        f->addRow(U("Pas"), m_sPas);
        f->addRow(U("Premier trou depuis le bord"), m_sDepart);
        f->addRow(U("Longueur rainurée (centrée)"), m_sRainuresL);
        f->addRow(U("Largeur utile (centrée, goulottes autour)"), m_sUtileW);
        auto maj = [this]{
            const QString m = m_cbMatiere->currentData().toString();
            const bool trous = (m == "acier" || m == "rainures");
            m_sTrouD->setEnabled(trous); m_sPas->setEnabled(trous); m_sDepart->setEnabled(trous);
            m_sRainuresL->setEnabled(m == "rainures");
        };
        connect(m_cbMatiere, &QComboBox::currentIndexChanged, this, maj);
        m_onglets->addTab(p, U("3  Table"));
    }
    // 4. Broche
    {
        auto *p = new QWidget;
        p->setObjectName("transparent");
        auto *f = new QFormLayout(p);
        f->setLabelAlignment(Qt::AlignRight);
        m_sNez = spin(p, 10, 2000, 1); m_sBroche = spin(p, 20, 400, 0);
        m_sPalpD = spin(p, 1, 300, 1); m_sPalpH = spin(p, 1, 500, 1);
        f->addRow(U("Nez de broche au-dessus de la table (Z machine 0)"), m_sNez);
        f->addRow(U("Ø de la broche"), m_sBroche);
        f->addRow(U("Palpeur d'outil : Ø"), m_sPalpD);
        f->addRow(U("Palpeur d'outil : hauteur sur la table"), m_sPalpH);
        f->addRow(note(p, U("Pour le nez de broche : en Z machine 0, mesurer la distance entre le nez (sans outil) et le dessus de la table.")));
        m_onglets->addTab(p, U("4  Broche"));
    }
    // 5. Calage
    {
        auto *p = new QWidget;
        p->setObjectName("transparent");
        auto *v = new QVBoxLayout(p);
        m_lblCalage = new QLabel(p);
        m_lblCalage->setWordWrap(true);
        v->addWidget(m_lblCalage);
        auto *f = new QFormLayout;
        f->setLabelAlignment(Qt::AlignRight);
        m_cbPalp = new QCheckBox(U("Placer la table d'après le palpeur d'outil (G30 P3)"), p);
        m_sPalpX = spin(p, -5000, 5000, 1); m_sPalpY = spin(p, -5000, 5000, 1);
        f->addRow(m_cbPalp);
        f->addRow(U("Palpeur : X depuis le centre de la table"), m_sPalpX);
        f->addRow(U("Palpeur : Y depuis le centre de la table"), m_sPalpY);
        v->addLayout(f);
        v->addWidget(note(p, U("Méthode : après les POM, amener la broche à la main au-dessus du centre de la table, "
                               "puis softkey « Centre table = broche actuelle ». EazyNC relève le centre et, si le palpeur "
                               "d'outil est connu, sa position sur la table. Vérifier ensuite en déplaçant X et Y : "
                               "la machine 3D doit suivre.")));
        connect(m_cbPalp, &QCheckBox::toggled, this, [this](bool on){ m_sPalpX->setEnabled(on); m_sPalpY->setEnabled(on); });
        v->addStretch(1);
        m_onglets->addTab(p, U("5  Calage"));
    }
    h->addWidget(centre, 1);

    // Aperçu 3D (machine active, outil à sa position réelle)
    auto *droite = new QWidget(w);
    droite->setObjectName("panneau");
    droite->setMinimumWidth(360);
    auto *dv = new QVBoxLayout(droite);
    dv->setContentsMargins(6, 6, 6, 6);
    auto *la = new QLabel(U("Aperçu 3D — machine active"), droite); la->setObjectName("sousTitre");
    dv->addWidget(la);
    m_apercu = new Sim3DWidget(droite);
    m_apercu->setObjectName("simConfig");
    if (QWidget *tp = m_apercu->findChild<QWidget *>("tpBar")) tp->hide();
    m_apercu->setShowTool(true);
    m_apercu->setShowToolPath(false);
    m_apercu->setApercuHorsLigne(true);    // machine visible même sans CNC12
    m_apercu->setMinimumHeight(240);
    dv->addWidget(m_apercu, 1);
    // L'aperçu suit tout de suite le type, la table, le nez et la broche cochés
    for (QRadioButton *rb : m_rbType)
        connect(rb, &QRadioButton::toggled, this, [this](bool on) { if (on) majApercuDirect(); });
    for (QDoubleSpinBox *sp : {m_sL, m_sW, m_sEp, m_sTrouD, m_sPas, m_sDepart, m_sRainuresL, m_sUtileW, m_sNez, m_sBroche})
        connect(sp, &QDoubleSpinBox::valueChanged, this, [this] { majApercuDirect(); });
    connect(m_cbMatiere, &QComboBox::currentIndexChanged, this, [this] { majApercuDirect(); });
    dv->addWidget(note(droite, U("Sans CNC12 : machine au repos. Après les prises d'origine machine, elle suit la position réelle. Double-clic : tout voir.")));
    h->addWidget(droite, 1);
    return w;
}

QString ConfigPage::nomSelection() const
{
    QListWidgetItem *it = m_liste ? m_liste->currentItem() : nullptr;
    return it ? it->data(Qt::UserRole).toString() : QString();
}

void ConfigPage::remplirListe(const QString &selection)
{
    const QString actif = MachineModel::nomActif();
    QSignalBlocker b(m_liste);
    m_liste->clear();
    for (const QString &n : MachineModel::liste()) {
        auto *it = new QListWidgetItem(n == actif ? n + U("   ● active") : n, m_liste);
        it->setData(Qt::UserRole, n);
        if (n == actif) { QFont f = it->font(); f.setBold(true); it->setFont(f); it->setForeground(QColor("#5E8A12")); }
    }
    int row = 0;
    for (int k = 0; k < m_liste->count(); ++k)
        if (m_liste->item(k)->data(Qt::UserRole).toString() == selection) row = k;
    if (m_liste->count()) { m_liste->setCurrentRow(row); chargerFormulaire(nomSelection()); }
    else {
        m_nomCfg.clear();
        m_lblNom->setText(U("Aucune machine"));
        m_lblSource->setText(U("softkey « Nouvelle machine »"));
    }
}

void ConfigPage::chargerFormulaire(const QString &nom)
{
    MachineConfig c;
    if (!c.lire(dossierDe(nom))) return;
    annulerApercuDirect();                       // aperçu non enregistré : on revient à la machine enregistrée
    m_chargementFormulaire = true;
    if (!c.brut.contains("palpeur")) {           // ancien fichier : palpeur des réglages actuels
        c.palpD = MachineGeo::i().palpD; c.palpH = MachineGeo::i().palpH;
    }
    m_cfg = c; m_nomCfg = nom;
    m_lblNom->setText(nom);
    m_lblSource->setText(trf(c.source == "importee" ? U("Modèle importé (CAO)") : U("Modèle simple (blocs)")));
    const int t = c.type == "table" ? 1 : c.type == "col" ? 2 : 0;
    if (m_rbType[t]) m_rbType[t]->setChecked(true);
    m_sL->setValue(c.tableL); m_sW->setValue(c.tableW); m_sEp->setValue(c.tableEp);
    m_cbMatiere->setCurrentIndex(qMax(0, m_cbMatiere->findData(c.matiere)));
    m_sTrouD->setValue(c.trouD); m_sPas->setValue(c.pas); m_sDepart->setValue(c.depart);
    m_sRainuresL->setValue(c.rainuresL); m_sUtileW->setValue(c.utileW);
    m_sNez->setValue(c.nezHaut); m_sBroche->setValue(c.brocheD);
    m_sPalpD->setValue(c.palpD); m_sPalpH->setValue(c.palpH);
    m_cbPalp->setChecked(c.palpConnu);
    m_sPalpX->setValue(c.palpX); m_sPalpY->setValue(c.palpY);
    m_sPalpX->setEnabled(c.palpConnu); m_sPalpY->setEnabled(c.palpConnu);
    // Un modèle importé garde sa table et son type (pièces CAO)
    const bool simple = c.source != "importee";
    for (QRadioButton *rb : m_rbType) rb->setEnabled(simple);
    for (QWidget *x : std::initializer_list<QWidget*>{m_cbMatiere, m_sTrouD, m_sPas, m_sDepart, m_sRainuresL, m_sUtileW, m_sBroche}) x->setEnabled(simple);
    if (simple) emit m_cbMatiere->currentIndexChanged(m_cbMatiere->currentIndex());
    m_chargementFormulaire = false;
    majInfos();
}

void ConfigPage::majApercuDirect()
{
    if (m_chargementFormulaire || m_nomCfg.isEmpty() || m_cfg.source == "importee") return;
    if (m_nomCfg != MachineModel::nomActif()) return;      // l'aperçu montre la machine active
    MachineConfig c = m_cfg;
    lireFormulaire(c);
    MachineModel::i().apercuSimple(c);
    m_apercuModifie = true;
    if (m_apercu) { m_apercu->update(); m_apercu->fitAll(); }
}

void ConfigPage::annulerApercuDirect()
{
    if (!m_apercuModifie) return;
    m_apercuModifie = false;
    MachineModel::i().recharger();
    if (m_apercu) m_apercu->update();
}

void ConfigPage::hideEvent(QHideEvent *e)
{
    annulerApercuDirect();                       // les autres vues gardent la machine enregistrée
    QWidget::hideEvent(e);
}

void ConfigPage::lireFormulaire(MachineConfig &c) const
{
    c.type = m_rbType[1]->isChecked() ? "table" : m_rbType[2]->isChecked() ? "col" : "portique";
    c.tableL = m_sL->value(); c.tableW = m_sW->value(); c.tableEp = m_sEp->value();
    c.matiere = m_cbMatiere->currentData().toString();
    c.trouD = m_sTrouD->value(); c.pas = m_sPas->value(); c.depart = m_sDepart->value();
    c.rainuresL = m_sRainuresL->value(); c.utileW = m_sUtileW->value();
    c.nezHaut = m_sNez->value(); c.brocheD = m_sBroche->value();
    c.palpD = m_sPalpD->value(); c.palpH = m_sPalpH->value();
    c.palpConnu = m_cbPalp->isChecked();
    c.palpX = m_sPalpX->value(); c.palpY = m_sPalpY->value();
}

void ConfigPage::appliquerMachineActive()
{
    m_apercuModifie = false;
    MachineModel &mm = MachineModel::i();
    mm.recharger();
    MachineConfig c;
    if (c.lire(MachineModel::dossier())) {
        // La table et le palpeur servent aussi aux alertes de la simulation
        MachineGeo &g = MachineGeo::i();
        g.tableL = c.tableL; g.tableW = c.tableW; g.tableEp = c.tableEp;
        g.palpD = c.palpD; g.palpH = c.palpH;
        g.enregistrer();
        ++g.version;
    }
    emit machineChangee();
}

void ConfigPage::enregistrerMachine()
{
    if (m_nomCfg.isEmpty()) return;
    lireFormulaire(m_cfg);
    if (!m_cfg.ecrire(dossierDe(m_nomCfg))) {
        QMessageBox::warning(this, U("Machine"), U("Impossible d'écrire machine.json dans\n") + dossierDe(m_nomCfg));
        return;
    }
    if (m_nomCfg == MachineModel::nomActif()) appliquerMachineActive();
    m_lblSource->setText(m_lblSource->text().section(U("  ·"), 0, 0) + U("  ·  enregistrée"));
}

void ConfigPage::nouvelleMachine()
{
    bool ok = false;
    const QString n = QInputDialog::getText(this, U("Nouvelle machine"), U("Nom de la machine :"),
                                            QLineEdit::Normal, U("Ma machine"), &ok).trimmed();
    if (!ok) return;
    if (!nomValide(n) || QFileInfo::exists(dossierDe(n))) {
        QMessageBox::warning(this, U("Nouvelle machine"), U("Nom invalide ou déjà utilisé."));
        return;
    }
    MachineConfig c;
    c.nom = n;
    const MachineGeo &g = MachineGeo::i();
    c.tableL = g.tableL; c.tableW = g.tableW; c.tableEp = g.tableEp;
    c.palpD = g.palpD; c.palpH = g.palpH;
    if (!c.ecrire(dossierDe(n))) { QMessageBox::warning(this, U("Nouvelle machine"), U("Impossible de créer le dossier.")); return; }
    const bool premiere = MachineModel::liste().size() == 1;
    if (premiere) { MachineModel::setNomActif(n); appliquerMachineActive(); }
    remplirListe(n);
    m_onglets->setCurrentIndex(0);
}

void ConfigPage::dupliquerMachine()
{
    const QString src = nomSelection();
    if (src.isEmpty()) return;
    bool ok = false;
    const QString n = QInputDialog::getText(this, U("Dupliquer"), U("Nom de la copie :"),
                                            QLineEdit::Normal, src + U(" copie"), &ok).trimmed();
    if (!ok) return;
    if (!nomValide(n) || QFileInfo::exists(dossierDe(n))) {
        QMessageBox::warning(this, U("Dupliquer"), U("Nom invalide ou déjà utilisé."));
        return;
    }
    if (!copierDossier(dossierDe(src), dossierDe(n))) { QMessageBox::warning(this, U("Dupliquer"), U("Copie impossible.")); return; }
    MachineConfig c;
    if (c.lire(dossierDe(n))) { c.nom = n; c.ecrire(dossierDe(n)); }
    remplirListe(n);
}

void ConfigPage::renommerMachine()
{
    const QString ancien = nomSelection();
    if (ancien.isEmpty()) return;
    bool ok = false;
    const QString n = QInputDialog::getText(this, U("Renommer"), U("Nouveau nom :"),
                                            QLineEdit::Normal, ancien, &ok).trimmed();
    if (!ok || n == ancien) return;
    if (!nomValide(n) || QFileInfo::exists(dossierDe(n))) {
        QMessageBox::warning(this, U("Renommer"), U("Nom invalide ou déjà utilisé."));
        return;
    }
    const bool etaitActive = (ancien == MachineModel::nomActif());
    if (!QDir().rename(dossierDe(ancien), dossierDe(n))) {
        QMessageBox::warning(this, U("Renommer"), U("Renommage impossible (fichier ouvert ?)."));
        return;
    }
    MachineConfig c;
    if (c.lire(dossierDe(n))) { c.nom = n; c.ecrire(dossierDe(n)); }
    m_nomCfg.clear();
    if (etaitActive) { MachineModel::setNomActif(n); MachineModel::i().dossierActif = dossierDe(n); }
    remplirListe(n);
}

void ConfigPage::rendreActive()
{
    const QString n = nomSelection();
    if (n.isEmpty()) return;
    MachineModel::setNomActif(n);
    appliquerMachineActive();
    remplirListe(n);
}

void ConfigPage::calerCentre()
{
    if (m_nomCfg.isEmpty()) return;
    double x = 0, y = 0, z = 0;
    if (!positionMachine || !positionMachine(x, y, z)) {
        QMessageBox::information(this, U("Calage"), U("Position machine inconnue : CNC12 doit être connecté et les prises d'origine machine (POM) faites."));
        return;
    }
    lireFormulaire(m_cfg);
    m_cfg.centreConnu = true; m_cfg.centreX = x; m_cfg.centreY = y;
    const MachineGeo &g = MachineGeo::i();
    QString txt = U("Centre de la table relevé : X %1  Y %2 (coordonnées machine).").arg(x, 0, 'f', 2).arg(y, 0, 'f', 2);
    if (g.palpOk) {
        m_cfg.palpConnu = true;
        m_cfg.palpX = g.palpX - x; m_cfg.palpY = g.palpY - y;
        txt += U("\nPalpeur d'outil : X %1  Y %2 depuis le centre de la table.").arg(m_cfg.palpX, 0, 'f', 1).arg(m_cfg.palpY, 0, 'f', 1);
    }
    m_cfg.ecrire(dossierDe(m_nomCfg));
    chargerFormulaire(m_nomCfg);
    if (m_nomCfg == MachineModel::nomActif()) appliquerMachineActive();
    m_onglets->setCurrentIndex(4);
    QMessageBox::information(this, U("Calage"), txt);
}

void ConfigPage::ouvrirDossierMachine()
{
    const QString n = nomSelection();
    const QString d = n.isEmpty() ? MachineModel::racine() : dossierDe(n);
    QDir().mkpath(d);
    QDesktopServices::openUrl(QUrl::fromLocalFile(d));
}

// ═════════════════════════════════════════════════════════════
//  LANGUE, AFFICHAGE, CNC12, UNITÉS, DOSSIERS
// ═════════════════════════════════════════════════════════════
QWidget *ConfigPage::construireLangue()
{
    auto *w = new QWidget; w->setObjectName("panneau");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(14, 10, 14, 10);
    v->addWidget(titre(U("Langue"), U("Les textes de l'interface sont dans le fichier eazync.msg (dossier « lang » à côté d'EazyNC), "
                                    "une entrée par texte avec une ligne par langue (fr:, en:…). Pour ajouter une langue, "
                                    "il suffit d'ajouter ses lignes dans ce fichier.")));
    auto *f = new QFormLayout;
    m_cbLangue = new QComboBox(w);
    QStringList langs = Translator::instance().availableLanguages();
    for (const char *l : {"fr", "en"}) if (!langs.contains(l)) langs << l;
    const QHash<QString, QString> noms = { {"fr", U("Français")}, {"en", "English"}, {"de", "Deutsch"},
                                           {"es", U("Español")}, {"it", "Italiano"}, {"pt", U("Português")} };
    for (const QString &c : langs) m_cbLangue->addItem(noms.value(c, c), c);
    m_cbLangue->setCurrentIndex(qMax(0, m_cbLangue->findData(Translator::instance().language())));
    f->addRow(U("Langue de l'interface"), m_cbLangue);
    v->addLayout(f);
    m_lblLangue = note(w, U("La traduction est commencée : le fichier contient déjà les textes des onglets et de plusieurs menus, "
                            "l'interface les utilisera petit à petit."));
    v->addWidget(m_lblLangue);
    v->addStretch(1);
    return w;
}

QWidget *ConfigPage::construireAffichage()
{
    auto *w = new QWidget; w->setObjectName("panneau");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(14, 10, 14, 10);
    v->addWidget(titre(U("Affichage"), U("Thème de toute l'application (même effet que le bouton en haut).")));
    m_rbClair = new QRadioButton(U("Mode clair"), w);
    m_rbSombre = new QRadioButton(U("Mode sombre"), w);
    auto *grp = new QButtonGroup(w);
    grp->addButton(m_rbClair); grp->addButton(m_rbSombre);
    v->addWidget(m_rbClair);
    v->addWidget(m_rbSombre);
    connect(m_rbSombre, &QRadioButton::toggled, this, [this](bool on){ if (on != Theme::sombre()) emit themeDemande(on); });

    // 01/01/2027 : moteur de simulation 3D (caché tant qu'il n'est pas prêt)
    if (Heightmap::kCouchesDispo) {
    v->addSpacing(12);
    v->addWidget(titre(TRF("Simulation 3D"),
                       TRF("« Couches » montre la matière au-dessus d'un creux : rainure en T, filetage, dessous de chanfrein. "
                           "Si la simulation est trop lente ou s'affiche mal sur votre PC, prenez « Classique ».")));
    {
        auto *rbCouches = new QRadioButton(TRF("Couches (rainures en T, filetages)"), w);
        auto *rbClass   = new QRadioButton(TRF("Classique (une hauteur par point, plus rapide)"), w);
        auto *g = new QButtonGroup(w);
        g->addButton(rbCouches); g->addButton(rbClass);
        const bool c = QSettings("EazyNC", "EazyNC").value("sim/couches", false).toBool();
        rbCouches->setChecked(c); rbClass->setChecked(!c);
        connect(rbCouches, &QRadioButton::toggled, this, [](bool on) {
            QSettings("EazyNC", "EazyNC").setValue("sim/couches", on);
            Sim3DWidget::changerMoteur(on);          // appliqué tout de suite
        });
        v->addWidget(rbCouches);
        v->addWidget(rbClass);
    }
    }

    // 01/01/2027 : message au démarrage quand une nouvelle version sort
    v->addSpacing(12);
    v->addWidget(titre(TRF("Nouvelles versions"),
                       TRF("Au démarrage, si le PC a Internet, EazySmartNC regarde sur GitHub s'il existe une version plus récente.")));
    auto *cbMaj = new QCheckBox(TRF("Prévenir des nouvelles versions"), w);
    cbMaj->setChecked(MajVersion::actif());
    connect(cbMaj, &QCheckBox::toggled, this, [](bool on) { MajVersion::setActif(on); });
    v->addWidget(cbMaj);
    v->addStretch(1);
    return w;
}

QWidget *ConfigPage::construireCnc12()
{
    auto *w = new QWidget; w->setObjectName("panneau");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(14, 10, 14, 10);
    v->addWidget(titre(U("Liaison CNC12"), U("EazyNC lance CNC12 au démarrage et dialogue avec lui par l'API Centroid (CentroidWrapper v2).")));
    m_lblCnc12 = new QLabel(w);
    m_lblCnc12->setWordWrap(true);
    m_lblCnc12->setTextFormat(Qt::RichText);
    v->addWidget(m_lblCnc12);

    // 28/12/2026 : dossier de CNC12 (C:\cncm fraisage, C:\cncr Router…)
    v->addSpacing(12);
    v->addWidget(titre(TRF("Dossier de CNC12"),
                       TRF("Automatique : le CNC12 qui tourne, sinon C:\\cncm (fraisage), C:\\cncr (Router) ou C:\\cnct (tour).")));
    {
        auto *h = new QHBoxLayout;
        auto *ed = new QLineEdit(w);
        ed->setReadOnly(true);
        ed->setMinimumHeight(40);
        auto *bPar = new QPushButton(TRF("Parcourir…"), w);
        auto *bAuto = new QPushButton(TRF("Automatique"), w);
        bPar->setMinimumHeight(40); bAuto->setMinimumHeight(40);
        h->addWidget(ed, 1); h->addWidget(bPar); h->addWidget(bAuto);
        v->addLayout(h);
        auto *etat = new QLabel(w);
        etat->setWordWrap(true);
        etat->setTextFormat(Qt::RichText);
        v->addWidget(etat);
        auto nomDe = [](const QString &p) {
            return p == "cncm" ? QString::fromUtf8("CNC12 fraisage (cncm.exe)")
                 : p == "cncr" ? QStringLiteral("CNC12 Router (cncr.exe)")
                 : p == "cnct" ? QStringLiteral("CNC12 tour (cnct.exe)") : QString();
        };
        auto maj = [ed, etat, nomDe] {
            const QString choisi = Cnc12::dossierChoisi();
            const QString d = choisi.isEmpty() ? Cnc12::dossier() : choisi;
            ed->setText(QDir::toNativeSeparators(d) + (choisi.isEmpty() ? TRF("   (automatique)") : QString()));
            const QString p = Cnc12::prefixeDe(d);
            QString t = p.isEmpty()
                ? QString("<span style='color:#C02020'>&#10007; %1</span>").arg(TRF("Aucun CNC12 dans ce dossier."))
                : QString("<span style='color:#3B8A12'>&#10003; %1</span>").arg(TRF("%1 trouvé.").arg(nomDe(p)));
            if (QDir::fromNativeSeparators(d) != Cnc12::dossier() || p != Cnc12::prefixe())
                t += "<br>" + TRF("Prend effet au prochain démarrage d'EazyNC (en cours : %1).").arg(Cnc12::dossierNatif());
            etat->setText(t);
        };
        maj();
        connect(bPar, &QPushButton::clicked, this, [this, maj] {
            const QString d = QFileDialog::getExistingDirectory(this, TRF("Dossier de CNC12"), Cnc12::dossierNatif());
            if (d.isEmpty()) return;
            if (Cnc12::prefixeDe(d).isEmpty()
                && QMessageBox::question(this, TRF("Dossier de CNC12"),
                       TRF("Aucun programme CNC12 (cncm.exe, cncr.exe ou cnct.exe) dans ce dossier.\n\nLe garder quand même ?"))
                   != QMessageBox::Yes) return;
            Cnc12::definirDossier(d);
            maj();
        });
        connect(bAuto, &QPushButton::clicked, this, [maj] { Cnc12::definirDossier(QString()); maj(); });
    }

    // 26/12/2026 : PLC EazySmartNC (fonctions à cocher, installation)
    v->addSpacing(12);
    v->addWidget(titre(TRF("PLC EazySmartNC"),
                       TRF("Jog par le PLC (×1 / ×10 / ×100), Départ cycle protégé, Stop de la manivelle en pause, broche gardée en MDI.")));
    {
        auto *h = new QHBoxLayout;
        auto *lbl = new QLabel(w);
        lbl->setWordWrap(true);
        auto maj = [lbl] {
            lbl->setText(PlcInstall::plcRotInstalle() ? TRF("Installé : PLC complet (avec le jog par le PLC).")
                         : PlcInstall::plcEazyInstalle() ? TRF("Installé : PLC sécurité (sans le jog par le PLC).")
                         : PlcInstall::cnc12Present() ? TRF("Pas installé : CNC12 garde son PLC d'origine.")
                         : (Cnc12::present() && !Cnc12::estFraisage() && !Cnc12::estRouter())
                             ? TRF("%1 : le PLC EazySmartNC (fait pour Acorn fraisage ou Router) n'est pas proposé.").arg(Cnc12::nomVersion())
                             : TRF("CNC12 (Acorn fraisage ou Router) introuvable dans %1.").arg(Cnc12::dossierNatif()));
        };
        maj();
        auto *b = new QPushButton(TRF("Fonctions et installation…"), w);
        b->setMinimumHeight(40);
        connect(b, &QPushButton::clicked, this, [this, maj] {
            PlcInstall d(false, this);
            d.exec();
            maj();
            if (d.aLanceInstalleur()) window()->close();
        });
        h->addWidget(lbl, 1);
        h->addWidget(b);
        v->addLayout(h);
    }

    // 24/12/2026 : mode hors ligne (programmer sans CNC12 : bureau, essai du logiciel)
    v->addSpacing(12);
    v->addWidget(titre(TRF("Mode hors ligne"),
                       TRF("Pour programmer sans machine : au bureau, ou pour essayer EazyNC.")));
    auto *cbHors = new QCheckBox(TRF("Hors ligne : ne pas lancer CNC12 et ne pas s'y connecter"), w);
    cbHors->setChecked(QSettings("EazyNC", "EazyNC").value("liaison/horsLigne", false).toBool());
    connect(cbHors, &QCheckBox::toggled, this, [](bool on) {
        QSettings("EazyNC", "EazyNC").setValue("liaison/horsLigne", on);
    });
    v->addWidget(cbHors);

    // 24/12/2026 : journal de diagnostic détaillé (testeurs)
    v->addSpacing(12);
    v->addWidget(titre(TRF("Journal de diagnostic"),
                       TRF("Pour nous aider à comprendre un problème chez vous (fenêtres, jog, vitesses).")));
    auto *cbDiag = new QCheckBox(TRF("Noter en détail dans le journal : fenêtres au premier plan, boutons du pupitre, vitesses mesurées"), w);
    cbDiag->setChecked(Diagnostic::actif());
    connect(cbDiag, &QCheckBox::toggled, this, [](bool on) { Diagnostic::setActif(on); });
    v->addWidget(cbDiag);
    v->addWidget(note(w, TRF("Lecture seule : rien n'est envoyé à CNC12. Le journal est dans le dossier « journaux » "
                             "à côté d'EazyNC.exe : envoyez-le avec votre rapport.")));
    v->addWidget(note(w, TRF("Programmation, simulation et G-code restent disponibles. Exécution, mode manuel et "
                             "table d'outils CNC12 ne sont pas reliés à la machine. "
                             "Prend effet au prochain démarrage d'EazyNC.")));

    // 26/12/2026 : broche sans codeur -> temps fixe pour prendre sa vitesse
    v->addSpacing(12);
    v->addWidget(titre(TRF("Broche"),
                       TRF("Temps pour passer de l'arrêt à la vitesse maxi (pas de codeur : EazyNC attend ce temps).")));
    {
        auto *h = new QHBoxLayout;
        h->addWidget(new QLabel(TRF("Montée en vitesse de la broche :"), w));
        auto *sp = new QDoubleSpinBox(w);
        sp->setRange(0.5, 60.0); sp->setDecimals(1); sp->setSingleStep(0.5); sp->setSuffix(" s");
        sp->setValue(QSettings("EazyNC", "EazyNC").value("broche/montee", 8.0).toDouble());
        connect(sp, &QDoubleSpinBox::valueChanged, this, [](double s) {
            QSettings("EazyNC", "EazyNC").setValue("broche/montee", s);
        });
        h->addWidget(sp);
        h->addStretch(1);
        v->addLayout(h);
    }
    v->addWidget(note(w, TRF("Sert au Départ cycle après un Stop (la broche repart, puis le mouvement) et à "
                             "« Aborder la position » (tempo avant de descendre). Mets un peu de marge.")));

    // 30/12/2026 : réglage « Manivelle en 3D ROT » retiré (jog et manivelle tournés
    // abandonnés) : le jog et la manivelle restent en axes machine.

    // 30/12/2026 (Jb) : vitesses du jog CONTINU (touche tenue) pour x1 / x10 / x100.
    // Le pas du jog pas à pas et de la manivelle reste celui du Wizard (paramètre 40).
    v->addSpacing(12);
    v->addWidget(titre(TRF("Jog continu (touche tenue)"),
                       TRF("Vitesse pour x1, x10 et x100. Le pas du jog pas à pas et de la manivelle reste celui du Wizard de CNC12.")));
    {
        const bool po = Unites::pouces();
        const double k = po ? 1.0 / Unites::MM_PAR_POUCE : 1.0;
        double cnc[3] = {0, 0, 0}, maxXY = 0;
        CentroidBridgeWrapper::avancesJogCnc12(cnc, &maxXY);
        // Sans le PLC EazySmartNC complet, ces vitesses ne servent à rien : on le dit
        if (!PlcInstall::plcRotInstalle() || !PlcInstall::jogPlc()) {
            auto *av = new QLabel(TRF("⚠  Vous devez installer les fonctions PLC (case « Jog par le PLC ») pour utiliser ces trois avances : "
                                      "PLC EazySmartNC, bouton « Fonctions et installation… » plus haut."), w);
            av->setWordWrap(true);
            av->setStyleSheet("QLabel{background:#FFF1C2;color:#7A4B00;font-weight:bold;border:1px solid #E0B040;"
                              "border-radius:4px;padding:6px 10px;}");
            v->addWidget(av);
        }
        auto *g = new QGridLayout;
        QDoubleSpinBox *sp[3];
        const char *noms[3] = { "x1", "x10", "x100" };
        for (int i = 0; i < 3; ++i) {
            sp[i] = new QDoubleSpinBox(w);
            sp[i]->setRange(0, 50000 * k);
            sp[i]->setDecimals(po ? 1 : 0);
            sp[i]->setSuffix(po ? " in/min" : " mm/min");
            sp[i]->setMinimumWidth(150);
            const double val = PlcInstall::jogContinu(i);
            sp[i]->setValue((val > 0 ? val : cnc[i]) * k);
            g->addWidget(new QLabel(QString::fromLatin1(noms[i]), w), i, 0);
            g->addWidget(sp[i], i, 1);
            auto *lc = new QLabel(cnc[i] > 0 ? TRF("CNC12 : %1").arg(QString::number(cnc[i] * k, 'f', po ? 1 : 0)) : QString(), w);
            lc->setStyleSheet("color:#6B746B;");
            g->addWidget(lc, i, 2);
            connect(sp[i], qOverload<double>(&QDoubleSpinBox::valueChanged), this, [i, k](double x) {
                PlcInstall::setJogContinu(i, x / k);
            });
        }
        auto *bCnc = new QPushButton(TRF("Reprendre les valeurs de CNC12"), w);
        g->addWidget(bCnc, 3, 1);
        g->setColumnStretch(3, 1);
        connect(bCnc, &QPushButton::clicked, this, [sp, cnc, k]() mutable {
            for (int i = 0; i < 3; ++i) { PlcInstall::setJogContinu(i, 0.0); QSignalBlocker b(sp[i]); sp[i]->setValue(cnc[i] * k); }
        });
        v->addLayout(g);
        v->addWidget(note(w, maxXY > 0
            ? TRF("Plafonnées à 98 % de la vitesse maxi de l'axe (X/Y %1, config CNC12). Z prend les mêmes vitesses, plafonnées par Z.")
                  .arg(QString::number(maxXY * k, 'f', po ? 1 : 0) + (po ? " in/min" : " mm/min"))
            : TRF("Plafonnées à 98 % de la vitesse maxi de chaque axe (config CNC12).")));
    }
    v->addStretch(1);
    return w;
}

QWidget *ConfigPage::construireUnites()
{
    auto *w = new QWidget; w->setObjectName("panneau");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(14, 10, 14, 10);
    v->addWidget(titre(U("Unités du G-code"),
                       U("EazySmartNC calcule en millimètres. En pouces, le G-code sort converti : "
                         "G20, cotes en pouces, avances en pouces/min.")));
    auto *au = new QRadioButton(U("Automatique : comme CNC12"), w);
    auto *mm = new QRadioButton(U("Millimètres (G21)"), w);
    auto *po = new QRadioButton(U("Pouces (G20)"), w);
    auto *grp = new QButtonGroup(w);
    grp->addButton(au, Unites::Automatique);
    grp->addButton(mm, Unites::Millimetres);
    grp->addButton(po, Unites::Pouces);
    if (QAbstractButton *b = grp->button(Unites::mode())) b->setChecked(true);
    v->addWidget(au); v->addWidget(mm); v->addWidget(po);
    auto *etat = note(w, QString());
    auto majEtat = [etat]{
        const int c = Unites::uniteCnc12();
        const QString cnc = c == 20 ? U("pouces") : c == 21 ? U("millimètres") : U("inconnue (%1 introuvable)").arg(QFileInfo(Cnc12::fichierCfg()).fileName());
        etat->setText(trf(U("CNC12 est réglé en : %1.  Le G-code sortira en : %2."))
                          .arg(trf(cnc), trf(Unites::pouces() ? U("pouces (G20)") : U("millimètres (G21)"))));
    };
    majEtat();
    connect(grp, &QButtonGroup::idClicked, w, [majEtat](int id){
        Unites::setMode(Unites::Mode(id));
        majEtat();
    });
    v->addWidget(etat);
    v->addWidget(note(w, U("En pouces, les blocs et le BLK FORM se saisissent en pouces : cotes, avances en pouces/min, "
                           "pouces/tour ou pouces/dent, Vc en SFM. Les programmes restent enregistrés en mm : "
                           "on peut changer d'unité à tout moment, puis régénérer le G-code.")));
    v->addWidget(note(w, U("Table d'outils, contours, fichiers de points, convertisseur DXF et usinage 3D suivent aussi l'unité. "
                           "Un DXF sans unité écrite est lu dans l'unité choisie. Le pas des tarauds reste en mm "
                           "(pouce : 25,4 / filets par pouce).")));
    v->addStretch(1);
    return w;
}

QWidget *ConfigPage::construireDossiers()
{
    auto *w = new QWidget; w->setObjectName("panneau");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(14, 10, 14, 10);
    v->addWidget(titre(U("Dossiers"), U("Où EazyNC range ses fichiers.")));
    m_lblDossiers = new QLabel(w);
    m_lblDossiers->setWordWrap(true);
    m_lblDossiers->setTextFormat(Qt::RichText);
    m_lblDossiers->setTextInteractionFlags(Qt::TextSelectableByMouse);
    v->addWidget(m_lblDossiers);
    v->addStretch(1);
    return w;
}

// Réglages par défaut des nouveaux programmes (copiés dans chaque nouveau BLK FORM)
QWidget *ConfigPage::construireProgrammes()
{
    auto *panneau = new QWidget; panneau->setObjectName("panneau");
    auto *hp = new QHBoxLayout(panneau);
    hp->setContentsMargins(14, 10, 14, 10);
    hp->setSpacing(16);
    auto *w = new QWidget(panneau); w->setObjectName("transparent");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    hp->addWidget(w, 3);
    // Dessin d'aide à droite : change au survol / clic d'un réglage
    auto *aide = new HelpAnimWidget(panneau);
    aide->setMinimumSize(400, 280);
    aide->setMaximumHeight(420);
    {
        auto *col = new QVBoxLayout; col->addWidget(aide); col->addStretch(1);
        hp->addLayout(col, 2);
    }
    aide->setScene("h_approche");
    struct Survol : QObject {
        HelpAnimWidget *a; std::function<QString()> cle;
        Survol(HelpAnimWidget *x, std::function<QString()> c, QObject *p) : QObject(p), a(x), cle(std::move(c)) {}
        bool eventFilter(QObject *, QEvent *ev) override {
            if (ev->type() == QEvent::Enter || ev->type() == QEvent::FocusIn) a->setScene(cle());
            return false;
        }
    };
    auto survol = [aide](QWidget *x, std::function<QString()> c) { if (x) x->installEventFilter(new Survol(aide, std::move(c), x)); };
    v->addWidget(titre(U("Réglages par défaut des programmes"),
                       U("Chaque nouveau programme (BLK FORM) part de ces valeurs. "
                         "Les programmes déjà faits gardent les leurs.")));
    auto *f = new QFormLayout;
    auto spin = [w](double val) {
        auto *sp = new QDoubleSpinBox(w);
        sp->setRange(-1000.0, 1000.0); sp->setDecimals(3); sp->setSuffix(" mm");
        sp->setValue(val); sp->setMinimumWidth(160);
        return sp;
    };
    auto *spApp = spin(DefautsProgramme::zApproche());
    auto *spSaut = spin(DefautsProgramme::zSautBride());
    // Mode du saut de bride : boutons radio ; « Z max » = G53 Z0, la cote ne sert plus (grisée)
    auto *rbAbs = new QRadioButton(U("Absolu (cote pièce)"), w);
    auto *rbInc = new QRadioButton(U("Incrémental (au-dessus du Z départ de chaque bloc)"), w);
    auto *rbMax = new QRadioButton(U("Z max, origine machine (G53 Z0) : en haut de la course"), w);
    auto *grpSaut = new QButtonGroup(w);
    grpSaut->addButton(rbAbs, 0); grpSaut->addButton(rbInc, 1); grpSaut->addButton(rbMax, 2);
    const int modeSaut = DefautsProgramme::zSautBrideMachine() ? 2 : DefautsProgramme::zSautBrideInc() ? 1 : 0;
    grpSaut->button(modeSaut)->setChecked(true);
    auto *boxSaut = new QWidget(w);
    boxSaut->setObjectName("transparent");          // fond du panneau, pas blanc
    {
        auto *vb = new QVBoxLayout(boxSaut); vb->setContentsMargins(0, 0, 0, 0); vb->setSpacing(2);
        vb->addWidget(rbAbs); vb->addWidget(rbInc); vb->addWidget(rbMax);
    }
    auto *spLiai = spin(DefautsProgramme::zLiaison());
    auto *cbM25 = new QComboBox(w);
    cbM25->addItem(U("M25 (origine machine)"));
    cbM25->addItem(U("G28 (point de référence)"));
    cbM25->setCurrentIndex(DefautsProgramme::m25RetourOrigine() ? 0 : 1);
    f->addRow(U("Z approche"), spApp);
    f->addRow(U("Mode du saut de bride"), boxSaut);
    auto *lblSaut = new QLabel(U("Z saut de bride"), w);
    f->addRow(lblSaut, spSaut);
    f->addRow(U("Z de liaison"), spLiai);
    f->addRow(U("Retour Z en fin de programme"), cbM25);
    for (QWidget *c : {static_cast<QWidget*>(spApp), static_cast<QWidget*>(spSaut),
                       static_cast<QWidget*>(spLiai), static_cast<QWidget*>(cbM25)})
        c->setMaximumWidth(320);
    v->addLayout(f);
    connect(spApp,  &QDoubleSpinBox::valueChanged, this, [](double x){ DefautsProgramme::enregistrer("zApproche", x); });
    connect(spSaut, &QDoubleSpinBox::valueChanged, this, [](double x){ DefautsProgramme::enregistrer("zSautBride", x); });
    connect(spLiai, &QDoubleSpinBox::valueChanged, this, [](double x){ DefautsProgramme::enregistrer("zLiaison", x); });
    auto majSaut = [spSaut, lblSaut](int i) {
        spSaut->setEnabled(i != 2);                 // Z max : la cote est ignorée
        lblSaut->setEnabled(i != 2);
    };
    majSaut(modeSaut);
    auto cleSaut = [grpSaut]() { const int i = grpSaut->checkedId();
        return QString(i == 2 ? "h_saut_max" : i == 1 ? "h_saut_inc" : "h_saut_abs"); };
    survol(spApp, []{ return QString("h_approche"); });
    survol(rbAbs, []{ return QString("h_saut_abs"); });
    survol(rbInc, []{ return QString("h_saut_inc"); });
    survol(rbMax, []{ return QString("h_saut_max"); });
    survol(spSaut, cleSaut);
    survol(spLiai, []{ return QString("h_liaison"); });
    survol(cbM25, []{ return QString("h_retour"); });
    connect(grpSaut, &QButtonGroup::idClicked, aide, [aide](int i){
        aide->setScene(i == 2 ? "h_saut_max" : i == 1 ? "h_saut_inc" : "h_saut_abs"); });
    connect(grpSaut, &QButtonGroup::idClicked, this, [majSaut](int i){
        DefautsProgramme::enregistrer("zSautBrideInc", i == 1);
        DefautsProgramme::enregistrer("zSautBrideMachine", i == 2);
        majSaut(i);
    });
    connect(cbM25, &QComboBox::currentIndexChanged, this, [](int i){ DefautsProgramme::enregistrer("m25RetourOrigine", i == 0); });

    // ── Plateau martyr (01/01/2027) ──
    //  Profondeurs des usinages qui traversent le brut, et plaque dessinée
    //  sous le brut dans la simulation (place sur la table en repère machine).
    {
        auto *st = new QLabel(U("Plateau martyr"), w); st->setObjectName("sousTitre");
        v->addSpacing(8);
        v->addWidget(st);
        const QJsonObject dm = DefautsProgramme::martyr();
        auto *fm = new QFormLayout;
        auto *rbLim = new QCheckBox(U("Limiter les profondeurs au dessous du brut +"), w);
        rbLim->setChecked(dm["martyrMode"].toString() == "limite");
        auto *spLim = spin(dm["martyr"].toDouble()); spLim->setRange(0.0, 100.0); spLim->setMaximumWidth(160);
        spLim->setEnabled(rbLim->isChecked());
        auto *boxM = new QWidget(w); boxM->setObjectName("transparent");
        {
            auto *hb = new QHBoxLayout(boxM); hb->setContentsMargins(0,0,0,0); hb->setSpacing(8);
            hb->addWidget(rbLim); hb->addWidget(spLim); hb->addStretch();
        }
        fm->addRow(U("Usinage qui traverse le brut"), boxM);
        auto *cbVoir = new QCheckBox(U("Afficher le martyr dans la simulation"), w);
        cbVoir->setChecked(dm["martyrVoir"].toBool());
        auto *spEp = spin(dm["martyrEp"].toDouble()); spEp->setRange(0.1, 500.0); spEp->setMaximumWidth(160);
        auto *cbCourses = new QCheckBox(U("Remplir toute la zone de travail de CNC12"), w);
        cbCourses->setChecked(dm["martyrCourses"].toBool());
        auto spinSigne = [w](double val) {                 // signe toujours affiché (+500 / -200)
            auto *sp = new SpinSigne(w);
            sp->setRange(-5000.0, 5000.0); sp->setDecimals(3); sp->setSuffix(" mm");
            sp->setValue(val); sp->setMinimumWidth(160);
            return sp;
        };
        QDoubleSpinBox *spMX = spinSigne(dm["martyrX"].toDouble());
        QDoubleSpinBox *spMY = spinSigne(dm["martyrY"].toDouble());
        QDoubleSpinBox *spML = spinSigne(dm["martyrL"].toDouble()); spML->setRange(-10000.0, 10000.0);
        QDoubleSpinBox *spMW = spinSigne(dm["martyrW"].toDouble()); spMW->setRange(-10000.0, 10000.0);
        for (QDoubleSpinBox *sp : {spMX, spMY, spML, spMW}) sp->setMaximumWidth(160);
        fm->addRow(QString(), cbVoir);
        fm->addRow(U("Épaisseur"), spEp);
        fm->addRow(QString(), cbCourses);
        fm->addRow(U("Coin du martyr X machine (G53)"), spMX);
        fm->addRow(U("Coin du martyr Y machine (G53)"), spMY);
        fm->addRow(U("Dimension en X depuis le coin (+/−)"), spML);
        fm->addRow(U("Dimension en Y depuis le coin (+/−)"), spMW);
        v->addLayout(fm);
        auto majM = [=]{
            spLim->setEnabled(rbLim->isChecked());
            const bool on = cbVoir->isChecked();
            spEp->setEnabled(on); cbCourses->setEnabled(on);
            for (QDoubleSpinBox *sp : {spMX, spMY, spML, spMW}) sp->setEnabled(on && !cbCourses->isChecked());
        };
        majM();
        connect(rbLim, &QCheckBox::toggled, this, [majM](bool b){
            DefautsProgramme::enregistrer("martyrMode", b ? "limite" : "programme"); majM(); });
        connect(cbVoir, &QCheckBox::toggled, this, [majM](bool b){ DefautsProgramme::enregistrer("martyrVoir", b); majM(); });
        connect(cbCourses, &QCheckBox::toggled, this, [majM](bool b){ DefautsProgramme::enregistrer("martyrCourses", b); majM(); });
        const std::pair<QDoubleSpinBox*, const char*> sps[] = {
            {spLim, "martyr"}, {spEp, "martyrEp"}, {spMX, "martyrX"}, {spMY, "martyrY"}, {spML, "martyrL"}, {spMW, "martyrW"}};
        for (const auto &p : sps) {
            const QString cle = QString::fromLatin1(p.second);
            connect(p.first, &QDoubleSpinBox::valueChanged, this, [cle](double x){ DefautsProgramme::enregistrer(cle, x); });
        }
    }
    v->addWidget(note(w, U("Enregistré tout de suite, sur ce PC. Chacun garde ses propres réglages.")));

    // ── Position repos (softkey du Mode manuel + touche PARK de CNC12) ──
    //  Z remonte toujours en haut (Z0 machine), puis X et Y ensemble, en G0.
    //  X et Y : saisis, ou pris à la position actuelle avec la croix (TNC).
    //  park.mac de CNC12 : écrit seulement par le bouton « Installer pour la touche PARK ».
    {
        auto *st = new QLabel(U("Position repos"), w); st->setObjectName("sousTitre");
        v->addSpacing(10);
        v->addWidget(st);
        auto *fr = new QFormLayout;
        QSettings cfg("EazyNC", "EazyNC");
        auto *spX = spin(cfg.value("repos/X", 0.0).toDouble());
        auto *spY = spin(cfg.value("repos/Y", 0.0).toDouble());
        for (QDoubleSpinBox *sp : {spX, spY}) {
            sp->setRange(-5000.0, 5000.0); sp->setMaximumWidth(320);
            sp->setSuffix(Unites::pouces() ? " in" : " mm");
            sp->setDecimals(Unites::pouces() ? 4 : 3);
        }
        fr->addRow(U("X machine (G53)"), spX);
        fr->addRow(U("Y machine (G53)"), spY);
        // la croix : 4 flèches vers un rond = prendre la position actuelle
        auto *croix = new QToolButton(w);
        croix->setIcon(iconeCroix()); croix->setIconSize(QSize(40, 40));
        croix->setText(U("Prendre X Y\nposition actuelle"));
        croix->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        croix->setMinimumHeight(52);
        croix->setToolTip(U("Amenez la machine à l'endroit voulu, puis appuyez : X et Y machine sont mémorisés"));
        fr->addRow(QString(), croix);
        v->addLayout(fr);
        auto *etat = new QLabel(w); etat->setObjectName("note"); etat->setWordWrap(true);

        // 28/12/2026 (Jb) : park.mac de l'utilisateur jamais touché tout seul. Changer X / Y
        // enregistre seulement la Position repos d'EazySmartNC (softkey du Mode manuel,
        // fichier eazync_repos.cnc). park.mac (touche PARK de CNC12) n'est écrit que par le
        // bouton « Installer… », après confirmation ; l'ancien est gardé et peut être remis.
        auto cheminPark = [] { return Cnc12::chemin("system") + "/park.mac"; };
        auto estLeNotre = [cheminPark] {
            QFile f(cheminPark());
            return f.open(QIODevice::ReadOnly) && f.read(400).contains("ecrite par EazyNC");
        };
        auto majEtatPark = [etat, estLeNotre, spX, spY] {
            const QString n1 = QString::number(spX->value(), 'f', 4), n2 = QString::number(spY->value(), 'f', 4);
            etat->setText(estLeNotre()
                ? U("Touche PARK de CNC12 : park.mac d'EazySmartNC installé (Z0 machine, puis X %1  Y %2 machine).").arg(n1, n2)
                : U("Touche PARK de CNC12 : le park.mac de CNC12 est gardé (EazySmartNC n'y touche pas). "
                    "La softkey « Position repos » d'EazySmartNC va en X %1  Y %2 machine.").arg(n1, n2));
        };
        auto ecrirePark = [spX, spY, etat, cheminPark, majEtatPark]() {
            const QString dir = Cnc12::chemin("system");
            if (!QDir(dir).exists()) { etat->setText(U("CNC12 introuvable (%1) : park.mac non écrit.").arg(Cnc12::dossierNatif())); return; }
            const QString chemin = cheminPark();
            // 1re fois : on garde le park.mac qui était là (Centroid ou celui de l'utilisateur)
            QFile ancien(chemin);
            if (ancien.exists() && !QFile::exists(dir + "/park_avant_eazync.mac")) {
                bool deja = false;
                if (ancien.open(QIODevice::ReadOnly)) { deja = ancien.read(400).contains("EazyNC"); ancien.close(); }
                if (!deja) QFile::copy(chemin, dir + "/park_avant_eazync.mac");
            }
            QFile f(chemin);
            if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) { etat->setText(U("Impossible d'écrire park.mac.")); return; }
            const QString n1 = QString::number(spX->value(), 'f', 4), n2 = QString::number(spY->value(), 'f', 4);
            const QByteArray txt =
                "; park.mac - Position repos ecrite par EazyNC (Configuration > Programmes)\r\n"
                "; Z remonte en haut (Z0 machine), puis X et Y ensemble, en rapide (G0)\r\n"
                "; Ancien fichier garde dans park_avant_eazync.mac\r\n"
                "IF #50001\r\n"
                "IF #4201 || #4202 THEN GOTO 1000\r\n"
                "G90\r\n"
                "G0 G53 Z0\r\n"
                "G0 G53 X" + n1.toLatin1() + " Y" + n2.toLatin1() + "\r\n"
                "N1000\r\n";
            f.write(txt); f.close();
            majEtatPark();
        };
        // Valeurs : enregistrées pour EazySmartNC ; park.mac réécrit seulement s'il est déjà le nôtre
        auto valeursChangees = [spX, spY, estLeNotre, ecrirePark, majEtatPark]() {
            QSettings c("EazyNC", "EazyNC");
            c.setValue("repos/X", spX->value()); c.setValue("repos/Y", spY->value());
            if (estLeNotre()) ecrirePark(); else majEtatPark();
        };
        survol(spX, []{ return QString("h_repos"); });
        survol(spY, []{ return QString("h_repos"); });
        survol(croix, []{ return QString("h_repos"); });
        connect(spX, &QDoubleSpinBox::editingFinished, this, valeursChangees);
        connect(spY, &QDoubleSpinBox::editingFinished, this, valeursChangees);
        connect(croix, &QToolButton::clicked, this, [this, spX, spY, valeursChangees] {
            double x = 0, y = 0, z = 0;
            if (!positionMachine || !positionMachine(x, y, z)) {
                QMessageBox::information(this, U("Position repos"),
                    U("Position machine inconnue : CNC12 doit être connecté et les prises d'origine machine (POM) faites."));
                return;
            }
            spX->setValue(x); spY->setValue(y);
            valeursChangees();
        });
        auto *hp = new QHBoxLayout;
        auto *bPark = new QPushButton(U("Installer pour la touche PARK de CNC12"), w);
        auto *bParkOrig = new QPushButton(U("Remettre le park.mac d'avant"), w);
        for (QPushButton *b : {bPark, bParkOrig}) { b->setMinimumHeight(40); hp->addWidget(b); }
        hp->addStretch(1);
        connect(bPark, &QPushButton::clicked, this, [this, ecrirePark] {
            if (QMessageBox::question(this, U("Position repos"),
                    U("Écrire park.mac (touche PARK de CNC12) avec cette Position repos ?\n\n"
                      "Le park.mac en place est gardé dans park_avant_eazync.mac (la première fois). "
                      "Pour que la touche PARK l'utilise : paramètre 413 sur 1 dans CNC12.")) != QMessageBox::Yes) return;
            ecrirePark();
        });
        connect(bParkOrig, &QPushButton::clicked, this, [this, cheminPark, majEtatPark] {
            const QString av = Cnc12::chemin("system") + "/park_avant_eazync.mac";
            if (!QFile::exists(av)) {
                QMessageBox::information(this, U("Position repos"), U("Pas de park.mac d'avant EazySmartNC à remettre."));
                return;
            }
            if (QMessageBox::question(this, U("Position repos"), U("Remettre le park.mac d'avant EazySmartNC ?")) != QMessageBox::Yes) return;
            QFile::remove(cheminPark());
            QFile::copy(av, cheminPark());
            majEtatPark();
        });
        v->addLayout(hp);
        majEtatPark();
        v->addWidget(etat);
        v->addWidget(note(w, U("Z remonte toujours en premier, tout en haut (Z0 machine), puis X et Y ensemble, en rapide. "
                               "La softkey « Position repos » du Mode manuel fait ce mouvement, sans toucher à CNC12.\n"
                               "Touche PARK de CNC12 : si vous avez déjà votre park.mac, EazySmartNC n'y touche pas. Pour "
                               "utiliser celui d'EazySmartNC : bouton « Installer pour la touche PARK de CNC12 », puis dans CNC12, "
                               "paramètres machine, mettez le paramètre 413 sur 1.")));
    }

    // ── Reprise : « Aborder la position » (28/12/2026, Jb) ──
    //  L'utilisateur approche lui-même l'outil (après un changement de plaquettes),
    //  puis l'abordage finit lentement : X Y à cette avance, Z au jog lent de CNC12.
    {
        auto *st = new QLabel(U("Reprise : aborder la position"), w); st->setObjectName("sousTitre");
        v->addSpacing(10);
        v->addWidget(st);
        auto *fr = new QFormLayout;
        auto *spA = spin(QSettings("EazyNC", "EazyNC").value("reprise/avanceXY", 1000.0).toDouble());
        spA->setRange(10.0, 20000.0); spA->setDecimals(0); spA->setSuffix(" mm/min"); spA->setMaximumWidth(320);
        fr->addRow(U("Avance d'abordage X Y"), spA);
        v->addLayout(fr);
        connect(spA, &QDoubleSpinBox::editingFinished, this, [spA] {
            QSettings("EazyNC", "EazyNC").setValue("reprise/avanceXY", spA->value());
        });
        v->addWidget(note(w, U("Après un Dégagement manuel, approchez vous-même l'outil au plus près (jog, manivelle), "
                               "puis « Aborder la position » finit le trajet lentement : X et Y à cette avance, Z au jog "
                               "lent de la machine (config CNC12). Si l'outil est plus bas que le point d'arrêt, Z remonte "
                               "d'abord. Pas de rapide.")));
    }

    // ── Changement d'outil M6 (palpeur d'outil fixe, sans changeur) ──
    //  28/12/2026 : la macro mfunc6.mac de Jb (v4), écrite dans le dossier de
    //  CNC12 avec la position de changement réglée ici. Rien n'est écrit tant
    //  qu'on n'a pas appuyé sur « Installer la macro M6 ». La 1re fois, le
    //  mfunc6.mac en place est gardé dans mfunc6_avant_eazync.mac.
    {
        auto *st = new QLabel(trf(U("Changement d'outil M6 (palpeur d'outil, sans changeur)")), w); st->setObjectName("sousTitre");
        v->addSpacing(10);
        v->addWidget(st);
        v->addWidget(note(w, trf(U("Pour les machines avec un palpeur d'outil fixe (entrée et vitesses réglées dans le Wizard de CNC12) et sans changeur "
                                   "d'outil. Au M6 : arrêt broche et arrosage, la machine va à la position de changement, vous "
                                   "mettez l'outil, Cycle Start, l'outil est palpé et sa longueur est enregistrée dans la table "
                                   "d'outils de CNC12. Les fraises sans coupe au centre (cochées dans le Tableau outils) sont "
                                   "palpées décalées, sur une dent."))));
        auto *fr = new QFormLayout;
        QSettings cfg("EazyNC", "EazyNC");
        auto *spX = spin(cfg.value("m6/X", 0.0).toDouble());
        auto *spY = spin(cfg.value("m6/Y", 0.0).toDouble());
        auto *spZ = spin(cfg.value("m6/Z", 0.0).toDouble());
        for (QDoubleSpinBox *sp : {spX, spY, spZ}) {
            sp->setRange(-5000.0, 5000.0); sp->setMaximumWidth(220);
            sp->setSuffix(Unites::pouces() ? " in" : " mm");
            sp->setDecimals(Unites::pouces() ? 4 : 3);
        }
        spZ->setRange(-5000.0, 0.0);
        fr->addRow(trf(U("X machine (G53)")), spX);
        fr->addRow(trf(U("Y machine (G53)")), spY);
        fr->addRow(trf(U("Z de changement, machine (G53)")), spZ);
        auto *prendre = new QToolButton(w);
        prendre->setIcon(iconeCroix()); prendre->setIconSize(QSize(40, 40));
        prendre->setText(trf(U("Prendre X Y Z\nposition actuelle")));
        prendre->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        prendre->setMinimumHeight(52);
        prendre->setToolTip(trf(U("Amenez la machine à l'endroit où vous changez l'outil, puis appuyez : X, Y et Z machine sont mémorisés")));
        fr->addRow(QString(), prendre);
        // 28/12/2026 : position du palpeur réglée ici (plus de G30 P3 du Wizard),
        // à droite de la position de changement (deux colonnes : la page tient en hauteur)
        auto *stC = new QLabel(trf(U("Position de changement")), w);
        auto *stP = new QLabel(trf(U("Palpeur d'outil")), w);
        for (QLabel *l : {stC, stP}) { QFont fP = l->font(); fP.setBold(true); l->setFont(fP); }
        fr->insertRow(0, stC);
        auto *frP = new QFormLayout;
        frP->addRow(stP);
        // pas encore réglé : on part du point de référence 3 de CNC12 (G30 P3, Wizard)
        const MachineGeo &geo = MachineGeo::i();
        auto *spTX = spin(cfg.value("m6/TX", geo.palpOk ? geo.palpX : 0.0).toDouble());
        auto *spTY = spin(cfg.value("m6/TY", geo.palpOk ? geo.palpY : 0.0).toDouble());
        auto *spTZ = spin(cfg.value("m6/TZ", 0.0).toDouble());
        for (QDoubleSpinBox *sp : {spTX, spTY, spTZ}) {
            sp->setRange(-5000.0, 5000.0); sp->setMaximumWidth(220);
            sp->setSuffix(Unites::pouces() ? " in" : " mm");
            sp->setDecimals(Unites::pouces() ? 4 : 3);
        }
        spTZ->setRange(-5000.0, 0.0);
        frP->addRow(trf(U("X du palpeur, machine (G53)")), spTX);
        frP->addRow(trf(U("Y du palpeur, machine (G53)")), spTY);
        frP->addRow(trf(U("Z de départ du palpage, machine (G53)")), spTZ);
        auto *prendreP = new QToolButton(w);
        prendreP->setIcon(iconeCroix()); prendreP->setIconSize(QSize(40, 40));
        prendreP->setText(trf(U("Prendre X Y Z\nposition actuelle")));
        prendreP->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        prendreP->setMinimumHeight(52);
        prendreP->setToolTip(trf(U("Amenez la broche (avec un outil) juste au-dessus du centre du palpeur, un peu plus haut que l'outil le plus long, puis appuyez")));
        frP->addRow(QString(), prendreP);
        auto *cbDemander = new QCheckBox(trf(U("Demander si le même outil a déjà été palpé (garder sa longueur ou palper à nouveau)")), w);
        cbDemander->setChecked(cfg.value("m6/demander", true).toBool());
        auto *deuxCol = new QHBoxLayout;
        deuxCol->addLayout(fr); deuxCol->addSpacing(30); deuxCol->addLayout(frP); deuxCol->addStretch(1);
        v->addLayout(deuxCol);
        v->addWidget(cbDemander);
        auto *h = new QHBoxLayout;
        auto *bInstaller = new QPushButton(trf(U("Installer la macro M6")), w);
        auto *bOrigine = new QPushButton(trf(U("Remettre la macro d'origine")), w);
        for (QPushButton *b : {bInstaller, bOrigine}) { b->setMinimumHeight(44); b->setMinimumWidth(240); }
        h->addWidget(bInstaller); h->addWidget(bOrigine); h->addStretch(1);
        v->addLayout(h);
        auto *etat = new QLabel(w); etat->setObjectName("note"); etat->setWordWrap(true);
        v->addWidget(etat);
        v->addWidget(note(w, trf(U("Z remonte toujours en haut (Z0 machine) avant d'aller en X Y, puis descend au Z de changement "
                                   "(0 = reste en haut). Pour le palpage : Z remonte en haut, X Y vont au palpeur, Z descend au "
                                   "Z de départ (0 = part d'en haut), puis l'outil descend jusqu'au contact. La position du palpeur "
                                   "se règle ici ; l'entrée du palpeur et les vitesses de palpage restent celles du Wizard. "
                                   "Les messages de la macro sont dans la langue d'EazySmartNC au moment de l'installation."))));

        static const char *MARQUE = "; Ecrit par EazySmartNC (Configuration > Programmes)";
        auto fichier = [] { return Cnc12::chemin("mfunc6.mac"); };
        auto estLaNotre = [fichier] {
            QFile f(fichier());
            return f.open(QIODevice::ReadOnly) && f.read(600).contains(MARQUE);
        };
        auto majEtat = [etat, bOrigine, estLaNotre] {
            const QString dir = Cnc12::dossier();
            const bool sauvee = QFile::exists(dir + "/mfunc6_avant_eazync.mac") || QFile::exists(dir + "/mfunc6_avant_eazync.aucun");
            bOrigine->setEnabled(estLaNotre() && sauvee);
            if (!QDir(dir).exists())
                etat->setText(trf(U("CNC12 introuvable (%1).")).arg(Cnc12::dossierNatif()));
            else if (estLaNotre())
                etat->setText(trf(U("Macro M6 d'EazySmartNC installée dans %1.")).arg(QDir::toNativeSeparators(dir + "/mfunc6.mac")));
            else
                etat->setText(trf(U("Macro M6 d'EazySmartNC non installée : CNC12 garde son mfunc6.mac.")));
        };
        auto ecrire = [spX, spY, spZ, spTX, spTY, spTZ, cbDemander, etat, fichier, estLaNotre, majEtat](bool installer) {
            QSettings c("EazyNC", "EazyNC");
            c.setValue("m6/X", spX->value()); c.setValue("m6/Y", spY->value()); c.setValue("m6/Z", spZ->value());
            c.setValue("m6/demander", cbDemander->isChecked());
            c.setValue("m6/TX", spTX->value()); c.setValue("m6/TY", spTY->value()); c.setValue("m6/TZ", spTZ->value());
            if (!installer && !estLaNotre()) { majEtat(); return; }      // pas installée : on garde juste les réglages
            const QString dir = Cnc12::dossier();
            if (qAbs(spTX->value()) < 1e-9 && qAbs(spTY->value()) < 1e-9) {
                etat->setText(trf(U("Réglez d'abord la position du palpeur d'outil (X et Y) : macro M6 non écrite.")));
                return;
            }
            if (!QDir(dir).exists() || !QFile::exists(Cnc12::chemin("system/tt_check_configuration.cnc"))) {
                etat->setText(trf(U("CNC12 introuvable (%1) : macro M6 non écrite.")).arg(Cnc12::dossierNatif()));
                return;
            }
            // 1re fois : on garde ce qui était là (Centroid, ou la macro de l'utilisateur)
            if (!estLaNotre() && !QFile::exists(dir + "/mfunc6_avant_eazync.mac") && !QFile::exists(dir + "/mfunc6_avant_eazync.aucun")) {
                if (QFile::exists(fichier())) QFile::copy(fichier(), dir + "/mfunc6_avant_eazync.mac");
                else { QFile a(dir + "/mfunc6_avant_eazync.aucun"); if (a.open(QIODevice::WriteOnly)) a.write("pas de mfunc6.mac avant EazySmartNC\r\n"); }
            }
            const bool en = !Translator::instance().estFrancais();
            const int dec = 4;
            auto n = [dec](double x) { return QString::number(x, 'f', dec).toLatin1(); };
            const QByteArray dirCnc = QDir::toNativeSeparators(dir).toLatin1();
            QByteArray t;
            t += "; mfunc6.mac - changement d'outil manuel + palpeur d'outil fixe / manual tool change + fixed tool probe\r\n";
            t += QByteArray(MARQUE) + "\r\n";
            t += "; Position de changement / tool change position (G53) : X " + n(spX->value()) + "  Y " + n(spY->value())
               + "  Z " + n(spZ->value()) + "\r\n";
            t += "; Palpeur d'outil / tool probe (G53) : X " + n(spTX->value()) + "  Y " + n(spTY->value())
               + "  Z depart / start " + n(spTZ->value()) + "\r\n";
            t += "; Ancien fichier / previous file : mfunc6_avant_eazync.mac\r\n";
            t += "; #29100+T = decalage du palpage de l'outil T (mm), rempli par EazySmartNC / probe offset of tool T\r\n";
            t += "IF #50001                        ; pas de lecture anticipee / no look-ahead\r\n";
            t += "IF #4201 || #4202 THEN GOTO 1000 ; rien en graphique ou recherche / nothing in graphics or search\r\n";
            t += "#149002 = 0\r\n";
            t += "IF [#4120 > 0] && [#4120 <= 200] THEN #149002 = #[29100 + #4120]\r\n";
            if (cbDemander->isChecked()) {
                t += "IF #4120 != #149001 THEN GOTO 400\r\n";
                t += "#32100 = 0\r\n";
                t += en ? "M224 #32100 \"This tool was already measured.\\n\\n1 = keep its length (no probing)\\n0 or Cycle Start = probe again\\n\\nChoice:\"\r\n"
                        : "M224 #32100 \"Cet outil a deja ete palpe.\\n\\n1 = garder sa hauteur (pas de palpage)\\n0 ou Cycle Start = palper a nouveau\\n\\nChoix :\"\r\n";
                t += "IF #32100 == 1 THEN GOTO 900\r\n";
                t += "N400\r\n";
            }
            t += "M5\r\nM9\r\n";
            t += "G65 \"" + dirCnc + "\\system\\tt_check_configuration.cnc\"\r\n";
            t += "G90\r\n";
            t += "G0 G53 Z0\r\n";
            t += "G0 G53 X" + n(spX->value()) + " Y" + n(spY->value()) + "\r\n";
            if (spZ->value() < 0.0) t += "G0 G53 Z" + n(spZ->value()) + "\r\n";
            t += en ? "M200 \"Put the tool in, then Cycle Start to continue...\"\r\n"
                    : "M200 \"Mettre l'outil en place, puis Cycle Start pour continuer...\"\r\n";
            t += en ? "IF #149002 > 0 THEN M200 \"Offset probing (no center cutting):\\nturn the cutter by hand to put a tooth / insert\\non the X- side (toward the probe).\\nCycle Start to continue...\"\r\n"
                    : "IF #149002 > 0 THEN M200 \"Palpage decale (pas de coupe au centre) :\\ntourner la fraise a la main pour mettre\\nune dent / plaquette cote X- (vers le palpeur).\\nCycle Start pour continuer...\"\r\n";
            t += "G0 G53 Z0\r\n";
            t += "N550\r\n";
            t += "G90\r\n";
            t += "G0 G53 X" + n(spTX->value()) + " Y" + n(spTY->value()) + "\r\n";
            t += "IF #149002 > 0 THEN G91 G0 X[#149002]\r\n";
            t += "G90\r\n";
            if (spTZ->value() < 0.0) t += "G0 G53 Z" + n(spTZ->value()) + "\r\n";
            t += "M115 /Z P[#33001] F[#33002]\r\n";
            t += "M116 /Z P-[#33001] F[#33003]\r\n";
            t += "M115 /Z P[#33001] F[#33003]\r\n";
            t += "G10 H[#12000] R[#5023]\r\n";
            t += "G43 H[#12000]\r\n";
            t += "#149001 = #4120\r\n";
            t += "G90\r\n";
            t += "G0 G53 Z0\r\n";
            t += "GOTO 1000\r\n";
            t += "N900\r\n";
            t += "G43 H[#12000]\r\n";
            t += "N1000\r\n";
            QFile f(fichier());
            if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                etat->setText(trf(U("Impossible d'écrire %1.")).arg(QDir::toNativeSeparators(fichier())));
                return;
            }
            f.write(t); f.close();
            majEtat();
        };
        connect(bInstaller, &QPushButton::clicked, this, [this, ecrire] {
            const auto r = QMessageBox::question(this, trf(U("Changement d'outil M6")),
                trf(U("Écrire la macro M6 d'EazySmartNC dans %1 ?\n\nLe mfunc6.mac en place est gardé dans "
                      "mfunc6_avant_eazync.mac (la première fois). Vérifiez que le palpeur d'outil est réglé dans le "
                      "Wizard de CNC12, et faites le premier essai avec la main sur l'arrêt d'urgence.")).arg(Cnc12::dossierNatif()));
            if (r == QMessageBox::Yes) ecrire(true);
        });
        connect(bOrigine, &QPushButton::clicked, this, [this, fichier, majEtat] {
            const QString dir = Cnc12::dossier();
            if (QMessageBox::question(this, trf(U("Changement d'outil M6")),
                    trf(U("Remettre le mfunc6.mac d'avant EazySmartNC ?"))) != QMessageBox::Yes) return;
            QFile::remove(fichier());
            if (QFile::exists(dir + "/mfunc6_avant_eazync.mac")) QFile::copy(dir + "/mfunc6_avant_eazync.mac", fichier());
            majEtat();
        });
        connect(spX, &QDoubleSpinBox::editingFinished, this, [ecrire] { ecrire(false); });
        connect(spY, &QDoubleSpinBox::editingFinished, this, [ecrire] { ecrire(false); });
        connect(spZ, &QDoubleSpinBox::editingFinished, this, [ecrire] { ecrire(false); });
        connect(cbDemander, &QCheckBox::toggled, this, [ecrire] { ecrire(false); });
        for (QDoubleSpinBox *sp : {spTX, spTY, spTZ})
            connect(sp, &QDoubleSpinBox::editingFinished, this, [ecrire] { ecrire(false); });
        connect(prendreP, &QToolButton::clicked, this, [this, spTX, spTY, spTZ, ecrire] {
            double x = 0, y = 0, z = 0;
            if (!positionMachine || !positionMachine(x, y, z)) {
                QMessageBox::information(this, trf(U("Changement d'outil M6")),
                    trf(U("Position machine inconnue : CNC12 doit être connecté et les prises d'origine machine (POM) faites.")));
                return;
            }
            spTX->setValue(x); spTY->setValue(y); spTZ->setValue(qMin(z, 0.0));
            ecrire(false);
        });
        connect(prendre, &QToolButton::clicked, this, [this, spX, spY, spZ, ecrire] {
            double x = 0, y = 0, z = 0;
            if (!positionMachine || !positionMachine(x, y, z)) {
                QMessageBox::information(this, trf(U("Changement d'outil M6")),
                    trf(U("Position machine inconnue : CNC12 doit être connecté et les prises d'origine machine (POM) faites.")));
                return;
            }
            spX->setValue(x); spY->setValue(y); spZ->setValue(qMin(z, 0.0));
            ecrire(false);
        });
        majEtat();
    }
    v->addStretch(1);
    return panneau;
}

void ConfigPage::majInfos()
{
    const MachineGeo &g = MachineGeo::i();
    auto fc = [](double x){ return QString::number(x, 'f', 1); };
    if (m_lblCourses) {
        m_lblCourses->setText(g.coursesOk
            ? U("Lues dans CNC12 :\nX  %1 → %2\nY  %3 → %4\nZ  %5 → %6")
                  .arg(fc(g.cMin[0]), fc(g.cMax[0]), fc(g.cMin[1]), fc(g.cMax[1]), fc(g.cMin[2]), fc(g.cMax[2]))
            : (m_cfg.coursesConnues
                   ? U("Courses de cette machine (machine.json) :\nX  %1\nY  %2\nZ  %3\n"
                       "Utilisées pour l'aperçu tant que CNC12 n'a pas donné les siennes.")
                         .arg(fc(m_cfg.coursesX), fc(m_cfg.coursesY), fc(m_cfg.coursesZ))
                   : U("Courses non lues (CNC12 non connecté ou POM non faites).")));
    }
    if (m_lblCalage) {
        QString t = g.palpOk ? U("Palpeur d'outil lu dans CNC12 (G30 P3) : X %1  Y %2.").arg(fc(g.palpX), fc(g.palpY))
                             : U("Palpeur d'outil non lu dans CNC12.");
        if (m_cfg.centreConnu) t += U("\nCentre de table relevé : X %1  Y %2.").arg(fc(m_cfg.centreX), fc(m_cfg.centreY));
        else t += U("\nCentre de table pas encore relevé.");
        m_lblCalage->setText(t);
    }
    if (m_rbSombre) { QSignalBlocker b1(m_rbSombre), b2(m_rbClair); (Theme::sombre() ? m_rbSombre : m_rbClair)->setChecked(true); }
    if (m_lblCnc12 && infoCnc12) m_lblCnc12->setText(infoCnc12());
    if (m_lblDossiers) {
        auto ligne = [](const QString &nom, const QString &chemin) {
            return QString("<p><b>%1</b><br>%2</p>").arg(nom, chemin.isEmpty() ? U("<i>non trouvé</i>") : QDir::toNativeSeparators(chemin).toHtmlEscaped());
        };
        m_lblDossiers->setText(ligne(U("Programmes"), dossierProgrammes ? dossierProgrammes() : QString())
                               + ligne(U("Machines"), MachineModel::racine())
                               + ligne(U("Machine active"), MachineModel::dossier())
                               + ligne(U("Table d'outils"), fichierOutils ? fichierOutils() : QString())
                               + ligne(U("Fichier des langues"), Translator::instance().filePath()));
    }
}

// ═════════════════════════════════════════════════════════════
void ConfigPage::appliquerTheme()
{
    const Theme::Pal &t = Theme::pal();
    setStyleSheet(QString(
        "QWidget#pageConfig{background:%1;}"
        "QWidget#transparent,QTabWidget QStackedWidget{background:transparent;}"
        "QWidget#menuConfig,QWidget#panneau{background:%2;border:1px solid %3;border-radius:8px;}"
        "QLabel{color:%4;background:transparent;font-size:10pt;}"
        "QMessageBox{background:%2;}"                    // questions (avant : texte clair sur fond clair)
        "QLabel#titreMenu{font-size:13pt;font-weight:bold;padding:4px 2px 8px 2px;}"
        "QLabel#titre{font-size:14pt;font-weight:bold;}"
        "QLabel#sousTitre{font-size:11pt;font-weight:bold;}"
        "QLabel#note{color:%5;font-size:9pt;}"
        "QLabel#badge{background:%6;color:%7;border-radius:4px;padding:3px 8px;font-size:9pt;font-weight:bold;}"
        "QToolButton#rubrique{background:%8;color:%9;border:1px solid %10;border-radius:6px;font-size:11pt;font-weight:bold;text-align:left;padding-left:12px;}"
        "QToolButton#rubrique:hover{background:%11;}"
        "QToolButton#rubrique:checked{background:%6;color:%7;border-color:%6;}"
        "QRadioButton,QCheckBox{color:%4;background:transparent;font-size:10pt;spacing:8px;}"
        "QTabBar{background:transparent;}"
        "QDoubleSpinBox,QComboBox,QLineEdit{background:%12;color:%13;border:1px solid %3;border-radius:4px;padding:4px 6px;font-size:10pt;}"
        "QDoubleSpinBox:disabled,QComboBox:disabled{color:%5;}"
        // liste déroulante des QComboBox : mêmes couleurs que le champ (avant : blanc sur blanc)
        "QComboBox QAbstractItemView{background:%12;color:%13;border:1px solid %3;selection-background-color:%6;selection-color:%7;outline:none;}"
        "QListWidget{background:%12;color:%13;border:1px solid %3;border-radius:4px;font-size:10pt;}"
        "QListWidget::item{padding:8px 6px;}"
        "QListWidget::item:selected{background:%8;color:%9;}"
        "QTabWidget::pane{border:none;}"
        "QTabBar::tab{background:%8;color:%9;border-radius:5px;padding:7px 14px;margin:2px 3px 6px 0;font-weight:bold;}"
        "QTabBar::tab:selected{background:%6;color:%7;}")
        .arg(t.fond, t.panneau, t.bord, t.texte, t.texteSec, t.actif, t.actifTexte)
        .arg(t.btn, t.btnTexte, t.btnBord, t.btnSurvol, t.champ, t.champTexte));
    for (QToolButton *b : m_sk) {
        QFont f = b->font(); f.setBold(true); f.setPointSize(9); b->setFont(f);
    }
    majInfos();
}

// ═════════════════════════════════════════════════════════════
//  DISPOSITION (éditeur de la page Exécution)
// ═════════════════════════════════════════════════════════════
QWidget *ConfigPage::construireDisposition()
{
    auto *w = new QWidget;
    w->setObjectName("panneau");
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(16, 12, 16, 12);
    v->setSpacing(10);
    v->addWidget(titre(U("Disposition des pages"),
        U("Chaque morceau des pages Exécution, Mode manuel et MDI (cotes, outil, avance, boutons, liste, vue 3D…) "
          "se déplace, s'étire et change de couleur. On peut ajouter des étiquettes, des cadres et les boutons VCP de Centroid.")));
    auto *h = new QHBoxLayout;
    auto *lp = new QLabel(U("Page :"), w);
    lp->setStyleSheet("font-weight:bold;");
    m_cbPageDisp = new QComboBox(w);
    for (const char *p : { "execution", "manuel", "mdi" })
        m_cbPageDisp->addItem(Disposition::nomPage(QString::fromLatin1(p)), QString::fromLatin1(p));
    m_cbPageDisp->setMinimumWidth(220);
    connect(m_cbPageDisp, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]{ majDisposition(); });
    h->addWidget(lp); h->addWidget(m_cbPageDisp); h->addStretch(1);
    v->addLayout(h);
    m_lblDisp = new QLabel(w);
    m_lblDisp->setObjectName("badge");
    v->addWidget(m_lblDisp, 0, Qt::AlignLeft);
    v->addWidget(note(w, U("« Modifier la page » ouvre la vraie page en mode édition : on voit exactement le résultat. "
                           "Un panneau sur le côté donne les éléments à ajouter, la taille, la police et les couleurs. "
                           "« Enregistrer » enregistre et verrouille ; « Annuler » revient à l'état d'avant.")));
    v->addWidget(note(w, U("Un cadre emmène ce qu'il contient ; tirer la limite entre deux cadres voisins agrandit l'un et réduit l'autre. "
                           "Le pupitre (broche, jogs, avance, cycle) est le même sur Mode manuel et MDI : chaque page a sa propre place pour lui.")));
    v->addWidget(note(w, U("« Pupitre du VCP CNC12 » remplace notre pupitre de la page par le VCP de CNC12 (la peau active, avec ses boutons à leur place) ; "
                           "« Notre pupitre » fait l'inverse. Ensuite tout reste modifiable : taille du bloc, boutons à agrandir, retirer ou ajouter.")));
    v->addWidget(note(w, U("Obligatoires (sécurité) : Stop et Arrêt avance sur chaque page, Message CNC12 sur chaque page. "
                           "La disposition est enregistrée avec la machine active (machines/<machine>/disposition.json).")));
    v->addStretch(1);
    majDisposition();
    return w;
}

QString ConfigPage::pageDisp() const
{
    return m_cbPageDisp ? m_cbPageDisp->currentData().toString() : QStringLiteral("execution");
}

void ConfigPage::majDisposition()
{
    if (!m_lblDisp) return;
    bool v = true;
    Disposition::charger(pageDisp(), &v);
    m_lblDisp->setText(v ? U("🔒 Verrouillée — « Déverrouiller » pour la modifier") : U("🔓 Modifiable"));
    if (m_rub == RDisposition) majSoftkeys();
}
