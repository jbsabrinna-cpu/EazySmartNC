// ═══════════════════════════════════════════════════════════════
//  uniteditor_sommaire.cpp — Sommaire complet des units
//
//  Comme le formulaire de vue d'ensemble de smarT.NC (iTNC 530) :
//  tout ce qui sert à chaque fois se règle dans le Sommaire, les
//  autres onglets ne servent qu'à affiner. Ajouté ici :
//    • le choix Ébauche + finition / Ébauche / Finition,
//    • la position angulaire (poche rect., rainure, tenon rect.),
//    • le point de référence de la poche (7 9 / 5 / 1 3),
//    • le type et le point de référence de la rainure,
//    • 3 positions X / Y / Z départ saisies directement
//      (au-delà : onglet Position, jusqu'à 10 points, ou motifs).
//  Tout est relié aux champs existants des autres onglets (les deux
//  restent toujours identiques) : rien ne change dans le .enc.
// ═══════════════════════════════════════════════════════════════
#include "uniteditor.h"
#include "translator.h"
#include "ui_UnitEditor.h"
#include "modeusin_widget.h"
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QCheckBox>
#include <cmath>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QComboBox>
#include "taraudsnormes.h"
#include <QEvent>
#include <functional>

namespace {
QPushButton *petitBouton(const QString &t, int largeur = 0)
{
    auto *b = new QPushButton(t);
    b->setCheckable(true);
    b->setFocusPolicy(Qt::NoFocus);
    b->setMinimumHeight(30);
    if (largeur > 0) b->setFixedWidth(largeur);
    b->setStyleSheet(
        "QPushButton{background:#eef0f4;border:1px solid #b8bcc6;border-radius:4px;padding:2px 8px;font-weight:600;}"
        "QPushButton:checked{background:#dbe7fb;border:2px solid #3b7ddd;color:#0a2a5a;}");
    return b;
}
QLabel *libelle(const QString &t)
{
    auto *l = new QLabel(t);
    l->setMinimumWidth(90);
    return l;
}
// Les dessins (cadre AIDE) au survol ET au clic, comme dans les onglets PM
struct SurvolAide : QObject {
    std::function<void()> f;
    SurvolAide(QObject *p, std::function<void()> fn) : QObject(p), f(std::move(fn)) {}
    bool eventFilter(QObject *, QEvent *ev) override {
        if (ev->type() == QEvent::Enter || ev->type() == QEvent::FocusIn
            || ev->type() == QEvent::MouseButtonPress) f();
        return false;
    }
};
} // namespace

void UnitEditor::construireSommaireExtras()
{
    if (m_somXBox) return;
    auto *vbox = ui->sep2 ? qobject_cast<QVBoxLayout*>(ui->sep2->parentWidget()->layout()) : nullptr;
    if (!vbox) return;
    const int idx = vbox->indexOf(ui->sep2);
    if (idx < 0) return;

    m_somXBox = new QWidget;
    auto *lay = new QVBoxLayout(m_somXBox);
    lay->setContentsMargins(0, 4, 0, 0);
    lay->setSpacing(4);

    // ── Opérations d'usinage ─────────────────────────────────
    m_somOpRow = new QWidget;
    {
        auto *h = new QHBoxLayout(m_somOpRow);
        h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
        h->addWidget(libelle(QString::fromUtf8("Opérations")));
        m_somOp = new QButtonGroup(this);
        m_somOp->setExclusive(true);
        const QStringList noms = {QString::fromUtf8("Ébauche + finition"), QString::fromUtf8("Ébauche"),
                                  QString::fromUtf8("Finition")};
        for (int i = 0; i < 3; ++i) { auto *b = petitBouton(noms[i]); m_somOp->addButton(b, i); h->addWidget(b); }
        h->addStretch();
    }
    lay->addWidget(m_somOpRow);
    connect(m_somOp, &QButtonGroup::idClicked, this, [this](int id) {
        if (m_somSync) return;
        ModeUsinWidget *mw = (m_blockMode == Contour) ? m_modeUsinContour : m_modeUsin;
        if (!mw) return;
        mw->setMode(id);
        emit mw->modeChanged(id);          // même chemin que la tuile du PM
    });
    for (ModeUsinWidget *mw : {m_modeUsin, m_modeUsinContour})
        if (mw) connect(mw, &ModeUsinWidget::modeChanged, this, [this](int m) {
            if (m_somSync || !m_somOp) return;
            m_somSync = true;
            if (auto *b = m_somOp->button(m)) b->setChecked(true);
            m_somSync = false;
            prevoirMajSommaire();
        });

    // ── Outil d'ébauche (poche contour, Ébauche seule ou Finition) ──
    //    L'outil de l'unit ne vide que la matière que l'outil d'ébauche
    //    n'a pas pu atteindre (comme Q18 du cycle 22 TNC).
    m_somToolEbRow = new QWidget;
    {
        auto *h = new QHBoxLayout(m_somToolEbRow);
        h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
        m_somToolEbLbl = libelle(QString::fromUtf8("Outil d'ébauche"));
        h->addWidget(m_somToolEbLbl);
        m_somToolEb = new QLineEdit;
        m_somToolEb->setPlaceholderText(QString::fromUtf8("outil qui a ébauché, ex : T19"));
        m_somToolEb->setToolTip(QString::fromUtf8(
            "Outil qui a déjà ébauché la poche (ex : T19).\n"
            "L'outil de cette unit enlève seulement la matière restante\n"
            "jusqu'aux surépaisseurs, puis fait les passes de finition."));
        h->addWidget(m_somToolEb, 1);
    }
    lay->addWidget(m_somToolEbRow);
    connect(m_somToolEb, &QLineEdit::textChanged, this, [this](const QString &v) {
        if (m_somSync || !m_cntToolRefEbauche) return;
        m_somSync = true; m_cntToolRefEbauche->setText(v.trimmed().toUpper()); m_somSync = false;
    });
    if (m_cntToolRefEbauche)
        connect(m_cntToolRefEbauche, &QLineEdit::textChanged, this, [this](const QString &v) {
            if (m_somSync || !m_somToolEb) return;
            m_somSync = true; m_somToolEb->setText(v); m_somSync = false;
        });
    connect(m_somOp, &QButtonGroup::idClicked, this, [this](int){ prevoirMajSommaire(); });

    // ── Bloc CONTOUR : stratégie avec pré-évidement ──────────
    m_somStratRow = new QWidget;
    {
        auto *h = new QHBoxLayout(m_somStratRow);
        h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
        h->addWidget(libelle(QString::fromUtf8("Stratégie")));
        m_somStrat = new QButtonGroup(this);
        m_somStrat->setExclusive(true);
        const QList<QPair<int, QString>> st = {{1, QString::fromUtf8("Coins")},
                                               {2, QString::fromUtf8("Coins + contour")},
                                               {0, QString::fromUtf8("Contour seul")}};
        for (const auto &e : st) { auto *b = petitBouton(e.second); m_somStrat->addButton(b, e.first); h->addWidget(b); }
        m_somStrat->button(1)->setToolTip(QString::fromUtf8("Seulement les angles où l'outil de pré-évidement a laissé de la matière"));
        m_somStrat->button(2)->setToolTip(QString::fromUtf8("Les angles d'abord, puis le tour complet, à chaque profondeur"));
        m_somStrat->button(0)->setToolTip(QString::fromUtf8("Le tour complet, sans passage spécial dans les angles"));
        h->addStretch();
    }
    lay->addWidget(m_somStratRow);
    connect(m_somStrat, &QButtonGroup::idClicked, this, [this](int id) {
        if (m_somSync) return;
        m_cntStrat = id;
        {   // même choix dans l'onglet PM Contour
            const bool was = m_syncing; m_syncing = true;
            if (m_cntRbFinitContour)   m_cntRbFinitContour->setChecked(id == 0);
            if (m_cntRbFinitCoins)     m_cntRbFinitCoins->setChecked(id == 1);
            if (m_cntRbFinitCoinsCont) m_cntRbFinitCoinsCont->setChecked(id == 2);
            m_syncing = was;
        }
        if (!m_syncing) emit dataChanged();
    });
    connect(m_somToolEb, &QLineEdit::textChanged, this, [this](const QString &) {
        if (m_somSync) return;
        if (m_cntTrace) { prevoirMajSommaire(); if (!m_syncing) emit dataChanged(); }
    });

    // ── Bloc CONTOUR : surépaisseur de finition, passe, correction ──
    m_somTraceBox = new QWidget;
    {
        auto *v = new QVBoxLayout(m_somTraceBox);
        v->setContentsMargins(0, 0, 0, 0); v->setSpacing(4);
        auto ligne = [&](const QString &lib, QLineEdit *&ed, const QString &tip) {
            auto *w = new QWidget; auto *h = new QHBoxLayout(w);
            h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
            h->addWidget(libelle(lib));
            ed = new QLineEdit; ed->setToolTip(tip);
            h->addWidget(ed, 1);
            v->addWidget(w);
            connect(ed, &QLineEdit::textChanged, this, [this](const QString &) {
                if (m_somSync) return;
                if (!m_syncing) emit dataChanged();
            });
        };
        ligne(QString::fromUtf8("Surép. finition"), m_somSurepFin,
              QString::fromUtf8("Laissée par les passes en profondeur, enlevée par une dernière passe.\n0 = pas de passe de finition séparée."));
        ligne(QString::fromUtf8("Passe finition"), m_somPasseFin,
              QString::fromUtf8("Profondeur de passe de la finition (libre).\nVide ou 0 = la même que la profondeur de passe."));
        ligne(QString::fromUtf8("Correction"), m_somCorr,
              QString::fromUtf8("Correction par côté, comme le DR de la TNC.\nNégatif = enlève plus. Écart mesuré sur une cote ÷ 2."));
        m_somSurepFin->setPlaceholderText("0");
        m_somPasseFin->setPlaceholderText(QString::fromUtf8("= profondeur de passe"));
        m_somCorr->setPlaceholderText(QString::fromUtf8("0   (par côté, - = enlève plus)"));
    }
    lay->addWidget(m_somTraceBox);

    // ── Blocs de trous : ce qui sert selon le cycle (24/12/2026) ──
    //  perçage : profondeur de passe (G83) ; pointage : tempo au fond ;
    //  taraudage : pas, pas à gauche, et l'avance calculée (F = pas × S)
    m_somTrouBox = new QWidget;
    {
        auto *v = new QVBoxLayout(m_somTrouBox);
        v->setContentsMargins(0, 0, 0, 0); v->setSpacing(4);
        auto ligne = [&](QWidget *&row, const QString &lib, QLineEdit *&ed, QLineEdit *pm, const QString &tip) {
            row = new QWidget; auto *h = new QHBoxLayout(row);
            h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
            h->addWidget(libelle(lib));
            ed = new QLineEdit; ed->setToolTip(tip);
            h->addWidget(ed, 1);
            v->addWidget(row);
            if (!pm) return;
            QLineEdit *e = ed;
            connect(e, &QLineEdit::textChanged, this, [this, pm](const QString &t) {
                if (m_somSync) return;
                m_somSync = true; pm->setText(t); m_somSync = false;   // l'onglet PM émet dataChanged
            });
            connect(pm, &QLineEdit::textChanged, this, [this, e](const QString &t) {
                if (m_somSync || e->hasFocus()) return;
                m_somSync = true; e->setText(t); m_somSync = false;
            });
        };
        ligne(m_somTrouPasseRow, QString::fromUtf8("Prof. de passe"), m_somTrouPasse, m_trouProfPasse,
              QString::fromUtf8("0 = d'un coup (G81) ; sinon débourrage par passes (G83)"));
        m_somTrouPasse->setPlaceholderText(QString::fromUtf8("0 = d'un coup"));
        ligne(m_somTrouTempoRow, QString::fromUtf8("Tempo fond (s)"), m_somTrouTempo, m_trouTempoFond,
              QString::fromUtf8("Pause au fond du trou, en secondes"));
        m_somTrouTempo->setPlaceholderText("0.5");
        // taraudage
        m_somTarRow = new QWidget;
        {
            auto *g = new QVBoxLayout(m_somTarRow); g->setContentsMargins(0, 0, 0, 0); g->setSpacing(2);
            // choix du taraud (même liste que l'onglet PM) — 24/12/2026
            auto *h0 = new QHBoxLayout; h0->setSpacing(4);
            h0->addWidget(libelle(QString::fromUtf8("Taraud")));
            m_somTarNorme = new QComboBox;
            for (const auto &n : Tarauds::normes()) m_somTarNorme->addItem(trf(n.titre), n.code);
            m_somTarChoix = new QComboBox; m_somTarChoix->setMaxVisibleItems(20);
            m_somTarChoix->setProperty("uniteFixe", true);
            h0->addWidget(m_somTarNorme, 1); h0->addWidget(m_somTarChoix, 1);
            g->addLayout(h0);
            auto *h = new QHBoxLayout; h->setSpacing(4);
            h->addWidget(libelle(QString::fromUtf8("Pas")));
            m_somTarPas = new QLineEdit; h->addWidget(m_somTarPas, 1);
            m_somTarGauche = new QCheckBox(QString::fromUtf8("Pas à gauche"));
            h->addWidget(m_somTarGauche);
            g->addLayout(h);
            m_somTarF = new QLabel; m_somTarF->setStyleSheet("color:#2a5a9a;font-size:11px;");
            g->addWidget(m_somTarF);
        }
        v->addWidget(m_somTarRow);
        if (m_tarPas) {
            connect(m_somTarPas, &QLineEdit::textChanged, this, [this](const QString &t) {
                if (m_somSync) return;
                m_somSync = true; m_tarPas->setText(t); m_somSync = false;
                prevoirMajSommaire();
            });
            connect(m_tarPas, &QLineEdit::textChanged, this, [this](const QString &t) {
                if (m_somSync || m_somTarPas->hasFocus()) return;
                m_somSync = true; m_somTarPas->setText(t); m_somSync = false;
                prevoirMajSommaire();
            });
        }
        if (m_tarGauche) {
            connect(m_somTarGauche, &QCheckBox::toggled, this, [this](bool on) {
                if (m_somSync) return;
                m_tarGauche->setChecked(on);
            });
            connect(m_tarGauche, &QCheckBox::toggled, this, [this](bool) { prevoirMajSommaire(); });
        }
        if (ui->editSomS) connect(ui->editSomS, &QLineEdit::textChanged, this, [this](const QString &) { prevoirMajSommaire(); });
        if (m_tarNorme && m_tarTaraud) {
            connect(m_somTarNorme, &QComboBox::currentIndexChanged, this, [this](int i) {
                if (m_somSync || i < 0) return;
                m_tarNorme->setCurrentIndex(i);          // remplit la liste de l'onglet PM et prend le 1er
                prevoirMajSommaire();
            });
            connect(m_somTarChoix, &QComboBox::activated, this, [this](int i) {
                if (m_somSync || i < 0) return;
                m_tarTaraud->setCurrentIndex(i);         // met le pas
                prevoirMajSommaire();
            });
            connect(m_tarTaraud, &QComboBox::currentIndexChanged, this, [this](int) { prevoirMajSommaire(); });
            connect(m_tarNorme, &QComboBox::currentIndexChanged, this, [this](int) { prevoirMajSommaire(); });
        }
    }
    lay->addWidget(m_somTrouBox);

    // ── Fraisage de filet : filetage, pas, pas à gauche ──────
    m_somFilBox = new QWidget;
    {
        auto *g = new QVBoxLayout(m_somFilBox); g->setContentsMargins(0, 0, 0, 0); g->setSpacing(3);
        auto *h0 = new QHBoxLayout; h0->setSpacing(4);
        h0->addWidget(libelle(QString::fromUtf8("Filetage")));
        m_somFilNorme = new QComboBox;
        for (const auto &n : Tarauds::normes()) m_somFilNorme->addItem(trf(n.titre), n.code);
        m_somFilChoix = new QComboBox; m_somFilChoix->setMaxVisibleItems(20);
        m_somFilChoix->setProperty("uniteFixe", true);
        h0->addWidget(m_somFilNorme, 1); h0->addWidget(m_somFilChoix, 1);
        g->addLayout(h0);
        auto *h = new QHBoxLayout; h->setSpacing(4);
        h->addWidget(libelle(QString::fromUtf8("Pas")));
        m_somFilPas = new QLineEdit; m_somFilPas->setProperty("uniteFixe", true);
        h->addWidget(m_somFilPas, 1);
        m_somFilGauche = new QCheckBox(QString::fromUtf8("Pas à gauche"));
        h->addWidget(m_somFilGauche);
        g->addLayout(h);
        auto *h2 = new QHBoxLayout; h2->setSpacing(4);
        h2->addWidget(libelle(QString::fromUtf8("Filets fraise")));
        m_somFilNb = new QLineEdit;
        m_somFilNb->setPlaceholderText(QString::fromUtf8("1 = fraise à un seul filet"));
        h2->addWidget(m_somFilNb, 1);
        g->addLayout(h2);
        m_somFilInfo = new QLabel; m_somFilInfo->setWordWrap(true);
        m_somFilInfo->setStyleSheet("color:#2a5a9a;font-size:11px;");
        g->addWidget(m_somFilInfo);
    }
    lay->addWidget(m_somFilBox);
    if (m_filNorme && m_filChoix && m_filPas && m_filGauche) {
        connect(m_somFilNorme, &QComboBox::currentIndexChanged, this, [this](int i) {
            if (m_somSync || i < 0) return;
            m_filNorme->setCurrentIndex(i);              // prend le 1er filetage de la norme (Ø et pas)
            prevoirMajSommaire();
        });
        connect(m_somFilChoix, &QComboBox::activated, this, [this](int i) {
            if (m_somSync || i < 0) return;
            m_filChoix->setCurrentIndex(i);
            prevoirMajSommaire();
        });
        connect(m_somFilPas, &QLineEdit::textEdited, this, [this](const QString &t) {
            m_filPas->setText(t);
            emit m_filPas->textEdited(t);                // « Pas libre » si ce n'est plus le pas normalisé
            prevoirMajSommaire();
        });
        if (m_filNb) {
            connect(m_somFilNb, &QLineEdit::textEdited, this, [this](const QString &t) { m_filNb->setText(t); });
            connect(m_filNb, &QLineEdit::textChanged, this, [this](const QString &) { prevoirMajSommaire(); });
            m_somFilNb->installEventFilter(new SurvolAide(m_somFilNb, [this]{ emit helpRequested("fil_nb"); }));
        }
        connect(m_somFilGauche, &QCheckBox::toggled, this, [this](bool on) {
            if (m_somSync) return;
            m_filGauche->setChecked(on);
        });
        connect(m_filChoix, &QComboBox::currentIndexChanged, this, [this](int) { prevoirMajSommaire(); });
        connect(m_filNorme, &QComboBox::currentIndexChanged, this, [this](int) { prevoirMajSommaire(); });
        connect(m_filPas, &QLineEdit::textChanged, this, [this](const QString &) { prevoirMajSommaire(); });
        connect(m_filGauche, &QCheckBox::toggled, this, [this](bool) { prevoirMajSommaire(); });
    }
    // la passe de finition est aussi dans l'onglet PM : on garde les deux en phase
    if (m_cntPasseFin) {
        connect(m_somPasseFin, &QLineEdit::textChanged, this, [this](const QString &t) {
            if (m_somSync || !m_cntPasseFin) return;
            m_somSync = true; m_cntPasseFin->setText(t.trimmed().isEmpty() ? "0" : t); m_somSync = false;
        });
        connect(m_cntPasseFin, &QLineEdit::textChanged, this, [this](const QString &t) {
            if (m_somSync || !m_somPasseFin) return;
            m_somSync = true; m_somPasseFin->setText(t == "0" ? QString() : t); m_somSync = false;
        });
    }

    // ── Position angulaire ───────────────────────────────────
    m_somAngleRow = new QWidget;
    {
        auto *h = new QHBoxLayout(m_somAngleRow);
        h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
        m_somAngleLbl = libelle(QString::fromUtf8("Pos. angulaire (°)"));
        h->addWidget(m_somAngleLbl);
        m_somAngle = new QLineEdit;
        h->addWidget(m_somAngle, 1);
    }
    lay->addWidget(m_somAngleRow);
    connect(m_somAngle, &QLineEdit::textChanged, this, [this](const QString &v) {
        if (m_somSync || !ui->editPMAngulaire) return;
        m_somSync = true; ui->editPMAngulaire->setText(v); m_somSync = false;
    });
    if (ui->editPMAngulaire)
        connect(ui->editPMAngulaire, &QLineEdit::textChanged, this, [this](const QString &v) {
            if (m_somSync || !m_somAngle) return;
            m_somSync = true; m_somAngle->setText(v); m_somSync = false;
        });

    // ── Point de référence de la poche (7 9 / 5 / 1 3) ────────
    m_somRefRow = new QWidget;
    {
        auto *h = new QHBoxLayout(m_somRefRow);
        h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
        h->addWidget(libelle(QString::fromUtf8("Point de réf.")));
        auto *g = new QWidget; auto *grid = new QGridLayout(g);
        grid->setContentsMargins(0, 0, 0, 0); grid->setSpacing(2);
        m_somRef = new QButtonGroup(this);
        m_somRef->setExclusive(true);
        const struct { int id, r, c; } pos[] = {{7,0,0},{9,0,2},{5,1,1},{1,2,0},{3,2,2}};
        for (const auto &p : pos) {
            auto *b = petitBouton(QString::number(p.id), 34);
            b->setMinimumHeight(24);
            m_somRef->addButton(b, p.id);
            grid->addWidget(b, p.r, p.c);
        }
        h->addWidget(g);
        auto *aide = new QLabel(QString::fromUtf8("5 = centre de la poche sur X/Y\n7 9 1 3 = un coin"));
        aide->setObjectName("somRefAide");
        aide->setStyleSheet("color:#666;font-size:10px;");
        h->addWidget(aide, 1);
    }
    lay->addWidget(m_somRefRow);
    connect(m_somRef, &QButtonGroup::idClicked, this, [this](int id) {
        if (m_somSync || !m_posGroup) return;
        if (auto *b = m_posGroup->button(id)) b->click();
    });
    if (m_posGroup)
        connect(m_posGroup, &QButtonGroup::idClicked, this, [this](int id) {
            if (m_somSync || !m_somRef) return;
            m_somSync = true; if (auto *b = m_somRef->button(id)) b->setChecked(true); m_somSync = false;
        });

    // ── Rainure : type, côté ouvert, point de référence ───────
    m_somRainRow = new QWidget;
    {
        auto *v = new QVBoxLayout(m_somRainRow);
        v->setContentsMargins(0, 0, 0, 0); v->setSpacing(4);
        auto *h1 = new QHBoxLayout; h1->setSpacing(4);
        h1->addWidget(libelle(QString::fromUtf8("Rainure")));
        m_somRainMode = new QButtonGroup(this); m_somRainMode->setExclusive(true);
        const QStringList t = {QString::fromUtf8("Fermée"), QString::fromUtf8("Ouverte 1 côté"),
                               QString::fromUtf8("Ouverte 2 côtés")};
        for (int i = 0; i < 3; ++i) { auto *b = petitBouton(t[i]); m_somRainMode->addButton(b, i); h1->addWidget(b); }
        h1->addStretch();
        v->addLayout(h1);
        m_somRainCoteRow = new QWidget;
        auto *h2 = new QHBoxLayout(m_somRainCoteRow); h2->setContentsMargins(0, 0, 0, 0); h2->setSpacing(4);
        h2->addWidget(libelle(QString::fromUtf8("Côté ouvert")));
        m_somRainCote = new QButtonGroup(this); m_somRainCote->setExclusive(true);
        const QStringList c = {QString::fromUtf8("Gauche"), QString::fromUtf8("Droite")};
        for (int i = 0; i < 2; ++i) { auto *b = petitBouton(c[i]); m_somRainCote->addButton(b, i); h2->addWidget(b); }
        h2->addStretch();
        v->addWidget(m_somRainCoteRow);
        auto *h3 = new QHBoxLayout; h3->setSpacing(4);
        h3->addWidget(libelle(QString::fromUtf8("Point de réf.")));
        m_somRainRef = new QButtonGroup(this); m_somRainRef->setExclusive(true);
        for (int i = 1; i <= 5; ++i) { auto *b = petitBouton(QString::number(i), 34); m_somRainRef->addButton(b, i); h3->addWidget(b); }
        auto *aide = new QLabel(QString::fromUtf8("1 = bout gauche · 3 = milieu · 5 = bout droit"));
        aide->setStyleSheet("color:#666;font-size:10px;");
        h3->addWidget(aide, 1);
        v->addLayout(h3);
    }
    lay->addWidget(m_somRainRow);

    // ── Rainure circulaire : point de référence, ouverture, nombre ──
    m_somRcRow = new QWidget;
    {
        auto *v = new QVBoxLayout(m_somRcRow);
        v->setContentsMargins(0, 0, 0, 0); v->setSpacing(4);
        auto *h1 = new QHBoxLayout; h1->setSpacing(4);
        h1->addWidget(libelle(QString::fromUtf8("Point de réf.")));
        m_somRcRef = new QButtonGroup(this); m_somRcRef->setExclusive(true);
        for (int i = 0; i <= 3; ++i) { auto *b = petitBouton(QString::number(i), 34); m_somRcRef->addButton(b, i); h1->addWidget(b); }
        auto *aide = new QLabel(trf(QString::fromUtf8("0 = centre · 1 = départ · 2 = milieu · 3 = fin")));
        aide->setStyleSheet("color:#666;font-size:10px;");
        h1->addWidget(aide, 1);
        v->addLayout(h1);
        auto *h2 = new QHBoxLayout; h2->setSpacing(4);
        h2->addWidget(libelle(QString::fromUtf8("Ouverture (°)")));
        m_somRcOuv = new QLineEdit; h2->addWidget(m_somRcOuv, 1);
        h2->addWidget(libelle(QString::fromUtf8("Nombre")));
        m_somRcNb = new QLineEdit; m_somRcNb->setMaximumWidth(60); h2->addWidget(m_somRcNb);
        v->addLayout(h2);
    }
    lay->addWidget(m_somRcRow);

    // ── Tenon rectangulaire : cotes du brut ──
    m_somTenRow = new QWidget;
    {
        auto *h = new QHBoxLayout(m_somTenRow);
        h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
        h->addWidget(libelle(QString::fromUtf8("Brut")));
        m_somTenL = new QLineEdit; m_somTenL->setPlaceholderText(trf(QString::fromUtf8("longueur")));
        m_somTenW = new QLineEdit; m_somTenW->setPlaceholderText(trf(QString::fromUtf8("largeur")));
        h->addWidget(m_somTenL, 1);
        h->addWidget(new QLabel(QString::fromUtf8("×")));
        h->addWidget(m_somTenW, 1);
    }
    lay->addWidget(m_somTenRow);
    // Tenon : rayon / chanfrein + position d'approche
    m_somTenRow2 = new QWidget;
    {
        auto *h = new QHBoxLayout(m_somTenRow2);
        h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
        h->addWidget(libelle(QString::fromUtf8("Angles")));
        m_somTenAngle = new QButtonGroup(this); m_somTenAngle->setExclusive(true);
        for (int i = 0; i < 2; ++i) {
            auto *b = petitBouton(trf(QString::fromUtf8(i == 0 ? "Rayon" : "Chanfrein")));
            m_somTenAngle->addButton(b, i); h->addWidget(b);
        }
        h->addSpacing(10);
        h->addWidget(new QLabel(trf(QString::fromUtf8("Approche"))));
        auto *g = new QWidget; auto *grid = new QGridLayout(g);
        grid->setContentsMargins(0, 0, 0, 0); grid->setSpacing(2);
        m_somTenApp = new QButtonGroup(this); m_somTenApp->setExclusive(true);
        const struct { int id, r, c; } pos[] = {{7,0,0},{8,0,1},{9,0,2},{4,1,0},{6,1,2},{1,2,0},{2,2,1},{3,2,2}};
        for (const auto &ps : pos) {
            auto *b = petitBouton(QString::number(ps.id), 30);
            b->setMinimumHeight(20);
            m_somTenApp->addButton(b, ps.id); grid->addWidget(b, ps.r, ps.c);
        }
        h->addWidget(g);
        h->addStretch(1);
    }
    lay->addWidget(m_somTenRow2);
    connect(m_somTenAngle, &QButtonGroup::idClicked, this, [this](int id) {
        if (m_somSync || !m_tenAngle) return;
        if (auto *b = m_tenAngle->button(id)) b->click();
    });
    connect(m_somTenApp, &QButtonGroup::idClicked, this, [this](int id) {
        if (m_somSync || !m_tenApp) return;
        if (auto *b = m_tenApp->button(id)) b->click();
    });
    connect(m_somRcRef, &QButtonGroup::idClicked, this, [this](int id) {
        if (m_somSync || !m_rcRef) return;
        if (auto *b = m_rcRef->button(id)) b->click();
        prevoirMajSommaire();
    });
    auto relierTexte = [this](QLineEdit *som, std::function<QLineEdit*()> cible) {
        connect(som, &QLineEdit::textChanged, this, [this, cible](const QString &t) {
            if (m_somSync) return;
            if (QLineEdit *le = cible()) { m_somSync = true; le->setText(t); m_somSync = false; }
        });
    };
    relierTexte(m_somRcOuv, [this]{ return m_rcOuv; });
    relierTexte(m_somRcNb,  [this]{ return m_rcNb; });
    relierTexte(m_somTenL,  [this]{ return m_tenBrutL; });
    relierTexte(m_somTenW,  [this]{ return m_tenBrutW; });
    auto relier = [this](QButtonGroup *som, std::function<QButtonGroup*()> cible) {
        connect(som, &QButtonGroup::idClicked, this, [this, cible](int id) {
            if (m_somSync) return;
            if (QButtonGroup *g = cible()) if (auto *b = g->button(id)) b->click();
            prevoirMajSommaire();
        });
    };
    relier(m_somRainMode, [this]{ return m_rainMode; });
    relier(m_somRainCote, [this]{ return m_rainCote; });
    relier(m_somRainRef,  [this]{ return m_rainRef; });

    // ── Positions : 3 points directs ─────────────────────────
    m_somPosBox = new QWidget;
    {
        auto *v = new QVBoxLayout(m_somPosBox);
        v->setContentsMargins(0, 2, 0, 0); v->setSpacing(3);
        auto *titre = new QLabel(QString::fromUtf8("Positions  (X · Y · Z départ)"));
        titre->setStyleSheet("font-weight:bold;");
        v->addWidget(titre);
        for (int i = 0; i < 3; ++i) {
            auto *row = new QWidget;
            auto *h = new QHBoxLayout(row);
            h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
            auto *n = new QLabel(QString::number(i + 1));
            n->setFixedWidth(14);
            n->setStyleSheet("font-weight:bold;color:#555;");
            h->addWidget(n);
            m_somPX[i] = new QLineEdit; m_somPX[i]->setPlaceholderText("X");
            m_somPY[i] = new QLineEdit; m_somPY[i]->setPlaceholderText("Y");
            m_somPZ[i] = new QLineEdit; m_somPZ[i]->setPlaceholderText(i == 0 ? "Z 0" : "Z");
            h->addWidget(new QLabel("X")); h->addWidget(m_somPX[i], 1);
            h->addWidget(new QLabel("Y")); h->addWidget(m_somPY[i], 1);
            h->addWidget(new QLabel("Z")); h->addWidget(m_somPZ[i], 1);
            v->addWidget(row);
            for (QLineEdit *le : {m_somPX[i], m_somPY[i], m_somPZ[i]})
                connect(le, &QLineEdit::textChanged, this, [this]{
                    if (!m_somSync) appliquerPositionsSommaire();
                });
        }
        m_somPosPlus = new QLabel;
        m_somPosPlus->setStyleSheet("color:#666;font-size:10px;");
        v->addWidget(m_somPosPlus);
    }
    lay->addWidget(m_somPosBox);

    // ── Aide dessinée au survol / au clic ────────────────────
    auto aide = [this](QWidget *w, std::function<QString()> cle) {
        if (w) w->installEventFilter(new SurvolAide(w, [this, cle]{ emit helpRequested(cle()); }));
    };
    const char *clesOp[] = {"mode_eb_fin", "mode_ebauche", "mode_finition"};
    for (int i = 0; i < 3; ++i) { const QString k = clesOp[i]; aide(m_somOp->button(i), [k]{ return k; }); }
    aide(m_somAngle, [this]{
        if (m_rcModeOn) return QString("rc_angles");
        if (m_rainModeOn) return QString("rain_angle");
        return QString("posang_%1").arg(m_posGroup ? m_posGroup->checkedId() : 5); });
    for (int id : {7, 9, 5, 1, 3}) aide(m_somRef->button(id), [id]{ return QString("posref_%1").arg(id); });
    for (int i = 0; i < 3; ++i) aide(m_somRainMode->button(i), [i]{ return QString("rain_mode_%1").arg(i); });
    for (int i = 0; i < 2; ++i) aide(m_somRainCote->button(i), []{ return QString("rain_mode_1"); });
    for (int i = 1; i <= 5; ++i) aide(m_somRainRef->button(i), []{ return QString("rain_ref"); });
    for (int i = 0; i <= 3; ++i) aide(m_somRcRef->button(i), []{ return QString("rc_ref"); });
    aide(m_somRcOuv, []{ return QString("rc_angles"); });
    aide(m_somRcNb,  []{ return QString("rc_repet"); });
    aide(m_somTenL,  []{ return QString("ten_brut"); });
    aide(m_somTenW,  []{ return QString("ten_brut"); });
    for (int id : {7, 8, 9, 4, 6, 1, 2, 3}) aide(m_somTenApp->button(id), []{ return QString("ten_app_lat"); });

    vbox->insertWidget(idx, m_somXBox);
}

// Recalcul différé (une fois par tour de boucle) : les chargements
// remplissent les champs dans un ordre qui varie selon le cycle.
void UnitEditor::prevoirMajSommaire()
{
    if (m_somMajPrevue) return;
    m_somMajPrevue = true;
    QTimer::singleShot(0, this, [this]{ m_somMajPrevue = false; majSommaireExtras(); });
}

void UnitEditor::majSommaireExtras()
{
    construireSommaireExtras();
    if (!m_somXBox) return;
    const bool poche   = (m_blockMode == Poche || m_blockMode == PocheRect || m_blockMode == PocheCirc);
    const bool rect    = poche && m_blockMode != PocheCirc;
    const bool contour = (m_blockMode == Contour);
    const bool positions = poche || m_blockMode == Trou;

    m_somSync = true;

    // Opérations
    ModeUsinWidget *mw = contour ? m_modeUsinContour : (poche ? m_modeUsin : nullptr);
    m_somOpRow->setVisible(mw != nullptr);
    if (mw) if (auto *b = m_somOp->button(mw->mode())) b->setChecked(true);

    // Bloc Contour (tracé) : pas d'Opérations, mais pré-évidement + stratégie
    const bool trace = contour && !m_pocMode && m_cntTrace;
    if (trace) m_somOpRow->setVisible(false);
    // Outil d'ébauche : poche contour en Ébauche seule ou Finition ;
    // outil de pré-évidement : bloc Contour
    const bool toolEb = ((contour && m_pocMode && mw && mw->mode() != 0) || trace) && m_cntToolRefEbauche;
    m_somToolEbRow->setVisible(toolEb);
    if (m_somToolEbLbl)
        m_somToolEbLbl->setText(trace ? QString::fromUtf8("Pré-évidement") : QString::fromUtf8("Outil d'ébauche"));
    if (trace) m_somToolEb->setPlaceholderText(QString::fromUtf8("vide = contour simple ; ex : T18 (grosse fraise d'avant)"));
    else       m_somToolEb->setPlaceholderText(QString::fromUtf8("outil qui a ébauché, ex : T19"));
    m_somStratRow->setVisible(trace && !m_somToolEb->text().trimmed().isEmpty());
    if (trace) if (auto *b = m_somStrat->button(m_cntStrat)) b->setChecked(true);
    m_somTraceBox->setVisible(trace);
    if (toolEb && !m_somToolEb->hasFocus() && m_somToolEb->text() != m_cntToolRefEbauche->text())
        m_somToolEb->setText(m_cntToolRefEbauche->text());

    // Angle : poche rect., rainure, tenon rect. (pas le surfaçage)
    const bool angle = rect && !m_surfMode;
    m_somAngleRow->setVisible(angle);
    if (angle && ui->editPMAngulaire && m_somAngle->text() != ui->editPMAngulaire->text())
        m_somAngle->setText(ui->editPMAngulaire->text());

    // Point de référence poche
    if (m_somAngleLbl)
        m_somAngleLbl->setText(trf(QString::fromUtf8(m_rcModeOn ? "Angle départ (°)" : "Pos. angulaire (°)")));
    const bool ref = rect && !m_surfMode && !m_rainModeOn && !m_rcModeOn;
    m_somRefRow->setVisible(ref);
    if (auto *a = m_somRefRow->findChild<QLabel*>("somRefAide"))
        a->setText(trf(QString::fromUtf8(m_tenModeOn ? "5 = centre du tenon sur X/Y\n7 9 1 3 = un coin"
                                                     : "5 = centre de la poche sur X/Y\n7 9 1 3 = un coin")));
    if (ref && m_posGroup) if (auto *b = m_somRef->button(m_posGroup->checkedId())) b->setChecked(true);

    // Rainure
    const bool rain = rect && m_rainModeOn && m_rainMode && m_rainCote && m_rainRef;   // rainure = poche rect. seulement
    m_somRainRow->setVisible(rain);
    if (rain) {
        if (auto *b = m_somRainMode->button(qMax(0, m_rainMode->checkedId()))) b->setChecked(true);
        if (auto *b = m_somRainCote->button(qMax(0, m_rainCote->checkedId()))) b->setChecked(true);
        if (auto *b = m_somRainRef->button(qMax(1, m_rainRef->checkedId())))   b->setChecked(true);
        m_somRainCoteRow->setVisible(m_rainMode->checkedId() == 1);
    }

    // Rainure circulaire
    const bool rc = rect && m_rcModeOn && m_rcRef && m_rcOuv && m_rcNb;
    m_somRcRow->setVisible(rc);
    if (rc) {
        if (auto *b = m_somRcRef->button(qMax(0, m_rcRef->checkedId()))) b->setChecked(true);
        if (!m_somRcOuv->hasFocus() && m_somRcOuv->text() != m_rcOuv->text()) m_somRcOuv->setText(m_rcOuv->text());
        if (!m_somRcNb->hasFocus()  && m_somRcNb->text()  != m_rcNb->text())  m_somRcNb->setText(m_rcNb->text());
    }

    // Tenon rectangulaire : brut
    const bool ten = rect && m_tenModeOn && m_tenBrutL && m_tenBrutW;
    m_somTenRow->setVisible(ten);
    m_somTenRow2->setVisible(ten && m_tenAngle && m_tenApp);
    if (ten && m_tenAngle && m_tenApp) {
        const bool s = m_somSync; m_somSync = true;
        if (auto *b = m_somTenAngle->button(qMax(0, m_tenAngle->checkedId()))) b->setChecked(true);
        if (auto *b = m_somTenApp->button(m_tenApp->checkedId())) b->setChecked(true);
        m_somSync = s;
    }
    if (ten) {
        if (!m_somTenL->hasFocus() && m_somTenL->text() != m_tenBrutL->text()) m_somTenL->setText(m_tenBrutL->text());
        if (!m_somTenW->hasFocus() && m_somTenW->text() != m_tenBrutW->text()) m_somTenW->setText(m_tenBrutW->text());
    }

    // Blocs de trous
    {
        const bool trou = (m_blockMode == Trou);
        const bool tar = trou && m_trouCycle == 3;
        m_somTrouBox->setVisible(trou);
        if (m_somTrouPasseRow) m_somTrouPasseRow->setVisible(trou && (m_trouCycle == 0 || m_trouCycle == 1));
        if (m_somTrouTempoRow) m_somTrouTempoRow->setVisible(trou && m_trouCycle == 5);
        if (m_somTarRow)       m_somTarRow->setVisible(tar);
        if (ui->frameDescente) {                                         // taraudage : F = pas × S, pas de champ
            if (tar) { ui->frameDescente->setVisible(false); ui->frameDescente->setProperty("cacheTar", true); }
            else if (ui->frameDescente->property("cacheTar").toBool()) {
                ui->frameDescente->setVisible(true); ui->frameDescente->setProperty("cacheTar", false);
            }
        }
        if (trou) {
            if (m_trouProfPasse && !m_somTrouPasse->hasFocus() && m_somTrouPasse->text() != m_trouProfPasse->text())
                m_somTrouPasse->setText(m_trouProfPasse->text());
            if (m_trouTempoFond && !m_somTrouTempo->hasFocus() && m_somTrouTempo->text() != m_trouTempoFond->text())
                m_somTrouTempo->setText(m_trouTempoFond->text());
            if (tar && m_tarPas) {
                if (!m_somTarPas->hasFocus() && m_somTarPas->text() != m_tarPas->text()) m_somTarPas->setText(m_tarPas->text());
                if (m_tarGauche) m_somTarGauche->setChecked(m_tarGauche->isChecked());
                const double pas = std::fabs(m_tarPas->text().replace(',', '.').toDouble());
                const double S = ui->editSomS ? ui->editSomS->text().replace(',', '.').toDouble() : 0.0;
                m_somTarF->setText(S > 0 && pas > 0
                    ? trf(QString::fromUtf8("Avance calculée : F = %1 × %2 = %3 mm/min")).arg(QString::number(pas), QString::number(S), QString::number(pas * S, 'f', 1))
                    : trf(QString::fromUtf8("Avance calculée : F = pas × S (vitesse S à renseigner)")));
            }
        }
    }

    // Taraudage : choix du taraud
    if (m_somTarNorme && m_tarNorme && m_tarTaraud && m_blockMode == Trou && m_trouCycle == 3) {
        const int iN = m_tarNorme->currentIndex();
        m_somTarNorme->setCurrentIndex(iN);
        if (m_somTarChoix->property("norme").toInt() != iN || m_somTarChoix->count() != m_tarTaraud->count()
            || !m_somTarChoix->property("norme").isValid()) {
            Tarauds::remplirCombo(m_somTarChoix, iN);
            m_somTarChoix->setProperty("norme", iN);
        }
        m_somTarChoix->setCurrentIndex(m_tarTaraud->currentIndex());
    }

    // Fraisage de filet
    {
        const bool fil = (m_blockMode == FraisageTrou) && m_filetMode && m_filNorme;
        if (m_somFilBox) m_somFilBox->setVisible(fil);
        if (fil) {
            const int iN = m_filNorme->currentIndex();
            m_somFilNorme->setCurrentIndex(iN);
            if (m_somFilChoix->property("norme").toInt() != iN || m_somFilChoix->count() != m_filChoix->count()
                || !m_somFilChoix->property("norme").isValid()) {
                Tarauds::remplirCombo(m_somFilChoix, iN);
                m_somFilChoix->setProperty("norme", iN);
            }
            m_somFilChoix->setCurrentIndex(m_filChoix->currentIndex());
            if (!m_somFilPas->hasFocus() && m_somFilPas->text() != m_filPas->text()) m_somFilPas->setText(m_filPas->text());
            m_somFilGauche->setChecked(m_filGauche->isChecked());
            if (m_filNb && !m_somFilNb->hasFocus() && m_somFilNb->text() != m_filNb->text()) m_somFilNb->setText(m_filNb->text());
            if (m_filInfo) m_somFilInfo->setText(m_filInfo->text());
        }
    }

    // Positions : seulement en mode Point / Tableau sans fichier de points
    const int mode = ui->stackPosition ? posWidgetToMode(ui->stackPosition->currentWidget()) : 0;
    const bool fichier = ui->editSomModelePts && !ui->editSomModelePts->text().trimmed().isEmpty();
    const bool direct = positions && (mode == 0 || mode == 4) && !fichier;
    m_somPosBox->setVisible(direct);
    bool saisieEnCours = false;
    for (int i = 0; i < 3; ++i)
        for (QLineEdit *le : {m_somPX[i], m_somPY[i], m_somPZ[i]})
            if (le->hasFocus()) saisieEnCours = true;
    if (direct && !saisieEnCours) {
        auto poser = [](QLineEdit *le, const QString &t){ if (le->text() != t) le->setText(t); };
        QString px[3], py[3], pz[3];
        int autres = 0;
        if (mode == 0) {
            px[0] = ui->editPosX ? ui->editPosX->text() : "0";
            py[0] = ui->editPosY ? ui->editPosY->text() : "0";
            pz[0] = m_editPosZ ? m_editPosZ->text() : "0";
        } else if (ui->tablePoints) {
            auto txt = [this](int r, int c){ auto *it = ui->tablePoints->item(r, c); return it ? it->text() : QString(); };
            for (int r = 0; r < ui->tablePoints->rowCount(); ++r) {
                const bool vide = qAbs(txt(r,1).toDouble()) < 1e-9 && qAbs(txt(r,2).toDouble()) < 1e-9;
                if (r < 3) { if (!vide) { px[r] = txt(r,1); py[r] = txt(r,2); pz[r] = txt(r,3); } }
                else if (!vide) ++autres;
            }
        }
        for (int i = 0; i < 3; ++i) { poser(m_somPX[i], px[i]); poser(m_somPY[i], py[i]); poser(m_somPZ[i], pz[i]); }
        m_somPosPlus->setText(autres > 0 ? trf(QString::fromUtf8("+ %1 autre(s) position(s) dans l'onglet Position")).arg(autres)
                                         : trf(QString::fromUtf8("Plus de 3 positions, ligne, grille, cercle : onglet Position")));
    }

    // « Modèle de points » reste toujours visible : c'est en cliquant dessus
    // qu'on ouvre les softkeys fichier de points / DXF.

    m_somSync = false;
}

// Sommaire → onglet Position : 1 point = mode Point, 2 ou 3 = mode
// Tableau (les points 4 à 10 déjà saisis dans l'onglet sont gardés).
void UnitEditor::appliquerPositionsSommaire()
{
    if (!ui->stackPosition) return;
    int dernier = -1;
    for (int i = 0; i < 3; ++i)
        if (!m_somPX[i]->text().trimmed().isEmpty() || !m_somPY[i]->text().trimmed().isEmpty()) dernier = i;
    auto val = [](QLineEdit *le){ const QString t = le->text().trimmed(); return t.isEmpty() ? QString("0") : t; };

    m_somSync = true;
    if (dernier <= 0) {
        ui->stackPosition->setCurrentWidget(posModeToWidget(0));
        if (ui->editPosX) ui->editPosX->setText(val(m_somPX[0]));
        if (ui->editPosY) ui->editPosY->setText(val(m_somPY[0]));
        if (m_editPosZ)   m_editPosZ->setText(val(m_somPZ[0]));
    } else if (ui->tablePoints) {
        ui->stackPosition->setCurrentWidget(posModeToWidget(4));
        QTableWidget *t = ui->tablePoints;
        t->blockSignals(true);
        while (t->rowCount() < 10) {
            const int r = t->rowCount();
            t->insertRow(r);
            t->setItem(r, 0, new QTableWidgetItem(QString::number(r + 1)));
            for (int c = 1; c <= 3; ++c) t->setItem(r, c, new QTableWidgetItem("0"));
        }
        for (int r = 0; r < 3; ++r) {
            const bool rempli = r <= dernier && (!m_somPX[r]->text().trimmed().isEmpty() || !m_somPY[r]->text().trimmed().isEmpty());
            t->setItem(r, 1, new QTableWidgetItem(rempli ? val(m_somPX[r]) : "0"));
            t->setItem(r, 2, new QTableWidgetItem(rempli ? val(m_somPY[r]) : "0"));
            t->setItem(r, 3, new QTableWidgetItem(rempli ? val(m_somPZ[r]) : "0"));
        }
        t->blockSignals(false);
    }
    m_somSync = false;
    updateSommairePosition();
    if (!m_syncing) emit dataChanged();
}
