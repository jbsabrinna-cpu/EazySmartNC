#pragma execution_character_set("utf-8")
#include <QVector3D>
#include <QFontMetrics>
#include "executionpage.h"
#include "unites.h"
#include "iconesection.h"
#include "sim3dwidget.h"
#include "simulationpage.h"
#include "Ncfileparser.h"
#include "disposition.h"
#include "elementspage.h"
#include "editionpage.h"
#include <QSet>
#include "boutonvcp.h"
#include "blocvcp.h"
#include "theme.h"

#include <QBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QListView>
#include <QStringListModel>
#include <QStackedWidget>
#include <QProgressBar>
#include <QRegularExpression>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include "gcodeengine.h"
#include <QMessageBox>
#include <QShowEvent>
#include <QTimer>
#include <QDateTime>
#include <cmath>
#include <QPainter>
#include <QPainterPath>
#include <QDebug>

// ── Couleurs du site ────────────────────────────────────────────
static const char *VERT  = "#A6CE39";
static const char *VERT2 = "#00B400";

static QString styleCarte()
{
    return QString(
        "QFrame[carte=\"true\"]{background:#F7F8F7;border:1px solid %1;border-radius:6px;}"
        "QLabel{background:transparent;border:none;color:#1E241E;}"
        "QLabel[titre=\"true\"]{font-size:9pt;font-weight:bold;letter-spacing:2px;color:#6B746B;}"
        "QLabel[sous=\"true\"]{font-size:9pt;color:#6B746B;}"
        "QProgressBar{background:#DDE1DD;border:none;border-radius:3px;max-height:6px;min-height:6px;}"
        "QProgressBar::chunk{background:%1;border-radius:3px;}").arg(VERT);
}


static QString duree(qint64 s)
{
    if (s < 0) s = 0;
    return QString::asprintf("%d:%02d:%02d", int(s / 3600), int(s / 60 % 60), int(s % 60));
}

// ═══════════════════════════════════════════════════════════════
ExecutionPage::ExecutionPage(QWidget *parent) : QWidget(parent)
{
    construire();
}

void ExecutionPage::construire()
{
    setObjectName("execPage");
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("#execPage{background:#E4E6E4;}" + styleCarte());

    // Chaque morceau de la page est un élément posé sur une grille
    // (Configuration → Disposition → Modifier la page, voir disposition.h).
    auto *racine = new QVBoxLayout(this);
    racine->setContentsMargins(0, 0, 0, 0);
    m_grille = new GrilleElements;
    racine->addWidget(m_grille);

    // ── Position ──
    m_titrePos = new TexteElt(TexteElt::Titre);
    m_titrePos->setText(QString::fromUtf8("POSITION · PIÈCE"));
    m_grille->ajouter("titre_pos", m_titrePos);
    const char *ids[3] = {"dro_x", "dro_y", "dro_z"};
    for (int a = 0; a < 3; ++a) {
        m_dro[a] = new DroAxeElt(a);
        m_grille->ajouter(ids[a], m_dro[a]);
    }
    {
        auto *w = new QWidget;
        auto *seg = new QHBoxLayout(w);
        seg->setContentsMargins(0, 0, 0, 0);
        seg->setSpacing(4);
        const char *modes[3] = {"Machine", "Pièce", "Reste"};
        for (int i = 0; i < 3; ++i) {
            m_seg[i] = new QPushButton(QString::fromUtf8(modes[i]));
            m_seg[i]->setCheckable(true);
            m_seg[i]->setFocusPolicy(Qt::NoFocus);
            m_seg[i]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            m_seg[i]->setStyleSheet(QString(
                "QPushButton{background:#fff;border:1px solid #C9CEC9;border-radius:4px;color:#6B746B;font-size:9pt;}"
                "QPushButton:checked{border:1px solid %1;border-bottom:3px solid %1;color:#1E241E;font-weight:bold;}").arg(VERT));
            connect(m_seg[i], &QPushButton::clicked, this, [this, i]{ m_modePos = i; majPositions(); });
            seg->addWidget(m_seg[i]);
        }
        m_grille->ajouter("bascule_pos", w);
    }

    // ── Outil, avance, broche ──
    m_lblOutil = new TexteElt;  m_lblOutil->setText("T-");
    m_lblF = new TexteElt;      m_lblF->setText(Unites::texteCnc("F 0 mm/min"));   m_lblF->setDroite("100 %");
    m_lblS = new TexteElt;      m_lblS->setText("S 0 tr/min");   m_lblS->setDroite("100 %");
    m_barF = new BarreElt;      m_barF->setRange(0, 150); m_barF->setValue(100);
    m_barS = new BarreElt;      m_barS->setRange(0, 150); m_barS->setValue(100);
    m_grille->ajouter("outil_nom", m_lblOutil);
    m_grille->ajouter("avance", m_lblF);
    m_grille->ajouter("barre_f", m_barF);
    m_grille->ajouter("vitesse", m_lblS);
    m_grille->ajouter("barre_s", m_barS);

    // ── Pupitre ──
    {
        auto *depart = new BoutonPupitreElt(QString::fromUtf8("▶"), QString::fromUtf8("Départ"), "#007A00", VERT);
        auto *arret  = new BoutonPupitreElt(QString::fromUtf8("❚❚"), QString::fromUtf8("Arrêt av."), "#B07000", "#E0B040");
        auto *stop   = new BoutonPupitreElt(QString::fromUtf8("■"), "Stop", "#C02020", "#E06060");
        auto *raz    = new BoutonPupitreElt(QString(), "Reset", "#1E241E", VERT);
        depart->setToolTip(QString::fromUtf8("Départ cycle : lance le programme chargé dans CNC12"));
        arret->setToolTip(QString::fromUtf8("Arrêt d'avance (feed hold)"));
        stop->setToolTip(QString::fromUtf8("Arrêt du cycle"));
        raz->setToolTip(QString::fromUtf8("Reset CNC12 (efface l'alarme)"));
        connect(depart, &QPushButton::clicked, this, &ExecutionPage::cycleStartRequested);
        connect(arret,  &QPushButton::clicked, this, &ExecutionPage::feedHoldRequested);
        connect(stop,   &QPushButton::clicked, this, &ExecutionPage::cycleStopRequested);
        connect(raz,    &QPushButton::clicked, this, &ExecutionPage::resetRequested);
        m_grille->ajouter("btn_depart", depart);
        m_grille->ajouter("btn_arret", arret);
        m_grille->ajouter("btn_stop", stop);
        m_grille->ajouter("btn_reset", raz);
    }

    // ── Sommaire : chapitres, blocs et annotations ; la partie en cours est surlignée en vert ──
        m_sommaire = new QListWidget;
        m_sommaire->setFrameShape(QFrame::NoFrame);
        m_sommaire->setSelectionMode(QAbstractItemView::NoSelection);
        m_sommaire->setFocusPolicy(Qt::NoFocus);
        m_sommaire->setWordWrap(true);
        m_sommaire->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        m_sommaire->setStyleSheet("QListWidget{background:transparent;}");   // pas de ::item : le fond vert doit passer
        m_sommaire->setSpacing(2);
        m_sommaire->setToolTip(QString::fromUtf8("Clic : choisir cette partie pour « Exécuter ce bloc » / « Exécuter à partir du bloc »"));
        // Un clic = même choix qu'un clic dans la liste des blocs
        connect(m_sommaire, &QListWidget::itemClicked, this, [this](QListWidgetItem *it){
            const int k = it->data(Qt::UserRole).toInt();
            if (k < 0 || k >= m_listeBlocs->count()) return;
            emit m_listeBlocs->itemClicked(m_listeBlocs->item(k));
            m_listeBlocs->scrollToItem(m_listeBlocs->item(k));
        });
    m_grille->ajouter("sommaire", m_sommaire);

    // ── Programme : onglets, nom, liste ──
    {
        auto *wOng = new QWidget;
        auto *cc = new QVBoxLayout(wOng);
        cc->setContentsMargins(0, 0, 0, 0);
        auto *h = new QHBoxLayout;
        h->setSpacing(6);
        const QString st = QString(
            "QPushButton{background:#fff;border:1px solid %1;border-radius:6px;padding:7px 0;font-weight:bold;font-size:10pt;color:#1E241E;}"
            "QPushButton:checked{background:%1;color:#000;}").arg(VERT);
        m_bBlocs = new QPushButton(QString::fromUtf8("▦  BLOCS"));
        m_bGcode = new QPushButton(QString::fromUtf8("≡  G-CODE"));
        for (QPushButton *b : {m_bBlocs, m_bGcode}) {
            b->setCheckable(true);
            b->setFocusPolicy(Qt::NoFocus);
            b->setStyleSheet(st);
            h->addWidget(b);
        }
        connect(m_bBlocs, &QPushButton::clicked, this, [this]{ choisirVue(0); });
        connect(m_bGcode, &QPushButton::clicked, this, [this]{ choisirVue(1); });
        cc->addLayout(h);
        m_grille->ajouter("onglets_prog", wOng);
    }
    m_lblProg = new TexteElt(TexteElt::Titre);
    m_lblProg->setText(QString::fromUtf8("Aucun programme — touche « Charger programme »"));
    m_grille->ajouter("nom_prog", m_lblProg);
    // Garde-fou : CNC12 n'a pas le programme affiché (bandeau rouge, caché si tout va bien)
    m_lblAlerteCnc = new QLabel;
    m_lblAlerteCnc->setWordWrap(true);
    m_lblAlerteCnc->setStyleSheet("color:#FFFFFF;background:#C62828;border-radius:4px;"
                                  "padding:6px 8px;font-size:10pt;font-weight:bold;");
    m_lblAlerteCnc->hide();
    m_grille->ajouter("alerte", m_lblAlerteCnc);
    m_lblMsg = new TexteElt(TexteElt::Message);
    m_grille->ajouter("message", m_lblMsg);

    m_pile = new QStackedWidget;
    m_listeBlocs = new QListWidget;
    m_listeBlocs->setFrameShape(QFrame::NoFrame);
    m_listeBlocs->setSelectionMode(QAbstractItemView::NoSelection);
    m_listeBlocs->setFocusPolicy(Qt::NoFocus);
    m_listeBlocs->setSpacing(3);
    m_listeBlocs->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_listeBlocs->setStyleSheet("QListWidget{background:transparent;}");
    // Un clic choisit un bloc (pour « Exécuter ce bloc » / « Exécuter à partir de ce bloc »)
    connect(m_listeBlocs, &QListWidget::itemClicked, this, [this](QListWidgetItem *it){
        const int k = m_listeBlocs->row(it);
        if (k < 0 || k >= m_sections.size()) return;
        const Section &s = m_sections[k];
        const int ancien = m_choix;
        m_choix = (s.op || s.nom == "BLK FORM" || k == m_choix) ? -1 : k;   // re-clic : on enlève le choix
        for (int j : {ancien, m_choix}) if (j >= 0 && j < m_rangs.size()) m_rangs[j].etat = -1;
        majBlocs();
    });
    m_pile->addWidget(m_listeBlocs);

    m_listeGcode = new QListView;
    m_modeleGcode = new QStringListModel(this);
    m_listeGcode->setModel(m_modeleGcode);
    m_listeGcode->setUniformItemSizes(true);
    m_listeGcode->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_listeGcode->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listeGcode->setStyleSheet(QString(
        "QListView{background:#F7F8F7;border:1px solid %1;border-radius:6px;font-family:Consolas,monospace;font-size:10pt;color:#1E241E;}"
        "QListView::item{padding:1px 6px;}"
        "QListView::item:selected{background:#EEF6DC;color:#000;border-left:4px solid %2;}").arg(VERT, VERT2));
    m_pile->addWidget(m_listeGcode);
    m_grille->ajouter("liste_prog", m_pile);

    // ── Avancement ──
    m_lblPct = new TexteElt;
    m_lblPct->setText("0 %");
    m_barProg = new BarreElt;
    m_barProg->setRange(0, 1000);
    m_lblTemps = new TexteElt(TexteElt::Titre);
    m_lblTemps->setText(QString::fromUtf8("0:00:00 écoulé"));
    m_grille->ajouter("pourcent", m_lblPct);
    m_grille->ajouter("barre_prog", m_barProg);
    m_grille->ajouter("temps", m_lblTemps);

    // ════ Droite : vue 3D en direct ════════════════════════════════
    auto *v3 = new QFrame;
    v3->setObjectName("vue3d");
    v3->setStyleSheet(QString("#vue3d{background:#121512;border:1px solid %1;border-radius:6px;}").arg(VERT));
    auto *vv = new QVBoxLayout(v3);
    vv->setContentsMargins(1, 1, 1, 1);
    vv->setSpacing(0);
    {
        auto *bar = new QWidget;
        bar->setFixedHeight(36);
        bar->setStyleSheet("background:transparent;");
        auto *h = new QHBoxLayout(bar);
        h->setContentsMargins(10, 0, 10, 0);
        h->setSpacing(8);
        auto *t = new QLabel(QString::fromUtf8("VUE 3D — EN DIRECT"));
        t->setStyleSheet("color:#E6EBE6;font-size:9pt;font-weight:bold;letter-spacing:2px;background:transparent;");
        h->addWidget(t, 1);
        const QString st = QString(
            "QPushButton{color:#9AA59A;border:1px solid #3A453A;border-radius:11px;padding:2px 10px;font-size:9pt;background:transparent;}"
            "QPushButton:checked{color:%1;border-color:%1;}").arg(VERT);
        auto puce = [&](const QString &txt) {
            auto *b = new QPushButton(txt);
            b->setCheckable(true);
            b->setChecked(true);
            b->setFocusPolicy(Qt::NoFocus);
            b->setStyleSheet(st);
            h->addWidget(b);
            return b;
        };
        m_chMat   = puce(QString::fromUtf8("Matière"));
        m_chOutil = puce("Outil");
        m_chParc  = puce(QString::fromUtf8("Parcours"));
        m_chMat->setToolTip(QString::fromUtf8("Matière pleine / transparente"));
        connect(m_chMat,   &QPushButton::toggled, this, [this](bool on){ if (m_sim) m_sim->setStockOpaque(on); });
        connect(m_chOutil, &QPushButton::toggled, this, [this](bool on){ if (m_sim) m_sim->setShowTool(on); });
        connect(m_chParc,  &QPushButton::toggled, this, [this](bool on){ if (m_sim) m_sim->setShowToolPath(on); });
        vv->addWidget(bar);
        auto *sep = new QFrame;
        sep->setFixedHeight(1);
        sep->setStyleSheet("background:#263026;border:none;");
        vv->addWidget(sep);
    }
    m_sim = new Sim3DWidget;
    m_sim->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // Les commandes de lecture appartiennent à la page Simulation : ici la vue suit la machine.
    if (QWidget *tp = m_sim->findChild<QWidget *>("tpBar")) tp->hide();
    vv->addWidget(m_sim, 1);
    m_lblPrep = new QLabel(QString::fromUtf8("Préparation de la vue 3D…"), m_sim);
    m_lblPrep->setStyleSheet(QString("color:%1;background:rgba(18,21,18,200);border:1px solid %1;border-radius:6px;padding:6px 12px;font-weight:bold;").arg(VERT));
    m_lblPrep->move(16, 16);
    m_lblPrep->adjustSize();
    m_lblPrep->hide();
    connect(m_sim, &Sim3DWidget::parcoursPret, this, [this]{
        m_lblPrep->hide();
        if (m_ligne > 1) m_sim->seekToLine(m_ligne - 1);
        m_dernier3D.start();
        qDebug() << "[EXEC] vue 3D prete";
    });
    m_grille->ajouter("vue3d", v3);
    rechargerDisposition();

    m_seg[m_modePos]->setChecked(true);
    choisirVue(0);
}

// ── Vue blocs / G-code ─────────────────────────────────────────
void ExecutionPage::choisirVue(int v)
{
    m_pile->setCurrentIndex(v);
    m_bBlocs->setChecked(v == 0);
    m_bGcode->setChecked(v == 1);
    if (v == 1 && m_ligne > 0) allerALigne(m_ligne);
}

void ExecutionPage::basculerBlocsGcode() { choisirVue(m_pile->currentIndex() == 0 ? 1 : 0); }

void ExecutionPage::basculerAgrandir3D()
{
    m_grille->setSeul(m_grille->seul().isEmpty() ? QStringLiteral("vue3d") : QString());
}

void ExecutionPage::montrerMessages()
{
    QMessageBox::information(this, "Messages CNC12",
        m_messages.isEmpty() ? QString::fromUtf8("Aucun message de CNC12.")
                             : m_messages.join("\n"));
}

void ExecutionPage::chercherLigne(int ligne)
{
    m_pile->setCurrentIndex(1);
    m_bBlocs->setChecked(false);
    m_bGcode->setChecked(true);
    allerALigne(ligne);
}

void ExecutionPage::allerALigne(int ligne)
{
    if (!m_modeleGcode || m_modeleGcode->rowCount() == 0) return;
    const QModelIndex i = m_modeleGcode->index(qBound(0, ligne - 1, m_modeleGcode->rowCount() - 1));
    m_listeGcode->setCurrentIndex(i);
    m_listeGcode->scrollTo(i, QAbstractItemView::PositionAtCenter);
}

// ── Chargement ─────────────────────────────────────────────────
void ExecutionPage::offerProgram(const QVector<BlockData> &blocks, const QVector<GCodeLine> &gcode, const QString &name)
{
    m_blocks = blocks;
    m_nomProg = QFileInfo(name).completeBaseName();
    if (m_nomProg.isEmpty()) m_nomProg = "Programme";
    m_infoCnc.clear();
    m_perime.clear();
    chargerLignes(gcode);
    emit programmeChange();
}

void ExecutionPage::loadRawFile(const QString &path)
{
    const QVector<GCodeLine> l = NcFileParser::parse(path);
    if (l.isEmpty()) return;
    m_ncPath = path;
    m_blocks.clear();
    m_nomProg = QFileInfo(path).completeBaseName();
    m_infoCnc.clear();
    m_perime.clear();
    chargerLignes(l);
    emit programmeChange();
}

void ExecutionPage::attendreGeneration(const QString &ncPrevu, const QString &raison)
{
    m_ncPath = ncPrevu;
    m_blocks.clear();
    m_nomProg = QFileInfo(ncPrevu).completeBaseName();
    m_infoCnc = QString::fromUtf8("G-code pas généré");
    m_perime = raison;
    chargerLignes({});
    emit programmeChange();
}

void ExecutionPage::setAlerteCnc12(const QString &txt)
{
    if (!m_lblAlerteCnc) return;
    if (txt == m_lblAlerteCnc->text() && m_lblAlerteCnc->isVisible() == !txt.isEmpty()) return;
    m_lblAlerteCnc->setText(txt);
    m_lblAlerteCnc->setVisible(!txt.isEmpty());
}

void ExecutionPage::setInfoCnc12(const QString &txt)
{
    m_infoCnc = txt;
    m_lblProg->setText(m_infoCnc.isEmpty() ? m_nomProg : m_nomProg + QString::fromUtf8("  ·  ") + m_infoCnc);
}

// Découpe le G-code en blocs à partir des repères écrits par EazyNC :
//   ( == BLOC n : TYPE : nom == )        un bloc du programme
//   ( --- Operation i/N : cycle --- )    une opération d'un bloc 3D
//   ( --- Material Size --- )            le BLK FORM
// Ancien .nc sans repère : un bloc par appel d'outil.
void ExecutionPage::chargerLignes(const QVector<GCodeLine> &lignes)
{
    QElapsedTimer chrono; chrono.start();
    m_lignes = lignes;
    m_sections.clear();
    m_choix = -1;
    m_ligne = 0;
    m_enCours = false;
    m_tempsAvant = 0;
    m_simCharge = false;

    static const QRegularExpression reBloc(R"(^==\s*BLOC(?:K)?\s+\d+\s*:\s*([^:]*?)\s*:\s*(.*?)\s*==$)");
    static const QRegularExpression reChap(R"(^==\s*CHAPITRE\s*:\s*(.*?)\s*==$)");
    static const QRegularExpression reOp(R"(^---\s*Operation\s+(\d+)/(\d+)\s*:\s*(.*?)\s*---$)", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression reOutil(R"((?:Appel outil|Tool call)\s+T(\d+))", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression reT(R"(\bT(\d+)\b)");

    bool reperes = false;
    for (const GCodeLine &l : lignes)
        if (l.type == GCodeLine::Comment && reBloc.match(l.comment.trimmed()).hasMatch()) { reperes = true; break; }

    QVector<int> niveaux;                     // 0 = bloc, 1 = opération
    // Icône : celle du bloc dans la page Programme, celle du cycle pour une opération 3D
    auto icone = [](const QString &t) -> QIcon { return iconeSection(t); };
    int numBloc = 0;
    for (int i = 0; i < lignes.size(); ++i) {
        const GCodeLine &l = lignes[i];
        if (l.type != GCodeLine::Comment) continue;
        const QString c = l.comment.trimmed();
        if (c.startsWith("Note :", Qt::CaseInsensitive)) {       // annotation du bloc précédent
            if (!m_sections.isEmpty()) m_sections.last().note = c.mid(6).trimmed();
            continue;
        }
        Section s;
        s.debut = i;
        int niv = 0;
        if (c.startsWith("--- Material Size", Qt::CaseInsensitive)) {
            s.nom = "BLK FORM"; s.icone = icone("BLK");
        } else if (reperes) {
            QRegularExpressionMatch m = reBloc.match(c);
            QRegularExpressionMatch mc = reChap.match(c);
            if (mc.hasMatch()) {                       // titre de chapitre : regroupe les blocs qui suivent
                s.nom = mc.captured(1);
                s.titre = true;
                s.icone = blockIcon(BlockType::Titre);
                niv = -1;
            } else if (m.hasMatch()) {
                s.nom = m.captured(2).isEmpty() ? m.captured(1) : m.captured(2);
                if (s.nom.compare(m.captured(1), Qt::CaseInsensitive) != 0) s.detail = m.captured(1);
                s.icone = icone(m.captured(1));
            } else if ((m = reOp.match(c)).hasMatch()) {
                s.nom = m.captured(1) + ". " + m.captured(3);
                s.icone = icone(m.captured(3));
                s.op = true;
                niv = 1;
            } else continue;
        } else {
            QRegularExpressionMatch m = reOutil.match(c);
            if (!m.hasMatch()) continue;
            s.nom = "Outil T" + m.captured(1);
        }
        // 30/12/2026 (Jb) : blocs numérotés comme dans la page Programme
        // ([1] BLK FORM, [2]…) ; les opérations d'un bloc ne comptent pas
        if (reperes && !s.op) s.num = ++numBloc;
        m_sections << s;
        niveaux << niv;
    }
    // Fin de chaque bloc : début du suivant de même niveau ou plus haut
    for (int k = 0; k < m_sections.size(); ++k) {
        int fin = lignes.size() - 1;
        for (int j = k + 1; j < m_sections.size(); ++j)
            if (niveaux[j] <= niveaux[k]) { fin = m_sections[j].debut - 1; break; }
        m_sections[k].fin = fin;
        const bool aDesOps = k + 1 < m_sections.size() && niveaux[k + 1] > niveaux[k];
        // Outil utilisé dans le bloc
        if (!m_sections[k].titre && m_sections[k].nom != "BLK FORM" && !m_sections[k].nom.startsWith("Outil T") && !aDesOps) {
            for (int i = m_sections[k].debut; i <= qMin(fin, m_sections[k].debut + 400); ++i) {
                const GCodeLine &l = lignes[i];
                if (l.type == GCodeLine::Comment) continue;
                QRegularExpressionMatch m = reT.match(l.code.toUpper());
                if (m.hasMatch()) {
                    const QString t = "T" + m.captured(1);
                    m_sections[k].detail = m_sections[k].detail.isEmpty() ? t : m_sections[k].detail + QString::fromUtf8(" · ") + t;
                    break;
                }
            }
        }
    }

    qDebug() << "[EXEC] blocs" << m_sections.size() << "en" << chrono.elapsed() << "ms";
    // Temps estimé ligne par ligne (avance programmée, rapide à 5000 mm/min).
    // Lecture caractère par caractère : 180 000 lignes en quelques dizaines de ms.
    m_tCumul.resize(lignes.size());
    {
        double x = 0, y = 0, z = 0, f = 1000, t = 0;
        int mode = 0;
        const double rapide = 5000.0 / Unites::facteurMm(lignes);   // mm/min ou pouces/min
        for (int i = 0; i < lignes.size(); ++i) {
            const GCodeLine &l = lignes[i];
            if (l.type != GCodeLine::Comment && l.type != GCodeLine::Blank && !l.code.isEmpty()
                && !l.code.contains(QLatin1String("::::"))) {
                const QChar *c = l.code.constData();
                const int n = int(l.code.size());
                double nx = x, ny = y, nz = z;
                bool bouge = false, g28 = false;
                for (int k = 0; k < n; ) {
                    const char ch = char(c[k].toUpper().toLatin1());
                    if (ch == ';' || ch == '(') break;
                    if (ch < 'A' || ch > 'Z') { ++k; continue; }
                    int a = k + 1;
                    while (a < n && c[a] == ' ') ++a;
                    int b = a;
                    if (b < n && (c[b] == '-' || c[b] == '+')) ++b;
                    while (b < n && (c[b].isDigit() || c[b] == '.')) ++b;
                    if (b == a) { k = a; continue; }
                    bool ok = false;
                    const double v = QStringView(c + a, b - a).toDouble(&ok);
                    k = b;
                    if (!ok) continue;
                    switch (ch) {
                    case 'G': if (v == 28) g28 = true; else if (v >= 0 && v <= 3 && v == int(v)) mode = int(v); break;
                    case 'X': nx = v; bouge = true; break;
                    case 'Y': ny = v; bouge = true; break;
                    case 'Z': nz = v; bouge = true; break;
                    case 'F': if (v > 0) f = v; break;
                    default: break;
                    }
                }
                if (bouge && !g28) {
                    const double d = std::sqrt((nx - x) * (nx - x) + (ny - y) * (ny - y) + (nz - z) * (nz - z));
                    t += d / (mode == 0 ? rapide : f) * 60.0;
                    x = nx; y = ny; z = nz;
                }
            }
            m_tCumul[i] = float(t);
        }
    }
    qDebug() << "[EXEC] temps estime" << chrono.elapsed() << "ms";
    // Liste G-code
    {
        QStringList txt;
        txt.reserve(lignes.size());
        const int larg = QString::number(lignes.size()).size();
        for (int i = 0; i < lignes.size(); ++i) {
            const GCodeLine &l = lignes[i];
            const QString code = l.type == GCodeLine::Comment ? "( " + l.comment + " )" : l.code;
            txt << QString("%1  %2").arg(i + 1, larg).arg(code);
        }
        m_modeleGcode->setStringList(txt);
    }

    // Liste des blocs
    m_listeBlocs->clear();
    m_rangs.clear();
    bool dansChapitre = false;                 // blocs d'un chapitre : décalés comme des paragraphes
    for (const Section &s : std::as_const(m_sections)) {
        if (s.titre) dansChapitre = true;
        auto *f = new QFrame;
        auto *h = new QHBoxLayout(f);
        const int retrait = (dansChapitre && !s.titre && s.nom != "BLK FORM") ? 22 : 0;
        h->setContentsMargins((s.op ? 28 : 10) + retrait, 6, 10, 6);

        h->setSpacing(10);
        auto *ic = new QLabel;
        const int cote = s.op ? 34 : 42;
        ic->setFixedSize(cote, cote);
        ic->setAlignment(Qt::AlignCenter);
        ic->setStyleSheet("background:#fff;border:1px solid #C9CEC9;border-radius:5px;");
        if (!s.icone.isNull()) ic->setPixmap(s.icone.pixmap(cote - 6, cote - 6));
        h->addWidget(ic);
        auto *col = new QVBoxLayout;
        col->setSpacing(1);
        auto *n = new QLabel(s.num > 0 ? QString("[%1]  %2").arg(s.num).arg(s.nom) : s.nom);
        n->setStyleSheet(s.titre ? "font-weight:bold;font-size:12pt;color:#1E3D1A;background:transparent;border:none;"
                                 : "font-weight:bold;font-size:10pt;background:transparent;border:none;");
        col->addWidget(n);
        if (!s.detail.isEmpty()) {
            auto *d = new QLabel(s.detail);
            d->setStyleSheet("font-size:9pt;color:#6B746B;background:transparent;border:none;");
            col->addWidget(d);
        }
        Ligne r;
        r.f = f;
        r.pb = new QProgressBar;
        r.pb->setRange(0, 1000);
        r.pb->setTextVisible(false);
        r.pb->setStyleSheet(QString("QProgressBar{background:#DDE1DD;border:none;border-radius:2px;max-height:4px;min-height:4px;}"
                                    "QProgressBar::chunk{background:%1;border-radius:2px;}").arg(VERT2));
        r.pb->hide();
        col->addWidget(r.pb);
        h->addLayout(col, 1);
        r.st = new QLabel;
        r.st->setStyleSheet(QString("font-size:9pt;font-weight:bold;color:%1;background:transparent;border:none;").arg(VERT2));
        h->addWidget(r.st);
        auto *it = new QListWidgetItem(m_listeBlocs);
        it->setSizeHint(QSize(0, s.op ? 48 : 58));
        m_listeBlocs->setItemWidget(it, f);
        m_rangs << r;
    }
    if (m_sections.isEmpty()) {
        auto *it = new QListWidgetItem(QString::fromUtf8("  Programme sans découpage en blocs — voir G-CODE"), m_listeBlocs);
        it->setForeground(QColor("#6B746B"));
    }

    remplirSommaire();
    qDebug() << "[EXEC] listes" << chrono.elapsed() << "ms";
    setInfoCnc12(m_infoCnc);
    majBlocs();
    if (isVisible()) construire3D();
    emit lignesChargees();
}

// Vue 3D : construite à l'affichage de la page (pas de calcul pour rien en arrière-plan)
void ExecutionPage::construire3D()
{
    if (m_simCharge || m_lignes.isEmpty() || !m_sim) return;
    m_simCharge = true;
    QElapsedTimer chrono; chrono.start();
    const StockData brut = SimulationPage::stockDepuisGcode(m_lignes);
    if (brut.valid) {
        m_sim->setStock(brut);
        m_sim->onRebuildHeightmap();
    }
    m_sim->setStockOpaque(m_chMat->isChecked());
    m_sim->setShowTool(m_chOutil->isChecked());
    m_sim->setShowToolPath(m_chParc->isChecked());
    m_sim->fitAll();
    m_lblPrep->show();
    m_lblPrep->raise();
    m_sim->buildMovesOnlyAsync(m_lignes, SimulationPage::rayonOutil(m_lignes));   // la page reste utilisable
    qDebug() << "[EXEC] vue 3D" << chrono.elapsed() << "ms";
}

void ExecutionPage::showEvent(QShowEvent *e)
{
    QWidget::showEvent(e);
    if (!m_simCharge && !m_lignes.isEmpty())
        QTimer::singleShot(0, this, [this]{ construire3D(); });
}

// ── Sommaire : chapitres, blocs (décalés) et annotations ──────
void ExecutionPage::remplirSommaire()
{
    if (!m_sommaire) return;
    m_sommaire->clear();
    m_sommaireEtat = QVector<int>(m_sections.size(), -1);
    bool chapitre = false;
    for (int k = 0; k < m_sections.size(); ++k) {
        const Section &s = m_sections[k];
        if (s.op || s.nom == "BLK FORM") continue;        // opérations : seulement dans la liste des blocs
        if (s.titre) chapitre = true;
        QString t = s.titre ? s.nom.toUpper() : ((chapitre ? QStringLiteral("      ") : QString()) + s.nom);
        if (!s.note.isEmpty())
            t += QString::fromUtf8("\n%1      ✎ %2").arg(chapitre && !s.titre ? QStringLiteral("      ") : QString(), s.note);
        auto *it = new QListWidgetItem(t, m_sommaire);
        it->setData(Qt::UserRole, k);
        it->setData(Qt::UserRole + 1, t);
        QFont f = it->font();
        f.setPointSizeF(s.titre ? 10.5 : 9.5);
        f.setBold(s.titre);
        it->setFont(f);
        it->setForeground(QColor(s.titre ? "#1E3D1A" : "#202020"));
    }
    if (m_sommaire->count() == 0)
        new QListWidgetItem(QString::fromUtf8("Pas de chapitre ni de bloc"), m_sommaire);
}

// ── État des blocs selon la ligne exécutée ─────────────────────
void ExecutionPage::majBlocs()
{
    const int cur = m_ligne - 1;                  // index 0
    for (int k = 0; k < m_sections.size() && k < m_rangs.size(); ++k) {
        const Section &s = m_sections[k];
        Ligne &r = m_rangs[k];
        int etat = 0;                             // 0 à venir, 1 en cours, 2 fait
        if (cur >= 0 && cur > s.fin) etat = 2;
        else if (cur >= s.debut && cur <= s.fin) etat = 1;
        if (etat == 1) {
            const int n = qMax(1, s.fin - s.debut);
            r.pb->setValue(qBound(0, (cur - s.debut) * 1000 / n, 1000));
        }
        if (m_sommaire && k < m_sommaireEtat.size() && m_sommaireEtat[k] != etat) {
            m_sommaireEtat[k] = etat;
            for (int j = 0; j < m_sommaire->count(); ++j) {
                QListWidgetItem *it = m_sommaire->item(j);
                if (it->data(Qt::UserRole).toInt() != k) continue;
                it->setBackground(etat == 1 ? QColor("#B9E3A3") : QBrush(Qt::NoBrush));
                it->setForeground(etat == 2 ? QColor("#7A857A") : QColor(s.titre ? "#1E3D1A" : "#202020"));
                QString t = it->data(Qt::UserRole + 1).toString();
                if (etat == 2) t = QString::fromUtf8("✓ ") + t;
                else if (etat == 1) t = QString::fromUtf8("▶ ") + t;
                it->setText(t);
                if (etat == 1 && !s.titre) m_sommaire->scrollToItem(it);
            }
        }
        if (etat == r.etat) continue;
        r.etat = etat;
        QString st;
        if (etat == 2)
            st = QString("QFrame{background:#F7F8F7;border:1px solid #C9CEC9;border-left:4px solid %1;border-radius:6px;}").arg(VERT);
        else if (etat == 1)
            st = QString("QFrame{background:#fff;border:2px solid %1;border-left:5px solid %2;border-radius:6px;}").arg(VERT, VERT2);
        else
            st = "QFrame{background:#F7F8F7;border:1px solid #C9CEC9;border-left:4px solid #C9CEC9;border-radius:6px;}";
        if (s.titre && k != m_choix)              // titre de chapitre : fond vert
            st.replace("background:#F7F8F7", "background:#E3EFDA").replace("background:#fff", "background:#EEF6E6");
        if (k == m_choix)                         // bloc choisi pour « Exécuter… »
            st = "QFrame{background:#E8F1FF;border:2px solid #1E5FD0;border-left:5px solid #1E5FD0;border-radius:6px;}";
        r.f->setStyleSheet(st + "QLabel{border:none;}");
        r.st->setText(etat == 2 ? QString::fromUtf8("✓") : etat == 1 ? QString::fromUtf8("▶ en cours") : QString());
        r.pb->setVisible(etat == 1);
        if (etat == 1) m_listeBlocs->scrollToItem(m_listeBlocs->item(k));
    }

    // Avancement global (au temps estimé, plus juste qu'au nombre de lignes)
    const float tot = m_tCumul.isEmpty() ? 0.f : m_tCumul.last();
    const float fait = (cur >= 0 && cur < m_tCumul.size()) ? m_tCumul[cur] : 0.f;
    const double frac = tot > 0 ? double(fait) / tot : 0.0;
    m_barProg->setValue(int(frac * 1000));
    m_lblPct->setText(QString("%1 %").arg(int(frac * 100)));
    const qint64 ecoule = m_tempsAvant + (m_enCours && m_chrono.isValid() ? m_chrono.elapsed() / 1000 : 0);
    double reste = tot - fait;
    if (fait > 30 && ecoule > 30) reste *= qBound(0.5, double(ecoule) / fait, 3.0);   // corrige selon la vitesse réelle
    m_lblTemps->setText(QString::fromUtf8("%1 écoulé   ·   ≈ %2 restant").arg(duree(ecoule), duree(qint64(reste))));
}

void ExecutionPage::setLigneCourante(int ligne, bool enCours)
{
    if (enCours && !m_enCours) m_chrono.start();
    if (!enCours && m_enCours && m_chrono.isValid()) m_tempsAvant += m_chrono.elapsed() / 1000;
    if (enCours && ligne > 0 && ligne < m_ligne - 50) { m_tempsAvant = 0; m_chrono.start(); }   // reparti du début
    if (enCours != m_enCours)
        for (BoutonVcp *b : m_vcp) b->setUsinageEnCours(enCours);
    m_enCours = enCours;
    const bool change = ligne != m_ligne;
    m_ligne = ligne;
    majBlocs();
    if (!change) return;
    if (m_pile->currentIndex() == 1) allerALigne(m_ligne);
    // Secours seulement : la matière suit la position réelle de la fraise
    // (updateDro). La ligne de CNC12 est lue EN AVANCE : s'y caler enlevait
    // la matière avant le passage de la fraise.
    const bool suiviRecent = m_suiviOk.isValid() && m_suiviOk.elapsed() < 5000;
    if (m_simCharge && enCours && !suiviRecent && (!m_dernier3D.isValid() || m_dernier3D.elapsed() > 5000)) {
        m_sim->seekToLine(qMax(0, m_ligne - 1));
        m_dernier3D.start();
    }
}

// ── Position, outil, avance ────────────────────────────────────
void ExecutionPage::updateDro(double wx, double wy, double wz, double mx, double my, double mz,
                              double dtgx, double dtgy, double dtgz)
{
    const double v[3][3] = {{mx, my, mz}, {wx, wy, wz}, {dtgx, dtgy, dtgz}};
    for (int i = 0; i < 3; ++i)
        for (int a = 0; a < 3; ++a) m_val[i][a] = v[i][a];
    majPositions();
    // La fraise suit toujours la machine (programme, MDI, jog, MPG)
    if (m_simCharge && m_sim) {
        m_sim->setLiveToolPos(QVector3D(float(wx), float(wy), float(wz)));
        // matière enlevée jusqu'à la fraise, ~3 fois par seconde (calcul en tâche de fond,
        // basse résolution pendant l'usinage). À 1 fois par seconde, la matière
        // avait jusqu'à 60 mm de retard sur la fraise à F3500.
        if (m_enCours && (!m_suivi.isValid() || m_suivi.elapsed() > 300)) {
            m_suivi.start();
            if (m_sim->suivreMachine(QVector3D(float(wx), float(wy), float(wz)), qMax(0, m_ligne - 1) + 2))
                m_suiviOk.start();
        }
    }
}

void ExecutionPage::majPositions()
{
    static const char *tt[3] = {"POSITION · MACHINE", "POSITION · PIÈCE", "POSITION · RESTE À PARCOURIR"};
    m_titrePos->setText(QString::fromUtf8(tt[m_modePos]));
    for (int i = 0; i < 3; ++i) m_seg[i]->setChecked(i == m_modePos);
    for (int a = 0; a < 3; ++a) m_dro[a]->setValeurs(m_val, m_modePos);
}

void ExecutionPage::updateSpindle(int rpm, int spindleOvr)
{
    m_lblS->setText(QString("S %1 tr/min").arg(rpm));
    m_lblS->setDroite(QString("%1 %").arg(spindleOvr));
    if (m_barS) m_barS->setValue(qBound(0, spindleOvr, 150));
}

void ExecutionPage::updateFeed(double feed, int ovr)
{
    m_feedOvr = ovr;
    m_lblF->setText(Unites::texteCnc(QString("F %1 mm/min").arg(qRound(feed))));
    m_lblF->setDroite(QString("%1 %").arg(ovr));
    m_barF->setValue(qBound(0, ovr, 150));
}

void ExecutionPage::updateTool(int tNum, int hNum, const QString &nom, double longueurH)
{
    QString s = QString("T%1").arg(tNum);
    if (!nom.trimmed().isEmpty()) s += QString::fromUtf8(" · ") + nom.trimmed();
    m_lblOutil->setText(s);
    // 29/12/2026 (Jb) : correcteur de longueur actif et sa valeur (table CNC12)
    QString d;
    if (hNum > 0) {
        d = QString("H%1").arg(hNum);
        if (!qIsNaN(longueurH)) d += QString::fromUtf8(" · L %1").arg(longueurH, 0, 'f', 3);
    }
    m_lblOutil->setDroite(d);
}

void ExecutionPage::setOrigineRot(const QString &icone, const QString &texte)
{
    m_titrePos->setIcone(icone.isEmpty() ? QString() : QString(":/icons/rot/%1.png").arg(icone));
    m_titrePos->setDroite(texte);
}

void ExecutionPage::setCouleursMessage(const QString &fond, const QString &texte)
{
    m_lblMsg->setCouleursForcees(fond, texte);
}

void ExecutionPage::updateMessages(const QString &msg)
{
    const QString m = msg.trimmed();
    if (m.isEmpty() || (!m_messages.isEmpty() && m_messages.last().endsWith(m))) return;
    m_messages << QDateTime::currentDateTime().toString("HH:mm:ss") + "  " + m;
    while (m_messages.size() > 200) m_messages.removeFirst();
    // les messages d'EazySmartNC gardent leur nom ; les autres viennent de CNC12
    const QString t = m.startsWith("EazyNC") || m.startsWith("EazySmartNC") ? m : QString::fromUtf8("CNC12 : ") + m;
    m_lblMsg->setToolTip(t);
    m_lblMsg->setText(t);
}


// ═══════════════════════════════════════════════════════════════
//  Exécuter un bloc seul / à partir d'un bloc
// ═══════════════════════════════════════════════════════════════
QString ExecutionPage::nomBlocChoisi() const
{
    return (m_choix >= 0 && m_choix < m_sections.size()) ? m_sections[m_choix].nom : QString();
}

QString ExecutionPage::fabriquerPartiel(bool seul, QString *err)
{
    auto erreur = [err](const QString &m) { if (err) *err = m; return QString(); };
    if (m_choix < 0 || m_choix >= m_sections.size()) return erreur(QString::fromUtf8("Choisissez d'abord un bloc dans la liste (un clic)."));
    if (m_ncPath.isEmpty() || m_lignes.isEmpty()) return erreur(QString::fromUtf8("Aucun programme chargé."));
    const Section &s = m_sections[m_choix];
    // Début du premier bloc (tout ce qui est avant = en-tête du programme)
    int debutBlocs = -1;
    for (const Section &x : std::as_const(m_sections))
        if (!x.op && x.nom != "BLK FORM") { debutBlocs = x.debut; break; }
    // Fin de programme
    int fin = int(m_lignes.size());
    for (int i = int(m_lignes.size()) - 1; i >= 0; --i)
        if (m_lignes[i].type == GCodeLine::Comment && m_lignes[i].comment.contains("End of Program", Qt::CaseInsensitive)) { fin = i; break; }
    if (debutBlocs < 0 || s.debut < debutBlocs) return erreur(QString::fromUtf8("Programme sans blocs EazyNC : impossible de le découper."));
    const int finBloc = seul ? qMin(s.fin + 1, fin) : fin;
    QVector<GCodeLine> out;
    out.reserve(debutBlocs + (finBloc - s.debut) + (m_lignes.size() - fin) + 4);
    for (int i = 0; i < debutBlocs; ++i) out << m_lignes[i];
    GCodeLine note; note.type = GCodeLine::Comment;
    note.comment = QString("== %1 : %2 (extrait de %3) ==")
                       .arg(seul ? "BLOC SEUL" : "A PARTIR DU BLOC", s.nom, QFileInfo(m_ncPath).fileName());
    note.code = "( " + note.comment + " )";
    out << note;
    // Changement d'outil retiré (« T.. deja en broche ») : on le remet, l'outil
    // en broche n'est peut-être plus le bon
    static const QRegularExpression reDeja(R"(^T(\d+) deja en broche)");
    static const QRegularExpression reTM6(R"(^\s*T\d+\s+M0*6\b)", QRegularExpression::CaseInsensitiveOption);
    bool outilVu = false;
    for (int i = s.debut; i < finBloc; ++i) {
        GCodeLine l = m_lignes[i];
        if (!outilVu) {
            if (l.type != GCodeLine::Comment && reTM6.match(l.code).hasMatch()) outilVu = true;
            else if (l.type == GCodeLine::Comment) {
                const QRegularExpressionMatch m = reDeja.match(l.comment.trimmed());
                if (m.hasMatch()) {
                    l.type = GCodeLine::ToolCall;
                    l.code = QString("T%1 M6").arg(m.captured(1));
                    l.comment = QString::fromUtf8("outil remis : programme partiel");
                    outilVu = true;
                }
            }
        }
        out << l;
    }
    for (int i = fin; i < m_lignes.size(); ++i) out << m_lignes[i];
    if (!outilVu) return erreur(QString::fromUtf8("Pas d'appel d'outil trouvé dans ce bloc : programme partiel refusé."));
    // Fichier à côté du programme complet
    const QFileInfo fi(m_ncPath);
    QString nomS = s.nom;
    nomS.replace(QRegularExpression("[^A-Za-z0-9_-]+"), "_");
    const QString chemin = fi.absolutePath() + "/" + fi.completeBaseName() + (seul ? "-SEUL-" : "-DEPUIS-") + nomS.left(30) + ".nc";
    QFile f(chemin);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
        return erreur(QString::fromUtf8("Écriture impossible : ") + f.errorString());
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Latin1);
    ts << GCodeEngine::toText(out);
    f.close();
    return chemin;
}

// ── Disposition (éditeur dans Configuration) ───────────────────
// (Re)lit disposition.json de la machine active, crée les boutons VCP posés
// et place tous les éléments.
void ExecutionPage::rechargerDisposition()
{
    appliquerDisposition(Disposition::charger("execution"));
}

// Éléments créés à la demande : étiquettes, cadres, boutons VCP de Centroid
QWidget *ExecutionPage::creerElement(const QString &id)
{
    if (QWidget *c = creerElementCommun(id)) return c;      // étiquette, cadre, image, valeur PLC
    if (Disposition::estBlocVcp(id)) {                        // bloc VCP : ses boutons Centroid comme les autres
        auto *bl = new BlocVcpElt(Disposition::cleBloc(id));
        connect(bl, &BlocVcpElt::evenement, this, &ExecutionPage::boutonVcp);
        connect(bl, &BlocVcpElt::macro, this, &ExecutionPage::macroVcp);
        bl->setUsinageEnCours(m_enCours);
        m_vcp << bl->boutons();
        return bl;
    }
    if (Disposition::estVcp(id)) {
        const BoutonVcpDef *d = CatalogueVcp::instance().bouton(Disposition::nomVcp(id));
        if (!d) return nullptr;                              // pas de CNC12 sur ce PC
        auto *bt = new BoutonVcp(*d);
        bt->setUsinageEnCours(m_enCours);
        connect(bt, &BoutonVcp::evenement, this, &ExecutionPage::boutonVcp);
        connect(bt, &BoutonVcp::macro, this, &ExecutionPage::macroVcp);
        m_vcp << bt;
        return bt;
    }
    return nullptr;
}

// Pose une disposition : crée les éléments à la demande qui manquent, retire
// ceux qui ne servent plus, puis place tout (aussi pendant l'édition).
void ExecutionPage::appliquerDisposition(const QVector<PlacementElt> &p)
{
    QSet<QString> voulus;
    for (const PlacementElt &e : p) voulus.insert(e.id);
    for (const QString &id : m_grille->ids())                // un VCP réenregistré : ses blocs sont refaits
        if (auto *bl = qobject_cast<BlocVcpElt *>(m_grille->element(id)); bl && bl->perime()) voulus.remove(id);
    for (const QString &id : m_dynamiques) {
        if (voulus.contains(id)) continue;
        if (QWidget *w = m_grille->element(id)) {
            m_grille->retirer(id);
            if (auto *bt = qobject_cast<BoutonVcp *>(w)) m_vcp.removeAll(bt);
            if (auto *bl = qobject_cast<BlocVcpElt *>(w)) for (BoutonVcp *bt : bl->boutons()) m_vcp.removeAll(bt);
            w->hide();
            w->deleteLater();
        }
    }
    m_dynamiques.removeIf([&](const QString &id){ return !voulus.contains(id); });
    for (const PlacementElt &e : p) {
        if (m_grille->element(e.id)) continue;
        if (QWidget *w = creerElement(e.id)) {
            m_grille->ajouter(e.id, w);
            m_dynamiques << e.id;
        }
    }
    const int m = Theme::sombre() ? 1 : 0;
    for (BoutonVcp *bt : m_vcp)
        for (const PlacementElt &e : p)
            if (e.id == "vcp:" + bt->def().nom) bt->setCouleurs(e.cadre[m], e.fond[m], e.texte[m]);
    m_grille->appliquer(p);
}

void ExecutionPage::majVoyantsVcp(const std::function<bool(int)> &voyant)
{
    for (BoutonVcp *b : m_vcp)
    {
        if (b->def().voyant >= 0) b->setVoyant(voyant(b->def().voyant));
        if (b->def().memBascule >= 0) b->setBascule(voyant(-b->def().memBascule));   // < 0 : mémoire PLC
    }
}

// ── Mode édition sur la vraie page (Configuration → Disposition) ──
void ExecutionPage::entrerEdition()
{
    if (m_edition) return;
    m_grille->setSeul(QString());
    m_edition = new EditionPage(this);
    connect(m_edition, &EditionPage::termine, this, [this](bool enregistre){
        m_edition->hide();
        m_edition->deleteLater();
        m_edition = nullptr;
        rechargerDisposition();                     // ce qui est enregistré (ou l'ancien si annulé)
        emit editionTerminee(enregistre);
    });
}

QWidget *ExecutionPage::vue3d() const { return m_sim; }
