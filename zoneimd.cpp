#include "zoneimd.h"
#include "theme.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTextEdit>
#include <QButtonGroup>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDateTime>
#include <QKeyEvent>
#include <QtMath>
#include <QPainter>
#include <QMouseEvent>
#include <cmath>
#include <QSpinBox>
#include "translator.h"
#include <QToolButton>
#include <QPixmap>

namespace {
const char *AXES = "XYZ";

QString styleBtn(bool coche)
{
    return coche
        ? "QPushButton{background:#378ADD;color:#FFFFFF;border:1px solid #185FA5;border-radius:5px;font-weight:bold;font-size:9pt;padding:4px;}"
        : "QPushButton{background:#EBEBEB;color:#202020;border:1px solid #8A8A8A;border-radius:5px;font-weight:bold;font-size:9pt;padding:4px;}"
          "QPushButton:hover{border:1px solid #000000;}";
}
const QString STYLE_EDIT = "QLineEdit{background:#FFFFFF;border:2px solid #378ADD;border-radius:4px;"
                           "font-family:'IBM Plex Mono','Consolas',monospace;font-size:15pt;padding:2px 6px;}";
const QString STYLE_PETIT_EDIT = "QLineEdit{background:#FFFFFF;border:1px solid #8A8A8A;border-radius:4px;"
                                 "font-family:'IBM Plex Mono','Consolas',monospace;font-size:10pt;padding:1px 4px;}";
const QString STYLE_TITRE = "QLabel{color:#3a8f34;font-weight:bold;font-size:9pt;background:transparent;border:none;}";
const QString STYLE_GRIS  = "QLabel{color:#6a6a7a;font-size:8pt;font-weight:bold;background:transparent;border:none;}";
const QString STYLE_TEXTE = "QLabel{color:#202020;font-size:10pt;background:transparent;border:none;}";
const QString STYLE_MONO  = "QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:10pt;color:#202020;background:transparent;border:none;}";

QPushButton *bouton(const QString &t, QWidget *p, bool checkable = false)
{
    auto *b = new QPushButton(t, p);
    b->setCheckable(checkable);
    b->setFixedHeight(30);
    Theme::poser(b, styleBtn(false));
    if (checkable)
        QObject::connect(b, &QPushButton::toggled, b, [b](bool on){ Theme::poser(b, styleBtn(on)); });
    return b;
}
QString nombre(double v, int dec = 3) { return QString::number(v, 'f', dec).replace('.', ','); }
}

ZoneImd::ZoneImd(QWidget *parent) : QFrame(parent)
{
    // Style posé par le thème (20/12/2026) : en mode sombre le fond devient
    // sombre comme les textes (avant : fond gris clair + texte clair, illisible)
    setObjectName("cadreManuelImd");
    Theme::poser(this, "QFrame#cadreManuelImd{background:#F4F4F4;border:2px solid #3a8f34;border-radius:6px;}");
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(8, 4, 8, 6);
    m_pile = new QStackedWidget(this);
    connect(m_pile, &QStackedWidget::currentChanged, this, [this](int i){ emit origineActive(i == 2 ? m_axe : -1); });
    v->addWidget(m_pile);
    construireAccueil();
    construireSaisie();
    construireOrigine();
    construirePalpage();
    construireSoftkeys();
    Theme::poser(m_pile, "QStackedWidget{background:transparent;border:none;}");
    for (int i = 0; i < m_pile->count(); ++i) {
        QWidget *page = m_pile->widget(i);
        page->setObjectName(QString("pageImd%1").arg(i));
        Theme::poser(page, QString("QWidget#pageImd%1{background:#F4F4F4;}").arg(i));
    }
    connect(m_pile, &QStackedWidget::currentChanged, this, [this](int i){
        emit barrePalpage(i == 1 || i == 2 || i == 3);   // Broche, Origine (clic DRO) et palpage : softkeys
        majSoftkeys();
    });
    accueil();
}

double ZoneImd::lire(QLineEdit *e, bool *ok)
{
    QString t = e->text().trimmed();
    t.replace(',', '.');
    bool b = false;
    const double v = t.toDouble(&b);
    if (ok) *ok = b;
    return b ? v : 0.0;
}

// ─── Accueil ────────────────────────────────────────────────
void ZoneImd::construireAccueil()
{
    auto *w = new QWidget(m_pile);
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);
    auto *t = new QLabel("Commande manuelle", w); t->setStyleSheet(STYLE_TITRE);
    v->addWidget(t);
    auto *g = new QGridLayout; g->setHorizontalSpacing(16);
    auto col = [&](const QString &titre, QLabel *&val, int c) {
        auto *lt = new QLabel(titre, w); lt->setStyleSheet(STYLE_GRIS);
        val = new QLabel(QString::fromUtf8("—"), w);
        val->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:14pt;font-weight:bold;"
                           "color:#000000;background:transparent;border:none;}");
        g->addWidget(lt, 0, c); g->addWidget(val, 1, c);
    };
    col("M", m_lblM, 0); col("S", m_lblS, 1); col("F", m_lblF, 2);
    v->addLayout(g);
    auto *aide = new QLabel(QString::fromUtf8("Softkey Broche pour lancer la broche (S, M3/M4/M5) · clic sur X, Y, Z pour l'origine"), w);
    aide->setStyleSheet(STYLE_GRIS); aide->setWordWrap(true);
    v->addWidget(aide);
    m_hist = new QTextEdit(w);
    m_hist->setReadOnly(true);
    m_hist->setStyleSheet("QTextEdit{background:#FFFFFF;border:1px solid #B0B0B0;border-radius:4px;"
                          "font-family:'IBM Plex Mono','Consolas',monospace;font-size:9pt;color:#404040;}");
    v->addWidget(m_hist, 1);
    m_pile->addWidget(w);
}

void ZoneImd::accueil() { m_pile->setCurrentIndex(0); }

// ─── Origine cible : active (G92) ou n° du tableau ───────────
void ZoneImd::emettreOrigine(int axe, double pos, const QString &resume)
{
    emit definirOrigine(axe, pos, resume, m_cible);
}

int ZoneImd::noActif() const
{
    const int a = wcsActif ? wcsActif() : 0;
    return a >= 1 && a <= 18 ? a : 1;
}

QWidget *ZoneImd::ligneNumero(QWidget *parent, QSpinBox *&spin, QLabel *&lbl)
{
    auto *w = new QWidget(parent);
    auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0);
    auto *l = new QLabel(TRF("Numéro dans tableau ?"), w); l->setStyleSheet(STYLE_GRIS);
    spin = new QSpinBox(w); spin->setRange(1, 18); spin->setFixedWidth(70);
    lbl = new QLabel(w);
    lbl->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:10pt;color:#202020;"
                       "background:#FFFFFF;border:1px solid #B0B0B0;border-radius:4px;padding:2px 6px;}");
    h->addWidget(l); h->addWidget(spin); h->addWidget(lbl, 1);
    QSpinBox *sp = spin; QLabel *lb = lbl;
    connect(spin, qOverload<int>(&QSpinBox::valueChanged), this, [this, sp, lb]{ majNumero(sp, lb); majSoftkeys(); });
    return w;
}

void ZoneImd::majNumero(QSpinBox *spin, QLabel *lbl)
{
    if (!spin || !lbl) return;
    const int no = spin->value();
    QString lib = libelleOrigine ? libelleOrigine(no) : QString();
    if (origineVerrouillee && origineVerrouillee(no)) lib += TRF("  (verrouillée)");
    if (wcsActif && wcsActif() == no) lib += TRF("  · active");
    lbl->setText(lib);
}

void ZoneImd::ecrirePalpage(int cible)
{
    m_cible = cible;
    validerPalpage();
    m_cible = 0;
}

void ZoneImd::ecrireOrigineDro(int cible)
{
    m_cible = cible;
    valider();
    m_cible = 0;
}

void ZoneImd::setValeursActives(const QString &m, const QString &s, const QString &f)
{
    m_lblM->setText(m.isEmpty() ? QString::fromUtf8("—") : m);
    m_lblS->setText(s.isEmpty() ? QString::fromUtf8("—") : s);
    m_lblF->setText(f.isEmpty() ? QString::fromUtf8("—") : f);
}

void ZoneImd::ajouterHistorique(const QString &ligne)
{
    const QString l = QDateTime::currentDateTime().toString("HH:mm") + "  " + ligne;
    m_hist->setPlainText(l + (m_hist->toPlainText().isEmpty() ? QString() : "\n" + m_hist->toPlainText()));
}

// ─── Commande broche guidée (softkey « Broche ») ─────────────
//  Comme le MDI : S ? (Entrée, ou Ignorer = vitesse inchangée), puis
//  le sens aux softkeys M3 / M4 / M5. La commande part tout de suite
//  (CNC12 refuse le mode « attendre Départ cycle »).
void ZoneImd::construireSaisie()
{
    auto *w = new QWidget(m_pile);
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(6);
    auto *t = new QLabel(QString::fromUtf8("Broche"), w); t->setStyleSheet(STYLE_TITRE);
    v->addWidget(t);
    auto *h = new QHBoxLayout;
    m_lblLettre = new QLabel("S ?", w);
    m_lblLettre->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:20pt;font-weight:bold;"
                               "color:#0C447C;background:transparent;border:none;}");
    m_editSaisie = new QLineEdit(w);
    m_editSaisie->setStyleSheet(STYLE_EDIT);
    m_lblUnite = new QLabel("tr/min", w); m_lblUnite->setStyleSheet(STYLE_TEXTE);
    h->addWidget(m_lblLettre); h->addWidget(m_editSaisie, 1); h->addWidget(m_lblUnite);
    v->addLayout(h);
    m_lblApercuBroche = new QLabel(w);
    m_lblApercuBroche->setTextFormat(Qt::RichText);
    m_lblApercuBroche->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:12pt;"
                                     "background:#FFFFFF;border:1px solid #B0B0B0;border-radius:4px;padding:3px 6px;}");
    v->addWidget(m_lblApercuBroche);
    m_lblAideSaisie = new QLabel(w);
    m_lblAideSaisie->setWordWrap(true);
    m_lblAideSaisie->setStyleSheet("QLabel{background:#FAEEDA;color:#633806;border-radius:4px;padding:3px 6px;font-size:9pt;}");
    v->addWidget(m_lblAideSaisie);
    v->addStretch(1);
    connect(m_editSaisie, &QLineEdit::returnPressed, this, [this]{
        if (m_etapeBroche == 0) etapeBroche(1);   // S validé (vide = inchangé) -> sens
        else validerBroche(0);                    // Entrée sur le sens : S seul
    });
    connect(m_editSaisie, &QLineEdit::textEdited, this, [this]{ majApercuBroche(); });
    m_editSaisie->installEventFilter(this);
    m_pile->addWidget(w);
}

void ZoneImd::saisir(QChar) { saisirBroche(); }

bool ZoneImd::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == m_editSaisie && ev->type() == QEvent::KeyPress
        && static_cast<QKeyEvent *>(ev)->key() == Qt::Key_Escape) {
        accueil();
        return true;
    }
    return QFrame::eventFilter(obj, ev);
}

void ZoneImd::saisirBroche()
{
    m_sBroche.clear();
    m_pile->setCurrentIndex(1);
    etapeBroche(0);
}

void ZoneImd::etapeBroche(int etape)
{
    if (etape == 1 && m_etapeBroche == 0) {
        QString t = m_editSaisie->text().trimmed().toUpper().replace(',', '.');
        if (t.startsWith('S')) t.remove(0, 1);
        bool ok = false;
        const double vS = t.toDouble(&ok);
        m_sBroche = (ok && vS >= 0) ? QString::number(vS, 'g', 10) : QString();
    }
    m_etapeBroche = etape;
    if (etape == 0) {
        m_lblLettre->setText("S ?");
        m_lblUnite->setText("tr/min");
        m_editSaisie->setReadOnly(false);
        m_editSaisie->setText(m_sBroche);
        m_lblAideSaisie->setText(QString::fromUtf8("Vitesse de broche puis Entrée · Ignorer = vitesse inchangée · Échap pour annuler"));
    } else {
        m_lblLettre->setText(QString::fromUtf8("Sens ?"));
        m_lblUnite->clear();
        m_editSaisie->setReadOnly(true);
        m_editSaisie->setText(QString::fromUtf8("M3 / M4 / M5"));
        m_lblAideSaisie->setText(QString::fromUtf8("Softkeys : M3 droite · M4 gauche · M5 arrêt — la commande part tout de suite "
                                                   "(broche en AUTO) · Entrée = vitesse seule"));
    }
    majApercuBroche();
    majSoftkeys();
    m_editSaisie->selectAll();
    m_editSaisie->setFocus();
}

void ZoneImd::majApercuBroche()
{
    QString s = m_sBroche;
    if (m_etapeBroche == 0) {
        QString t = m_editSaisie->text().trimmed().toUpper().replace(',', '.');
        if (t.startsWith('S')) t.remove(0, 1);
        s = t;
    }
    QString html = s.isEmpty() ? QString() : QString("<span style='color:#6A1B9A;font-weight:bold;'>S%1</span>").arg(s.toHtmlEscaped());
    if (m_etapeBroche == 1) html += QString::fromUtf8(" <span style='color:#8E24AA;font-weight:bold;'>M?</span>");
    m_lblApercuBroche->setText(html.isEmpty() ? QString("<span style='color:#9E9E9E;'>…</span>") : html);
}

void ZoneImd::validerBroche(int m)
{
    QString cmd;
    if (m == 5) cmd = "M5";                                  // arrêt : la vitesse ne sert à rien
    else {
        if (!m_sBroche.isEmpty()) cmd = "S" + m_sBroche;
        if (m == 3 || m == 4) cmd += (cmd.isEmpty() ? "" : " ") + QString("M%1").arg(m);
    }
    if (!cmd.isEmpty()) {
        emit commande(cmd);
        ajouterHistorique(cmd);
    }
    accueil();
}

// ─── Origine ────────────────────────────────────────────────
void ZoneImd::construireOrigine()
{
    auto *w = new QWidget(m_pile);
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(5);

    auto *haut = new QHBoxLayout;
    m_lblTitre = new QLabel("Origine X", w); m_lblTitre->setStyleSheet(STYLE_TITRE);
    haut->addWidget(m_lblTitre); haut->addStretch(1);
    m_ligneMode = new QWidget(w);
    auto *hm = new QHBoxLayout(m_ligneMode); hm->setContentsMargins(0, 0, 0, 0);
    m_grpMode = new QButtonGroup(w);
    int i = 0;
    for (const char *t : { "Valeur", "Tangence", "Centrage" }) {
        auto *b = bouton(QString::fromUtf8(t), m_ligneMode, true);
        b->setFixedWidth(90);
        m_grpMode->addButton(b, i++);
        hm->addWidget(b);
    }
    m_grpMode->button(Valeur)->setChecked(true);
    m_grpMode->button(Valeur)->hide();             // la valeur directe passe par le clic sur l'axe
    haut->addWidget(m_ligneMode);
    v->addLayout(haut);

    // Tangence : axe palpé
    m_ligneAxeTg = new QWidget(w);
    auto *ha = new QHBoxLayout(m_ligneAxeTg); ha->setContentsMargins(0, 0, 0, 0);
    auto *la = new QLabel(QString::fromUtf8("Axe palpé"), m_ligneAxeTg); la->setStyleSheet(STYLE_GRIS);
    ha->addWidget(la);
    m_grpAxeTg = new QButtonGroup(m_ligneAxeTg);
    for (int k = 0; k < 3; ++k) {
        auto *b = bouton(QString(QChar(AXES[k])), m_ligneAxeTg, true);
        m_grpAxeTg->addButton(b, k);
        ha->addWidget(b);
    }
    m_grpAxeTg->button(0)->setChecked(true);
    v->addWidget(m_ligneAxeTg);

    // Valeur visée (face, origine ou milieu)
    auto *hv = new QHBoxLayout;
    m_lblFace = new QLabel("X =", w);
    m_lblFace->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:14pt;font-weight:bold;"
                             "background:transparent;border:none;}");
    m_editValeur = new QLineEdit("0", w);
    m_editValeur->setStyleSheet(STYLE_EDIT);
    // I : décaler l'origine de la valeur tapée (au lieu de la remplacer)
    m_btnInc = new QPushButton("I", w);
    m_btnInc->setCheckable(true);
    m_btnInc->setFixedSize(44, 40);
    m_btnInc->setFocusPolicy(Qt::NoFocus);
    m_btnInc->setToolTip(QString::fromUtf8("Incrémental : décaler l'origine de la valeur tapée"));
    m_btnInc->setStyleSheet("QPushButton{background:#FFFFFF;color:#555;border:2px solid #378ADD;border-radius:4px;"
                            "font-size:14pt;font-weight:bold;}"
                            "QPushButton:checked{background:#E08A00;color:#FFFFFF;border-color:#B06A00;}");
    connect(m_btnInc, &QPushButton::toggled, this, [this]{ majOrigine(); });
    hv->addWidget(m_lblFace); hv->addWidget(m_editValeur, 1); hv->addWidget(m_btnInc);
    v->addLayout(hv);

    // Tangence : côté de l'outil
    m_ligneCote = new QWidget(w);
    auto *hc = new QHBoxLayout(m_ligneCote); hc->setContentsMargins(0, 0, 0, 0);
    auto *lc = new QLabel(QString::fromUtf8("Sens de palpage"), m_ligneCote); lc->setStyleSheet(STYLE_GRIS);
    m_grpCote = new QButtonGroup(m_ligneCote);
    m_btnCoteMoins = bouton(QString::fromUtf8("X−"), m_ligneCote, true);
    auto *bc = bouton("Sans rayon", m_ligneCote, true);
    m_btnCotePlus = bouton("X+", m_ligneCote, true);
    m_grpCote->addButton(m_btnCoteMoins, -1);
    m_grpCote->addButton(bc, 0);
    m_grpCote->addButton(m_btnCotePlus, 1);
    m_btnCotePlus->setChecked(true);
    hc->addWidget(lc); hc->addWidget(m_btnCoteMoins); hc->addWidget(bc); hc->addWidget(m_btnCotePlus);
    v->addWidget(m_ligneCote);

    // Rayon (tangence) / cale (Z)
    m_ligneRayon = new QWidget(w);
    auto *hr = new QHBoxLayout(m_ligneRayon); hr->setContentsMargins(0, 0, 0, 0);
    m_lblOutil = new QLabel(m_ligneRayon); m_lblOutil->setStyleSheet(STYLE_TEXTE);
    auto *lr = new QLabel("Rayon", m_ligneRayon); lr->setStyleSheet(STYLE_GRIS);
    m_editRayon = new QLineEdit(m_ligneRayon); m_editRayon->setStyleSheet(STYLE_PETIT_EDIT); m_editRayon->setFixedWidth(90);
    hr->addWidget(m_lblOutil, 1); hr->addWidget(lr); hr->addWidget(m_editRayon);
    v->addWidget(m_ligneRayon);

    m_ligneCale = new QWidget(w);
    auto *hz = new QHBoxLayout(m_ligneCale); hz->setContentsMargins(0, 0, 0, 0);
    auto *lz = new QLabel(QString::fromUtf8("Cale / papier sous l'outil"), m_ligneCale); lz->setStyleSheet(STYLE_GRIS);
    m_editCale = new QLineEdit("0", m_ligneCale); m_editCale->setStyleSheet(STYLE_PETIT_EDIT); m_editCale->setFixedWidth(90);
    hz->addWidget(lz, 1); hz->addWidget(m_editCale);
    v->addWidget(m_ligneCale);

    // Centrage
    m_blocCentrage = new QWidget(w);
    auto *vc = new QVBoxLayout(m_blocCentrage); vc->setContentsMargins(0, 0, 0, 0); vc->setSpacing(4);
    auto *hf = new QHBoxLayout;
    m_grpForme = new QButtonGroup(m_blocCentrage);
    auto *bCav = bouton(QString::fromUtf8("Cavité"), m_blocCentrage, true);
    auto *bIlot = bouton(QString::fromUtf8("Îlot"), m_blocCentrage, true);
    m_grpForme->addButton(bCav, 0); m_grpForme->addButton(bIlot, 1);
    bCav->setChecked(true);
    m_grpAxes = new QButtonGroup(m_blocCentrage);
    auto *bX = bouton("X", m_blocCentrage, true);
    auto *bY = bouton("Y", m_blocCentrage, true);
    auto *bXY = bouton("X et Y", m_blocCentrage, true);
    m_grpAxes->addButton(bX, 0); m_grpAxes->addButton(bY, 1); m_grpAxes->addButton(bXY, 2);
    bX->setChecked(true);
    hf->addWidget(bCav); hf->addWidget(bIlot); hf->addSpacing(12);
    hf->addWidget(bX); hf->addWidget(bY); hf->addWidget(bXY);
    vc->addLayout(hf);
    m_btnPoint = bouton("Prendre point 1", m_blocCentrage);
    m_btnPoint->setStyleSheet("QPushButton{background:#E6F1FB;color:#0C447C;border:2px solid #378ADD;border-radius:5px;"
                              "font-weight:bold;font-size:10pt;padding:4px;}QPushButton:hover{border-color:#185FA5;}");
    vc->addWidget(m_btnPoint);
    m_lblPoints = new QLabel(m_blocCentrage); m_lblPoints->setStyleSheet(STYLE_MONO); m_lblPoints->setWordWrap(true);
    vc->addWidget(m_lblPoints);
    v->addWidget(m_blocCentrage);

    v->addWidget(ligneNumero(w, m_spinNoO, m_lblNoO));

    m_lblResultat = new QLabel(w);
    m_lblResultat->setWordWrap(true);
    m_lblResultat->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:10pt;font-weight:bold;"
                                 "color:#27500A;background:#EAF3DE;border-radius:4px;padding:3px 6px;}");
    v->addWidget(m_lblResultat);

    auto *hb = new QHBoxLayout;
    m_btnValider = bouton("Valider", w);
    auto *ann = bouton("Annuler", w);
    hb->addStretch(1); hb->addWidget(m_btnValider); hb->addWidget(ann);
    v->addLayout(hb);
    v->addStretch(1);

    connect(m_grpMode, &QButtonGroup::idClicked, this, [this](int id){ m_mode = id; m_points.clear(); majOrigine(); });
    connect(m_grpAxeTg, &QButtonGroup::idClicked, this, [this](int id){ m_axe = id; majOrigine(); });
    connect(m_grpCote, &QButtonGroup::idClicked, this, [this](int){ majOrigine(); });
    connect(m_grpForme, &QButtonGroup::idClicked, this, [this](int){ majOrigine(); });
    connect(m_grpAxes, &QButtonGroup::idClicked, this, [this](int){ m_points.clear(); majOrigine(); });
    for (QLineEdit *e : { m_editValeur, m_editRayon, m_editCale })
        connect(e, &QLineEdit::textChanged, this, [this]{ majOrigine(); });
    connect(m_editValeur, &QLineEdit::returnPressed, this, [this]{ if (m_btnValider->isEnabled()) valider(); });
    connect(m_btnPoint, &QPushButton::clicked, this, [this] {
        if (!posPiece || m_points.size() >= pointsAttendus()) return;
        const int axe = (m_grpAxes->checkedId() == 1) ? 1 : (m_grpAxes->checkedId() == 2 && m_points.size() >= 2 ? 1 : 0);
        m_points << posPiece(axe);
        majOrigine();
    });
    connect(m_btnValider, &QPushButton::clicked, this, [this]{ valider(); });
    connect(ann, &QPushButton::clicked, this, [this]{ accueil(); });
    m_pile->addWidget(w);
}

void ZoneImd::origine(int axe)
{
    m_palpage = false;
    m_axe = qBound(0, axe, 2);
    m_mode = Valeur;
    m_grpMode->button(Valeur)->setChecked(true);
    m_points.clear();
    m_editValeur->setText("0");
    if (m_btnInc) m_btnInc->setChecked(false);
    if (m_spinNoO) { const QSignalBlocker b(m_spinNoO); m_spinNoO->setValue(noActif()); }
    majNumero(m_spinNoO, m_lblNoO);
    m_pile->setCurrentIndex(2);
    emit origineActive(m_axe);
    majOrigine();
    m_editValeur->setFocus();
    m_editValeur->selectAll();
}

int ZoneImd::pointsAttendus() const
{
    return m_grpAxes->checkedId() == 2 ? 4 : 2;
}

QString ZoneImd::libellePointSuivant() const
{
    const int n = m_points.size();
    const bool xy = m_grpAxes->checkedId() == 2;
    const QChar a = (m_grpAxes->checkedId() == 1 || (xy && n >= 2)) ? 'Y' : 'X';
    const bool premier = (n % 2) == 0;
    const bool cavite = m_grpForme->checkedId() == 0;
    // Cavité : on part du milieu -> palpage − (paroi côté −) puis palpage + (paroi côté +)
    // Îlot   : on vient de l'extérieur -> palpage + (face côté −) puis palpage − (face côté +)
    const bool sensPlus = cavite ? !premier : premier;
    return QString::fromUtf8("Prendre point %1 : palpage %2%3 (%4)").arg(n + 1).arg(a)
        .arg(sensPlus ? "+" : QString::fromUtf8("−"))
        .arg(premier ? QString::fromUtf8("côté −") : QString::fromUtf8("côté +"));
}

void ZoneImd::majOrigine()
{
    const QChar a = AXES[m_axe];
    const bool z = m_axe == 2;
    m_lblTitre->setText(m_palpage ? QString::fromUtf8("Palpage manuel") : QString("Origine %1").arg(a));
    m_ligneMode->setVisible(m_palpage);
    m_ligneAxeTg->setVisible(m_palpage && m_mode == Tangence);
    m_btnCoteMoins->setText(QString::fromUtf8("Palpage ") + QString(a) + QString::fromUtf8("−"));
    m_btnCotePlus->setText(QString::fromUtf8("Palpage ") + QString(a) + "+");

    m_ligneCote->setVisible(m_mode == Tangence && !z);
    m_ligneRayon->setVisible(m_mode == Tangence && !z);
    m_ligneCale->setVisible(m_mode == Tangence && z);
    m_blocCentrage->setVisible(m_mode == Centrage);

    bool ok = false;
    const double val = lire(m_editValeur, &ok);
    const double r = lire(m_editRayon);
    const double d = 2.0 * r;
    QString res;
    bool valide = ok;

    if (m_btnInc) m_btnInc->setVisible(m_mode == Valeur);
    if (m_mode == Valeur) {
        const bool inc = m_btnInc && m_btnInc->isChecked();
        m_lblFace->setText(inc ? QString("I%1 =").arg(a) : QString("%1 =").arg(a));
        const double actuelle = posPiece ? posPiece(m_axe) : 0.0;
        if (inc)
            res = QString::fromUtf8("Décaler l'origine %1 de %2\nPosition actuelle : %1 = %3   →   devient %1 = %4")
                      .arg(a).arg(ok ? nombre(val, 4) : QString::fromUtf8("…")).arg(nombre(actuelle, 4))
                      .arg(ok ? nombre(actuelle - val, 4) : QString::fromUtf8("…"));
        else
            res = QString::fromUtf8("Position actuelle : %1 = %2   →   devient %1 = %3")
                      .arg(a).arg(nombre(actuelle, 4)).arg(ok ? nombre(val, 4) : QString::fromUtf8("…"));
    } else if (m_mode == Tangence) {
        if (z) {
            m_lblFace->setText(QString::fromUtf8("Face Z ="));   // palpage Z− (on descend sur la face)
            const double cale = lire(m_editCale);
            res = QString::fromUtf8("Pointe outil : Z = %1 + cale %2 = %3").arg(nombre(val), nombre(cale), nombre(val + cale, 4));
        } else {
            m_lblFace->setText(QString::fromUtf8("Face %1 =").arg(a));
            // Palpage X+ : l'outil avance vers X+ et touche la face -> il est côté −,
            // son centre = face − R. Palpage X− : centre = face + R.
            const int sens = m_grpCote->checkedId();
            const double pos = val - sens * r;
            res = sens == 0 ? QString::fromUtf8("Sans rayon : %1 = %2").arg(a).arg(nombre(val, 4))
                            : QString::fromUtf8("Centre outil : %1 = %2 %3 %4 = %5")
                                  .arg(a).arg(nombre(val)).arg(sens > 0 ? QString::fromUtf8("−") : "+").arg(nombre(r)).arg(nombre(pos, 4));
        }
    } else {
        m_lblFace->setText(QString::fromUtf8("Milieu ="));
        const bool cavite = m_grpForme->checkedId() == 0;
        QStringList lignes;
        auto largeur = [&](double p1, double p2) {
            const double ecart = qAbs(p2 - p1);
            return cavite ? ecart + d : ecart - d;
        };
        const char *noms[4] = { "X1", "X2", "Y1", "Y2" };
        const bool seulY = m_grpAxes->checkedId() == 1;
        for (int k = 0; k < m_points.size(); ++k) {
            const char *n = seulY ? noms[k + 2] : noms[k];
            lignes << QString("%1 = %2").arg(n).arg(nombre(m_points[k], 4));
        }
        m_lblPoints->setText(lignes.join("    "));
        const int attendus = pointsAttendus();
        m_btnPoint->setVisible(m_points.size() < attendus);
        if (m_points.size() < attendus) m_btnPoint->setText(libellePointSuivant());
        valide = ok && m_points.size() == attendus;
        if (m_points.size() >= 2) {
            const QChar a1 = seulY ? 'Y' : 'X';
            res = QString::fromUtf8("Longueur %1 mesurée (%2) : %3").arg(a1).arg(cavite ? "écart + D" : QString::fromUtf8("écart − D"))
                      .arg(nombre(largeur(m_points[0], m_points[1])));
            if (m_points.size() == 4)
                res += QString::fromUtf8("\nLongueur Y mesurée : %1").arg(nombre(largeur(m_points[2], m_points[3])));
        } else {
            res = QString::fromUtf8("Tangente une face puis « Prendre point »");
        }
    }
    m_lblResultat->setText(res);
    m_btnValider->setEnabled(valide);
    majSoftkeys();
}

void ZoneImd::valider()
{
    bool ok = false;
    const double val = lire(m_editValeur, &ok);
    if (!ok) return;
    const QChar a = AXES[m_axe];
    if (m_mode == Valeur) {
        if (m_btnInc && m_btnInc->isChecked()) {
            // Décalage incrémental : l'origine avance de val, la cote actuelle diminue d'autant
            const double actuelle = posPiece ? posPiece(m_axe) : 0.0;
            emettreOrigine(m_axe, actuelle - val,
                                QString::fromUtf8("Origine %1 décalée de %2").arg(a).arg(nombre(val, 4)));
        } else
            emettreOrigine(m_axe, val, QString("Origine %1 = %2").arg(a).arg(nombre(val, 4)));
    } else if (m_mode == Tangence) {
        if (m_axe == 2) {
            const double cale = lire(m_editCale);
            emettreOrigine(2, val + cale, QString::fromUtf8("Tangence Z : face %1, cale %2").arg(nombre(val), nombre(cale)));
        } else {
            const int sens = m_grpCote->checkedId();
            const double r = lire(m_editRayon);
            emettreOrigine(m_axe, val - sens * r,
                                QString::fromUtf8("Palpage %1%2 : face %3, R %4").arg(a)
                                    .arg(sens > 0 ? "+" : sens < 0 ? QString::fromUtf8("−") : QString::fromUtf8(" sans rayon"))
                                    .arg(nombre(val), nombre(r)));
        }
    } else {
        if (m_points.size() != pointsAttendus() || !posPiece) return;
        const bool cavite = m_grpForme->checkedId() == 0;
        const double d = 2.0 * lire(m_editRayon);
        auto regler = [&](int axe, double p1, double p2) {
            // milieu en coordonnées pièce actuelles ; la position actuelle devient
            // val + (position actuelle − milieu)
            const double milieu = (p1 + p2) / 2.0;
            const double ecart = qAbs(p2 - p1);
            const double longueur = cavite ? ecart + d : ecart - d;
            emettreOrigine(axe, val + (posPiece(axe) - milieu),
                                QString::fromUtf8("Centrage %1 %2 : milieu = %3, longueur %4")
                                    .arg(cavite ? QString::fromUtf8("cavité") : QString::fromUtf8("îlot"))
                                    .arg(QChar(AXES[axe])).arg(nombre(val)).arg(nombre(longueur)));
        };
        const int choix = m_grpAxes->checkedId();
        if (choix == 0) regler(0, m_points[0], m_points[1]);
        else if (choix == 1) regler(1, m_points[0], m_points[1]);
        else { regler(0, m_points[0], m_points[1]); regler(1, m_points[2], m_points[3]); }
    }
    accueil();
}

// ═════════════════════════════════════════════════════════════
//  PrismeWidget
// ═════════════════════════════════════════════════════════════
PrismeWidget::PrismeWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(300, 214);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    toutEtat(Normal);
}

void PrismeWidget::toutEtat(Etat e)
{
    for (const char *d : { "X+", "X-", "Y+", "Y-", "Z-", "Z+" }) m_etat[d] = e;
    update();
}

QTransform PrismeWidget::transfo() const
{
    const double sx = width() / 420.0, sy = height() / 300.0;
    const double k = qMin(sx, sy);
    QTransform t;
    t.translate((width() - 420 * k) / 2.0, (height() - 300 * k) / 2.0);
    t.scale(k, k);
    return t;
}

void PrismeWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setTransform(transfo());
    const QPen trait(QColor("#606060"), 1.2);
    const QPen cache(QColor("#909090"), 1.0, Qt::DashLine);
    auto poly = [&](std::initializer_list<QPointF> pts, const QColor &fond, const QPen &pen) {
        p.setPen(pen); p.setBrush(fond);
        p.drawPolygon(QPolygonF(QVector<QPointF>(pts)));
    };
    struct Fleche { QString dir; QPointF a, b; QRectF btn; };
    QList<Fleche> fl;
    if (!m_interieur) {
        poly({{120,230},{280,230},{280,160},{120,160}}, QColor("#F2F2F2"), trait);
        poly({{120,160},{280,160},{330,110},{170,110}}, QColor("#E2E2E2"), trait);
        poly({{280,230},{330,180},{330,110},{280,160}}, QColor("#D2D2D2"), trait);
        p.setPen(cache);
        p.drawLine(QPointF(120,230), QPointF(170,180));
        p.drawLine(QPointF(170,180), QPointF(330,180));
        p.drawLine(QPointF(170,180), QPointF(170,110));
        fl = { { "X+", {62,170},  {140,170}, {14,157,48,26} },
               { "X-", {392,170}, {312,170}, {370,157,48,26} },
               { "Y+", {150,268}, {196,222}, {100,262,48,26} },
               { "Y-", {300,62},  {258,104}, {300,36,48,26} },
               { "Z-", {210,52},  {210,128}, {186,20,48,26} },
               { "Z+", {230,296}, {230,238}, {252,266,48,26} } };
    } else {
        poly({{40,260},{320,260},{320,200},{40,200}}, QColor("#F2F2F2"), trait);
        poly({{40,200},{320,200},{390,130},{110,130}}, QColor("#E2E2E2"), trait);
        poly({{320,260},{390,190},{390,130},{320,200}}, QColor("#D2D2D2"), trait);
        poly({{92,190},{278,190},{334,140},{148,140}}, QColor("#CFCFCF"), trait);
        p.setPen(cache); p.setBrush(Qt::NoBrush);
        p.drawPolygon(QPolygonF(QVector<QPointF>{{92,228},{278,228},{334,178},{148,178}}));
        p.setPen(trait);
        p.drawLine(QPointF(148,140), QPointF(148,178));
        fl = { { "X-", {186,175}, {112,175}, {142,162,44,26} },
               { "X+", {240,175}, {312,175}, {218,162,44,26} },
               { "Y+", {246,150}, {272,145}, {272,124,44,24} },
               { "Y-", {196,194}, {176,216}, {128,214,44,24} },
               { "Z-", {356,62},  {300,152}, {332,36,48,26} },
               { "Z+", {64,298},  {64,266},  {80,270,44,24} } };
    }
    m_boutons.clear();
    const QColor bleu("#378ADD");
    for (const Fleche &f : fl) {
        // flèche
        p.setPen(QPen(bleu, 2)); p.setBrush(bleu);
        p.drawLine(f.a, f.b);
        const QLineF l(f.b, f.a);
        const double ang = std::atan2(-l.dy(), l.dx());
        const QPointF a1 = f.b + QPointF(std::cos(ang + 0.45) * 10, -std::sin(ang + 0.45) * 10);
        const QPointF a2 = f.b + QPointF(std::cos(ang - 0.45) * 10, -std::sin(ang - 0.45) * 10);
        p.drawPolygon(QPolygonF(QVector<QPointF>{ f.b, a1, a2 }));
        // bouton
        const Etat e = m_etat.value(f.dir, Normal);
        QColor fond("#FFFFFF"), bord("#8A8A8A"), texte("#202020");
        double ep = 1.0;
        if (e == Attendu) { fond = QColor("#E6F1FB"); bord = bleu; texte = QColor("#0C447C"); ep = 2.0; }
        if (e == Fait)    { fond = QColor("#639922"); bord = QColor("#3B6D11"); texte = Qt::white; }
        if (e == Choisi)  { fond = bleu; bord = QColor("#185FA5"); texte = Qt::white; }
        if (e == Inactif) { fond = QColor("#F0F0F0"); bord = QColor("#C8C8C8"); texte = QColor("#A0A0A0"); }
        p.setPen(QPen(bord, ep)); p.setBrush(fond);
        p.drawRoundedRect(f.btn, 5, 5);
        QFont fo = font(); fo.setBold(true); fo.setPixelSize(13); p.setFont(fo);
        p.setPen(texte);
        QString t = f.dir; t.replace('-', QString::fromUtf8("−"));
        if (e == Fait) t += QString::fromUtf8(" ✓");
        p.drawText(f.btn, Qt::AlignCenter, t);
        m_boutons[f.dir] = f.btn;
    }
}

void PrismeWidget::mousePressEvent(QMouseEvent *e)
{
    const QPointF pt = transfo().inverted().map(QPointF(e->pos()));
    for (auto it = m_boutons.cbegin(); it != m_boutons.cend(); ++it)
        if (it.value().adjusted(-4, -4, 4, 4).contains(pt) && m_etat.value(it.key()) != Inactif) {
            emit clic(it.key());
            return;
        }
}

// ═════════════════════════════════════════════════════════════
//  Palpage manuel guidé
// ═════════════════════════════════════════════════════════════
void ZoneImd::construirePalpage()
{
    auto *w = new QWidget(m_pile);
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(5);

    auto *haut = new QHBoxLayout;
    auto *titre = new QLabel("Palpage manuel", w); titre->setStyleSheet(STYLE_TITRE);
    haut->addWidget(titre); haut->addStretch(1);
    m_btnExt = bouton(QString::fromUtf8("Extérieur"), w, true);
    m_btnInt = bouton(QString::fromUtf8("Intérieur"), w, true);
    m_btnExt->setFixedWidth(90); m_btnInt->setFixedWidth(90);
    auto *grpEI = new QButtonGroup(w);
    grpEI->addButton(m_btnExt, 0); grpEI->addButton(m_btnInt, 1);
    m_btnExt->setChecked(true);
    haut->addWidget(m_btnExt); haut->addWidget(m_btnInt);
    v->addLayout(haut);

    m_pilePalp = new QStackedWidget(w);
    v->addWidget(m_pilePalp, 1);

    // ── Choix : la fonction se choisit dans les softkeys (façon TNC) ──
    auto *choix = new QWidget(m_pilePalp);
    auto *vc = new QVBoxLayout(choix); vc->setContentsMargins(0, 4, 0, 0); vc->setSpacing(6);
    auto *q = new QLabel(TRF("Fonctions de palpage"), choix);
    q->setStyleSheet("QLabel{font-size:12pt;font-weight:bold;color:#202020;background:transparent;border:none;}");
    vc->addWidget(q);
    auto *aideChoix = new QLabel(TRF("Choisis la fonction dans les softkeys en bas :\n"
                                     "  ROT : angle de la pièce posée de travers (2 points sur un côté)\n"
                                     "  Coin ROT : ROT + origine X/Y sur le coin (2 points par côté)\n"
                                     "  Coin sans ROT : X/Y à l'intersection de 2 côtés quelconques (pentes), rotation non touchée\n"
                                     "  Face : origine sur une face (X, Y ou Z), avec le rayon de l'outil\n"
                                     "  Milieu X / Milieu Y : milieu entre deux faces opposées\n"
                                     "  Centre : X puis Y, centre d'une poche, d'un alésage ou d'un îlot"), choix);
    aideChoix->setStyleSheet(STYLE_TEXTE);
    aideChoix->setWordWrap(true);
    vc->addWidget(aideChoix);
    vc->addStretch(1);
    m_pilePalp->addWidget(choix);

    // ── Travail : dessin + consignes ────────────────────────
    auto *trav = new QWidget(m_pilePalp);
    auto *ht = new QHBoxLayout(trav); ht->setContentsMargins(0, 0, 0, 0); ht->setSpacing(8);
    m_prisme = new PrismeWidget(trav);
    ht->addWidget(m_prisme, 6);
    auto *vd = new QVBoxLayout; vd->setSpacing(5);
    m_lblConsigne = new QLabel(trav);
    m_lblConsigne->setWordWrap(true);
    m_lblConsigne->setStyleSheet("QLabel{background:#E6F1FB;color:#0C447C;border-radius:4px;padding:5px 8px;font-size:10pt;}");
    vd->addWidget(m_lblConsigne);
    m_lblPris = new QLabel(trav); m_lblPris->setStyleSheet(STYLE_MONO); m_lblPris->setWordWrap(true);
    vd->addWidget(m_lblPris);
    auto *hv = new QHBoxLayout;
    m_lblValP = new QLabel("Face =", trav);
    m_lblValP->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:12pt;font-weight:bold;"
                             "background:transparent;border:none;}");
    m_editValP = new QLineEdit("0", trav); m_editValP->setStyleSheet(STYLE_EDIT);
    hv->addWidget(m_lblValP); hv->addWidget(m_editValP, 1);
    vd->addLayout(hv);
    auto *hr = new QHBoxLayout;
    m_lblOutilP = new QLabel(trav); m_lblOutilP->setStyleSheet(STYLE_TEXTE); m_lblOutilP->setWordWrap(true);
    auto *lr = new QLabel("R", trav); lr->setStyleSheet(STYLE_GRIS);
    m_editRayonP = new QLineEdit(trav); m_editRayonP->setStyleSheet(STYLE_PETIT_EDIT); m_editRayonP->setFixedWidth(80);
    hr->addWidget(m_lblOutilP, 1); hr->addWidget(lr); hr->addWidget(m_editRayonP);
    vd->addLayout(hr);
    auto *hz = new QHBoxLayout;
    m_lblCaleP = new QLabel(QString::fromUtf8("Cale / papier"), trav); m_lblCaleP->setStyleSheet(STYLE_GRIS);
    m_editCaleP = new QLineEdit("0", trav); m_editCaleP->setStyleSheet(STYLE_PETIT_EDIT); m_editCaleP->setFixedWidth(80);
    hz->addWidget(m_lblCaleP, 1); hz->addWidget(m_editCaleP);
    vd->addLayout(hz);
    vd->addWidget(ligneNumero(trav, m_spinNoP, m_lblNoP));
    m_lblResultatP = new QLabel(trav); m_lblResultatP->setWordWrap(true);
    m_lblResultatP->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:10pt;font-weight:bold;"
                                  "color:#27500A;background:#EAF3DE;border-radius:4px;padding:3px 6px;}");
    vd->addWidget(m_lblResultatP);
    vd->addStretch(1);
    auto *hb = new QHBoxLayout;
    auto *bRec = bouton("Recommencer", trav);
    auto *bRet = bouton("Retour", trav);
    m_btnValiderP = bouton("Valider", trav);
    hb->addWidget(bRec); hb->addWidget(bRet); hb->addStretch(1); hb->addWidget(m_btnValiderP);
    vd->addLayout(hb);
    ht->addLayout(vd, 5);
    m_pilePalp->addWidget(trav);
    m_pilePalp->addWidget(construireRotation(m_pilePalp));   // index 2 : rotation (ROT)

    auto *bas = new QHBoxLayout;
    bas->addStretch(1);
    auto *ann = bouton("Fermer", w);
    bas->addWidget(ann);
    v->addLayout(bas);

    connect(grpEI, &QButtonGroup::idClicked, this, [this](int id){
        m_interieur = id == 1; m_pris.clear(); m_dirFace.clear(); majPalpage(); });
    connect(m_prisme, &PrismeWidget::clic, this, [this](const QString &d){ clicFleche(d); });
    for (QLineEdit *e : { m_editValP, m_editRayonP, m_editCaleP })
        connect(e, &QLineEdit::textChanged, this, [this]{ majPalpage(); });
    connect(m_editValP, &QLineEdit::returnPressed, this, [this]{ if (m_btnValiderP->isEnabled()) validerPalpage(); });
    connect(bRec, &QPushButton::clicked, this, [this]{ m_pris.clear(); m_dirFace.clear(); majPalpage(); });
    connect(bRet, &QPushButton::clicked, this, [this]{ m_pilePalp->setCurrentIndex(0); });
    connect(m_btnValiderP, &QPushButton::clicked, this, [this]{ validerPalpage(); });
    connect(ann, &QPushButton::clicked, this, [this]{ accueil(); });
    connect(m_pilePalp, &QStackedWidget::currentChanged, this, [this](int i){
        m_btnExt->setVisible(i != 2);                       // Extérieur / Intérieur : pas pour ROT
        m_btnInt->setVisible(i != 2);
        majSoftkeys();
    });
    m_pile->addWidget(w);                                   // index 3
}

void ZoneImd::choisirTache(int tache, bool coin)
{
    if (tache == TRot || tache == TCoinSansRot) {
        m_sansRot = tache == TCoinSansRot;
        m_tache = TRot; m_ptsRot.clear();
        m_coinRot = coin || m_sansRot; m_dirCoin.clear(); m_ptsCoin.clear();
        m_lblRotTitre->setText(m_sansRot ? TRF("Coin sans ROT") : m_coinRot ? TRF("Coin ROT") : TRF("Palpage rotation"));
        const int act = wcsActif ? wcsActif() : 0;
        m_spinRotNo->setValue(act >= 1 ? act : 1);
        const double d = diametreOutil ? diametreOutil() : 0.0;
        m_editRayonRot->setText(nombre(d / 2.0));
        m_lblRotOutil->setText(nomOutil ? nomOutil() : QString());
        m_lblRotMsg->clear();
        m_pilePalp->setCurrentIndex(2);
        majRotation();
        return;
    }
    m_tache = tache; m_pris.clear(); m_dirFace.clear();
    if (m_spinNoP) { const QSignalBlocker b(m_spinNoP); m_spinNoP->setValue(noActif()); }
    majNumero(m_spinNoP, m_lblNoP);
    m_editValP->setText("0");
    m_pilePalp->setCurrentIndex(1);
    majPalpage();
}

void ZoneImd::palpage()
{
    const double d = diametreOutil ? diametreOutil() : 0.0;
    m_editRayonP->setText(nombre(d / 2.0));
    m_lblOutilP->setText(nomOutil ? nomOutil() : QString());
    m_pris.clear(); m_dirFace.clear();
    m_pilePalp->setCurrentIndex(0);
    m_pile->setCurrentIndex(3);
    majPalpage();
}

QStringList ZoneImd::flechesAttendues() const
{
    auto paire = [&](const char *a, const char *b) {
        QStringList l;
        if (!m_pris.contains(a)) l << a;
        if (!m_pris.contains(b)) l << b;
        return l;
    };
    switch (m_tache) {
    case TFace:     return { "X+", "X-", "Y+", "Y-", "Z-", "Z+" };
    case TMilieuX:  return paire("X+", "X-");
    case TMilieuY:  return paire("Y+", "Y-");
    case TCentreXY: { QStringList l = paire("X+", "X-"); return l.isEmpty() ? paire("Y+", "Y-") : l; }
    }
    return {};
}

void ZoneImd::clicFleche(const QString &dir)
{
    if (!flechesAttendues().contains(dir)) return;
    if (m_tache == TFace) m_dirFace = dir;
    else if (posPiece) { m_pris[dir] = posPiece(dir[0] == 'X' ? 0 : 1); m_dirFace.clear(); }
    majPalpage();
}

// Softkey de sens (X+ … Z+) : Face = sens de la face touchée ;
// Milieu / Centre = côté à prendre, enregistré ensuite par « Mémoriser »
void ZoneImd::sensPalpage(const QString &dir)
{
    if (!flechesAttendues().contains(dir)) { majPalpage(); return; }
    m_dirFace = dir;
    majPalpage();
}

void ZoneImd::memoriserPalpage()
{
    if (m_tache == TFace || !posPiece) return;
    if (m_dirFace.isEmpty() || !flechesAttendues().contains(m_dirFace)) return;
    m_pris[m_dirFace] = posPiece(m_dirFace[0] == 'X' ? 0 : 1);
    m_dirFace.clear();
    majPalpage();
}

void ZoneImd::majPalpage()
{
    if (!m_prisme) return;
    m_prisme->setInterieur(m_interieur);
    const QStringList att = flechesAttendues();
    for (const char *d : { "X+", "X-", "Y+", "Y-", "Z-", "Z+" }) {
        PrismeWidget::Etat e = PrismeWidget::Inactif;
        if (m_pris.contains(d)) e = PrismeWidget::Fait;
        else if (m_tache == TFace) e = (m_dirFace == d) ? PrismeWidget::Choisi : PrismeWidget::Normal;
        else if (att.contains(d)) e = (m_dirFace == d) ? PrismeWidget::Choisi : PrismeWidget::Attendu;
        m_prisme->setEtat(d, e);
    }
    const double r = lire(m_editRayonP);
    const double dOutil = 2.0 * r;
    bool ok = false;
    const double val = lire(m_editValP, &ok);
    auto txt = [](QString d){ return d.replace('-', QString::fromUtf8("−")); };
    auto paroi = [&](const QString &d) {
        const bool plus = d.endsWith('+');
        if (d == "Z-") return m_interieur ? QString::fromUtf8("le fond") : QString::fromUtf8("le dessus");
        if (d == "Z+") return QString::fromUtf8("le dessous");
        const QString axe = d.left(1);
        if (m_interieur) return QString::fromUtf8("la paroi côté %1%2").arg(axe).arg(plus ? "+" : QString::fromUtf8("−"));
        return QString::fromUtf8("la face côté %1%2").arg(axe).arg(plus ? QString::fromUtf8("−") : "+");
    };

    const bool z = m_dirFace.startsWith('Z');
    const bool zPlus = m_dirFace == "Z+";
    m_lblCaleP->setVisible(m_tache == TFace && z);
    m_editCaleP->setVisible(m_tache == TFace && z);
    QString consigne, resultat, pris;
    bool valide = false;

    if (m_tache == TFace) {
        m_lblValP->setText(z ? "Face Z =" : m_dirFace.isEmpty() ? "Face =" : QString("Face %1 =").arg(m_dirFace.left(1)));
        if (m_dirFace.isEmpty()) {
            consigne = QString::fromUtf8("Tangente une face, puis choisis dans les softkeys le sens dans lequel tu es venu.");
        } else if (zPlus) {
            consigne = QString::fromUtf8("Palpage Z+ : tu es monté sous %1.").arg(paroi("Z+"));
            const double cale = lire(m_editCaleP);
            resultat = QString::fromUtf8("Outil : Z = %1 − cale %2 = %3").arg(nombre(val), nombre(cale), nombre(val - cale, 4));
            valide = ok;
        } else if (z) {
            consigne = QString::fromUtf8("Palpage Z− : tu es descendu sur %1.").arg(paroi("Z-"));
            const double cale = lire(m_editCaleP);
            resultat = QString::fromUtf8("Pointe outil : Z = %1 + cale %2 = %3").arg(nombre(val), nombre(cale), nombre(val + cale, 4));
            valide = ok;
        } else {
            const int sens = m_dirFace.endsWith('+') ? 1 : -1;
            consigne = QString::fromUtf8("Palpage %1 : tu as touché %2.").arg(txt(m_dirFace), paroi(m_dirFace));
            resultat = QString::fromUtf8("Centre outil : %1 = %2 %3 %4 = %5").arg(m_dirFace.left(1)).arg(nombre(val))
                           .arg(sens > 0 ? QString::fromUtf8("−") : "+").arg(nombre(r)).arg(nombre(val - sens * r, 4));
            valide = ok;
        }
    } else {
        m_lblValP->setText(m_tache == TCentreXY ? "Centre =" : "Milieu =");
        for (auto it = m_pris.cbegin(); it != m_pris.cend(); ++it)
            pris += QString::fromUtf8("%1 pris : %2\n").arg(txt(it.key())).arg(nombre(it.value(), 4));
        auto longueur = [&](const char *a, const char *b) {
            const double ecart = qAbs(m_pris.value(a) - m_pris.value(b));
            return m_interieur ? ecart + dOutil : ecart - dOutil;
        };
        QStringList res;
        if (m_pris.contains("X+") && m_pris.contains("X-"))
            res << QString::fromUtf8("Longueur X mesurée : %1").arg(nombre(longueur("X+", "X-")));
        if (m_pris.contains("Y+") && m_pris.contains("Y-"))
            res << QString::fromUtf8("Longueur Y mesurée : %1").arg(nombre(longueur("Y+", "Y-")));
        resultat = res.join("\n");
        if (att.isEmpty()) {
            consigne = QString::fromUtf8("Mesure terminée : tape la valeur du milieu, puis « Écrire ».");
            valide = ok;
        } else if (!m_dirFace.isEmpty() && att.contains(m_dirFace)) {
            consigne = QString::fromUtf8("Tangente %1 en %2, puis « Mémoriser ».").arg(paroi(m_dirFace), txt(m_dirFace));
        } else if (att.size() == 2) {
            consigne = QString::fromUtf8("Choisis le sens %1 ou %2 dans les softkeys (%3 ou %4).")
                           .arg(txt(att[0]), txt(att[1]), paroi(att[0]), paroi(att[1]));
        } else {
            consigne = QString::fromUtf8("Choisis le sens %1 dans les softkeys, tangente %2, puis « Mémoriser ».").arg(txt(att[0]), paroi(att[0]));
        }
    }
    m_lblConsigne->setText(consigne);
    m_lblPris->setText(pris.trimmed());
    m_lblPris->setVisible(!pris.isEmpty());
    m_lblResultatP->setText(resultat);
    m_lblResultatP->setVisible(!resultat.isEmpty());
    m_btnValiderP->setEnabled(valide);
    majNumero(m_spinNoP, m_lblNoP);
    majSoftkeys();
}

void ZoneImd::validerPalpage()
{
    bool ok = false;
    const double val = lire(m_editValP, &ok);
    if (!ok) return;
    if (m_tache == TFace) {
        if (m_dirFace.isEmpty()) return;
        if (m_dirFace == "Z-") {
            const double cale = lire(m_editCaleP);
            emettreOrigine(2, val + cale, QString::fromUtf8("Palpage Z− : face %1, cale %2").arg(nombre(val), nombre(cale)));
        } else if (m_dirFace == "Z+") {
            const double cale = lire(m_editCaleP);
            emettreOrigine(2, val - cale, QString::fromUtf8("Palpage Z+ : face %1, cale %2").arg(nombre(val), nombre(cale)));
        } else {
            const int axe = m_dirFace[0] == 'X' ? 0 : 1;
            const int sens = m_dirFace.endsWith('+') ? 1 : -1;
            const double r = lire(m_editRayonP);
            QString d = m_dirFace; d.replace('-', QString::fromUtf8("−"));
            emettreOrigine(axe, val - sens * r, QString::fromUtf8("Palpage %1 : face %2, R %3").arg(d, nombre(val), nombre(r)));
        }
    } else {
        if (!flechesAttendues().isEmpty() || !posPiece) return;
        const double dOutil = 2.0 * lire(m_editRayonP);
        auto regler = [&](int axe, const char *a, const char *b) {
            const double p1 = m_pris.value(a), p2 = m_pris.value(b);
            const double milieu = (p1 + p2) / 2.0;
            const double ecart = qAbs(p2 - p1);
            const double longueur = m_interieur ? ecart + dOutil : ecart - dOutil;
            emettreOrigine(axe, val + (posPiece(axe) - milieu),
                                QString::fromUtf8("Milieu %1 %2 = %3 · longueur %4")
                                    .arg(m_interieur ? QString::fromUtf8("intérieur") : QString::fromUtf8("extérieur"))
                                    .arg(axe == 0 ? 'X' : 'Y').arg(nombre(val)).arg(nombre(longueur)));
        };
        if (m_tache == TMilieuX || m_tache == TCentreXY) regler(0, "X+", "X-");
        if (m_tache == TMilieuY || m_tache == TCentreXY) regler(1, "Y+", "Y-");
    }
    m_pris.clear(); m_dirFace.clear();
    accueil();
}

// ═════════════════════════════════════════════════════════════
//  Palpage rotation (ROT) — façon TNC « Palpage ROT »
//  Deux points touchés sur un même côté de la pièce, dans le même sens
//  d'approche : le rayon de l'outil décale les deux points pareil, l'angle
//  du côté est donc juste sans correction. Calcul comme la macro Centroid
//  set_laser_csr.cnc : atan2, -90° si le côté est le long de Y, ramené
//  entre -90° et +90°. Résultat écrit dans la rotation (SPC / CSR) d'une
//  origine CNC12.
// ═════════════════════════════════════════════════════════════
namespace {
QString deg(double a) { return QString::number(a, 'f', 4).replace('.', ',') + QString::fromUtf8("°"); }
}

namespace {
// Sens d'approche dans le dessin (Y écran vers le bas)
QPointF flecheEcran(const QString &d)
{
    if (d == "X+") return { 1, 0 };
    if (d == "X-") return { -1, 0 };
    if (d == "Y+") return { 0, -1 };
    return { 0, 1 };
}
// Sens d'approche en coordonnées machine (Y vers le haut)
QPointF flecheMachine(const QString &d)
{
    if (d == "X+") return { 1, 0 };
    if (d == "X-") return { -1, 0 };
    if (d == "Y+") return { 0, 1 };
    return { 0, -1 };
}
QString signe(QString d) { return d.replace('-', QString::fromUtf8("−")); }
}

void RotationWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#EEF1F4"));
    const double W = width(), H = height();
    const double s = qMin(W / 380.0, H / 270.0);
    p.translate(W / 2, H / 2);
    p.scale(s, s);
    // Axes machine
    p.setPen(QPen(QColor("#8A8A8A"), 1.5));
    p.drawLine(QPointF(-170, 110), QPointF(170, 110));
    p.drawLine(QPointF(-170, 110), QPointF(-170, -120));
    p.setPen(QColor("#5A5A5A"));
    p.drawText(QPointF(160, 125), "X");
    p.drawText(QPointF(-185, -110), "Y");
    // Pièce de travers (angle mesuré, sinon 8° pour l'exemple)
    if (m_pentes) { dessinPentes(p); return; }
    const double a = m_mesure ? qBound(-25.0, m_angle, 25.0) : 8.0;
    p.save();
    p.rotate(-a);                                       // Y vers le haut : angle positif = sens trigo
    const QRectF piece(-110, -70, 220, 140);
    p.setPen(QPen(QColor("#3E6E9E"), 2));
    p.setBrush(QColor("#D5E3F2"));
    p.drawRect(piece);
    // Côté palpé et points 1 / 2
    QPointF p1, p2;
    if (m_dir == "Y+")      { p1 = { -60, 70 };  p2 = { 60, 70 }; }
    else if (m_dir == "Y-") { p1 = { -60, -70 }; p2 = { 60, -70 }; }
    else if (m_dir == "X+") { p1 = { -110, 40 }; p2 = { -110, -40 }; }
    else                    { p1 = { 110, 40 };  p2 = { 110, -40 }; }
    p.setPen(QPen(QColor("#E24B4A"), 3));
    p.drawLine(p1, p2);
    auto point = [&](const QPointF &c, const QPointF &fl, const QString &n, bool fait, bool suivant) {
        const QPointF o = c - fl * 16;                  // centre de l'outil avant la face
        p.setPen(QPen(fait ? QColor("#3B6D11") : QColor("#A32D2D"), 2));
        p.setBrush(fait ? QColor("#97C459") : (suivant ? QColor("#F7C1C1") : QColor("#FFFFFF")));
        p.drawEllipse(o, 10, 10);
        p.setPen(QPen(QColor("#185FA5"), 2));
        p.drawLine(o - fl * 34, o - fl * 14);
        p.drawLine(o - fl * 14, o - fl * 14 + QPointF(fl.y() * 5 - fl.x() * 6, -fl.x() * 5 - fl.y() * 6));
        p.drawLine(o - fl * 14, o - fl * 14 + QPointF(-fl.y() * 5 - fl.x() * 6, fl.x() * 5 - fl.y() * 6));
        p.setPen(QColor("#202020"));
        p.drawText(o + QPointF(-4, 5), n);
    };
    const QPointF fl = flecheEcran(m_dir);
    point(p1, fl, "1", m_nb >= 1, m_nb == 0);
    point(p2, fl, "2", m_nb >= 2, m_nb == 1);
    // Coin : points 3 et 4 sur le côté perpendiculaire, coin à l'intersection
    if (m_coin && !m_dirCoin.isEmpty()) {
        const QPointF f3 = flecheEcran(m_dirCoin);
        QPointF p3, p4, coin;
        if (m_dir.startsWith('Y')) {                    // côté 1 horizontal, côté 2 vertical
            const double x = m_dirCoin == "X+" ? -110 : 110;
            const double y1 = p1.y();
            p3 = { x, y1 * 0.45 };
            p4 = { x, -y1 * 0.45 };
            coin = { x, y1 };
        } else {
            const double y = m_dirCoin == "Y+" ? 70 : -70;
            const double x1 = p1.x();
            p3 = { x1 * 0.45, y };
            p4 = { -x1 * 0.45, y };
            coin = { x1, y };
        }
        p.setPen(QPen(QColor("#E24B4A"), 3));
        p.drawLine(coin, p4 + (p4 - coin) * 0.15);
        point(p3, f3, "3", m_nbCoin >= 1, m_nb >= 2 && m_nbCoin == 0);
        point(p4, f3, "4", m_nbCoin >= 2, m_nb >= 2 && m_nbCoin == 1);
        p.setPen(QPen(QColor("#A32D2D"), 2));
        p.setBrush(QColor("#E24B4A"));
        p.drawEllipse(coin, 6, 6);
    }
    p.restore();
    // Angle
    if (m_mesure) {
        p.setPen(QColor("#0C447C"));
        QFont f = p.font(); f.setBold(true); f.setPointSizeF(f.pointSizeF() + 2); p.setFont(f);
        p.drawText(QPointF(-170, -105), QString::fromUtf8("α = %1").arg(deg(m_angle)));
    }
}

// « Coin sans ROT » : deux pentes (forme en V, sommet cassé), points 1-2
// sur la 1re, 3-4 sur la 2e, prolongements en pointillé jusqu'au coin calculé
void RotationWidget::dessinPentes(QPainter &p)
{
    const QPointF C(0, -95);                            // coin calculé (intersection)
    const QPointF g(-150, 95), d(150, 95);              // bas des pentes
    auto sur = [](QPointF a, QPointF b, double t) { return a + (b - a) * t; };
    const QPointF g1 = sur(C, g, 0.22), d1 = sur(C, d, 0.22);   // sommet cassé (chanfrein)
    QPolygonF piece{ g, g1, d1, d, QPointF(150, 120), QPointF(-150, 120) };
    p.setPen(QPen(QColor("#3E6E9E"), 2));
    p.setBrush(QColor("#D5E3F2"));
    p.drawPolygon(piece);
    p.setPen(QPen(QColor("#E24B4A"), 3));
    p.drawLine(g1, sur(C, g, 0.95));
    p.drawLine(d1, sur(C, d, 0.95));
    p.setPen(QPen(QColor("#606060"), 1.5, Qt::DashLine));
    p.drawLine(C, g1);
    p.drawLine(C, d1);
    auto point = [&](const QPointF &c, const QPointF &n, const QString &t, bool fait, bool suivant) {
        const QPointF o = c + n * 16;                   // centre de l'outil devant la pente
        p.setPen(QPen(fait ? QColor("#3B6D11") : QColor("#A32D2D"), 2));
        p.setBrush(fait ? QColor("#97C459") : (suivant ? QColor("#F7C1C1") : QColor("#FFFFFF")));
        p.drawEllipse(o, 10, 10);
        p.setPen(QColor("#202020"));
        p.drawText(o + QPointF(-4, 5), t);
    };
    auto normale = [](QPointF a, QPointF b) {           // vers l'extérieur (au-dessus de la pente)
        const QPointF u = (b - a) / std::hypot(b.x() - a.x(), b.y() - a.y());
        QPointF n(-u.y(), u.x());
        if (n.y() > 0) n = -n;
        return n;
    };
    const QPointF ng = normale(C, g), nd = normale(C, d);
    point(sur(C, g, 0.45), ng, "1", m_nb >= 1, m_nb == 0);
    point(sur(C, g, 0.80), ng, "2", m_nb >= 2, m_nb == 1);
    point(sur(C, d, 0.45), nd, "3", m_nbCoin >= 1, m_nb >= 2 && m_nbCoin == 0);
    point(sur(C, d, 0.80), nd, "4", m_nbCoin >= 2, m_nb >= 2 && m_nbCoin == 1);
    p.setPen(QPen(QColor("#A32D2D"), 2));
    p.setBrush(QColor("#E24B4A"));
    p.drawEllipse(C, 6, 6);
    p.setPen(QColor("#0C447C"));
    p.drawText(C + QPointF(12, 4), QString::fromUtf8("coin X / Y"));
}

QWidget *ZoneImd::construireRotation(QWidget *parent)
{
    auto *w = new QWidget(parent);
    auto *ht = new QHBoxLayout(w); ht->setContentsMargins(0, 0, 0, 0); ht->setSpacing(8);
    m_rotDessin = new RotationWidget(w);
    ht->addWidget(m_rotDessin, 6);
    auto *vd = new QVBoxLayout; vd->setSpacing(5);

    m_lblRotTitre = new QLabel(TRF("Palpage rotation"), w); m_lblRotTitre->setStyleSheet(STYLE_TITRE);
    vd->addWidget(m_lblRotTitre);
    const QString mono = "QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:10pt;color:#202020;"
                         "background:#FFFFFF;border:1px solid #B0B0B0;border-radius:4px;padding:3px 6px;}";

    m_lblRotConsigne = new QLabel(w);
    m_lblRotConsigne->setWordWrap(true);
    m_lblRotConsigne->setStyleSheet("QLabel{background:#E6F1FB;color:#0C447C;border-radius:4px;padding:5px 8px;font-size:10pt;}");
    vd->addWidget(m_lblRotConsigne);
    m_lblRotPts = new QLabel(w); m_lblRotPts->setStyleSheet(mono);
    vd->addWidget(m_lblRotPts);
    m_lblRotAngle = new QLabel(w);
    m_lblRotAngle->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:13pt;font-weight:bold;"
                                 "color:#27500A;background:#EAF3DE;border-radius:4px;padding:4px 8px;}");
    vd->addWidget(m_lblRotAngle);
    m_lblRotCoin = new QLabel(w);
    m_lblRotCoin->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:11pt;font-weight:bold;"
                                "color:#27500A;background:#EAF3DE;border-radius:4px;padding:4px 8px;}");
    vd->addWidget(m_lblRotCoin);

    // Rayon du palpeur (seulement pour le coin : l'angle n'en dépend pas)
    m_ligneRayonRot = new QWidget(w);
    auto *hr = new QHBoxLayout(m_ligneRayonRot); hr->setContentsMargins(0, 0, 0, 0);
    m_lblRotOutil = new QLabel(m_ligneRayonRot); m_lblRotOutil->setStyleSheet(STYLE_TEXTE); m_lblRotOutil->setWordWrap(true);
    auto *lr = new QLabel(TRF("R palpeur"), m_ligneRayonRot); lr->setStyleSheet(STYLE_GRIS);
    m_editRayonRot = new QLineEdit("0", m_ligneRayonRot); m_editRayonRot->setStyleSheet(STYLE_PETIT_EDIT); m_editRayonRot->setFixedWidth(80);
    hr->addWidget(m_lblRotOutil, 1); hr->addWidget(lr); hr->addWidget(m_editRayonRot);
    vd->addWidget(m_ligneRayonRot);
    connect(m_editRayonRot, &QLineEdit::textChanged, this, [this]{ majRotation(); });

    auto *ho = new QHBoxLayout;
    auto *lo = new QLabel(TRF("Numéro dans tableau ?"), w); lo->setStyleSheet(STYLE_GRIS);
    m_spinRotNo = new QSpinBox(w); m_spinRotNo->setRange(1, 18); m_spinRotNo->setFixedWidth(70);
    m_lblRotOrig = new QLabel(w); m_lblRotOrig->setStyleSheet(mono);
    ho->addWidget(lo); ho->addWidget(m_spinRotNo); ho->addWidget(m_lblRotOrig, 1);
    vd->addLayout(ho);
    connect(m_spinRotNo, qOverload<int>(&QSpinBox::valueChanged), this, [this]{ majRotation(); });

    m_lblRotMsg = new QLabel(w); m_lblRotMsg->setWordWrap(true); m_lblRotMsg->setStyleSheet(mono);
    vd->addWidget(m_lblRotMsg);
    vd->addStretch(1);
    ht->addLayout(vd, 5);
    return w;
}

double ZoneImd::angleRot(bool *ok) const
{
    if (ok) *ok = false;
    if (m_ptsRot.size() < 2) return 0.0;
    const double dx = m_ptsRot[1].x() - m_ptsRot[0].x();
    const double dy = m_ptsRot[1].y() - m_ptsRot[0].y();
    if (std::hypot(dx, dy) < 5.0) return 0.0;           // points trop proches : angle pas fiable
    double a = qRadiansToDegrees(std::atan2(dy, dx));
    if (m_dirRot.startsWith('X')) a -= 90.0;           // côté le long de Y
    while (a > 90.0)   a -= 180.0;
    while (a <= -90.0) a += 180.0;
    if (ok) *ok = true;
    return a;
}

// Coin = intersection du côté 1 (P1, P2) et du côté perpendiculaire qui
// passe par P3. Chaque droite est décalée du rayon du palpeur vers la
// pièce (sens d'approche), pour passer par les points de contact.
QPointF ZoneImd::coinRot(bool *ok) const
{
    // Coin = intersection des deux faces : chaque côté est la droite des
    // centres outil (2 points), décalée du rayon vers la face touchée
    // (sens d'approche). Marche pour un coin d'équerre ou deux pentes.
    if (ok) *ok = false;
    if (!m_coinRot || m_ptsRot.size() < 2 || m_ptsCoin.size() < 2 || m_dirCoin.isEmpty()) return {};
    const double r = lire(m_editRayonRot);
    auto face = [r](QPointF A, QPointF B, const QString &dir, QPointF &P, QPointF &u) {
        const double L = std::hypot(B.x() - A.x(), B.y() - A.y());
        if (L < 5.0) return false;                            // points trop proches
        u = QPointF((B.x() - A.x()) / L, (B.y() - A.y()) / L);
        QPointF n(-u.y(), u.x());
        const QPointF d = flecheMachine(dir);
        if (n.x() * d.x() + n.y() * d.y() < 0) n = -n;        // vers la face touchée
        P = A + n * r;
        return true;
    };
    QPointF P1, u1, P2, u2;
    if (!face(m_ptsRot[0], m_ptsRot[1], m_dirRot, P1, u1)) return {};
    if (!face(m_ptsCoin[0], m_ptsCoin[1], m_dirCoin, P2, u2)) return {};
    const double den = u1.x() * u2.y() - u1.y() * u2.x();    // sinus de l'angle entre les côtés
    if (std::fabs(den) < std::sin(qDegreesToRadians(5.0))) return {};   // presque parallèles
    const QPointF w = P2 - P1;
    const double t = (w.x() * u2.y() - w.y() * u2.x()) / den;
    if (ok) *ok = true;
    return P1 + u1 * t;
}

double ZoneImd::angleCotes(bool *ok) const
{
    // Angle du coin, entre les deux côtés pris depuis le coin vers leurs points
    if (ok) *ok = false;
    bool okC = false;
    const QPointF c = coinRot(&okC);
    if (!okC) return 0.0;
    const QPointF v1 = (m_ptsRot[0] + m_ptsRot[1]) / 2.0 - c;
    const QPointF v2 = (m_ptsCoin[0] + m_ptsCoin[1]) / 2.0 - c;
    const double n1 = std::hypot(v1.x(), v1.y()), n2 = std::hypot(v2.x(), v2.y());
    if (n1 < 1e-6 || n2 < 1e-6) return 0.0;
    const double cs = qBound(-1.0, (v1.x() * v2.x() + v1.y() * v2.y()) / (n1 * n2), 1.0);
    if (ok) *ok = true;
    return qRadiansToDegrees(std::acos(cs));
}

void ZoneImd::sensRot(const QString &dir)
{
    if (m_ptsRot.size() < 2) {                               // points 1 et 2 : 1er côté
        if (m_dirRot != dir) { m_dirRot = dir; m_ptsRot.clear(); m_lblRotMsg->clear(); }
    } else if (m_coinRot && (m_sansRot || dir[0] != m_dirRot[0])) {   // points 3 et 4 : 2e côté
        if (m_dirCoin != dir) { m_dirCoin = dir; m_ptsCoin.clear(); m_lblRotMsg->clear(); }
    }
    majRotation();
}

void ZoneImd::memoriserRot()
{
    if (!posMachine) return;
    const QPointF pos(posMachine(0), posMachine(1));
    if (m_ptsRot.size() < 2) {
        m_ptsRot.append(pos);
    } else if (m_coinRot && !m_dirCoin.isEmpty() && m_ptsCoin.size() < 2) {
        m_ptsCoin.append(pos);
    } else {
        return;
    }
    m_lblRotMsg->clear();
    majRotation();
}

void ZoneImd::majRotation()
{
    if (!m_rotDessin) return;
    bool ok = false;
    const double a = angleRot(&ok);
    bool okCoin = false;
    const QPointF coin = coinRot(&okCoin);
    m_rotDessin->setEtat(m_dirRot, m_ptsRot.size(), a, ok);
    m_rotDessin->setCoin(m_coinRot, m_dirCoin, m_ptsCoin.size(), m_sansRot);

    const QString d = signe(m_dirRot);
    const QString cote = m_sansRot ? TRF("la 1re pente")
                       : m_dirRot.startsWith('X') ? TRF("un côté le long de Y") : TRF("un côté le long de X");
    bool okAng = false;
    const double angC = angleCotes(&okAng);
    QString c;
    if (m_ptsRot.isEmpty())
        c = TRF("Point 1 : choisis le sens dans les softkeys (%1), viens tangenter %2, puis « Mémoriser ».").arg(d, cote);
    else if (m_ptsRot.size() == 1)
        c = TRF("Point 2 : sur le même côté, le plus loin possible du point 1, toujours en %1, puis « Mémoriser ».").arg(d);
    else if (!ok)
        c = TRF("Points trop proches (moins de 5 mm) : recommence en les écartant.");
    else if (m_coinRot && m_dirCoin.isEmpty())
        c = m_sansRot ? TRF("Point 3 : choisis le sens (X+ X− Y+ Y−) pour palper la 2e pente.")
          : m_dirRot.startsWith('Y') ? TRF("Point 3 (coin) : choisis X+ ou X− selon le côté à palper.")
                                     : TRF("Point 3 (coin) : choisis Y+ ou Y− selon le côté à palper.");
    else if (m_coinRot && m_ptsCoin.isEmpty())
        c = TRF("Point 3 : viens tangenter l'autre côté en %1, puis « Mémoriser ».").arg(signe(m_dirCoin));
    else if (m_coinRot && m_ptsCoin.size() == 1)
        c = TRF("Point 4 : sur ce même côté, le plus loin possible du point 3, toujours en %1, puis « Mémoriser ».").arg(signe(m_dirCoin));
    else if (m_coinRot && !okCoin)
        c = TRF("Coin impossible : points 3–4 trop proches ou côtés presque parallèles. « Recommencer ».");
    else if (m_sansRot)
        c = TRF("Coin mesuré : « Écrire origine actuelle » ou « Écrire dans » le n° choisi (X + Y, la rotation n'est pas touchée).");
    else if (m_coinRot)
        c = TRF("Angle et coin mesurés : « Écrire origine actuelle » ou « Écrire dans » le n° choisi (angle + X + Y).");
    else
        c = TRF("Angle mesuré : « Écrire origine actuelle » ou « Écrire dans » le n° choisi.");
    m_lblRotConsigne->setText(c);

    QStringList pts;
    for (int i = 0; i < m_ptsRot.size(); ++i)
        pts << QString("P%1  X %2  Y %3").arg(i + 1).arg(nombre(m_ptsRot[i].x(), 3), 10).arg(nombre(m_ptsRot[i].y(), 3), 10);
    for (int i = 0; i < m_ptsCoin.size(); ++i)
        pts << QString("P%1  X %2  Y %3").arg(i + 3).arg(nombre(m_ptsCoin[i].x(), 3), 10).arg(nombre(m_ptsCoin[i].y(), 3), 10);
    if (m_ptsRot.size() == 2)
        pts << TRF("Écart P1–P2 : %1").arg(nombre(std::hypot(m_ptsRot[1].x() - m_ptsRot[0].x(),
                                                              m_ptsRot[1].y() - m_ptsRot[0].y()), 3));
    m_lblRotPts->setText(pts.join("\n"));
    m_lblRotPts->setVisible(!pts.isEmpty());
    if (m_sansRot)
        m_lblRotAngle->setText(okAng ? TRF("Angle entre les côtés : %1").arg(deg(angC)) : TRF("Angle entre les côtés : —"));
    else {
        QString t = ok ? TRF("Angle de rotation basique : %1").arg(deg(a)) : TRF("Angle de rotation basique : —");
        if (m_coinRot && okAng) t += TRF("\nÉquerrage du coin : %1").arg(deg(angC));
        m_lblRotAngle->setText(t);
    }
    m_lblRotCoin->setVisible(m_coinRot);
    m_lblRotCoin->setText(okCoin ? TRF("Coin (machine) : X %1  Y %2").arg(nombre(coin.x(), 3), nombre(coin.y(), 3))
                                 : TRF("Coin (machine) : —"));
    m_ligneRayonRot->setVisible(m_coinRot);
    const int no = m_spinRotNo->value();
    QString lib = libelleOrigine ? libelleOrigine(no) : QString();
    if (origineVerrouillee && origineVerrouillee(no)) lib += TRF("  (verrouillée)");
    if (wcsActif && wcsActif() == no) lib += TRF("  · active");
    m_lblRotOrig->setText(lib);
    m_lblRotMsg->setVisible(!m_lblRotMsg->text().isEmpty());
    majSoftkeys();
}

void ZoneImd::ecrireRotCible(int no)
{
    bool ok = false;
    const double a = angleRot(&ok);
    if (!ok) return;
    bool okCoin = false;
    coinRot(&okCoin);
    if (m_sansRot && !okCoin) return;
    ecrireRot(a, m_coinRot && okCoin, no);
}

void ZoneImd::ecrireRot(double angle, bool avecCoin, int no)
{
    if (no < 1 || no > 18) {
        m_lblRotMsg->setText(TRF("⚠  Origine active inconnue (CNC12 non connecté ?)"));
        majRotation();
        return;
    }
    if (origineVerrouillee && origineVerrouillee(no)) {
        m_lblRotMsg->setText(TRF("⚠  Origine %1 verrouillée (Gestion pt origine)").arg(no));
        majRotation();
        return;
    }
    int rc = -1;
    QPointF coin;
    if (avecCoin && m_sansRot) {                      // Coin sans ROT : X / Y seulement
        bool ok = false;
        coin = coinRot(&ok);
        if (!ok || !ecrireCoin) return;
        rc = ecrireCoin(no, coin.x(), coin.y());
    } else if (avecCoin) {
        bool ok = false;
        coin = coinRot(&ok);
        if (!ok || !ecrireRotationCoin) return;
        rc = ecrireRotationCoin(no, angle, coin.x(), coin.y());
    } else {
        if (!ecrireRotation) return;
        rc = ecrireRotation(no, angle);
    }
    QString msg;
    const QString lib = libelleOrigine ? libelleOrigine(no) : QString::number(no);
    if (rc == 0) {
        if (avecCoin && m_sansRot) {
            msg = TRF("✓  Coin X %1 Y %2 écrit dans l'origine %3 (rotation non modifiée)")
                      .arg(nombre(coin.x(), 3), nombre(coin.y(), 3), lib);
            ajouterHistorique(TRF("Palpage coin sans ROT origine %1 : X %2, Y %3")
                                  .arg(no).arg(nombre(coin.x(), 3), nombre(coin.y(), 3)));
        } else if (avecCoin) {
            msg = TRF("✓  Rotation %1 + coin X %2 Y %3 écrits dans l'origine %4")
                      .arg(deg(angle), nombre(coin.x(), 3), nombre(coin.y(), 3), lib);
            ajouterHistorique(TRF("Palpage coin origine %1 : %2, X %3, Y %4")
                                  .arg(no).arg(deg(angle), nombre(coin.x(), 3), nombre(coin.y(), 3)));
        } else {
            msg = TRF("✓  Rotation %1 écrite dans l'origine %2").arg(deg(angle)).arg(lib);
            ajouterHistorique(TRF("Rotation de base origine %1 = %2").arg(no).arg(deg(angle)));
        }
        if (!m_sansRot && wcsActif && wcsActif() == no && qAbs(angle) > 1e-9)
            msg += TRF("\nOrigine active : la rotation s'applique tout de suite (programmes et DRO).");
    } else if (rc == 7) msg = TRF("⚠  CNC12 refuse : programme ou IMD en cours");
    else if (rc == -1)  msg = TRF("⚠  CNC12 n'est pas connecté");
    else if (rc == -99) msg = TRF("⚠  CNC12 n'a pas exécuté l'écriture : revenez à l'écran principal de CNC12 (pas dans un menu) et recommencez");
    else msg = TRF("⚠  refus de CNC12 (code %1)").arg(rc);
    m_lblRotMsg->setText(msg);
    majRotation();
}

// ═════════════════════════════════════════════════════════════
//  Softkeys du palpage, avec icônes (façon TNC)
//   Barre 0 : ROT | Coin ROT | Coin sans ROT | Face | Milieu X | Milieu Y | Centre | … | Fin
//   Barre 1 : X+ | X− | Y+ | Y− | Mémoriser | Recommencer | Initial. ROT | Écrire act. | Écrire dans | Retour
//   Barre 2 : (Face, Milieu, Centre : les flèches sont sur le dessin) … | Retour
// ═════════════════════════════════════════════════════════════
namespace {
QIcon iconePalpage(const QString &t)
{
    QPixmap px(56, 56);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor noir("#303030"), rouge("#E24B4A"), bleu("#185FA5"), vert("#3B6D11"), ambre("#854F0B");
    auto fleche = [&](QPointF a, QPointF b, const QColor &c, double l = 2.2) {
        p.setPen(QPen(c, l, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b);
        const QPointF d = (b - a) / std::hypot(b.x() - a.x(), b.y() - a.y());
        const QPointF n(-d.y(), d.x());
        p.drawLine(b, b - d * 7 + n * 5);
        p.drawLine(b, b - d * 7 - n * 5);
    };
    if (t == "ROT") {
        p.save(); p.translate(28, 28); p.rotate(-12);
        p.setPen(QPen(vert, 2)); p.setBrush(QColor("#C0DD97")); p.drawRect(QRectF(-17, -11, 34, 22));
        p.restore();
        p.setPen(QPen(QColor("#EF9F27"), 2)); p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(-4, 22, 40, 40), 0, 14 * 16);
        p.setPen(QPen(noir, 1.5)); p.drawLine(QPointF(8, 46), QPointF(52, 46));
    } else if (t == "COIN") {                                  // coin ROT : équerre machine en pointillé,
        p.setPen(QPen(noir, 1.4, Qt::DashLine));                // pièce de travers en trait fort
        p.drawLine(QPointF(10, 8), QPointF(10, 46)); p.drawLine(QPointF(10, 46), QPointF(50, 46));
        const QPointF c(10, 46), a1(22, 6), a2(50, 34);         // côtés à ~18° (équerre tournée)
        p.setPen(QPen(noir, 2.8)); p.drawLine(c, a1); p.drawLine(c, a2);
        p.setPen(Qt::NoPen); p.setBrush(rouge);
        for (double k : { 0.45, 0.8 }) { p.drawEllipse(c + (a1 - c) * k, 3, 3); p.drawEllipse(c + (a2 - c) * k, 3, 3); }
        p.setPen(QPen(bleu, 1.6)); p.setBrush(Qt::NoBrush); p.drawEllipse(c, 4.5, 4.5);
    } else if (t == "COINP") {                                 // coin sans ROT : deux pentes, coin prolongé
        const QPointF c(28, 8), g(6, 50), d(50, 50);
        const QPointF g1 = c + (g - c) * 0.3, d1 = c + (d - c) * 0.3;
        p.setPen(QPen(noir, 1.4, Qt::DashLine)); p.drawLine(c, g1); p.drawLine(c, d1);
        p.setPen(QPen(noir, 2.8)); p.drawLine(g1, g); p.drawLine(d1, d); p.drawLine(g1, d1);
        p.setPen(Qt::NoPen); p.setBrush(rouge);
        for (double k : { 0.5, 0.82 }) { p.drawEllipse(c + (g - c) * k, 3, 3); p.drawEllipse(c + (d - c) * k, 3, 3); }
        p.setPen(QPen(bleu, 1.6)); p.setBrush(Qt::NoBrush); p.drawEllipse(c, 4.5, 4.5);
    } else if (t == "FACE") {
        p.setPen(QPen(noir, 3)); p.drawLine(QPointF(38, 8), QPointF(38, 48));
        fleche(QPointF(8, 28), QPointF(32, 28), bleu);
    } else if (t == "MILX" || t == "MILY") {
        p.save();
        if (t == "MILY") { p.translate(28, 28); p.rotate(90); p.translate(-28, -28); }
        p.setPen(QPen(noir, 3)); p.drawLine(QPointF(8, 10), QPointF(8, 46)); p.drawLine(QPointF(48, 10), QPointF(48, 46));
        p.setPen(QPen(rouge, 1.6, Qt::DashLine)); p.drawLine(QPointF(28, 8), QPointF(28, 48));
        fleche(QPointF(24, 28), QPointF(12, 28), bleu, 1.6); fleche(QPointF(32, 28), QPointF(44, 28), bleu, 1.6);
        p.restore();
    } else if (t == "CENTRE") {
        p.setPen(QPen(noir, 2.5)); p.setBrush(Qt::NoBrush); p.drawEllipse(QPointF(28, 28), 20, 20);
        p.setPen(QPen(rouge, 2)); p.drawLine(QPointF(22, 28), QPointF(34, 28)); p.drawLine(QPointF(28, 22), QPointF(28, 34));
    } else if (t == "Z-" || t == "Z+") {                       // Z : face horizontale + flèche verticale
        const bool bas = t == "Z-";
        const double yf = bas ? 46 : 10;
        p.setPen(QPen(noir, 3.5)); p.drawLine(QPointF(12, yf), QPointF(44, yf));
        fleche(QPointF(28, bas ? 8 : 48), QPointF(28, bas ? 38 : 18), bleu, 2.6);
    } else if (t.startsWith('X') || t.startsWith('Y')) {        // sens de palpage : face + flèche
        const QPointF f = flecheEcran(t);
        const QPointF c(28, 28);
        const QPointF face = c + f * 18;
        const QPointF n(-f.y(), f.x());
        p.setPen(QPen(noir, 3.5)); p.drawLine(face + n * 16, face - n * 16);
        fleche(c - f * 18, c + f * 10, bleu, 2.6);
    } else if (t == "MEMO") {                                   // croix : 4 flèches vers un rond
        const QPointF c(28, 28);
        p.setPen(QPen(ambre, 2.2)); p.setBrush(Qt::NoBrush); p.drawEllipse(c, 6, 6);
        for (QPointF f : { QPointF(1, 0), QPointF(-1, 0), QPointF(0, 1), QPointF(0, -1) })
            fleche(c + f * 25, c + f * 10, ambre, 2.2);
    } else if (t == "ECRIRE") {
        p.setPen(QPen(vert, 2)); p.setBrush(Qt::NoBrush); p.drawRect(QRectF(8, 12, 40, 32));
        p.setPen(QPen(vert, 1.2));
        p.drawLine(QPointF(8, 23), QPointF(48, 23)); p.drawLine(QPointF(8, 33), QPointF(48, 33)); p.drawLine(QPointF(20, 12), QPointF(20, 44));
    } else if (t == "INIT") {
        p.setPen(QPen(noir, 2)); p.drawLine(QPointF(8, 44), QPointF(50, 44)); p.drawLine(QPointF(8, 44), QPointF(46, 24));
        p.setPen(QPen(QColor("#EF9F27"), 2)); p.drawArc(QRectF(-12, 24, 40, 40), 0, 27 * 16);
        p.setPen(QPen(rouge, 2.5)); p.drawLine(QPointF(36, 8), QPointF(50, 22)); p.drawLine(QPointF(50, 8), QPointF(36, 22));
    } else if (t == "REC") {
        p.setPen(QPen(noir, 2.5)); p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(12, 12, 32, 32), 60 * 16, 290 * 16);
        fleche(QPointF(44, 16), QPointF(44, 26), noir, 2.5);
    } else if (t == "RET") {
        fleche(QPointF(46, 28), QPointF(12, 28), noir, 2.8);
    } else if (t == "FIN") {
        p.setPen(QPen(noir, 2.5)); p.drawRect(QRectF(12, 12, 32, 32));
        p.drawLine(QPointF(20, 20), QPointF(36, 36)); p.drawLine(QPointF(36, 20), QPointF(20, 36));
    }
    p.end();
    return QIcon(px);
}
}

void ZoneImd::construireSoftkeys()
{
    m_skPalp = new QStackedWidget;
    const QString style =
        "QToolButton{background:#EBEBEB;color:#000000;border:1px solid #808080;border-radius:4px;font-size:8pt;font-weight:bold;}"
        "QToolButton:hover{background:#DBDBDB;}"
        "QToolButton:checked{background:#C0DD97;border:2px solid #3B6D11;}"
        "QToolButton:disabled{color:#A0A0A0;background:#E4E4E4;border-color:#C0C0C0;}";
    auto barre = [&]() {
        auto *w = new QWidget;
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(4, 0, 4, 0);
        h->setSpacing(2);
        m_skPalp->addWidget(w);
        return h;
    };
    auto sk = [&](QHBoxLayout *h, const QString &icone, const QString &texte, std::function<void()> fn,
                  bool coche = false) {
        auto *b = new QToolButton;
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        b->setFocusPolicy(Qt::NoFocus);
        b->setStyleSheet(style);
        b->setCheckable(coche);
        if (!icone.isEmpty()) {
            b->setIcon(iconePalpage(icone));
            b->setIconSize(QSize(44, 44));
            b->setToolButtonStyle(texte.isEmpty() ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextUnderIcon);
        } else {
            b->setToolButtonStyle(Qt::ToolButtonTextOnly);
        }
        b->setText(texte);
        if (fn) connect(b, &QToolButton::clicked, this, fn);
        else b->setEnabled(false);
        h->addWidget(b, 1);
        return b;
    };
    // Barre 0 : fonctions
    QHBoxLayout *h0 = barre();
    sk(h0, "ROT", TRF("ROT"), [this]{ choisirTache(TRot, false); });
    sk(h0, "COIN", TRF("Coin ROT"), [this]{ choisirTache(TRot, true); });
    sk(h0, "COINP", TRF("Coin sans ROT"), [this]{ choisirTache(TCoinSansRot, true); });
    sk(h0, "FACE", TRF("Face"), [this]{ choisirTache(TFace, false); });
    sk(h0, "MILX", TRF("Milieu X"), [this]{ choisirTache(TMilieuX, false); });
    sk(h0, "MILY", TRF("Milieu Y"), [this]{ choisirTache(TMilieuY, false); });
    sk(h0, "CENTRE", TRF("Centre"), [this]{ choisirTache(TCentreXY, false); });
    sk(h0, QString(), QString(), nullptr);
    sk(h0, QString(), QString(), nullptr);
    sk(h0, "FIN", TRF("Fin"), [this]{ accueil(); });
    // Barre 1 : ROT (+ coin)
    QHBoxLayout *h1 = barre();
    for (const char *d : { "X+", "X-", "Y+", "Y-" }) {
        const QString dir = d;
        m_skDir[dir] = sk(h1, dir, signe(dir), [this, dir]{ sensRot(dir); }, true);
    }
    m_skMemo = sk(h1, "MEMO", TRF("Mémoriser"), [this]{ memoriserRot(); });
    sk(h1, "REC", TRF("Recommencer"), [this]{
        m_ptsRot.clear(); m_dirCoin.clear(); m_ptsCoin.clear(); m_lblRotMsg->clear(); majRotation(); });
    sk(h1, "INIT", TRF("Initial. ROT"), [this]{ ecrireRot(0.0, false, m_spinRotNo->value()); });
    m_skEcrAct[0] = sk(h1, "ECRIRE", TRF("Écrire origine\nactuelle"), [this]{ ecrireRotCible(wcsActif ? wcsActif() : 0); });
    m_skEcrNo[0]  = sk(h1, "ECRIRE", TRF("Écrire dans"), [this]{ ecrireRotCible(m_spinRotNo->value()); });
    sk(h1, "RET", TRF("Retour"), [this]{ m_pilePalp->setCurrentIndex(0); });
    // Barre 2 : Face / Milieu / Centre
    QHBoxLayout *h2 = barre();
    for (const char *d : { "X+", "X-", "Y+", "Y-", "Z-", "Z+" }) {
        const QString dir = d;
        m_skDirP[dir] = sk(h2, dir, signe(dir), [this, dir]{ sensPalpage(dir); }, true);
    }
    m_skMemoP = sk(h2, "MEMO", TRF("Mémoriser"), [this]{ memoriserPalpage(); });
    m_skEcrAct[1] = sk(h2, "ECRIRE", TRF("Écrire origine\nactuelle"), [this]{ ecrirePalpage(0); });
    m_skEcrNo[1]  = sk(h2, "ECRIRE", TRF("Écrire dans"), [this]{ ecrirePalpage(m_spinNoP->value()); });
    sk(h2, "RET", TRF("Retour"), [this]{ m_pris.clear(); m_dirFace.clear(); m_pilePalp->setCurrentIndex(0); });
    // Barre 3 : Origine (clic sur X / Y / Z du DRO)
    QHBoxLayout *h3 = barre();
    m_skEcrAct[2] = sk(h3, "ECRIRE", TRF("Écrire origine\nactuelle"), [this]{ ecrireOrigineDro(0); });
    m_skEcrNo[2]  = sk(h3, "ECRIRE", TRF("Écrire dans"), [this]{ ecrireOrigineDro(m_spinNoO->value()); });
    for (int k = 0; k < 7; ++k) sk(h3, QString(), QString(), nullptr);
    sk(h3, "RET", TRF("Annuler"), [this]{ accueil(); });
    // Barre 4 : Broche (S ? puis sens)
    QHBoxLayout *h4 = barre();
    m_skBroche[0] = sk(h4, QString(), TRF("M3\ndroite"), [this]{ if (m_etapeBroche == 1) validerBroche(3); });
    m_skBroche[1] = sk(h4, QString(), TRF("M4\ngauche"), [this]{ if (m_etapeBroche == 1) validerBroche(4); });
    m_skBroche[2] = sk(h4, QString(), TRF("M5\narrêt"),  [this]{ validerBroche(5); });
    for (int k = 0; k < 3; ++k) sk(h4, QString(), QString(), nullptr);
    m_skBroche[3] = sk(h4, QString(), TRF("◄\nprécédent"), [this]{ if (m_etapeBroche == 1) etapeBroche(0); });
    m_skBroche[4] = sk(h4, QString(), TRF("►\nsuivant"),   [this]{
        if (m_etapeBroche == 0) etapeBroche(1); else validerBroche(0); });
    m_skBroche[5] = sk(h4, QString(), TRF("Ignorer\n(NO ENT)"), [this]{
        if (m_etapeBroche == 0) { m_editSaisie->clear(); etapeBroche(1); } else validerBroche(0); });
    sk(h4, "RET", TRF("Annuler"), [this]{ accueil(); });
}

void ZoneImd::majSoftkeys()
{
    if (!m_skPalp || !m_pilePalp) return;
    auto code = [this](int no) {
        const QString l = libelleOrigine ? libelleOrigine(no) : QString();
        return l.isEmpty() ? QString::number(no) : l.section(QString::fromUtf8(" · "), 0, 0);
    };
    auto libNo = [&](QToolButton *b, QSpinBox *sp) {
        if (b && sp) b->setText(TRF("Écrire dans\n%1").arg(code(sp->value())));
    };
    libNo(m_skEcrNo[0], m_spinRotNo);
    libNo(m_skEcrNo[1], m_spinNoP);
    libNo(m_skEcrNo[2], m_spinNoO);
    if (m_pile && m_pile->currentIndex() == 1) {               // commande Broche
        m_skPalp->setCurrentIndex(4);
        const bool sens = (m_etapeBroche == 1);
        if (m_skBroche[0]) {
            m_skBroche[0]->setEnabled(sens);
            m_skBroche[1]->setEnabled(sens);
            m_skBroche[3]->setEnabled(sens);
        }
        return;
    }
    if (m_pile && m_pile->currentIndex() == 2) {               // page Origine (clic DRO)
        m_skPalp->setCurrentIndex(3);
        const bool ok = m_btnValider && m_btnValider->isEnabled();
        m_skEcrAct[2]->setEnabled(ok);
        m_skEcrNo[2]->setEnabled(ok);
        return;
    }
    const int page = m_pilePalp->currentIndex();
    m_skPalp->setCurrentIndex(page == 2 ? 1 : page == 1 ? 2 : 0);
    if (page == 1) {                                           // Face / Milieu / Centre
        const QStringList att = flechesAttendues();
        for (auto it = m_skDirP.cbegin(); it != m_skDirP.cend(); ++it) {
            const QString d = it.key();
            it.value()->setEnabled(att.contains(d));
            it.value()->setChecked(d == m_dirFace);
        }
        m_skMemoP->setEnabled(m_tache != TFace && !m_dirFace.isEmpty() && att.contains(m_dirFace) && posPiece);
        const bool ok = m_btnValiderP && m_btnValiderP->isEnabled();
        m_skEcrAct[1]->setEnabled(ok);
        m_skEcrNo[1]->setEnabled(ok);
        return;
    }
    if (page != 2) return;
    // Sens : côté 1 tant que les 2 points ne sont pas pris, puis côté perpendiculaire (coin)
    const bool phaseCoin = m_ptsRot.size() >= 2;
    for (auto it = m_skDir.cbegin(); it != m_skDir.cend(); ++it) {
        const QString d = it.key();
        bool actif, coche;
        if (!phaseCoin) { actif = true; coche = d == m_dirRot; }
        else if (m_coinRot) { actif = (m_sansRot || d[0] != m_dirRot[0]) && m_ptsCoin.size() < 2; coche = d == m_dirCoin; }
        else { actif = false; coche = d == m_dirRot; }
        it.value()->setEnabled(actif);
        it.value()->setChecked(coche);
    }
    bool ok = false;
    angleRot(&ok);
    const bool memoPossible = m_ptsRot.size() < 2 || (m_coinRot && !m_dirCoin.isEmpty() && m_ptsCoin.size() < 2);
    m_skMemo->setEnabled(memoPossible && posMachine);
    bool okCoin = false;
    coinRot(&okCoin);
    const bool ecr = ok && (!m_coinRot || okCoin);
    m_skEcrAct[0]->setEnabled(ecr);
    m_skEcrNo[0]->setEnabled(ecr);
}

QWidget *ZoneImd::barreSoftkeys() const { return m_skPalp; }

QWidget *ZoneImd::zoneHistorique() const { return m_hist; }
