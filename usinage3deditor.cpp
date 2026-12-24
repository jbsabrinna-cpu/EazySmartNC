#pragma execution_character_set("utf-8")
#include "dossiers.h"
#include "usinage3deditor.h"
#include "unites.h"
#include "progression.h"
#include "modeusin_widget.h"
#include "tooldatabase.h"
#include "cadimporter.h"
#include "cadview3d.h"
#include "decoupe3d.h"
#include "cycles/usinage3dgenerator.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QInputDialog>
#include <QMenu>
// Zone automatique d'une opération ("relief" / "nonplanes" / "planes")
static QString typeZone(const QJsonObject &o)
{
    const QString t = o.value("zoneAuto").toString();
    if (!t.isEmpty()) return t;
    return o.value("zoneRelief").toBool(false) ? QStringLiteral("relief") : QString();
}
static QString nomZone(const QString &t)
{
    if (t == "relief") return QString::fromUtf8("contour du relief");
    if (t == "nonplanes") return QString::fromUtf8("parties non planes");
    if (t == "planes") return QString::fromUtf8("parties planes");
    return t;
}
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QFileDialog>
#include <QTimer>
#include <QComboBox>
#include <QCheckBox>
#include <QtMath>
#include <QLocale>
#include <QAbstractScrollArea>
#include <QScrollBar>
#include <QCoreApplication>
#include <QValidator>
#include "tooltabledialog.h"
#include <QFileInfo>
#include <QFrame>
#include <QDialog>
#include <QRegularExpression>
#include <cmath>
#include <QToolButton>
#include <QJsonArray>
#include <QSet>
#include <algorithm>
#include <functional>
#include <QVector3D>
#include <QButtonGroup>
#include <QSettings>
#include <QToolButton>
#include <QGridLayout>
#include <QMap>
#include <cmath>
#include <QApplication>
#include <QEvent>
#include "eazyfiledialog.h"
#include <QListWidget>
#include <QMenu>
#include <QAction>
#include <QPainter>
#include <QFont>
#include <QPixmap>
#include <QIcon>

// ═══════════════════════════════════════════════════════════════
//  Plan pour les vues 3D (repère du STEP) : le brut du BLK FORM est
//  défini dans le repère machine (longueur en X machine). Le calcul se
//  fait donc comme pour le G-code, pièce tournée dans le repère machine,
//  puis les contours reviennent dans le repère du STEP pour l'affichage.
// ═══════════════════════════════════════════════════════════════
static Usinage3DPlan planPourVue(QJsonObject d, const CadDocument &doc, double R, const Orientation3D &orV)
{
    const bool tourne = !orV.identite() && orV.m[2][0] == 0 && orV.m[2][1] == 0 && orV.m[2][2] == 1;
    if (!tourne) return Usinage3DGenerator::plan(d, doc, R);
    CadDocument docM = doc;
    orV.appliquer(docM);
    QJsonArray cz;
    for (const QJsonValue &ct : d["contoursZone"].toArray()) {
        QJsonArray pa;
        for (const QJsonValue &p : ct.toArray()) {
            const QJsonArray a = p.toArray();
            const QVector3D q = orV.versMachine(QVector3D(a[0].toDouble(), a[1].toDouble(), a[2].toDouble()));
            pa.append(QJsonArray{q.x(), q.y(), q.z()});
        }
        cz.append(pa);
    }
    if (!cz.isEmpty()) d["contoursZone"] = cz;
    Usinage3DPlan pl = Usinage3DGenerator::plan(d, docM, R);
    auto versMod = [&orV](Contours2D &cs) {
        for (Contour2D &c : cs)
            for (QPointF &p : c) {
                const QVector3D q = orV.versModele(QVector3D(float(p.x()), float(p.y()), 0.0f));
                p = QPointF(q.x(), q.y());
            }
    };
    for (Couche3D &c : pl.couches) { versMod(c.ombre); versMod(c.aVider); }
    versMod(pl.limite);
    versMod(pl.zone);
    for (double *v : {pl.origine, pl.brutMin, pl.brutMax}) {
        const QVector3D q = orV.versModele(QVector3D(float(v[0]), float(v[1]), float(v[2])));
        v[0] = q.x(); v[1] = q.y(); v[2] = q.z();
    }
    for (int k = 0; k < 2; ++k)
        if (pl.brutMin[k] > pl.brutMax[k]) std::swap(pl.brutMin[k], pl.brutMax[k]);
    return pl;
}

namespace {
QLabel *section(const QString &t)
{
    auto *l = new QLabel(t);
    l->setStyleSheet("color:#3a8f34;font-size:15px;font-weight:700;letter-spacing:2px;padding-top:6px;");
    return l;
}
QFrame *ligne()
{
    auto *f = new QFrame; f->setFrameShape(QFrame::HLine);
    f->setStyleSheet("QFrame{background:#c8ccd8;}");
    return f;
}
// Survol d'un champ → clé d'aide
struct Survol : QObject {
    Usinage3DEditor *ed; QString cle;
    Survol(Usinage3DEditor *e, const QString &k, QObject *p) : QObject(p), ed(e), cle(k) {}
    bool eventFilter(QObject *, QEvent *ev) override {
        if (ev->type() == QEvent::Enter) emit ed->helpRequested(cle);
        if (ev->type() == QEvent::Leave) emit ed->helpRequested(QString());
        return false;
    }
};
} // namespace

// Molette sur un champ ou une liste : ne change PAS la valeur,
// elle fait défiler la page comme ailleurs.
struct SansMolette : QObject {
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override {
        if (e->type() != QEvent::Wheel) return false;
        for (QWidget *w = qobject_cast<QWidget*>(o); w; w = w->parentWidget())
            if (auto *sa = qobject_cast<QAbstractScrollArea*>(w)) {
                QCoreApplication::sendEvent(sa->verticalScrollBar(), e);
                break;
            }
        return true;
    }
};

// Champ numérique qui accepte le point ET la virgule (comme les autres
// units) : affichage avec un point, la virgule tapée devient un point.
struct SpinPoint : QDoubleSpinBox {
    SpinPoint() { setLocale(QLocale::c()); }
    QValidator::State validate(QString &txt, int &pos) const override {
        txt.replace(',', '.');
        return QDoubleSpinBox::validate(txt, pos);
    }
};

QDoubleSpinBox *Usinage3DEditor::champ(double val, double mini, double maxi, int dec, const QString &suffixe)
{
    auto *s = new SpinPoint;
    s->setRange(mini, maxi);
    s->setDecimals(dec);
    s->setValue(val);
    s->setSuffix(suffixe);
    s->setButtonSymbols(QAbstractSpinBox::NoButtons);
    connect(s, &QDoubleSpinBox::valueChanged, this, [this]{ if (!m_chargement) emit dataChanged(); });
    return s;
}

Usinage3DEditor::Usinage3DEditor(QWidget *parent) : QWidget(parent)
{
    setStyleSheet(
        "Usinage3DEditor { background:#D6D6D6; }"
        "QLabel { font-size:13pt; }"
        "QLineEdit, QDoubleSpinBox, QSpinBox { font-size:14pt; padding:3px 6px; background:#FFFFFF;"
        "  color:#0000CC; border:1px solid #909090; border-radius:3px; }"
        "QLineEdit:focus, QDoubleSpinBox:focus, QSpinBox:focus { border:2px solid #0000FF; }"
        "QPushButton { font-size:12pt; padding:6px 14px; }");

    auto *vl = new QVBoxLayout(this);
    vl->setContentsMargins(10, 8, 10, 8);
    vl->setSpacing(6);

    auto *titre = new QLabel("Usinage 3D");
    titre->setStyleSheet("font-size:15pt;font-weight:bold;color:#202020;");
    vl->addWidget(titre);
    m_titreBloc = titre;


    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    vl->addLayout(form);

    // ── MODÈLE 3D ─────────────────────────────────────────────
    form->addRow(section("MODÈLE 3D"));
    {
        auto *w = new QWidget; auto *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        m_fichier = new QLineEdit;
        m_fichier->setPlaceholderText("fichier STEP ou IGES");
        m_fichier->setReadOnly(true);
        auto *bParc = new QPushButton("Choisir…");
        m_bParc = bParc;
        h->addWidget(m_fichier, 1); h->addWidget(bParc);
        form->addRow("Fichier", w);
        connect(bParc, &QPushButton::clicked, this, &Usinage3DEditor::choisirFichier);
    }
    m_infoFichier = new QLabel;
    m_infoFichier->setStyleSheet("color:#505050;font-size:11pt;");
    m_infoFichier->setWordWrap(true);
    form->addRow("", m_infoFichier);
    {
        auto *b3d = new QPushButton("Vue 3D — choisir la zone (arêtes / faces)");
        b3d->setMinimumHeight(40);
        form->addRow("", b3d);
        connect(b3d, &QPushButton::clicked, this, &Usinage3DEditor::ouvrirVue3D);
    }
    {   // Clic dans la vue 3D de droite : zone (vert) ou cavités exclues (rouge)
        auto *w = new QWidget; auto *hm = new QHBoxLayout(w); hm->setContentsMargins(0, 0, 0, 0);
        m_bModeZone = new QPushButton(QString::fromUtf8("Zone (vert)"));
        m_bModeExcl = new QPushButton(QString::fromUtf8("Exclure cavités (rouge)"));
        for (QPushButton *b : {m_bModeZone, m_bModeExcl}) { b->setCheckable(true); b->setMinimumHeight(34); hm->addWidget(b); }
        m_bModeZone->setStyleSheet("QPushButton{font-size:11pt;} QPushButton:checked{background:#2a9a3a;color:white;font-weight:bold;}");
        m_bModeExcl->setStyleSheet("QPushButton{font-size:11pt;} QPushButton:checked{background:#C83228;color:white;font-weight:bold;}");
        m_bModeZone->setChecked(true);
        auto *grpM = new QButtonGroup(w); grpM->addButton(m_bModeZone, 0); grpM->addButton(m_bModeExcl, 1); grpM->setExclusive(true);
        form->addRow(QString::fromUtf8("Clic en 3D"), w);
        connect(grpM, &QButtonGroup::idClicked, this, [this](int id){
            if (m_vue) m_vue->setModeExclure(id == 1);
            cacherCouches();
        });
        m_bRecalc = new QPushButton(QString::fromUtf8("Recalculer les couches"));
        m_bRecalc->setMinimumHeight(34);
        m_bRecalc->setStyleSheet("QPushButton{font-size:11pt;color:#3070E0;font-weight:bold;}");
        form->addRow("", m_bRecalc);
        connect(m_bRecalc, &QPushButton::clicked, this, &Usinage3DEditor::majVueMaintenant);
    }
    {   // Cases « Afficher » de la vue 3D : couches d'ébauche, de finition, pavé de surfaçage
        auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0);
        m_cbEb   = new QCheckBox(QString::fromUtf8("Ébauche (orange)"));
        m_cbFin  = new QCheckBox(QString::fromUtf8("Finition (vert)"));
        m_cbPave = new QCheckBox(QString::fromUtf8("Surfaçage (bleu)"));
        for (QCheckBox *c : {m_cbEb, m_cbFin, m_cbPave}) { c->setChecked(true); c->setStyleSheet("font-size:11pt;"); h->addWidget(c); }
        // G0 du chemin outil (traits rouges) : on peut les cacher pour mieux voir les passes
        m_cbG0 = new QCheckBox(QString::fromUtf8("G0 (rouge)"));
        m_cbG0->setChecked(QSettings("EazyNC", "EazyNC").value("u3d/afficherG0", true).toBool());
        m_cbG0->setStyleSheet("font-size:11pt;");
        m_cbG0->setToolTip(QString::fromUtf8("Afficher les déplacements rapides (G0) du chemin outil"));
        h->addWidget(m_cbG0);
        h->addStretch();
        form->addRow(QString::fromUtf8("Afficher"), w);
        for (QCheckBox *c : {m_cbEb, m_cbFin, m_cbPave})
            connect(c, &QCheckBox::toggled, this, [this]{
                if (m_vue) m_vue->setAffichage(m_cbEb->isChecked(), m_cbFin->isChecked(), m_cbPave->isChecked());
            });
        connect(m_cbG0, &QCheckBox::toggled, this, [this](bool on){
            QSettings("EazyNC", "EazyNC").setValue("u3d/afficherG0", on);
            if (m_vue && m_cheminAffiche) m_vue->setChemin(m_cheminCoupe, on ? m_cheminRapide : QVector<QVector3D>(), m_cheminCol);
        });
    }
    m_zBas = champ(0.0, -1000.0, 1000.0, 3, " mm");
    m_decoupe = champ(0.5, 0.0, 20.0, 2, " mm");
    connect(m_zBas, &QDoubleSpinBox::valueChanged, this, [this](double v){
        if (m_chargement) return;
        const QJsonArray o = m_d["origine"].toArray();
        m_zBasModele = (m_pouce ? v * Unites::MM_PAR_POUCE : v) + (o.size() == 3 ? o[2].toDouble() : 0.0);
    });

    // ── ORIGINE PIÈCE ET BRUT ─────────────────────────────────
    { QWidget *lg = ligne(); form->addRow(lg); m_lignesOrig << lg; }
    form->addRow(section("ORIGINE PIÈCE ET BRUT"));
    {
        auto *w = new QWidget; auto *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        auto *pave = new QWidget; auto *g = new QGridLayout(pave);
        g->setSpacing(3); g->setContentsMargins(0, 0, 0, 0);
        m_grpOrig = new QButtonGroup(this);
        m_grpOrig->setExclusive(true);
        static const char *sym[9] = {"↙", "↓", "↘", "←", "●", "→", "↖", "↑", "↗"};
        for (int p = 1; p <= 9; ++p) {
            auto *b = new QToolButton;
            b->setText(QString::fromUtf8(sym[p - 1]));
            b->setCheckable(true);
            b->setFixedSize(46, 40);
            b->setStyleSheet("QToolButton{font-size:16pt;background:#F0F0F0;border:1px solid #909090;}"
                             "QToolButton:checked{background:#3070E0;color:white;}");
            m_grpOrig->addButton(b, p);
            g->addWidget(b, 2 - (p - 1) / 3, (p - 1) % 3);      // 7 8 9 en haut
        }
        h->addWidget(pave);
        auto *col = new QFormLayout;
        m_refOrig = new QComboBox; m_refOrig->addItems({"du brut", "de la pièce"});
        m_zOrig = new QComboBox;
        m_zOrig->addItems({"dessus du brut", "dessus de la pièce", "dessous de la pièce"});
        col->addRow("X0 Y0 : coin / milieu", m_refOrig);
        col->addRow("Z0 sur le", m_zOrig);
        h->addLayout(col, 1);
        form->addRow("Origine", w);
        m_lignesOrig << w;
        connect(m_grpOrig, &QButtonGroup::idClicked, this, [this]{ majOrigine(); });
        connect(m_refOrig, &QComboBox::currentIndexChanged, this, [this]{ majOrigine(); });
        connect(m_zOrig, &QComboBox::currentIndexChanged, this, [this]{ majOrigine(); });
    }
    m_modeBrut = new QComboBox;
    m_modeBrut->addItems({"autour de la pièce (surépaisseurs)", "dimensions fixes (planche)"});
    form->addRow("Brut", m_modeBrut);
    m_bSx = champ(5.0, 0, 500, 2, " mm");  m_bSy = champ(5.0, 0, 500, 2, " mm");
    m_bZp = champ(1.0, 0, 500, 2, " mm");  m_bZm = champ(3.0, 0, 500, 2, " mm");
    m_bL = champ(220.0, 0, 5000, 2, " mm"); m_bW = champ(70.0, 0, 5000, 2, " mm");
    m_bH = champ(15.0, 0, 1000, 2, " mm");
    form->addRow("Surép. en X (chaque côté)", m_bSx);
    form->addRow("Surép. en Y (chaque côté)", m_bSy);
    form->addRow("Surép. au-dessus", m_bZp);
    form->addRow("Surép. en dessous", m_bZm);
    form->addRow("Longueur X", m_bL);
    form->addRow("Largeur Y", m_bW);
    form->addRow("Épaisseur Z", m_bH);
    m_formBrut = form;
    m_lignesOrig << m_modeBrut << m_bSx << m_bSy << m_bZp << m_bZm << m_bL << m_bW << m_bH;
    for (QDoubleSpinBox *s : {m_bSx, m_bSy, m_bZp, m_bZm, m_bL, m_bW, m_bH})
        connect(s, &QDoubleSpinBox::valueChanged, this, [this]{ if (!m_chargement) majOrigine(); });
    connect(m_modeBrut, &QComboBox::currentIndexChanged, this, [this]{ majOrigine(); });
    m_infoBrut = new QLabel;
    m_infoBrut->setStyleSheet("color:#205080;font-size:11pt;");
    m_infoBrut->setWordWrap(true);
    form->addRow("", m_infoBrut);
    {
        auto *bBlk = new QPushButton("Remplir le BLK FORM avec ce brut");
        bBlk->setMinimumHeight(38);
        form->addRow("", bBlk);
        m_lignesOrig << bBlk;
        connect(bBlk, &QPushButton::clicked, this, [this]{
            if (!assurerBBox()) return;
            majOrigine();
            const QJsonArray o = m_d["origine"].toArray(), a = m_d["brutMin"].toArray(), b = m_d["brutMax"].toArray();
            if (o.size() != 3 || a.size() != 3 || b.size() != 3) return;
            auto r = [](double v){ return qRound(v * 1000.0) / 1000.0; };
            QJsonObject lim;
            lim["xMinus"] = r(a[0].toDouble() - o[0].toDouble()); lim["xPlus"] = r(b[0].toDouble() - o[0].toDouble());
            lim["yMinus"] = r(a[1].toDouble() - o[1].toDouble()); lim["yPlus"] = r(b[1].toDouble() - o[1].toDouble());
            lim["zMinus"] = r(a[2].toDouble() - o[2].toDouble()); lim["zPlus"] = r(b[2].toDouble() - o[2].toDouble());
            emit remplirBlkForm(lim);
            m_infoBrut->setText(m_infoBrut->text() + QString::fromUtf8("\n✔ BLK FORM rempli."));
        });
    }

    // ── OPÉRATIONS ────────────────────────────────────────────
    //  Une opération = un cycle + un outil + SA zone (faces cliquées).
    //  On ajoute un cycle par la barre des familles au-dessus de la vue 3D.
    { QWidget *lg = ligne(); form->addRow(lg); m_cacheOps << lg; }
    { QWidget *sc = section(QString::fromUtf8("OPÉRATIONS")); form->addRow(sc); m_cacheOps << sc; }
    m_listeOps = new QListWidget;
    m_listeOps->setIconSize(QSize(34, 34));
    m_listeOps->setMinimumHeight(4 * 50 + 6);
    m_listeOps->setStyleSheet(
        "QListWidget{background:#FFFFFF;border:1px solid #909090;font-size:11pt;}"
        "QListWidget::item{padding:4px;border-bottom:1px solid #E0E0E0;color:#202020;}"
        "QListWidget::item:selected{background:#EEFAEE;color:#101010;border:2px solid #1F9E1F;}");
    form->addRow(m_listeOps);
    m_cacheOps << m_listeOps;
    connect(m_listeOps, &QListWidget::currentRowChanged, this, [this](int r){
        if (m_majListe || r < 0) return;
        choisirOperation(r);
    });
    {
        auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0);
        m_bHaut  = new QPushButton(QString::fromUtf8("▲ Monter"));
        m_bBas   = new QPushButton(QString::fromUtf8("▼ Descendre"));
        m_bDup   = new QPushButton(QString::fromUtf8("Dupliquer"));
        m_bSuppr = new QPushButton(QString::fromUtf8("Supprimer"));
        auto *bEF = new QPushButton(QString::fromUtf8("+ Ébauche + Finition"));
        for (QPushButton *b : {m_bHaut, m_bBas, m_bDup, m_bSuppr, bEF}) {
            b->setMinimumHeight(32); b->setStyleSheet("QPushButton{font-size:10pt;padding:4px 8px;}"); h->addWidget(b);
        }
        form->addRow(w);
        m_cacheOps << w;
        // Un bloc 3D = une opération (softkeys de la famille 3D) : pas de liste
        for (QWidget *x : std::as_const(m_cacheOps)) form->setRowVisible(x, false);
        auto deplacer = [this](int de, int vers) {
            if (de < 0 || vers < 0 || de >= m_ops.size() || vers >= m_ops.size()) return;
            sauverOpCourante();
            const QJsonValue v = m_ops[de];
            m_ops.removeAt(de); m_ops.insert(vers, v);
            m_opCour = -1;
            majListeOps();
            choisirOperation(vers);
            emit dataChanged();
        };
        connect(m_bHaut, &QPushButton::clicked, this, [this, deplacer]{ deplacer(m_opCour, m_opCour - 1); });
        connect(m_bBas,  &QPushButton::clicked, this, [this, deplacer]{ deplacer(m_opCour, m_opCour + 1); });
        connect(m_bDup, &QPushButton::clicked, this, [this]{
            if (m_opCour < 0) return;
            sauverOpCourante();
            const QJsonValue copie = m_ops.at(m_opCour);
            m_ops.insert(m_opCour + 1, copie);
            const int n = m_opCour + 1;
            m_opCour = -1;
            majListeOps(); choisirOperation(n);
            emit dataChanged();
        });
        connect(m_bSuppr, &QPushButton::clicked, this, [this]{
            if (m_opCour < 0 || m_opCour >= m_ops.size()) return;
            m_ops.removeAt(m_opCour);
            const int n = qMin(m_opCour, int(m_ops.size()) - 1);
            m_opCour = -1;
            majListeOps();
            if (n >= 0) choisirOperation(n); else { m_grpEb->setVisible(false); m_grpFin->setVisible(false); m_grpCt->setVisible(false); majInfoFonds(); }
            emit dataChanged();
        });
        connect(bEF, &QPushButton::clicked, this, &Usinage3DEditor::ajouterEbaucheFinition);
    }

    // ── RÉGLAGES DE L'OPÉRATION CHOISIE ───────────────────────
    form->addRow(ligne());
    m_titreOp = section(QString::fromUtf8("RÉGLAGES DE L'OPÉRATION"));
    form->addRow(m_titreOp);
    m_infoZoneOp = new QLabel;
    m_infoZoneOp->setStyleSheet("color:#205080;font-size:11pt;");
    m_infoZoneOp->setWordWrap(true);
    {
        auto *w = new QWidget; auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0);
        auto *bEff = new QPushButton(QString::fromUtf8("Toute la pièce"));
        bEff->setToolTip(QString::fromUtf8("Efface la zone de cette opération : elle usine toute la pièce"));
        bEff->setStyleSheet("QPushButton{font-size:10pt;padding:4px 8px;}");
        auto *bRel = new QPushButton(QString::fromUtf8("Zone auto ▾"));
        bRel->setToolTip(QString::fromUtf8("Zones automatiques :\n"
                                           "• Contour du relief : silhouette de ce qui dépasse du fond plat (personnage d'un portrait)\n"
                                           "• Parties non planes : tout sauf les grandes surfaces planes (pour la boule)\n"
                                           "• Parties planes : fond, dessus du cadre... (fraise plate à grand pas)"));
        bRel->setStyleSheet("QPushButton{font-size:10pt;padding:4px 8px;}");
        h->addWidget(m_infoZoneOp, 1); h->addWidget(bRel); h->addWidget(bEff);
        form->addRow("Zone", w);
        auto *menuZ = new QMenu(bRel);
        auto choisir = [this](const QString &type, const QString &titre, const QString &texte, double defaut) {
            if (m_opCour < 0 || m_opCour >= m_ops.size()) return;
            QJsonObject o = m_ops[m_opCour].toObject();
            bool ok = false;
            const double ancien = (typeZone(o) == type) ? o.value("debordRelief").toDouble(defaut) : defaut;
            const double debAff = QInputDialog::getDouble(this, titre, Unites::texte(texte),
                Unites::aff(ancien), Unites::aff(-5.0), Unites::aff(20.0), m_pouce ? 3 : 1, &ok);
            if (!ok) return;
            const double deb = Unites::lireMm(debAff, ancien);         // affiché -> mm
            o.remove("facesZone"); o.remove("contoursZone"); o.remove("zoneRelief");
            o["zoneAuto"] = type; o["debordRelief"] = deb;
            m_ops[m_opCour] = o;
            m_zBasModele = (m_doc && !m_doc->mesh.isEmpty()) ? double(m_doc->bbMin[2]) : 0.0;   // dessous de la pièce
            majOrigine();
            m_selAJour = true;
            majInfoFonds(); majListeOps();
            emit dataChanged();
            if (m_tmrVue) m_tmrVue->start(50);
        };
        menuZ->addAction(QString::fromUtf8("Contour du relief"), this, [choisir]{
            choisir("relief", QString::fromUtf8("Contour du relief"),
                    QString::fromUtf8("Débord autour de la silhouette (mm) :\nl'outil travaille jusqu'à cette distance au-delà du pied du relief."), 1.0); });
        menuZ->addAction(QString::fromUtf8("Parties non planes (boule)"), this, [choisir]{
            choisir("nonplanes", QString::fromUtf8("Parties non planes"),
                    QString::fromUtf8("Débord sur les parties planes (mm) :\nrecouvrement avec la finition des plats."), 1.0); });
        menuZ->addAction(QString::fromUtf8("Parties planes (fraise plate)"), this, [choisir]{
            choisir("planes", QString::fromUtf8("Parties planes"),
                    QString::fromUtf8("Débord (mm, négatif = rentrer dans les plats) :"), 0.0); });
        bRel->setMenu(menuZ);
        connect(bEff, &QPushButton::clicked, this, [this]{
            if (m_opCour < 0 || m_opCour >= m_ops.size()) return;
            QJsonObject o = m_ops[m_opCour].toObject();
            o.remove("facesZone"); o.remove("contoursZone"); o.remove("zoneRelief"); o.remove("zoneAuto");
            m_ops[m_opCour] = o;
            m_zBasModele = 0.0;
            m_selAJour = true;
            majInfoFonds(); majListeOps();
            emit dataChanged();
            if (m_tmrVue) m_tmrVue->start(50);
        });
    }
    form->addRow("Z bas de l'usinage", m_zBas);
    form->addRow("Découper plus bas de", m_decoupe);

    // Outil + paramètres de coupe, dans le formulaire du groupe (ébauche ou finition)
    auto outil = [this](QFormLayout *f, const QString &lib, QLineEdit *&t, QLabel *&nom) {
        auto *w = new QWidget; auto *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        t = new QLineEdit; t->setMaximumWidth(90); t->setPlaceholderText("T");
        nom = new QLabel;
        nom->setStyleSheet("background:#FFFFFF;color:#204060;font-weight:bold;font-size:12pt;"
                           "border:1px solid #909090;border-radius:3px;padding:2px 6px;");
        auto *bTab = new QPushButton("Tableau outils…");
        poserLogoTableauOutil(bTab);
        bTab->setMinimumHeight(32);
        h->addWidget(t); h->addWidget(nom, 1); h->addWidget(bTab);
        f->addRow(lib, w);
        QLineEdit *tt = t; QLabel *nn = nom;
        connect(bTab, &QPushButton::clicked, this, [this, tt]{
            auto *dlg = new ToolTableDialog(this);
            dlg->setByName(false);
            dlg->setLectureSeule(true);           // Programmation : choix seulement
            dlg->setModeChoix(true);
            dlg->allerAOutil(tt->text().trimmed().toInt());
            dlg->setAttribute(Qt::WA_DeleteOnClose);
            connect(dlg, &ToolTableDialog::toolSelected, this, [tt](const ToolData &td){
                tt->setText(QString::number(td.T));
            });
            dlg->exec();
        });
        connect(t, &QLineEdit::textChanged, this, [this, tt, nn]{
            majNomOutil(tt, nn);
            if (!m_chargement) { majListeOps(); emit dataChanged(); }
        });
    };
    auto coupe = [this](QFormLayout *f, Coupe3D &c, QLineEdit *t, double sv, double fv, double fpv) {
        c.t = t;
        auto ligneMode = [this, f](const QString &lib, QDoubleSpinBox *&v, QComboBox *&m,
                                   const QStringList &modes, double val) {
            auto *w = new QWidget; auto *h = new QHBoxLayout(w);
            h->setContentsMargins(0, 0, 0, 0);
            v = champ(val, 0, 60000, 3, "");
            m = new QComboBox; m->addItems(modes); m->setMinimumWidth(150);
            h->addWidget(v, 1); h->addWidget(m);
            f->addRow(lib, w);
            connect(m, &QComboBox::currentIndexChanged, this, [this]{
                majCalculs(); if (!m_chargement) emit dataChanged(); });
        };
        const QStringList mS = {"S  tr/min", "Vc  m/min"};
        const QStringList mF = {"F  mm/min", "Fu  mm/tr", "Fz  mm/dent"};
        ligneMode("Broche", c.s, c.ms, mS, sv);
        ligneMode("Avance", c.f, c.mf, mF, fv);
        ligneMode("Avance de plongée", c.fp, c.mfp, mF, fpv);
        c.calc = new QLabel;
        c.calc->setStyleSheet("color:#205080;font-size:11pt;");
        f->addRow("", c.calc);
        for (QDoubleSpinBox *x : {c.s, c.f, c.fp})
            connect(x, &QDoubleSpinBox::valueChanged, this, &Usinage3DEditor::majCalculs);
        connect(t, &QLineEdit::textChanged, this, &Usinage3DEditor::majCalculs);
        c.f->installEventFilter(new Survol(this, "avance", c.f));
        c.fp->installEventFilter(new Survol(this, "avance_plongee", c.fp));
    };
    auto groupe = [form](QWidget *&g) {
        g = new QWidget;
        auto *f = new QFormLayout(g);
        f->setContentsMargins(0, 0, 0, 0);
        f->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        f->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->addRow(g);
        return f;
    };

    // ── Opération d'ÉBAUCHE ──
    {
        QFormLayout *f = groupe(m_grpEb);
        m_formEb = f;
        outil(f, "Outil d'ébauche", m_outilEb, m_nomEb);
        coupe(f, m_cEb, m_outilEb, 8000, 1200, 400);
        m_passeEb   = champ(2.0, 0.05, 50.0, 2, " mm");
        m_recouvrement = new QSpinBox;
        m_recouvrement->setRange(5, 95); m_recouvrement->setValue(40); m_recouvrement->setSuffix(" %");
        m_recouvrement->setButtonSymbols(QAbstractSpinBox::NoButtons);
        connect(m_recouvrement, &QSpinBox::valueChanged, this, [this]{ if (!m_chargement) emit dataChanged(); });
        m_surepLat  = champ(0.3, 0.0, 10.0, 2, " mm");
        m_surepFond = champ(0.2, 0.0, 10.0, 2, " mm");
        f->addRow("Profondeur de passe", m_passeEb);
        f->addRow("Recouvrement", m_recouvrement);
        m_sensEb = new QComboBox;
        m_sensEb->addItems({QString::fromUtf8("Avalant"), QString::fromUtf8("Opposition"), QString::fromUtf8("Les deux (aller-retour)")});
        m_sensEb->setStyleSheet("font-size:12pt;");
        connect(m_sensEb, &QComboBox::currentIndexChanged, this, [this]{ if (!m_chargement) emit dataChanged(); });
        f->addRow(QString::fromUtf8("Sens d'usinage"), m_sensEb);
        f->addRow("Surépaisseur latérale", m_surepLat);
        f->addRow("Surépaisseur de fond", m_surepFond);
        m_passeEb->installEventFilter(new Survol(this, "prof_passe", m_passeEb));
        m_recouvrement->installEventFilter(new Survol(this, "recouvrement", m_recouvrement));
        m_surepLat->installEventFilter(new Survol(this, "surep_lat", m_surepLat));
        m_surepFond->installEventFilter(new Survol(this, "surep_fond", m_surepFond));
        auto *bC = new QPushButton("Voir les couches d'ébauche");
        m_bCouches = bC;
        bC->setMinimumHeight(38);
        f->addRow("", bC);
        m_infoCouches = new QLabel;
        m_infoCouches->setStyleSheet("color:#205080;font-size:11pt;");
        m_infoCouches->setWordWrap(true);
        f->addRow("", m_infoCouches);
        connect(bC, &QPushButton::clicked, this, &Usinage3DEditor::voirCouches);
    }

    // ── Contournage : réglages en plus de l'outil / passe / surépaisseur (groupe ébauche) ──
    {
        QFormLayout *f = groupe(m_grpCt);
        m_cbFinCt = new QCheckBox(QString::fromUtf8("Finition de contour : une passe à 0 mm sur toute la hauteur"));
        m_cbFinCt->setStyleSheet("font-size:12pt;");
        m_cbFinCt->setChecked(true);
        f->addRow("", m_cbFinCt);
        m_avFinCt = champ(0.0, 0.0, 20000.0, 3, "");
        m_avFinCt->setToolTip(QString::fromUtf8("Même unité que l'avance (mm/min, mm/tr ou mm/dent). 0 = même avance que l'ébauche."));
        f->addRow(QString::fromUtf8("Avance de finition"), m_avFinCt);
        m_sensCt = new QComboBox;
        m_sensCt->addItems({QString::fromUtf8("Avalant (concordance)"), QString::fromUtf8("Opposition")});
        m_sensCt->setStyleSheet("font-size:12pt;");
        f->addRow(QString::fromUtf8("Mode"), m_sensCt);
        m_rEntreeCt = champ(3.0, 0.5, 50.0, 1, " mm");
        f->addRow(QString::fromUtf8("Entrée / sortie en arc, rayon"), m_rEntreeCt);
        auto *n = new QLabel(QString::fromUtf8("Contour pris dans le modèle 3D à Z bas (la pièce, ou les faces choisies) — même origine et même brut que l'ébauche."));
        n->setWordWrap(true);
        n->setStyleSheet("color:#6a7090;font-size:10pt;font-style:italic;");
        f->addRow("", n);
        connect(m_cbFinCt, &QCheckBox::toggled, this, [this](bool on){
            m_avFinCt->setEnabled(on);
            if (!m_chargement) emit dataChanged();
        });
        connect(m_sensCt, &QComboBox::currentIndexChanged, this, [this]{ if (!m_chargement) emit dataChanged(); });
    }

    // ── Opération de FINITION ──
    {
        QFormLayout *f = groupe(m_grpFin);
        m_formFin = f;
        m_stratFin = new QComboBox;
        m_stratFin->addItems({QString::fromUtf8("Finition Z constant (parois raides)"),
                              QString::fromUtf8("Finition balayage (dessus peu pentus)"),
                              QString::fromUtf8("Finition Z constant puis balayage"),
                              QString::fromUtf8("Finition mixte (Z constant sur les parois, balayage ailleurs)")});
        m_stratFin->setStyleSheet("font-size:12pt;");
        f->addRow(QString::fromUtf8("Cycle"), m_stratFin);
        outil(f, "Outil de finition", m_outilFin, m_nomFin);
        coupe(f, m_cFin, m_outilFin, 10000, 1500, 400);
        m_passeFin = champ(0.5, 0.01, 20.0, 2, " mm");
        m_pasFin   = champ(0.3, 0.01, 20.0, 2, " mm");
        f->addRow("Profondeur de passe", m_passeFin);
        {   // Pas (écart entre passes) + hauteur de crête que ça donne avec l'outil
            m_lignePas = new QWidget; auto *hp = new QHBoxLayout(m_lignePas); hp->setContentsMargins(0, 0, 0, 0); hp->setSpacing(10);
            m_lblCrete = new QLabel;
            m_lblCrete->setStyleSheet("color:#6a7090;font-size:10pt;font-style:italic;");
            hp->addWidget(m_pasFin, 1); hp->addWidget(m_lblCrete);
            f->addRow("Pas", m_lignePas);
            connect(m_pasFin, &QDoubleSpinBox::valueChanged, this, [this]{ majChampsFin(); });
            connect(m_outilFin, &QLineEdit::textChanged, this, [this]{ majChampsFin(); });
        }
        {   // Reprise : seulement là où les opérations d'avant ont laissé de la matière
            auto *w = new QWidget; auto *hp = new QHBoxLayout(w); hp->setContentsMargins(0, 0, 0, 0);
            m_cbReprise = new QCheckBox(QString::fromUtf8("Seulement la matière restante, plus de"));
            m_cbReprise->setStyleSheet("font-size:12pt;");
            m_cbReprise->setToolTip(QString::fromUtf8("Reprise : la matière laissée par les opérations précédentes (blocs d'avant) est calculée ;\n"
                                                      "cette finition ne passe que là où il en reste plus que le seuil\n"
                                                      "(ex. : copier le bloc de la boule, mettre une fraise plus petite, cocher)."));
            m_seuilReprise = champ(0.05, 0.005, 5.0, 3, " mm");
            hp->addWidget(m_cbReprise); hp->addWidget(m_seuilReprise, 1);
            f->addRow(QString::fromUtf8("Reprise"), w);
            m_seuilReprise->setEnabled(false);
            connect(m_cbReprise, &QCheckBox::toggled, this, [this](bool on){
                m_seuilReprise->setEnabled(on);
                if (!m_chargement) { majListeOps(); emit dataChanged(); }
            });
        }
        m_angleSep = champ(35.0, 5.0, 85.0, 0, QString::fromUtf8(" °"));
        m_angleSep->setToolTip(QString::fromUtf8("Pente au-dessus de laquelle on passe en Z constant (les deux finitions se recouvrent d'environ 1 mm)"));
        f->addRow(QString::fromUtf8("Angle de séparation"), m_angleSep);
        {
            auto *w = new QWidget; auto *hp = new QHBoxLayout(w); hp->setContentsMargins(0, 0, 0, 0);
            m_cbProf = new QCheckBox(QString::fromUtf8("Passes en profondeur, max"));
            m_cbProf->setStyleSheet("font-size:12pt;");
            m_cbProf->setToolTip(QString::fromUtf8("Le balayage est refait de haut en bas par couches (à plat sous la couche),\n"
                                                   "pour ne pas prendre toute la matière d'un coup sans ébauche avant."));
            m_passeProf = champ(1.0, 0.1, 20.0, 2, " mm");
            hp->addWidget(m_cbProf); hp->addWidget(m_passeProf, 1);
            // Réglages avancés repliés (passes en profondeur)
            m_btnAvFin = new QToolButton;
            m_btnAvFin->setText(QString::fromUtf8("Avancé ▸"));
            m_btnAvFin->setCheckable(true);
            m_btnAvFin->setStyleSheet("font-size:11pt;");
            f->addRow("", m_btnAvFin);
            connect(m_btnAvFin, &QToolButton::toggled, this, [this](bool on){
                m_btnAvFin->setText(on ? QString::fromUtf8("Avancé ▾") : QString::fromUtf8("Avancé ▸"));
                majChampsFin();
            });
            m_ligneProf = w;
            f->addRow(QString::fromUtf8("Balayage"), w);
            connect(m_cbProf, &QCheckBox::toggled, this, [this](bool on){
                m_passeProf->setEnabled(on);
                if (!m_chargement) { majListeOps(); emit dataChanged(); }
            });
        }
        {   // Parcours du balayage : une seule ligne, 3 choix
            auto *w = new QWidget; auto *hp = new QHBoxLayout(w); hp->setContentsMargins(0, 0, 0, 0); hp->setSpacing(6);
            m_motifBal = new QComboBox; m_motifBal->addItems({QString::fromUtf8("Lignes"), QString::fromUtf8("Escargot"), QString::fromUtf8("Écart constant")});
            m_motifBal->setToolTip(QString::fromUtf8("Écart constant : passes à la même distance les unes des autres LE LONG de la surface (plat et pentes), reliées en spirale"));
            m_sensBal = new QComboBox; m_sensBal->addItems({QString::fromUtf8("Aller-retour"), QString::fromUtf8("Avalant"), QString::fromUtf8("Opposition")});
            m_angleBal = champ(-1.0, -1.0, 179.0, 0, QString::fromUtf8(" °"));
            m_angleBal->setSpecialValueText(QString::fromUtf8("auto"));
            m_angleBal->setToolTip(QString::fromUtf8("Angle des lignes : 0 = selon X, 90 = selon Y, auto = dans la plus grande longueur"));
            m_departEsc = new QComboBox; m_departEsc->addItems({QString::fromUtf8("De l'extérieur"), QString::fromUtf8("Du centre")});
            for (QComboBox *c : {m_motifBal, m_sensBal, m_departEsc}) c->setStyleSheet("font-size:12pt;");
            auto *la = new QLabel(QString::fromUtf8("Angle")); m_lblAngleBal = la;
            auto *ld = new QLabel(QString::fromUtf8("Départ")); m_lblDepEsc = ld;
            hp->addWidget(m_motifBal); hp->addWidget(m_sensBal);
            hp->addWidget(la); hp->addWidget(m_angleBal);
            hp->addWidget(ld); hp->addWidget(m_departEsc);
            hp->addStretch(1);
            f->addRow(QString::fromUtf8("Parcours"), w);
            auto chg = [this]{
                majParcours();
                if (m_titreBloc && m_opCour >= 0) m_titreBloc->setText(Usinage3DGenerator::nomBloc(opCourante()));
                if (!m_chargement) { majListeOps(); emit dataChanged(); }
            };
            connect(m_motifBal, &QComboBox::currentIndexChanged, this, chg);
            connect(m_sensBal, &QComboBox::currentIndexChanged, this, chg);
            connect(m_departEsc, &QComboBox::currentIndexChanged, this, chg);
            connect(m_angleBal, &QDoubleSpinBox::valueChanged, this, [this]{ if (!m_chargement) emit dataChanged(); });
            majParcours();
        }
        auto *bord = new QLabel(QString::fromUtf8("Bord de zone : arrêt au bord des faces choisies (point de contact), sortie dans le prolongement de la surface"));
        bord->setWordWrap(true);
        bord->setStyleSheet("color:#6a7090;font-size:10pt;font-style:italic;");
        f->addRow("", bord);
        connect(m_stratFin, &QComboBox::currentIndexChanged, this, [this](int i){
            m_angleSep->setEnabled(i == 3);
            majChampsFin();
            m_cbProf->setEnabled(i != 0);                  // Z constant : déjà par couches
            majParcours();
            m_passeProf->setEnabled(i != 0 && m_cbProf->isChecked());
            if (m_chargement) return;
            majListeOps();
            if (m_opCour >= 0) {
                m_titreOp->setText(QString::fromUtf8("RÉGLAGES"));
                if (m_titreBloc) m_titreBloc->setText(Usinage3DGenerator::nomBloc(opCourante()));
            }
            emit dataChanged();
        });
    }
    m_grpEb->setVisible(false); m_grpFin->setVisible(false); m_grpCt->setVisible(false);

    // ── VALIDER : calcul du chemin outil de ce bloc ──
    m_bValider = new QPushButton(QString::fromUtf8("✔  Valider : calculer le chemin outil"));
    m_bValider->setMinimumHeight(46);
    m_bValider->setStyleSheet("QPushButton{font-size:13pt;font-weight:bold;color:#FFFFFF;background:#2E8B3A;"
                              "border:1px solid #1E6B2A;border-radius:4px;}"
                              "QPushButton:hover{background:#38A047;}QPushButton:pressed{background:#1E6B2A;}");
    vl->addWidget(m_bValider);
    connect(m_bValider, &QPushButton::clicked, this, &Usinage3DEditor::validerDemande);
    m_infoChemin = new QLabel;
    m_infoChemin->setStyleSheet("color:#205080;font-size:11pt;");
    m_infoChemin->setWordWrap(true);
    vl->addWidget(m_infoChemin);
    // réglage changé : le chemin affiché n'est plus le bon
    connect(this, &Usinage3DEditor::dataChanged, this, [this]{
        if (m_chargement || !m_cheminAffiche) return;
        effacerChemin(QString::fromUtf8("<span style='color:#B06000;'>Réglages changés : « Valider » pour recalculer le chemin outil</span>"));
    });

    auto *note = new QLabel(QString::fromUtf8(
        "Là où l'outil d'ébauche est trop gros pour passer, l'ébauche laisse plus de matière ;\n"
        "la finition en tient compte."));
    note->setStyleSheet("color:#6a7090;font-size:10pt;font-style:italic;");
    vl->addWidget(note);
    vl->addStretch();

    auto *sm = new SansMolette(this);
    for (auto *w : findChildren<QAbstractSpinBox*>()) { w->installEventFilter(sm); w->setFocusPolicy(Qt::StrongFocus); }
    for (auto *w : findChildren<QComboBox*>())        { w->installEventFilter(sm); w->setFocusPolicy(Qt::StrongFocus); }

    charger(QJsonObject());
}

void Usinage3DEditor::majNomOutil(QLineEdit *t, QLabel *nom)
{
    bool ok = false;
    const int n = t->text().trimmed().toInt(&ok);
    QString s;
    if (ok && n > 0)
        if (const ToolData *td = ToolDatabase::instance().toolByT(n)) s = td->description;
    nom->setText(s);
}

void Usinage3DEditor::choisirFichier()
{
    const QString dep = m_fichier->text().isEmpty() ? dossierProgrammesDefaut()
                                                    : QFileInfo(m_fichier->text()).absolutePath();
    const QString f = EazyFileDialog::ouvrir(this, "Modèle 3D", dep, {"step", "stp", "iges", "igs", "stl"}, "STEP");
    if (f.isEmpty()) return;
    if (f != m_fichier->text()) {
        for (const char *k : {"facesFonds", "zFonds", "facesZone", "contoursZone", "zFondsAuto", "bbMin", "bbMax",
                              "origine", "brutMin", "brutMax", "facesExclues"}) m_d.remove(QString::fromLatin1(k));
        sauverOpCourante();
        for (int i = 0; i < m_ops.size(); ++i) {           // autre pièce : les zones ne valent plus rien
            QJsonObject o = m_ops[i].toObject();
            o.remove("facesZone"); o.remove("contoursZone"); o.remove("zBasModele"); o.remove("zBas");
            m_ops[i] = o;
        }
        m_zBasModele = 0.0;
        majListeOps();
    }
    m_fichier->setText(f);
    majInfoFonds();
    if (!m_chargement) emit dataChanged();
    // le fichier choisi s'ouvre tout de suite dans la visionneuse 3D
    QTimer::singleShot(0, this, &Usinage3DEditor::ouvrirVue3D);
}

void Usinage3DEditor::ouvrirVue3D()
{
    if (m_fichier->text().isEmpty()) { choisirFichier(); return; }
    QDialog dlg(this);
    dlg.setWindowTitle("Usinage 3D — " + QFileInfo(m_fichier->text()).fileName()
                       + QString::fromUtf8(" — choix de la zone"));
    auto *l = new QVBoxLayout(&dlg);
    l->setContentsMargins(2, 2, 2, 2);
    auto *v = new CadView3D(&dlg);
    l->addWidget(v, 1);
    auto *bas = new QHBoxLayout;
    auto *bVal = new QPushButton("Valider la zone");
    auto *bAnn = new QPushButton("Annuler");
    bVal->setMinimumHeight(40); bAnn->setMinimumHeight(40);
    bas->addStretch(); bas->addWidget(bAnn); bas->addWidget(bVal);
    l->addLayout(bas);
    connect(bVal, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(bAnn, &QPushButton::clicked, &dlg, &QDialog::reject);

    QApplication::setOverrideCursor(Qt::WaitCursor);
    {
        const CadDocument doc = CadImporter::load(m_fichier->text());
        v->setDocument(doc);
        m_d["bbMin"] = QJsonArray{doc.bbMin[0], doc.bbMin[1], doc.bbMin[2]};
        m_d["bbMax"] = QJsonArray{doc.bbMax[0], doc.bbMax[1], doc.bbMax[2]};
        // pas encore de zone : Z bas = dessous de la pièce
        if (opCourante()["facesZone"].toArray().isEmpty() && opCourante()["contoursZone"].toArray().isEmpty())
            m_zBasModele = doc.bbMin[2];
    }
    QApplication::restoreOverrideCursor();
    majOrigine();
    {
        const QJsonArray o = m_d["origine"].toArray(), a = m_d["brutMin"].toArray(), b = m_d["brutMax"].toArray();
        if (o.size() == 3 && a.size() == 3 && b.size() == 3) {
            { const Orientation3D oa = Orientation3D::depuis(m_blk["orient"].toArray());   // trièdre = axes machine (comme le BLK FORM)
              v->setAxesMachine(oa.axe(0), oa.axe(1), oa.axe(2)); }
            v->setRepere(QVector3D(o[0].toDouble(), o[1].toDouble(), o[2].toDouble()),
                         QVector3D(a[0].toDouble(), a[1].toDouble(), a[2].toDouble()),
                         QVector3D(b[0].toDouble(), b[1].toDouble(), b[2].toDouble()));
        }
    }
    {   // sélection déjà faite (opération courante)
        const QJsonObject opc = opCourante();
        QSet<int> faces;
        for (const QJsonValue &x : opc["facesZone"].toArray()) faces.insert(x.toInt());
        v->setFacesChoisies(faces);
        QVector<QVector<QVector3D>> cts;
        for (const QJsonValue &ct : opc["contoursZone"].toArray()) {
            QVector<QVector3D> pts;
            for (const QJsonValue &p : ct.toArray()) {
                const QJsonArray a = p.toArray();
                pts << QVector3D(float(a[0].toDouble()), float(a[1].toDouble()), float(a[2].toDouble()));
            }
            cts << pts;
        }
        v->setContoursChoisis(cts);
    }
    v->setSelectionFaces(true);
    dlg.resize(1200, 760);
    dlg.setWindowState(Qt::WindowMaximized);
    if (dlg.exec() != QDialog::Accepted) return;

    // Zone : faces + contours (points 3D arrondis au µm)
    QJsonArray fa;
    for (int f : v->facesChoisies()) fa.append(f);
    QJsonArray ca;
    for (const auto &ct : v->contoursChoisis()) {
        QJsonArray pa;
        for (const QVector3D &p : ct)
            pa.append(QJsonArray{qRound(p.x() * 1000.0) / 1000.0, qRound(p.y() * 1000.0) / 1000.0,
                                 qRound(p.z() * 1000.0) / 1000.0});
        ca.append(pa);
    }
    if (m_opCour >= 0 && m_opCour < m_ops.size()) {
        QJsonObject o = m_ops[m_opCour].toObject();
        o["facesZone"] = fa; o["contoursZone"] = ca;
        if (!fa.isEmpty() || !ca.isEmpty()) { o.remove("zoneRelief"); o.remove("zoneAuto"); }
        m_ops[m_opCour] = o;
    }
    m_d.remove("facesFonds"); m_d.remove("zFonds");
    // fonds plats trouvés automatiquement (faces planes horizontales)
    QList<double> zf = v->zFondsPlats();
    std::sort(zf.begin(), zf.end(), std::greater<double>());
    QJsonArray za;
    for (double z : zf) za.append(qRound(z * 1000.0) / 1000.0);
    m_d["zFondsAuto"] = za;
    if (!v->selectionVide()) {
        m_zBasModele = v->zBasSelection();          // Z bas rempli tout seul, modifiable
        majOrigine();                               // -> affiché dans le repère pièce
    }
    majInfoFonds();
    majListeOps();
    m_selAJour = true;
    if (!m_chargement) emit dataChanged();
}

void Usinage3DEditor::majInfoFonds()
{
    QString s = m_fichier->text().isEmpty() ? QString("aucun fichier")
                                            : QFileInfo(m_fichier->text()).fileName();
    if (!m_fichier->text().isEmpty()) {
        const QJsonObject opc = opCourante();
        const int nc = opc["contoursZone"].toArray().size(), nf = opc["facesZone"].toArray().size();
        if (m_infoZoneOp)
            m_infoZoneOp->setText(!typeZone(opc).isEmpty()
                                  ? QString::fromUtf8("%1 (automatique), débord %2 mm").arg(nomZone(typeZone(opc))).arg(Unites::nb(opc["debordRelief"].toDouble(1.0)))
                                  : nc + nf == 0 ? QString::fromUtf8("toute la pièce — cliquez des faces dans la vue 3D pour la limiter")
                                               : QString::fromUtf8("%1 face(s), %2 contour(s) — clic dans la vue 3D : ajouter / retirer").arg(nf).arg(nc));
        if (m_infoZoneOp) m_infoZoneOp->setText(Unites::texte(m_infoZoneOp->text()));   // mm -> in
        s += QString::fromUtf8("   —   %1 opération(s)").arg(m_ops.size());
        const QJsonArray zfa = m_d["zFondsAuto"].toArray();
        if (!zfa.isEmpty()) {
            const QJsonArray o = m_d["origine"].toArray();
            const double oz = o.size() == 3 ? o[2].toDouble() : 0.0;
            QStringList zl;
            for (const QJsonValue &v : zfa) zl << (m_pouce ? QString::number((v.toDouble() - oz) / Unites::MM_PAR_POUCE, 'f', 3)
                                                          : QString::number(v.toDouble() - oz, 'f', 2));
            s += QString::fromUtf8("\n%1 fond(s) plat(s) trouvé(s), en orange dans la vue — Z %2 (vidés entièrement en finition)")
                     .arg(zfa.size()).arg(zl.join(" / "));
        }
        const int nex = m_d["facesExclues"].toArray().size();
        if (nex > 0) s += QString::fromUtf8("\n%1 face(s) de cavité exclue(s) (rouge) : pas usinées ici").arg(nex);
    }
    m_infoFichier->setText(s);
}

void Usinage3DEditor::setModeleBlk(const QJsonObject &m)
{
    m_blk = m;
    const bool fige = blkFige();
    if (m_formBrut)
        for (QWidget *w : std::as_const(m_lignesOrig)) m_formBrut->setRowVisible(w, !fige && false);
    if (m_bParc) m_bParc->setVisible(!fige);
}

void Usinage3DEditor::charger(const QJsonObject &d)
{
    m_chargement = true;
    m_pouce = Unites::pouces();
    Unites::preparerSpins(this, m_pouce);                 // décimales et « in » avant les valeurs
    m_d = d;
    // opérations (ancien bloc : converti) ; les anciennes clés d'outil sortent du bloc
    m_ops = Usinage3DGenerator::operations(d);
    const QStringList anciennes = QStringLiteral("modeUsin outilEb outilFin passeEb recouvrement surepLat surepFond "
        "passeFin pasFin stratFin angleSep facesZone contoursZone zBas zBasModele "
        "sEb modeSEb avanceEb modeAvanceEb avPlongeeEb modeAvPlongeeEb "
        "sFin modeSFin avanceFin modeAvanceFin avPlongeeFin modeAvPlongeeFin").split(QLatin1Char(' '));
    for (const QString &k : anciennes) m_d.remove(k);
    m_fichier->setText(blkFige() ? m_blk["fichier"].toString() : d["fichier"].toString());
    if (auto *b = m_grpOrig->button(d["origPos"].toInt(7))) b->setChecked(true);
    m_refOrig->setCurrentIndex(d["origRef"].toInt(0));
    m_zOrig->setCurrentIndex(d["origZ"].toInt(0));
    m_modeBrut->setCurrentIndex(d["brutMode"].toInt(0));
    m_bSx->setValue(d["brutSx"].toDouble(5.0)); m_bSy->setValue(d["brutSy"].toDouble(5.0));
    m_bZp->setValue(d["brutZp"].toDouble(1.0)); m_bZm->setValue(d["brutZm"].toDouble(3.0));
    m_bL->setValue(d["brutL"].toDouble(220.0)); m_bW->setValue(d["brutW"].toDouble(70.0));
    m_bH->setValue(d["brutH"].toDouble(15.0));
    affPouces({m_bSx, m_bSy, m_bZp, m_bZm, m_bL, m_bW, m_bH});
    m_opCour = -1;
    m_chargement = false;
    effacerChemin(QString::fromUtf8("« Valider » pour calculer et voir le chemin outil de ce bloc"));
    majListeOps();
    if (!m_ops.isEmpty()) choisirOperation(0);
    else { m_grpEb->setVisible(false); m_grpFin->setVisible(false); m_grpCt->setVisible(false); majInfoFonds(); }
    majOrigine();
    m_selAJour = true;
    if (m_tmrVue) m_tmrVue->start(50);
    Unites::adapterTextes(this);                          // pouces : « mm » -> « in »
}

QJsonObject Usinage3DEditor::donnees() const
{
    QJsonObject d = m_d;
    d["fichier"]      = m_fichier->text();
    QJsonArray ops = m_ops;
    if (m_opCour >= 0 && m_opCour < ops.size()) ops[m_opCour] = opDepuisChamps(ops[m_opCour].toObject());
    d["operations"]   = ops;
    d["origPos"]      = m_grpOrig->checkedId() > 0 ? m_grpOrig->checkedId() : 7;
    d["origRef"]      = m_refOrig->currentIndex();
    d["origZ"]        = m_zOrig->currentIndex();
    d["brutMode"]     = m_modeBrut->currentIndex();
    // cases en pouces -> mm (une valeur inchangée garde sa valeur exacte)
    auto lg = [&](const char *k, const QDoubleSpinBox *s) {
        d[k] = m_pouce ? Unites::lireMm(s->value(), m_d.value(k).toDouble(s->value() * Unites::MM_PAR_POUCE)) : s->value(); };
    lg("brutSx", m_bSx); lg("brutSy", m_bSy); lg("brutZp", m_bZp); lg("brutZm", m_bZm);
    lg("brutL", m_bL); lg("brutW", m_bW); lg("brutH", m_bH);
    if (blkFige()) {                      // origine et brut : ceux du BLK FORM figé
        d["fichier"] = m_blk["fichier"];
        for (const char *k : {"orient", "origMode", "origPoint", "origRef3", "origPos", "origRef", "origZ", "brutMode",
                              "brutSx", "brutSy", "brutZp", "brutZm", "brutL", "brutW", "brutH", "brutZal"})
            if (m_blk.contains(QString::fromLatin1(k))) d[QString::fromLatin1(k)] = m_blk[QString::fromLatin1(k)];
    }
    return d;
}

// ═══════════════════════════════════════════════════════════════
//  Opérations
// ═══════════════════════════════════════════════════════════════
namespace {
QPixmap iconeOp(const QString &type)
{
    const bool eb = (type == "ebauche"), ct = (type == "contour");
    QPixmap p(34, 34); p.fill(Qt::transparent);
    QPainter g(&p);
    g.setRenderHint(QPainter::Antialiasing);
    g.setPen(Qt::NoPen);
    g.setBrush(eb ? QColor(232, 137, 42) : ct ? QColor(40, 100, 200) : QColor(47, 158, 72));
    g.drawRoundedRect(QRectF(0, 0, 34, 34), 5, 5);
    g.setPen(Qt::white);
    QFont f; f.setBold(true); f.setPointSize(15); g.setFont(f);
    g.drawText(QRectF(0, 0, 34, 34), Qt::AlignCenter, eb ? QString::fromUtf8("É") : ct ? QString("C") : QString("F"));
    return p;
}
// Bulle d'aide d'un cycle : dessin + texte
QString bulleCycle(const QString &type)
{
    struct B { const char *img, *titre, *texte, *oui, *non; };
    B b{"", "", "", "", ""};
    if (type == "ebauche")  b = {"ebauche", "Ébauche par couches", "Enlève la matière par couches à Z fixe, du bord du brut vers la pièce. Laisse une surépaisseur et des marches pour la finition.", "Toujours en premier, avec une fraise plate assez grosse", "Ne finit pas les surfaces courbes (marches)"};
    if (type == "balayage") b = {"balayage", "Finition balayage", "Allers-retours en lignes parallèles ; l'outil suit la surface en montant et en descendant.", "Dessus peu pentus, galbes doux", "Parois raides : les passes s'écartent sur la pente"};
    if (type == "zconst")   b = {"zconst", "Finition Z constant", "L'outil fait le tour de la pièce à une hauteur fixe, puis descend d'un pas et recommence.", "Parois raides, flancs", "Dessus plats : les tours s'écartent sur le plat"};
    if (type == "mixte")    b = {"mixte", "Finition mixte", "Z constant sur les parois raides, balayage sur les dessus ; les deux se recouvrent d'environ 1 mm. Réglage : angle de séparation (35°).", "Pièces avec dessus galbé et flancs (chevalet)", ""};
    if (type == "zbal")     b = {"zbal", "Finition Z constant puis balayage", "Z constant sur toute la pièce, puis un balayage sur toute la pièce.", "Sûr : tout est repassé deux fois", "Plus long que la finition mixte"};
    if (type == "contour")  b = {"contour", "Contournage", "Fait le tour du contour de la pièce avec une fraise plate : passes en Z avec une surépaisseur, puis une passe de finition à 0 sur toute la hauteur. Entrée et sortie en arc tangent.", "Flancs verticaux, bord de la pièce net jusqu'en bas", "Ne finit pas les dessus galbés (boule)"};
    if (type == "crayon")   b = {"crayon", "Reprise crayon (plus tard)", "Passe seulement au fond des angles rentrants, là où la grosse boule n'a pas pu descendre.", "Après une finition, avec une boule plus petite", ""};
    if (!*b.img) return QString();
    QString t = QString("<table cellspacing=6><tr><td><img src=':/aide3d/%1.png'></td><td width=270>"
                        "<b style='color:#0030A0;font-size:12pt;'>%2</b><br>%3").arg(b.img, QString::fromUtf8(b.titre), QString::fromUtf8(b.texte));
    if (*b.oui) t += QString::fromUtf8("<br><span style='color:#1D7A2E;'>✔ %1</span>").arg(QString::fromUtf8(b.oui));
    if (*b.non) t += QString::fromUtf8("<br><span style='color:#B02020;'>✘ %1</span>").arg(QString::fromUtf8(b.non));
    return t + "</td></tr></table>";
}
}

QJsonObject Usinage3DEditor::opCourante() const
{
    if (m_opCour < 0 || m_opCour >= m_ops.size()) return QJsonObject();
    return opDepuisChamps(m_ops[m_opCour].toObject());
}

int Usinage3DEditor::premiereOp(bool ebauche) const
{
    for (int i = 0; i < m_ops.size(); ++i)
        if (Usinage3DGenerator::estEbauche(m_ops[i].toObject()) == ebauche) return i;
    return -1;
}

// Nouvelle opération : outil et vitesses repris de la dernière opération de la même famille
QJsonObject Usinage3DEditor::opParDefaut(const QString &type) const
{
    const bool ct = (type == "contour");
    const bool eb = (type == "ebauche") || ct;           // contournage : fraise plate comme l'ébauche
    QJsonObject o;
    for (int i = m_ops.size() - 1; i >= 0; --i) {
        const QJsonObject p = (i == m_opCour) ? opCourante() : m_ops[i].toObject();
        const bool pEb = Usinage3DGenerator::estEbauche(p) || Usinage3DGenerator::estContour(p);
        if (pEb == eb) {
            for (const char *k : {"outil", "s", "modeS", "avance", "modeAvance", "avPlongee", "modeAvPlongee",
                                  "passe", "pas", "angleSep", "recouvrement", "surepLat", "surepFond"})
                if (p.contains(QString::fromLatin1(k))) o[QString::fromLatin1(k)] = p[QString::fromLatin1(k)];
            break;
        }
    }
    o["type"] = type;
    if (!o.contains("passe")) o["passe"] = eb ? 2.0 : 0.5;
    if (ct) {
        o["surepLat"] = 0.2;
        o["finCt"] = true; o["sensCt"] = 0; o["rEntreeCt"] = 3.0; o["avanceFinCt"] = 0.0;
        o["passe"] = 2.0;
        o.remove("recouvrement"); o.remove("surepFond");
    }
    if (eb) {
        if (!o.contains("s")) { o["s"] = 8000; o["avance"] = 1200; o["avPlongee"] = 400; }
        if (!o.contains("recouvrement")) o["recouvrement"] = 40;
        if (!o.contains("surepLat")) o["surepLat"] = 0.3;
        if (!o.contains("surepFond")) o["surepFond"] = 0.2;
    } else {
        if (!o.contains("s")) { o["s"] = 10000; o["avance"] = 1500; o["avPlongee"] = 400; }
        if (!o.contains("pas")) o["pas"] = 0.3;
        if (!o.contains("angleSep")) o["angleSep"] = 35.0;
    }
    return o;
}

QJsonObject Usinage3DEditor::opDepuisChamps(const QJsonObject &base) const
{
    QJsonObject o = base;
    const bool ct = Usinage3DGenerator::estContour(base);
    const bool eb = Usinage3DGenerator::estEbauche(base) || ct;
    const Coupe3D &c = eb ? m_cEb : m_cFin;
    if (ct) {
        o["outil"] = m_outilEb->text().trimmed();
        o["passe"] = m_passeEb->value();
        o["surepLat"] = m_surepLat->value();
        o["finCt"] = m_cbFinCt->isChecked();
        o["avanceFinCt"] = m_avFinCt->value();
        o["sensCt"] = m_sensCt->currentIndex();
        o["rEntreeCt"] = m_rEntreeCt->value();
    } else if (eb) {
        o["outil"] = m_outilEb->text().trimmed();
        o["passe"] = m_passeEb->value();
        o["recouvrement"] = m_recouvrement->value();
        o["sensEb"] = m_sensEb->currentIndex();
        o["surepLat"] = m_surepLat->value();
        o["surepFond"] = m_surepFond->value();
    } else {
        const QStringList types = {QStringLiteral("zconst"), QStringLiteral("balayage"), QStringLiteral("zbal"), QStringLiteral("mixte")};
        o["type"] = types.at(qBound(0, m_stratFin->currentIndex(), 3));
        o["outil"] = m_outilFin->text().trimmed();
        o["passe"] = m_passeFin->value();
        o["pas"] = m_pasFin->value();
        o["angleSep"] = m_angleSep->value();
        o["profondeurs"] = m_cbProf->isChecked() && m_stratFin->currentIndex() != 0;
        o["passeProf"] = m_passeProf->value();
        o["motifBal"] = m_motifBal->currentIndex();
        o["sensBal"] = m_sensBal->currentIndex();
        o["angleBal"] = m_angleBal->value();
        o["departEsc"] = m_departEsc->currentIndex();
        o["reprise"] = m_cbReprise->isChecked();
        o["seuilReprise"] = m_seuilReprise->value();
    }
    o["s"] = c.s->value();             o["modeS"] = c.ms->currentIndex();
    o["avance"] = c.f->value();        o["modeAvance"] = c.mf->currentIndex();
    o["avPlongee"] = c.fp->value();    o["modeAvPlongee"] = c.mfp->currentIndex();
    o["zBas"] = m_zBas->value();
    o["zBasModele"] = m_zBasModele;
    o["decoupeSous"] = m_decoupe->value();
    if (m_pouce) {                     // pouces affichés -> mm (valeurs inchangées : exactes)
        for (const char *k : {"passe", "surepLat", "avanceFinCt", "rEntreeCt", "surepFond", "pas", "passeProf",
                              "seuilReprise", "avance", "avPlongee", "zBas", "decoupeSous"}) {
            if (!o.value(k).isDouble()) continue;
            const double v = o.value(k).toDouble();
            o[k] = base.value(k).isDouble() ? Unites::lireMm(v, base.value(k).toDouble()) : v * Unites::MM_PAR_POUCE;
        }
        if (o.value("modeS").toInt() == 1) {           // Vc : SFM -> m/min
            const double v = o.value("s").toDouble(), anc = base.value("s").toDouble(-1);
            o["s"] = (base.value("modeS").toInt() == 1 && std::fabs(anc * Unites::PIEDS_PAR_METRE - v) <= 0.01)
                         ? anc : v / Unites::PIEDS_PAR_METRE;
        }
    }
    return o;
}

void Usinage3DEditor::sauverOpCourante()
{
    if (m_opCour >= 0 && m_opCour < m_ops.size())
        m_ops[m_opCour] = opDepuisChamps(m_ops[m_opCour].toObject());
}

void Usinage3DEditor::chargerOp(const QJsonObject &op)
{
    m_chargement = true;
    const bool ct = Usinage3DGenerator::estContour(op);
    const bool eb = Usinage3DGenerator::estEbauche(op) || ct;
    Coupe3D &c = eb ? m_cEb : m_cFin;
    if (ct) {
        m_outilEb->setText(op["outil"].toString());
        m_passeEb->setValue(op["passe"].toDouble(2.0));
        m_surepLat->setValue(op["surepLat"].toDouble(0.2));
        m_cbFinCt->setChecked(op["finCt"].toBool(true));
        m_avFinCt->setValue(op["avanceFinCt"].toDouble(0.0));
        m_avFinCt->setEnabled(m_cbFinCt->isChecked());
        m_sensCt->setCurrentIndex(qBound(0, op["sensCt"].toInt(0), 1));
        m_rEntreeCt->setValue(op["rEntreeCt"].toDouble(3.0));
    } else if (eb) {
        m_outilEb->setText(op["outil"].toString());
        m_passeEb->setValue(op["passe"].toDouble(2.0));
        m_recouvrement->setValue(op["recouvrement"].toInt(40));
        m_sensEb->setCurrentIndex(qBound(0, op["sensEb"].toInt(0), 2));
        m_surepLat->setValue(op["surepLat"].toDouble(0.3));
        m_surepFond->setValue(op["surepFond"].toDouble(0.2));
    } else {
        const QString t = op["type"].toString();
        m_stratFin->setCurrentIndex(t == "zconst" ? 0 : t == "balayage" ? 1 : t == "zbal" ? 2 : 3);
        m_outilFin->setText(op["outil"].toString());
        m_passeFin->setValue(op["passe"].toDouble(0.5));
        m_pasFin->setValue(op["pas"].toDouble(0.3));
        m_angleSep->setValue(op["angleSep"].toDouble(35.0));
        m_angleSep->setEnabled(m_stratFin->currentIndex() == 3);
        m_cbProf->setChecked(op["profondeurs"].toBool(false));
        m_passeProf->setValue(op["passeProf"].toDouble(1.0));
        m_cbProf->setEnabled(m_stratFin->currentIndex() != 0);
        m_passeProf->setEnabled(m_cbProf->isEnabled() && m_cbProf->isChecked());
        majChampsFin();
        m_motifBal->setCurrentIndex(qBound(0, op["motifBal"].toInt(0), 2));
        m_sensBal->setCurrentIndex(qBound(0, op["sensBal"].toInt(0), 2));
        m_angleBal->setValue(op["angleBal"].toDouble(-1.0));
        m_departEsc->setCurrentIndex(qBound(0, op["departEsc"].toInt(0), 1));
        m_cbReprise->setChecked(op["reprise"].toBool(false));
        m_seuilReprise->setValue(op["seuilReprise"].toDouble(0.05));
        m_seuilReprise->setEnabled(m_cbReprise->isChecked());
        majParcours();
    }
    c.ms->setCurrentIndex(op["modeS"].toInt(0));
    c.mf->setCurrentIndex(op["modeAvance"].toInt(0));
    c.mfp->setCurrentIndex(op["modeAvPlongee"].toInt(0));
    c.s->setValue(op["s"].toDouble(eb ? 8000 : 10000));
    c.f->setValue(op["avance"].toDouble(eb ? 1200 : 1500));
    c.fp->setValue(op["avPlongee"].toDouble(400));
    m_zBasModele = op["zBasModele"].toDouble(op["zBas"].toDouble(0.0));
    m_zBas->setValue(op["zBas"].toDouble(0.0));
    m_decoupe->setValue(op["decoupeSous"].toDouble(m_d["decoupeSous"].toDouble(0.5)));
    m_grpEb->setVisible(eb);
    m_grpFin->setVisible(!eb);
    m_grpCt->setVisible(ct);
    // lignes propres à l'ébauche par couches : cachées pour le contournage
    if (m_formEb) {
        m_formEb->setRowVisible(m_recouvrement, !ct);
        m_formEb->setRowVisible(m_sensEb, !ct);
        m_formEb->setRowVisible(m_surepFond, !ct);
        if (m_bCouches) m_formEb->setRowVisible(m_bCouches, !ct);
        if (m_infoCouches) m_formEb->setRowVisible(m_infoCouches, !ct);
        if (auto *lb = qobject_cast<QLabel*>(m_formEb->labelForField(m_outilEb->parentWidget())))
            lb->setText(ct ? QString::fromUtf8("Outil (fraise plate)") : QString::fromUtf8("Outil d'ébauche"));
    }
    m_chargement = false;
    majCalculs();
    // mm -> pouces à l'affichage : seulement les cases que cette opération vient de remplir
    if (ct)      affPouces({m_passeEb, m_surepLat, m_avFinCt, m_rEntreeCt});
    else if (eb) affPouces({m_passeEb, m_surepLat, m_surepFond});
    else         affPouces({m_passeFin, m_pasFin, m_passeProf, m_seuilReprise});
    affPouces({c.f, c.fp, m_zBas});
    affPouces({m_decoupe});
    if (m_pouce && c.ms->currentIndex() == 1) {        // Vc : m/min -> SFM
        const bool ch = m_chargement; m_chargement = true;
        c.s->setValue(c.s->value() * Unites::PIEDS_PAR_METRE);
        m_chargement = ch;
    }
    if (m_pouce) majCalculs();
}

void Usinage3DEditor::choisirOperation(int i)
{
    if (i < 0 || i >= m_ops.size()) return;
    if (i != m_opCour) sauverOpCourante();
    m_opCour = i;
    const QJsonObject op = m_ops[i].toObject();
    chargerOp(op);
    m_titreOp->setText(QString::fromUtf8("RÉGLAGES"));
    if (m_titreBloc) m_titreBloc->setText(Usinage3DGenerator::nomBloc(op));
    if (m_listeOps && m_listeOps->currentRow() != i) {
        m_majListe = true; m_listeOps->setCurrentRow(i); m_majListe = false;
    }
    if (m_bHaut)  m_bHaut->setEnabled(i > 0);
    if (m_bBas)   m_bBas->setEnabled(i < m_ops.size() - 1);
    if (m_bDup)   m_bDup->setEnabled(true);
    if (m_bSuppr) m_bSuppr->setEnabled(true);
    majOrigine();
    majInfoFonds();
    m_selAJour = true;                    // faces de cette opération dans la vue
    if (m_tmrVue) m_tmrVue->start(50);
}

void Usinage3DEditor::majListeOps()
{
    if (!m_listeOps) return;
    m_majListe = true;
    const int cour = m_opCour;
    // avertissements (matière non ébauchée) : gardés dans chaque opération
    {
        QJsonArray tous = m_ops;
        if (cour >= 0 && cour < tous.size()) tous[cour] = opCourante();
        for (int i = 0; i < m_ops.size(); ++i) {
            QJsonObject o = m_ops[i].toObject();
            // Un bloc = une opération : l'ébauche est dans un AUTRE bloc. La vraie
            // vérification (matière restante de tous les blocs d'avant) est faite au
            // calcul du G-code (« !! ATTENTION : matiere non ebauchee... »).
            const QString a = (m_ops.size() > 1 && m_doc && !m_doc->mesh.isEmpty())
                              ? Usinage3DGenerator::avertissement(tous, i, *m_doc) : QString();
            if (a.isEmpty()) o.remove("avertissement"); else o["avertissement"] = a;
            m_ops[i] = o;
        }
    }
    m_listeOps->clear();
    for (int i = 0; i < m_ops.size(); ++i) {
        QJsonObject op = (i == cour) ? opCourante() : m_ops[i].toObject();
        const QString avert = m_ops[i].toObject()["avertissement"].toString();
        const int nf = op["facesZone"].toArray().size(), nc = op["contoursZone"].toArray().size();
        QString zone = !typeZone(op).isEmpty() ? nomZone(typeZone(op))
                     : (nf + nc == 0) ? QString::fromUtf8("toute la pièce")
                     : QString::fromUtf8("%1 face(s)%2").arg(nf).arg(nc ? QString::fromUtf8(", %1 contour(s)").arg(nc) : QString());
        QString outil = op["outil"].toString();
        if (!outil.isEmpty()) {
            bool ok = false; const int t = outil.toInt(&ok);
            QString nom;
            if (ok) if (const ToolData *td = ToolDatabase::instance().toolByT(t)) nom = td->description;
            outil = "T" + outil + (nom.isEmpty() ? QString() : "  " + nom);
        } else outil = QString::fromUtf8("outil ?");
        auto *it = new QListWidgetItem(QIcon(iconeOp(op["type"].toString())),
            QString::fromUtf8("%1. %2\n     Zone : %3    ·    %4").arg(i + 1)
                .arg(Usinage3DGenerator::nomCycle(op["type"].toString()), zone, outil));
        QString bulle = bulleCycle(op["type"].toString());
        if (!avert.isEmpty()) {
            it->setText(it->text() + QString::fromUtf8("\n     ⚠ ") + avert.section(QString::fromUtf8(" — "), 0, 0));
            it->setForeground(QColor(190, 90, 0));
            bulle = QString::fromUtf8("<b style='color:#B05000;'>⚠ ") + avert.toHtmlEscaped() + "</b><br>" + bulle;
        }
        it->setToolTip(bulle);
        it->setSizeHint(QSize(0, avert.isEmpty() ? 48 : 68));
        m_listeOps->addItem(it);
    }
    if (cour >= 0 && cour < m_ops.size()) m_listeOps->setCurrentRow(cour);
    if (m_bDup)   m_bDup->setEnabled(cour >= 0);
    if (m_bSuppr) m_bSuppr->setEnabled(cour >= 0);
    m_majListe = false;
}

void Usinage3DEditor::ajouterOperation(const QString &type)
{
    sauverOpCourante();
    m_ops.append(opParDefaut(type));
    const int n = int(m_ops.size()) - 1;
    m_opCour = -1;
    majListeOps();
    choisirOperation(n);
    if (!m_chargement) emit dataChanged();
}

void Usinage3DEditor::ajouterEbaucheFinition()
{
    sauverOpCourante();
    m_ops.append(opParDefaut("ebauche"));
    m_ops.append(opParDefaut("mixte"));
    const int n = int(m_ops.size()) - 2;
    m_opCour = -1;
    majListeOps();
    choisirOperation(n);
    emit dataChanged();
}

// Barre des familles de cycles (au-dessus de la vue 3D) : un bouton par
// famille, la liste des cycles se déroule ; bulle d'aide au survol.
QWidget *Usinage3DEditor::barreFamilles()
{
    if (m_barreFam) return m_barreFam;
    m_barreFam = new QWidget;
    auto *h = new QHBoxLayout(m_barreFam);
    h->setContentsMargins(0, 0, 0, 0); h->setSpacing(4);
    const QString st = "QToolButton{font-size:10pt;font-weight:bold;padding:3px 10px;background:#FAFAFA;border:1px solid #909090;border-radius:3px;}"
                       "QToolButton:hover{background:#D6E8FF;border:1px solid #3070E0;}"
                       "QToolButton:disabled{color:#A0A0A0;}"
                       "QToolButton::menu-indicator{subcontrol-position:right center;}";
    auto famille = [&](const QString &txt, const QList<QPair<QString, QString>> &cycles, bool actif) {
        auto *b = new QToolButton;
        b->setText(txt + "  ");
        b->setStyleSheet(st);
        b->setPopupMode(QToolButton::InstantPopup);
        b->setEnabled(actif);
        if (!actif) b->setToolTip(QString::fromUtf8("Plus tard"));
        auto *m = new QMenu(b);
        m->setToolTipsVisible(true);
        m->setStyleSheet("QMenu{font-size:11pt;} QMenu::item{padding:6px 18px;} QMenu::item:selected{background:#D6E8FF;color:#0000C0;}");
        for (const auto &c : cycles) {
            QAction *a = m->addAction(c.first);
            a->setToolTip(bulleCycle(c.second));
            if (c.second == "crayon") a->setEnabled(false);
            else { const QString t = c.second; connect(a, &QAction::triggered, this, [this, t]{ ajouterOperation(t); }); }
        }
        b->setMenu(m);
        h->addWidget(b);
    };
    famille(QString::fromUtf8("▤ Surfaçage"), {}, false);
    famille(QString::fromUtf8("≋ Ébauche"), {{QString::fromUtf8("Ébauche par couches"), "ebauche"}}, true);
    famille(QString::fromUtf8("◠ Finition"), {{QString::fromUtf8("Finition balayage"), "balayage"},
                                             {QString::fromUtf8("Finition Z constant"), "zconst"},
                                             {QString::fromUtf8("Finition mixte"), "mixte"},
                                             {QString::fromUtf8("Finition Z constant puis balayage"), "zbal"},
                                             {QString::fromUtf8("Reprise crayon (plus tard)"), "crayon"}}, true);
    famille(QString::fromUtf8("◯ Perçage"), {}, false);
    // « 2D sur 3D → Contournage » : remplacé par le bloc Contournage 3D (softkey 3D).
    // Le calcul reste pour les anciens programmes.
    h->addStretch();
    return m_barreFam;
}

// S et F réels (tr/min, mm/min) à partir des modes Vc / Fu / Fz,
// avec le Ø et le nombre de dents de l'outil du tableau.
void Usinage3DEditor::majCalculs()
{
    for (Coupe3D *c : {&m_cEb, &m_cFin}) {
        if (!c->calc) continue;
        const ToolData *td = nullptr;
        bool ok = false; const int n = c->t->text().trimmed().toInt(&ok);
        if (ok && n > 0) td = ToolDatabase::instance().toolByT(n);
        const double D = td ? td->Routil * 2.0 : 0.0;
        const int z = td ? td->nbDents : 0;
        double S = c->s->value();
        const double vcMmin = m_pouce ? c->s->value() / Unites::PIEDS_PAR_METRE : c->s->value();   // SFM -> m/min
        if (c->ms->currentIndex() == 1) S = D > 0 ? vcMmin * 1000.0 / (M_PI * D) : 0.0;
        auto F = [&](QDoubleSpinBox *v, QComboBox *m) -> double {
            switch (m->currentIndex()) {
            case 1: return v->value() * S;                       // Fu mm/tr
            case 2: return z > 0 ? v->value() * z * S : 0.0;      // Fz mm/dent
            default: return v->value();                           // F mm/min
            }
        };
        QString txt;
        if (S <= 0) txt = "→ choisir l'outil (Ø) pour calculer S";
        else {
            const double f = F(c->f, c->mf), fp = F(c->fp, c->mfp);
            txt = Unites::texte(QString("→ S %1 tr/min   F %2 mm/min   F plongée %3 mm/min"))
                      .arg(qRound(S)).arg(f > 0 ? QString::number(qRound(f)) : "?")
                      .arg(fp > 0 ? QString::number(qRound(fp)) : "?");
            if ((c->mf->currentIndex() == 2 || c->mfp->currentIndex() == 2) && z <= 0)
                txt += "   (nb de dents manquant)";
        }
        c->calc->setText(txt);
    }
}

// Encombrement du STEP (chargé une fois, gardé dans le bloc)
bool Usinage3DEditor::assurerBBox()
{
    if (m_d["bbMin"].toArray().size() == 3 && m_d["bbMax"].toArray().size() == 3) return true;
    if (m_fichier->text().isEmpty()) return false;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const CadDocument doc = CadImporter::load(m_fichier->text());
    QApplication::restoreOverrideCursor();
    if (doc.mesh.isEmpty()) return false;
    m_d["bbMin"] = QJsonArray{doc.bbMin[0], doc.bbMin[1], doc.bbMin[2]};
    m_d["bbMax"] = QJsonArray{doc.bbMax[0], doc.bbMax[1], doc.bbMax[2]};
    return true;
}

// Origine pièce + brut, dans le repère du STEP ; affichage dans le repère pièce
void Usinage3DEditor::majOrigine()
{
    if (m_formBrut)
        for (QWidget *w : std::as_const(m_lignesOrig)) m_formBrut->setRowVisible(w, false);
    if (!blkFige()) {
        m_infoBrut->setText(QString::fromUtf8("<span style='color:#C02020;font-weight:bold;'>Origine et brut : le BLK FORM "
            "n'est pas figé.</span><br>Faites la mise en place dans BLK FORM → Modèle 3D, puis « Calculer et figer »."));
        if (!m_chargement) emit dataChanged();
        return;
    }
    {
        // Origine et brut du BLK FORM (repère machine) -> repère du STEP pour ce bloc
        const QJsonArray o = m_blk["origine"].toArray(), a = m_blk["brutMin"].toArray(), b = m_blk["brutMax"].toArray();
        const QJsonArray pa = m_blk["bbMin"].toArray(), pb = m_blk["bbMax"].toArray();
        if (o.size() == 3 && a.size() == 3 && b.size() == 3) {
            const Orientation3D or_ = Orientation3D::depuis(m_blk["orient"].toArray());
            const QVector3D om = or_.versModele(QVector3D(o[0].toDouble(), o[1].toDouble(), o[2].toDouble()));
            QVector3D mn(1e30f, 1e30f, 1e30f), mx(-1e30f, -1e30f, -1e30f);
            for (int i = 0; i < 8; ++i) {
                const QVector3D q = or_.versModele(QVector3D((i & 1 ? b : a)[0].toDouble(), (i & 2 ? b : a)[1].toDouble(),
                                                             (i & 4 ? b : a)[2].toDouble()));
                for (int k = 0; k < 3; ++k) { mn[k] = qMin(mn[k], q[k]); mx[k] = qMax(mx[k], q[k]); }
            }
            m_d["origine"] = QJsonArray{om.x(), om.y(), om.z()};
            m_d["brutMin"] = QJsonArray{mn.x(), mn.y(), mn.z()};
            m_d["brutMax"] = QJsonArray{mx.x(), mx.y(), mx.z()};
            const bool av = m_chargement; m_chargement = true;
            m_zBas->setValue(m_pouce ? (m_zBasModele - om.z()) / Unites::MM_PAR_POUCE : m_zBasModele - om.z());
            m_chargement = av;
            auto f = [this](double v){ return m_pouce ? QString::number(v / Unites::MM_PAR_POUCE, 'f', 3) : QString::number(v, 'f', 2); };
            QString piece;
            if (pa.size() == 3 && pb.size() == 3)
                piece = QString::fromUtf8("   Pièce %1 × %2 × %3 mm").arg(f(pb[0].toDouble() - pa[0].toDouble()),
                            f(pb[1].toDouble() - pa[1].toDouble()), f(pb[2].toDouble() - pa[2].toDouble()));
            m_infoBrut->setText(QString::fromUtf8("<b style='color:#2a7a2a;'>🔒 Origine et brut : BLK FORM (figé)</b><br>"
                "Brut %1 × %2 × %3 mm%4<br>Dans le repère pièce :  X %5 / %6   Y %7 / %8   Z %9 / %10")
                .arg(f(b[0].toDouble() - a[0].toDouble()), f(b[1].toDouble() - a[1].toDouble()), f(b[2].toDouble() - a[2].toDouble()), piece)
                .arg(f(a[0].toDouble() - o[0].toDouble()), f(b[0].toDouble() - o[0].toDouble()),
                     f(a[1].toDouble() - o[1].toDouble()), f(b[1].toDouble() - o[1].toDouble()),
                     f(a[2].toDouble() - o[2].toDouble()), f(b[2].toDouble() - o[2].toDouble())));
            m_infoBrut->setText(Unites::texte(m_infoBrut->text()));   // mm -> in
        }
        if (!m_chargement) emit dataChanged();
        return;
    }
    const bool fixe = m_modeBrut->currentIndex() == 1;
    if (m_formBrut) {
        for (QWidget *w : {static_cast<QWidget*>(m_bSx), static_cast<QWidget*>(m_bSy)}) m_formBrut->setRowVisible(w, !fixe);
        m_formBrut->setRowVisible(m_bZm, !fixe);
        for (QWidget *w : {static_cast<QWidget*>(m_bL), static_cast<QWidget*>(m_bW), static_cast<QWidget*>(m_bH)})
            m_formBrut->setRowVisible(w, fixe);
    }
    const QJsonArray mi = m_d["bbMin"].toArray(), ma = m_d["bbMax"].toArray();
    if (mi.size() != 3 || ma.size() != 3) {
        m_infoBrut->setText(m_fichier->text().isEmpty()
            ? QString::fromUtf8("Choisissez d'abord le fichier 3D.")
            : QString::fromUtf8("Ouvrez la vue 3D une fois pour lire l'encombrement de la pièce."));
        if (!m_chargement) emit dataChanged();
        return;
    }
    double pMin[3], pMax[3], bMin[3], bMax[3];
    for (int i = 0; i < 3; ++i) { pMin[i] = mi[i].toDouble(); pMax[i] = ma[i].toDouble(); }
    if (!fixe) {
        const double s[3] = {vm(m_bSx), vm(m_bSy), 0.0};
        for (int i = 0; i < 2; ++i) { bMin[i] = pMin[i] - s[i]; bMax[i] = pMax[i] + s[i]; }
        bMin[2] = pMin[2] - vm(m_bZm); bMax[2] = pMax[2] + vm(m_bZp);
    } else {
        const double cx = (pMin[0] + pMax[0]) / 2, cy = (pMin[1] + pMax[1]) / 2;
        bMin[0] = cx - vm(m_bL) / 2; bMax[0] = cx + vm(m_bL) / 2;
        bMin[1] = cy - vm(m_bW) / 2; bMax[1] = cy + vm(m_bW) / 2;
        bMax[2] = pMax[2] + vm(m_bZp); bMin[2] = bMax[2] - vm(m_bH);
    }
    const int pos = m_grpOrig->checkedId() > 0 ? m_grpOrig->checkedId() : 7;
    const double *rMin = m_refOrig->currentIndex() == 0 ? bMin : pMin;
    const double *rMax = m_refOrig->currentIndex() == 0 ? bMax : pMax;
    const int colX = (pos - 1) % 3, rowY = (pos - 1) / 3;
    double o[3];
    o[0] = rMin[0] + colX * 0.5 * (rMax[0] - rMin[0]);
    o[1] = rMin[1] + rowY * 0.5 * (rMax[1] - rMin[1]);
    o[2] = m_zOrig->currentIndex() == 0 ? bMax[2] : (m_zOrig->currentIndex() == 1 ? pMax[2] : pMin[2]);
    auto arr = [](const double *v){ return QJsonArray{v[0], v[1], v[2]}; };
    m_d["origine"] = arr(o); m_d["brutMin"] = arr(bMin); m_d["brutMax"] = arr(bMax);

    // Z bas affiché dans le repère pièce
    const bool av = m_chargement; m_chargement = true;
    m_zBas->setValue(m_pouce ? (m_zBasModele - o[2]) / Unites::MM_PAR_POUCE : m_zBasModele - o[2]);
    m_chargement = av;

    auto f = [this](double v){ return m_pouce ? QString::number(v / Unites::MM_PAR_POUCE, 'f', 3) : QString::number(v, 'f', 2); };
    m_infoBrut->setText(QString::fromUtf8(
        "Brut %1 × %2 × %3 mm   —   dans le repère pièce :  X %4 / %5   Y %6 / %7   Z %8 / %9\n"
        "Pièce :  X %10 / %11   Y %12 / %13   Z %14 / %15")
        .arg(f(bMax[0] - bMin[0]), f(bMax[1] - bMin[1]), f(bMax[2] - bMin[2]),
             f(bMin[0] - o[0]), f(bMax[0] - o[0]), f(bMin[1] - o[1]), f(bMax[1] - o[1]))
        .arg(f(bMin[2] - o[2]), f(bMax[2] - o[2]),
             f(pMin[0] - o[0]), f(pMax[0] - o[0]), f(pMin[1] - o[1]), f(pMax[1] - o[1]),
             f(pMin[2] - o[2]), f(pMax[2] - o[2])));
    m_infoBrut->setText(Unites::texte(m_infoBrut->text()));   // mm -> in
    if (!m_chargement) emit dataChanged();
}

// ── Couches d'ébauche ───────────────────────────────────────────
//  niveaux : dessus du brut − passe, − 2 passes, ... jusqu'à Z bas − découpe
//            + un niveau sur chaque fond plat (Z fond + surép. de fond)
//  zone à vider à chaque niveau : limite − (ombre de la pièce + surép. latérale)
//  limite : le brut, ou la zone choisie agrandie du Ø outil (dans le brut)
void Usinage3DEditor::voirCouches()
{
    if (m_fichier->text().isEmpty()) { m_infoCouches->setText(QString::fromUtf8("Choisissez d'abord le fichier 3D.")); return; }
    if (!blkFige()) {
        m_infoCouches->setText(QString::fromUtf8("<span style='color:#C02020;font-weight:bold;'>Figez d'abord l'origine "
                                                 "dans le BLK FORM (Modèle 3D).</span>"));
        return;
    }
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const CadDocument doc = CadImporter::load(m_fichier->text());
    if (doc.mesh.isEmpty()) { QApplication::restoreOverrideCursor(); return; }
    m_d["bbMin"] = QJsonArray{doc.bbMin[0], doc.bbMin[1], doc.bbMin[2]};
    m_d["bbMax"] = QJsonArray{doc.bbMax[0], doc.bbMax[1], doc.bbMax[2]};
    if (opCourante()["facesZone"].toArray().isEmpty() && opCourante()["contoursZone"].toArray().isEmpty()
        && std::fabs(m_zBasModele) < 1e-9)
        m_zBasModele = doc.bbMin[2];
    majOrigine();
    const QJsonArray o = m_d["origine"].toArray(), bmi = m_d["brutMin"].toArray(), bma = m_d["brutMax"].toArray();
    const double oz = o[2].toDouble();

    // couches de l'opération d'ébauche (la courante, sinon la première)
    const QJsonObject tout = donnees();
    const QJsonArray ops = tout["operations"].toArray();
    int iEb = (m_opCour >= 0 && Usinage3DGenerator::estEbauche(ops[m_opCour].toObject())) ? m_opCour : premiereOp(true);
    if (iEb < 0) { QApplication::restoreOverrideCursor(); m_infoCouches->setText(QString::fromUtf8("Aucune opération d'ébauche.")); return; }
    const QJsonObject opEb = ops[iEb].toObject();
    double R = 0.0;
    {
        bool okT = false; const int t = opEb["outil"].toString().trimmed().toInt(&okT);
        if (okT && t > 0) if (const ToolData *td = ToolDatabase::instance().toolByT(t)) R = td->Routil;
    }
    QJsonObject dd = Usinage3DGenerator::pourOperation(tout, opEb);
    const Usinage3DPlan pl = planPourVue(dd, doc, R, Orientation3D::depuis(m_blk["orient"].toArray()));
    QVector<Couche3D> couches = pl.couches;
    const double passe = opEb["passe"].toDouble(2.0);

    QApplication::restoreOverrideCursor();

    // Résumé (Z dans le repère pièce)
    int nPlats = 0, nVides = 0;
    QStringList liste;
    for (const Couche3D &c : couches) {
        if (c.facePlane) ++nPlats;
        if (c.aVider.isEmpty()) ++nVides;
        liste << QString::number(c.z - oz, 'f', 2) + (c.facePlane ? "*" : "");
    }
    m_infoCouches->setText(QString::fromUtf8("%1 couches, de Z %2 à Z %3 (passe %4 mm)%5\nZ : %6%7")
        .arg(couches.size())
        .arg(couches.isEmpty() ? 0.0 : couches.first().z - oz, 0, 'f', 2)
        .arg(couches.isEmpty() ? 0.0 : couches.last().z - oz, 0, 'f', 2)
        .arg(passe, 0, 'f', 2)
        .arg(nPlats ? QString::fromUtf8(", dont %1 sur fond plat (*)").arg(nPlats) : QString())
        .arg(liste.join("  "))
        .arg(R <= 0 ? QString::fromUtf8("\n(outil d'ébauche sans rayon : zone non agrandie)") : QString()));

    // Vue 3D des couches
    QDialog dlg(this);
    dlg.setWindowTitle(QString::fromUtf8("Couches d'ébauche — ") + QFileInfo(m_fichier->text()).fileName());
    auto *l = new QVBoxLayout(&dlg);
    l->setContentsMargins(2, 2, 2, 2);
    auto *v = new CadView3D(&dlg);
    l->addWidget(v, 1);
    auto *info = new QLabel(m_infoCouches->text());
    info->setWordWrap(true);
    info->setStyleSheet("font-size:11pt;padding:4px;");
    l->addWidget(info);
    auto *bF = new QPushButton("Fermer");
    bF->setMinimumHeight(38);
    l->addWidget(bF, 0, Qt::AlignRight);
    connect(bF, &QPushButton::clicked, &dlg, &QDialog::accept);
    v->setDocument(doc);
    { const Orientation3D oa = Orientation3D::depuis(m_blk["orient"].toArray());   // trièdre = axes machine (comme le BLK FORM)
      v->setAxesMachine(oa.axe(0), oa.axe(1), oa.axe(2)); }
    v->setRepere(QVector3D(o[0].toDouble(), o[1].toDouble(), o[2].toDouble()),
                 QVector3D(bmi[0].toDouble(), bmi[1].toDouble(), bmi[2].toDouble()),
                 QVector3D(bma[0].toDouble(), bma[1].toDouble(), bma[2].toDouble()));
    v->setCouches(couches);
    dlg.resize(1200, 760);
    dlg.setWindowState(Qt::WindowMaximized);
    dlg.exec();
}

// ═══════════════════════════════════════════════════════════════
//  Vue 3D intégrée (colonne de droite de la page Programme)
// ═══════════════════════════════════════════════════════════════
void Usinage3DEditor::setVue(CadView3D *v)
{
    m_vue = v;
    if (!m_tmrVue) {
        m_tmrVue = new QTimer(this);
        m_tmrVue->setSingleShot(true);
        m_tmrVue->setInterval(500);
        connect(m_tmrVue, &QTimer::timeout, this, &Usinage3DEditor::majVue);
        // tout changement de réglage -> couches recalculées (après une pause)
        connect(this, &Usinage3DEditor::dataChanged, m_tmrVue, [this]{ if (!m_chargement) m_tmrVue->start(); });
    }
    if (v) connect(v, &CadView3D::facesChanged, this, &Usinage3DEditor::zoneDepuisVue, Qt::UniqueConnection);
}

// Pendant la sélection (zone / cavités) : on ne voit que la pièce
void Usinage3DEditor::cacherCouches()
{
    m_couchesCachees = true;
    if (m_vue) { m_vue->setCouches({}); m_vue->setPave({}, 0, 0); }
    if (m_infoCouches)
        m_infoCouches->setText(QString::fromUtf8("Couches cachées pendant la sélection — « Recalculer les couches » pour les voir"));
}

// Ouverture du bloc : on montre le modèle et la zone, SANS calculer les couches
// (avant : tout était recalculé à chaque ouverture -> ça ramait).
void Usinage3DEditor::majVueSansCouches()
{
    m_couchesCachees = true;
    m_selAJour = true;
    if (m_tmrVue) m_tmrVue->stop();
    majVue();
    if (m_infoCouches)
        m_infoCouches->setText(QString::fromUtf8("« Recalculer les couches » pour les voir dans la vue 3D"));
}

void Usinage3DEditor::majVueMaintenant()
{
    m_couchesCachees = false;
    m_selAJour = true;
    if (m_tmrVue) m_tmrVue->stop();
    majVue();
}

void Usinage3DEditor::majVue()
{
    if (!m_vue || !isVisible()) return;
    if (Progression::enCours) { if (m_tmrVue) m_tmrVue->start(); return; }   // calcul du G-code : plus tard
    const QString f = m_fichier->text();
    if (f.isEmpty() || !blkFige()) { m_vue->setCouches({}); m_vue->setPave({}, 0, 0); return; }
    if (!m_doc || m_docChemin != f) {
        QApplication::setOverrideCursor(Qt::WaitCursor);
        m_doc = std::make_shared<CadDocument>(CadImporter::load(f));
        QApplication::restoreOverrideCursor();
        m_docChemin = f;
        if (m_doc->mesh.isEmpty()) return;
        m_vue->setDocument(*m_doc);
        m_selAJour = true;
    }
    const CadDocument &doc = *m_doc;
    m_d["bbMin"] = QJsonArray{doc.bbMin[0], doc.bbMin[1], doc.bbMin[2]};
    m_d["bbMax"] = QJsonArray{doc.bbMax[0], doc.bbMax[1], doc.bbMax[2]};
    const bool av = m_chargement; m_chargement = true;
    majOrigine();
    m_chargement = av;
    const QJsonArray o = m_d["origine"].toArray(), a = m_d["brutMin"].toArray(), b = m_d["brutMax"].toArray();
    if (o.size() == 3 && a.size() == 3 && b.size() == 3) {
        { const Orientation3D oa = Orientation3D::depuis(m_blk["orient"].toArray());   // trièdre = axes machine (comme le BLK FORM)
          m_vue->setAxesMachine(oa.axe(0), oa.axe(1), oa.axe(2)); }
        m_vue->setRepere(QVector3D(o[0].toDouble(), o[1].toDouble(), o[2].toDouble()),
                         QVector3D(a[0].toDouble(), a[1].toDouble(), a[2].toDouble()),
                         QVector3D(b[0].toDouble(), b[1].toDouble(), b[2].toDouble()));
    }
    if (m_selAJour) {                                    // zone enregistrée du bloc
        m_selAJour = false;
        const QJsonObject opc = opCourante();
        QSet<int> faces;
        for (const QJsonValue &x : opc["facesZone"].toArray()) faces.insert(x.toInt());
        m_vue->setFacesChoisies(faces);
        QVector<QVector<QVector3D>> cts;
        for (const QJsonValue &ct : opc["contoursZone"].toArray()) {
            QVector<QVector3D> pts;
            for (const QJsonValue &p : ct.toArray()) {
                const QJsonArray q = p.toArray();
                pts << QVector3D(float(q[0].toDouble()), float(q[1].toDouble()), float(q[2].toDouble()));
            }
            cts << pts;
        }
        m_vue->setContoursChoisis(cts);
        QSet<int> ex;
        for (const QJsonValue &x : m_d["facesExclues"].toArray()) ex.insert(x.toInt());
        m_vue->setFacesExclues(ex);
        m_vue->setSelectionFaces(true);
        m_vue->setModeExclure(m_bModeExcl && m_bModeExcl->isChecked());
    }
    if (m_couchesCachees) { cacherCouches(); return; }
    // Couches en direct : ébauche (orange) de l'opération d'ébauche (la courante,
    // sinon la première) ; finition (vert) de l'opération de finition (la
    // courante, sinon la première), dans sa zone ; pavé de surfaçage (bleu).
    const QJsonObject tout = donnees();
    const QJsonArray ops = tout["operations"].toArray();
    const bool courEb = m_opCour >= 0 && m_opCour < ops.size() && Usinage3DGenerator::estEbauche(ops[m_opCour].toObject());
    const int iEb = courEb ? m_opCour : premiereOp(true);
    const int iFin = (!courEb && m_opCour >= 0 && m_opCour < ops.size()) ? m_opCour : premiereOp(false);
    if (std::fabs(m_zBasModele) < 1e-9 && opCourante()["facesZone"].toArray().isEmpty() && opCourante()["contoursZone"].toArray().isEmpty())
        m_zBasModele = doc.bbMin[2];
    auto rayon = [](const QJsonObject &op) -> double {
        bool okT = false; const int t = op["outil"].toString().trimmed().toInt(&okT);
        if (okT && t > 0) if (const ToolData *td = ToolDatabase::instance().toolByT(t)) return double(td->Routil);
        return 0.0;
    };
    QApplication::setOverrideCursor(Qt::WaitCursor);
    Usinage3DPlan plEb, plFin;
    const Orientation3D orV = Orientation3D::depuis(m_blk["orient"].toArray());
    if (iEb >= 0) plEb = planPourVue(Usinage3DGenerator::pourOperation(tout, ops[iEb].toObject()), doc, rayon(ops[iEb].toObject()), orV);
    QVector<Couche3D> fin;
    if (iFin >= 0) {
        const QJsonObject opF = ops[iFin].toObject();
        plFin = planPourVue(Usinage3DGenerator::pourOperation(tout, opF), doc, 0.0, orV);
        double pas = qMax(0.1, opF["passe"].toDouble(0.5));
        const double zTop = doc.bbMax[2];
        while ((zTop - plFin.zFin) / pas > 80) pas *= 2;     // lisible : 80 lignes au plus
        QVector<QPair<double, bool>> niv;
        for (double z = zTop - pas * 0.5; z > plFin.zFin + 1e-6; z -= pas) niv << qMakePair(z, false);
        fin = Decoupe3D::couchesAuxNiveaux(doc.mesh, niv);
        const Contours2D lim = plFin.zone.isEmpty() ? plFin.limite
                             : Decoupe3D::intersection(plFin.limite, Decoupe3D::decaler(plFin.zone, rayon(opF)));
        for (Couche3D &c : fin) c.ombre = Decoupe3D::intersection(c.ombre, lim);
    }
    QApplication::restoreOverrideCursor();
    m_vue->setCouches(iEb >= 0 ? plEb.couches : QVector<Couche3D>(), fin);
    const double zSurf = doc.bbMax[2] + (iEb >= 0 ? ops[iEb].toObject()["surepFond"].toDouble(0.2) : 0.0);
    if (iEb >= 0 && plEb.brutMax[2] > zSurf + 1e-3 && !plEb.limite.isEmpty())
        m_vue->setPave(plEb.limite.first(), zSurf, plEb.brutMax[2]);
    else
        m_vue->setPave({}, 0, 0);
    m_vue->setAffichage(m_cbEb->isChecked(), m_cbFin->isChecked(), m_cbPave->isChecked());
    majListeOps();                                       // avertissements (le modèle est chargé)
    const double oz = o.size() == 3 ? o[2].toDouble() : 0.0;
    if (iEb >= 0)
        m_infoCouches->setText(QString::fromUtf8("%1 couches, de Z %2 à Z %3 (vue 3D à droite)")
            .arg(plEb.couches.size())
            .arg(plEb.couches.isEmpty() ? 0.0 : plEb.couches.first().z - oz, 0, 'f', 2)
            .arg(plEb.couches.isEmpty() ? 0.0 : plEb.couches.last().z - oz, 0, 'f', 2));
}

// Zone cliquée dans la vue intégrée -> bloc (faces, contours, fonds, Z bas)
void Usinage3DEditor::zoneDepuisVue()
{
    if (!m_vue || m_chargement) return;
    QJsonArray fa;
    for (int f : m_vue->facesChoisies()) fa.append(f);
    QJsonArray ca;
    for (const auto &ct : m_vue->contoursChoisis()) {
        QJsonArray pa;
        for (const QVector3D &p : ct)
            pa.append(QJsonArray{qRound(p.x() * 1000.0) / 1000.0, qRound(p.y() * 1000.0) / 1000.0,
                                 qRound(p.z() * 1000.0) / 1000.0});
        ca.append(pa);
    }
    if (m_opCour >= 0 && m_opCour < m_ops.size()) {       // zone de l'opération choisie
        QJsonObject o = m_ops[m_opCour].toObject();
        o["facesZone"] = fa; o["contoursZone"] = ca;
        if (!fa.isEmpty() || !ca.isEmpty()) { o.remove("zoneRelief"); o.remove("zoneAuto"); }
        m_ops[m_opCour] = o;
    }
    QJsonArray ex;
    for (int f : m_vue->facesExclues()) ex.append(f);
    m_d["facesExclues"] = ex;
    m_d.remove("facesFonds"); m_d.remove("zFonds");
    QList<double> zf = m_vue->zFondsPlats();
    std::sort(zf.begin(), zf.end(), std::greater<double>());
    QJsonArray za;
    for (double z : zf) za.append(qRound(z * 1000.0) / 1000.0);
    m_d["zFondsAuto"] = za;
    if (!m_vue->selectionVide()) m_zBasModele = m_vue->zBasSelection();   // Z bas rempli tout seul
    majOrigine();
    majInfoFonds();
    majListeOps();
    cacherCouches();
    emit dataChanged();
}


// Parcours du balayage : l'angle ne sert qu'aux lignes, le départ qu'à l'escargot ;
// en escargot, « aller-retour » n'existe pas (on tourne toujours dans le même sens).
// Finition : l'écran ne montre que les réglages utiles au cycle choisi.
//  Balayage seul : un seul « Pas » (écart entre passes) ; profondeur de passe
//  pour le Z constant, angle de séparation pour la mixte ; passes en
//  profondeur sous « Avancé ». À côté du pas : la crête qu'il laisse.
void Usinage3DEditor::majChampsFin()
{
    if (!m_formFin || !m_stratFin || !m_lignePas || !m_btnAvFin || !m_ligneProf || !m_cbProf || !m_lblCrete) return;
    const int s = m_stratFin->currentIndex();          // 0 Z const, 1 balayage, 2 Z const + balayage, 3 mixte
    // mixte + écart constant : pas en Z des parois calculé (règle de l'hypoténuse)
    const bool hypo = s == 3 && m_motifBal && m_motifBal->currentIndex() == 2;
    m_formFin->setRowVisible(m_passeFin, s != 1 && !hypo);
    m_formFin->setRowVisible(m_angleSep, s == 3);
    if (QWidget *l = m_formFin->labelForField(m_lignePas))
        if (auto *lbl = qobject_cast<QLabel*>(l))
            lbl->setText(s == 1 ? QString::fromUtf8("Pas") : QString::fromUtf8("Écart max entre passes"));
    m_formFin->setRowVisible(m_btnAvFin, s != 0);
    m_formFin->setRowVisible(m_ligneProf, s != 0 && (m_btnAvFin->isChecked() || m_cbProf->isChecked()));
    // Hauteur de crête laissée entre deux passes
    QString t;
    bool ok = false;
    const int T = m_outilFin ? m_outilFin->text().trimmed().toInt(&ok) : 0;
    if (ok && T > 0) {
        if (const ToolData *td = ToolDatabase::instance().toolByT(T)) {
            const double r = td->Routil, p = vm(m_pasFin);
            if (r > 0) {
                if (td->toolType == ToolData::Boule) {
                    const double h = (p * 0.5 < r) ? r - std::sqrt(r * r - p * p * 0.25) : r;
                    t = QString::fromUtf8("crête ≈ %1 %2").arg(Unites::nb(h, h < 0.01 ? 4 : 3), Unites::lg());
                    // Z constant : l'écart n'est tenu que sur les parois ; sur un dessus
                    // peu pentu les couches s'écartent beaucoup (le plat n'est pas usiné)
                    if (s == 0 || s == 2)
                        t += QString::fromUtf8(" sur les parois — dessus peu pentu : bien plus (mixte conseillé)");
                    else if (hypo && m_angleSep)
                        t += QString::fromUtf8(" partout (parois : pas Z auto %1 %2)")
                                 .arg(Unites::nb(p * std::sin(qDegreesToRadians(m_angleSep->value()))), Unites::lg());
                } else {
                    t = (p < 2.0 * r) ? QString::fromUtf8("fraise plate : passes jointives")
                                      : QString::fromUtf8("pas plus grand que l'outil !");
                }
            }
        }
    }
    m_lblCrete->setText(t);
}

void Usinage3DEditor::majParcours()
{
    if (!m_motifBal) return;
    majChampsFin();
    const bool actif = m_stratFin && m_stratFin->currentIndex() != 0;   // Z constant seul : pas de balayage
    const bool esc = m_motifBal->currentIndex() == 1;
    const bool tours = m_motifBal->currentIndex() >= 1;          // escargot ou écart constant : pas d'angle, un seul sens
    m_motifBal->setEnabled(actif);
    m_sensBal->setEnabled(actif);
    m_angleBal->setVisible(!tours); m_lblAngleBal->setVisible(!tours);
    m_departEsc->setVisible(esc); m_lblDepEsc->setVisible(esc);
    m_angleBal->setEnabled(actif); m_departEsc->setEnabled(actif);
    if (tours && m_sensBal->currentIndex() == 0) {
        const bool b = m_sensBal->blockSignals(true);
        m_sensBal->setCurrentIndex(1);
        m_sensBal->blockSignals(b);
    }
}


// ═══════════════════════════════════════════════════════════════
//  Chemin outil du bloc validé (G-code du bloc, repère pièce)
//   pièce -> machine (+ origine du BLK FORM) -> repère du STEP (sens des axes)
// ═══════════════════════════════════════════════════════════════
void Usinage3DEditor::afficherChemin(const QVector<GCodeLine> &lignes)
{
    if (!m_vue) return;
    const Orientation3D or_ = Orientation3D::depuis(m_blk["orient"].toArray());
    const QJsonArray o = m_blk["origine"].toArray();
    const QVector3D om = o.size() == 3 ? QVector3D(float(o[0].toDouble()), float(o[1].toDouble()), float(o[2].toDouble()))
                                       : QVector3D();
    auto versVue = [&](double x, double y, double z) { return or_.versModele(QVector3D(float(x), float(y), float(z)) + om); };
    static const QRegularExpression reMot("([GXYZ])\\s*([-+]?\\d*\\.?\\d+)");
    QVector<QVector3D> coupe, rapide;
    double x = 0, y = 0, z = 0, zHaut = -1e30; int mode = 0; bool aPos = false;
    double Lc = 0, Lr = 0;
    for (const GCodeLine &l : lignes) {
        QString c = l.code;
        const int p = c.indexOf('(');
        if (p >= 0) c.truncate(p);
        c = c.trimmed().toUpper();
        if (c.isEmpty()) continue;
        if (c.contains("G53")) { if (zHaut > -1e29) z = zHaut; continue; }   // dégagement machine : en haut
        double nx = x, ny = y, nz = z; bool mv = false;
        auto it = reMot.globalMatch(c);
        while (it.hasNext()) {
            const auto m = it.next();
            const QChar w = m.captured(1)[0];
            const double v = m.captured(2).toDouble();
            if (w == 'G') { const int g = int(std::lround(v)); if (g >= 0 && g <= 3) mode = g; }
            else if (w == 'X') { nx = v; mv = true; }
            else if (w == 'Y') { ny = v; mv = true; }
            else if (w == 'Z') { nz = v; mv = true; }
        }
        if (!mv) continue;
        if (aPos) {
            const double L = std::sqrt((nx - x) * (nx - x) + (ny - y) * (ny - y) + (nz - z) * (nz - z));
            QVector<QVector3D> &dst = (mode == 0) ? rapide : coupe;
            dst << versVue(x, y, z) << versVue(nx, ny, nz);
            (mode == 0 ? Lr : Lc) += L;
        }
        x = nx; y = ny; z = nz; aPos = true;
        zHaut = qMax(zHaut, z);
    }
    const QString t = opCourante()["type"].toString();
    // finitions en MAGENTA : en vert, le chemin se perdait sur les faces de la zone (vertes)
    const QVector3D col = t == "ebauche" ? QVector3D(1.0f, 0.58f, 0.15f)
                        : t == "contour" ? QVector3D(0.25f, 0.55f, 1.0f) : QVector3D(0.90f, 0.15f, 0.65f);
    m_cheminCoupe = coupe; m_cheminRapide = rapide; m_cheminCol = col;
    m_vue->setChemin(coupe, (m_cbG0 && !m_cbG0->isChecked()) ? QVector<QVector3D>() : rapide, col);
    m_cheminAffiche = true;
    if (m_infoChemin)
        m_infoChemin->setText(QString::fromUtf8("<span style='color:#1E7A2E;'><b>✔ Chemin outil calculé</b></span> : "
                                                "%1 m en usinage, %2 m en rapide (rouge)")
                              .arg(Lc / 1000.0, 0, 'f', 2).arg(Lr / 1000.0, 0, 'f', 2));
}

void Usinage3DEditor::effacerChemin(const QString &etat)
{
    if (m_vue) m_vue->setChemin({}, {}, QVector3D());
    m_cheminCoupe.clear(); m_cheminRapide.clear();
    m_cheminAffiche = false;
    if (m_infoChemin) m_infoChemin->setText(etat);
}

// ── Pouces (Configuration → Unités) ─────────────────────────────
double Usinage3DEditor::vm(const QDoubleSpinBox *s) const
{
    return m_pouce ? s->value() * Unites::MM_PAR_POUCE : s->value();
}
void Usinage3DEditor::affPouces(std::initializer_list<QDoubleSpinBox *> cases)
{
    if (!m_pouce) return;
    const bool ch = m_chargement; m_chargement = true;
    for (QDoubleSpinBox *s : cases)
        if (s) s->setValue(s->value() / Unites::MM_PAR_POUCE);
    m_chargement = ch;
}
