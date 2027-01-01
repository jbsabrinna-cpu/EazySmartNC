#include "donneescoupe.h"
#include "machinegeo.h"
#include <QMessageBox>
#pragma execution_character_set("utf-8")

#include "uniteditor.h"
#include "taraudsnormes.h"
#include "unites.h"

#include <QLineEdit>
// Case d'avance en rapide : « F-rapide » écrit dans la case (gras, figée)
// au lieu d'un 0 ou d'une case vide. En repassant en avance F, la dernière
// valeur tapée revient. Lu par toDouble(), « F-rapide » vaut 0 = rapide.
static void caseRapide(QLineEdit *e, bool rapide)
{
    if (!e) return;
    static const QString txt = QStringLiteral("F-rapide");
    if (rapide) {
        if (e->text() != txt) {
            if (e->text().toDouble() > 0) e->setProperty("valAvantRapide", e->text());
            e->setText(txt);
        }
        e->setEnabled(true);
        e->setReadOnly(true);
        e->setStyleSheet("font-weight:bold;");
    } else {
        if (e->text() == txt) e->setText(e->property("valAvantRapide").toString());
        e->setReadOnly(false);
        e->setEnabled(true);
        e->setStyleSheet("");
    }
}
#include "translator.h"
#include <QSignalBlocker>
#include <QPainterPath>
#include "pointfile.h"
#include "ui_UnitEditor.h"
#include "tooldatabase.h"
#include "pointspreviewwidget.h"
#include "fraisagetrougenerator.h"
#include <QFontMetrics>

#include "modeusin_widget.h"   // ← ajout pour le widget Mode Usinage

#include <QFileInfo>
#include <QJsonArray>
#include <QApplication>
#include <QFocusEvent>
#include <QTimer>
#include <QPainter>
#include <QToolButton>
#include <QFormLayout>
#include <QGridLayout>
#include <QButtonGroup>
#include <QPushButton>
#include <QPolygonF>
#include <QPaintEvent>
#include <functional>
#include <cmath>
#include <QPixmap>
#include <QPolygon>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QListWidget>
#include <QFileDialog>
#include <cmath>
#include "eazyfiledialog.h"

// Profondeur : une seule règle partout, comme sur la TNC (Q201) : affichée
// NÉGATIVE (vers le bas, dans la matière). On accepte les deux signes à la
// saisie, le calcul prend toujours la valeur absolue.
static QString profTxt(double p)
{
    const double a = std::fabs(p);
    return a < 1e-9 ? QStringLiteral("0") : QString::number(-a);
}

// ═══════════════════════════════════════════════════════════════
// PlongeeIconWidget supprimé — icônes gérées via :/options/ (QPixmap)



// ═══════════════════════════════════════════════════════════════
//  BadgeG — widget rond indiquant "paramètre hérité du BLK FORM"
//  - VERT  : valeur héritée (inchangée par l'utilisateur)
//  - ROUGE : valeur modifiée localement (n'hérite plus)
//  Un clic sur le badge rouge restaure la valeur héritée (→ vert).
// ═══════════════════════════════════════════════════════════════
class BadgeG : public QPushButton
{
public:
    explicit BadgeG(QWidget *parent = nullptr) : QPushButton(parent) {
        setText("G");
        setFixedSize(22, 22);
        setCursor(Qt::PointingHandCursor);
        setFlat(true);
        setFocusPolicy(Qt::NoFocus);
        setHeritance(true);
    }
    bool heritance() const { return m_inherit; }
    void setHeritance(bool on) {
        m_inherit = on;
        QString col  = on ? "#00AA00" : "#CC0000";
        QString tip  = on ? QStringLiteral("Valeur héritée du BLK FORM")
                          : QStringLiteral("Valeur modifiée localement\nCliquer pour restaurer la valeur du BLK FORM");
        setToolTip(tip);
        // Dessin fait à la main (paintEvent) : le style général des boutons
        // (marges intérieures, largeur mini) cachait le « G » -> rond vert plein.
        setStyleSheet("QPushButton{background:transparent;border:none;padding:0px;margin:0px;min-width:0px;min-height:0px;}");
        m_col = QColor(col);
        update();
    }
    // Callback à appeler quand le badge rouge est cliqué
    std::function<void()> onReset;
protected:
    void mousePressEvent(QMouseEvent *e) override {
        if (!m_inherit && onReset) onReset();
        QPushButton::mousePressEvent(e);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QColor c = m_col;
        if (underMouse()) c = c.lighter(115);
        const double d = qMin(width(), height()) - 1.0;
        const QRectF r((width() - d) / 2.0, (height() - d) / 2.0, d, d);
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawEllipse(r);
        QFont f = font();
        f.setBold(true);
        f.setPixelSize(qMax(9, int(d * 0.62)));
        p.setFont(f);
        p.setPen(Qt::white);
        p.drawText(r, Qt::AlignCenter, "G");
    }
private:
    bool m_inherit = true;
    QColor m_col = QColor("#00AA00");
};

// Survol / focus d'un champ -> dessin d'aide (clé) dans le panneau de droite
namespace {
class SurvolAide : public QObject {
public:
    UnitEditor *ed; QString cle;
    SurvolAide(UnitEditor *e, const QString &k, QObject *p) : QObject(p), ed(e), cle(k) {}
    bool eventFilter(QObject *, QEvent *ev) override {
        if (ev->type() == QEvent::Enter || ev->type() == QEvent::FocusIn) emit ed->helpRequested(cle);
        return false;
    }
};
void survolAide(UnitEditor *ed, QWidget *w, const QString &cle) { if (w) w->installEventFilter(new SurvolAide(ed, cle, w)); }
} // namespace

UnitEditor::UnitEditor(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::UnitEditor)
{
    ui->setupUi(this);

    // ── Z départ en mode Point (comme Ligne / Grille / Cercle) ──
    if (auto *fp = ui->pagePositionPoint ? ui->pagePositionPoint->findChild<QFormLayout*>("formPoint") : nullptr) {
        m_editPosZ = new QLineEdit("0", ui->pagePositionPoint);
        m_editPosZ->setObjectName("editPosZ");
        fp->addRow(new QLabel(QString::fromUtf8("Z départ"), ui->pagePositionPoint), m_editPosZ);
        connect(m_editPosZ, &QLineEdit::textChanged, this, [this](const QString&){ if (!m_syncing) emit dataChanged(); });
    }

    // ── Nom outil affiché À CÔTÉ du numéro (même ligne) ──────────
    //  Le champ T reste TOUJOURS numérique (obligatoire pour que le
    //  générateur G-code retrouve l'outil via toolByT()). Le nom
    //  n'est qu'informatif, mis à jour dès qu'un outil est sélectionné.
    //  Deux cadres sur la même ligne : carré numéro + rectangle nom.

    // ── Alignement des labels du Sommaire sur "Profondeur" ───────
    //  lblSomT/lblSomS sont figés à 30px dans le .ui, bien plus étroit
    //  que "Profondeur" (label le plus long du bloc Ø fini/Profondeur/
    //  Pas hélico, qui utilise lui un vrai QFormLayout auto-aligné).
    //  On harmonise pour que tous les champs commencent à la même
    //  position X, comme sur la page PM (déjà parfaitement alignée).
    if (ui->lblSomProfondeur) {
        int wRef = QFontMetrics(ui->lblSomProfondeur->font())
                       .horizontalAdvance(ui->lblSomProfondeur->text()) + 10;
        if (ui->lblSomT) ui->lblSomT->setMinimumWidth(wRef);
        if (ui->lblSomS) ui->lblSomS->setMinimumWidth(wRef);
    }

    // Sommaire : frameT contient déjà un QHBoxLayout (layoutT) —
    // on insère juste le nouveau label dedans, après editSomT.
    // GARDE-FOU : sans "if (!m_lblSomToolName)", ce bloc dupliquerait
    // le label à chaque rechargement (setBlockMode rappelé).
    if (ui->layoutT && !m_lblSomToolName) {
        int idxSomT = ui->layoutT->indexOf(ui->editSomT);
        ui->editSomT->setMaximumWidth(70);  // "carré" numéro
        m_lblSomToolName = new QLabel;
        m_lblSomToolName->setStyleSheet(
            "background:#FFFFFF;color:#204060;font-weight:bold;font-size:15px;"
            "border:1px solid #909090;border-radius:3px;padding:2px 6px;");
        // Pas de stretch=1 (débordait au-delà de lblSomTMode) — largeur
        // alignée sur les autres champs (S, avances) de la même colonne.
        ui->layoutT->insertWidget(idxSomT + 1, m_lblSomToolName);
        ui->layoutT->setAlignment(m_lblSomToolName, Qt::AlignVCenter);
        m_lblSomToolName->setFixedHeight(ui->editSomT->sizeHint().height());
        if (ui->editSomS) m_lblSomToolName->setMinimumWidth(ui->editSomS->sizeHint().width());
    }

    // Tool : reconstruction de la ligne T en côte-à-côte (numéro +
    // nom), via takeRow() — méthode Qt conçue pour restructurer une
    // ligne de QFormLayout proprement. GARDE-FOU obligatoire : sans
    // "if (!m_lblToolName)", ce bloc se ré-exécutait à CHAQUE appel
    // de setBlockMode(FraisageTrou) (donc à chaque rechargement de
    // bloc/programme), ré-appliquant takeRow()+insertRow() sur une
    // ligne déjà restructurée — corrompant le formulaire (labels
    // "F desc."/"F pendul." tronqués en "(mm/min)"/"(mm/tr)").
    if (ui->formTool && !m_lblToolName) {
        int row; QFormLayout::ItemRole role;
        ui->formTool->getWidgetPosition(ui->editToolT, &row, &role);
        if (row >= 0) {
            QFormLayout::TakeRowResult taken = ui->formTool->takeRow(row);
            QWidget *labelW = taken.labelItem ? taken.labelItem->widget() : nullptr;

            auto *wrap = new QWidget;
            auto *hl = new QHBoxLayout(wrap);
            hl->setContentsMargins(0,0,0,0); hl->setSpacing(4);
            ui->editToolT->setMaximumWidth(70);  // "carré" numéro
            m_lblToolName = new QLabel;
            m_lblToolName->setStyleSheet(
                "background:#FFFFFF;color:#204060;font-weight:bold;font-size:15px;"
                "border:1px solid #909090;border-radius:3px;padding:2px 6px;");
            hl->addWidget(ui->editToolT);
            hl->addWidget(m_lblToolName, 1);  // "rectangle" nom, extensible
            hl->setAlignment(m_lblToolName, Qt::AlignVCenter);
            m_lblToolName->setFixedHeight(ui->editToolT->sizeHint().height());

            if (labelW) ui->formTool->insertRow(row, labelW, wrap);
            else        ui->formTool->insertRow(row, "", wrap);

            delete taken.labelItem;    // ne détruit QUE le QLayoutItem, pas le widget
            delete taken.fieldItem;
        }

        // ── Réorganisation de l'onglet Outil en sections ─────────
        //  (outil, broche, avances, corrections, fonctions M) avec des
        //  libellés complets : les anciens libellés-icônes 24 px
        //  tronquaient le texte ("(m", "I. (n"...).
        {
            QFormLayout *f = ui->formTool;
            auto prendre = [f](QWidget *champ) -> QPair<QWidget*, QWidget*> {
                int r = -1; QFormLayout::ItemRole ro;
                f->getWidgetPosition(champ, &r, &ro);
                if (r < 0) return {nullptr, champ};
                QFormLayout::TakeRowResult t = f->takeRow(r);
                QWidget *l = t.labelItem ? t.labelItem->widget() : nullptr;
                QWidget *c = t.fieldItem ? t.fieldItem->widget() : champ;
                delete t.labelItem; delete t.fieldItem;
                return {l, c};
            };
            auto section = [](const QString &t) {
                auto *l = new QLabel(t);
                l->setStyleSheet("color:#3a8f34;font-size:15px;font-weight:700;"
                                 "letter-spacing:2px;padding-top:6px;");
                return l;
            };
            auto ligneSep = []() {
                auto *s = new QFrame; s->setFrameShape(QFrame::HLine);
                s->setStyleSheet("QFrame{background:#c8ccd8;}"); return s;
            };
            QWidget *wrapT = ui->editToolT->parentWidget();
            const auto rT   = prendre(wrapT && wrapT != ui->tabTool ? wrapT : ui->editToolT);
            const auto rS   = prendre(ui->editToolS);
            const auto rBr  = prendre(ui->widgetBroche);
            const auto rDe  = prendre(ui->editToolDescente);
            const auto rPe  = prendre(ui->editToolPendul);
            const auto rAv  = prendre(ui->editToolAvance);
            const auto rDL  = prendre(ui->editToolDL);
            const auto rDR  = prendre(ui->editToolDR);
            const auto rDR2 = prendre(ui->editToolDR2);
            const auto rM1  = prendre(ui->editToolFM1);
            const auto rM2  = prendre(ui->editToolFM2);

            // Libellés : texte simple, plus d'icône à taille fixe
            for (QLabel *l : {ui->lblToolT, ui->lblToolS, ui->lblToolDescente, ui->lblToolPendul,
                              ui->lblToolAvance, ui->lblToolDL, ui->lblToolDR, ui->lblToolDR2,
                              ui->lblToolFM1, ui->lblToolFM2, ui->lblToolBroche}) {
                if (!l) continue;
                l->setPixmap(QPixmap());
                l->setScaledContents(false);
                l->setMinimumSize(0, 0);
                l->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
                QFont fo = l->font(); fo.setBold(false); l->setFont(fo);
            }
            ui->lblToolT->setText("Numéro / nom");
            ui->lblToolS->setText("Vitesse broche S (tr/min)");
            ui->lblToolBroche->setText("Sens de rotation");
            ui->lblToolDescente->setText("Avance plongée (mm/min)");
            ui->lblToolPendul->setText("Avance rampe (mm/min)");
            ui->lblToolAvance->setText("Avance travail (mm/min)");
            ui->lblToolDL->setText("Correction longueur DL (mm)");
            ui->lblToolDR->setText("Correction rayon DR (mm)");
            ui->lblToolDR2->setText("Correction rayon d'angle DR2 (mm)");
            ui->lblToolFM1->setText("Fonction M 1");
            ui->lblToolFM2->setText("Fonction M 2");
            ui->radioM03->setText("M3  (sens horaire)");
            ui->radioM04->setText("M4  (sens anti-horaire)");
            ui->editToolDL->setPlaceholderText("0 = pas de correction");
            ui->editToolDR->setPlaceholderText("0 = pas de correction");
            ui->editToolDR2->setPlaceholderText("0 = pas de correction");
            ui->editToolFM1->setPlaceholderText("ex. M8 (arrosage)");
            ui->editToolFM2->setPlaceholderText("ex. M7 (brouillard)");

            f->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
            f->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
            auto ajouter = [f](const QPair<QWidget*, QWidget*> &r) {
                if (r.first) f->addRow(r.first, r.second); else f->addRow(QString(), r.second);
            };
            f->addRow(section("OUTIL"));            ajouter(rT);
            f->addRow(ligneSep());
            f->addRow(section("BROCHE"));           ajouter(rS);  ajouter(rBr);
            f->addRow(ligneSep());
            f->addRow(section("AVANCES"));          ajouter(rDe); ajouter(rPe); ajouter(rAv);
            f->addRow(ligneSep());
            f->addRow(section("CORRECTIONS OUTIL")); ajouter(rDL); ajouter(rDR); ajouter(rDR2);
            f->addRow(ligneSep());
            f->addRow(section("FONCTIONS M"));      ajouter(rM1); ajouter(rM2);
        }
    }

    // ── Recherche automatique du nom quand un NUMÉRO est tapé ────
    //  directement (sans passer par le tableau) — le nom déjà connu
    //  dans la base outils s'affiche quand même, pour la lisibilité.
    {
        auto lookupAndShowName = [this](const QString &text){
            bool ok = false;
            int t = text.trimmed().toInt(&ok);
            QString name;
            if (ok && t > 0) {
                if (const ToolData *td = ToolDatabase::instance().toolByT(t))
                    name = td->description;
            }
            if (m_lblSomToolName) m_lblSomToolName->setText(name);
            if (m_lblToolName)    m_lblToolName->setText(name);
        };
        connect(ui->editSomT,  &QLineEdit::textChanged, this, lookupAndShowName);
        connect(ui->editToolT, &QLineEdit::textChanged, this, lookupAndShowName);
    }

    // ─────────────────────────────────────────────
    //  Mode Usinage (Ébauche / Finition)
    // ─────────────────────────────────────────────
    m_modeUsin = new ModeUsinWidget(this);

    // On insère le widget tout en haut du panneau PM Poche
    ui->layoutPMpoche->insertWidget(0, m_modeUsin);

    connect(m_modeUsin, &ModeUsinWidget::modeChanged, this, [this](int m) {
        m_modeUsinValue = m;
        if (!m_syncing) emit dataChanged();
    });
    connect(m_modeUsin, &ModeUsinWidget::helpHover, this, &UnitEditor::helpRequested);

    // ─────────────────────────────────────────────
    //  Initialisation standard
    // ─────────────────────────────────────────────
    setupPositionPocheGroup();
    setupPlongeeIcons();
    setupPositionnementWidget();
    setupTrouTab();
    setupContourTab();
    setupFraisageTrouTab();
    setupConnections();
    setupToolSelectButton();
    ui->radioM03->setChecked(true);
    updateBadgeS();
    updateBadgeDescente();
    updateBadgePendul();
    updateBadgeAvance();
    connect(this, &UnitEditor::dataChanged, this, &UnitEditor::updateFtPointsPreview);
    QTimer::singleShot(0, this, [this]{ applyStyleSheet(); });
}

UnitEditor::~UnitEditor()
{
    delete ui;
}

static const QString CSS = QStringLiteral(
    // Taille de texte augmentée : la colonne de saisie a de la place,
    // on privilégie la lisibilité (pupitre / écran d'atelier).
    "QWidget { background:#D6D6D6; color:#202020; font-size:12.5pt; }"
    "QTabWidget::pane { background:#D6D6D6; border:1px solid #808080; }"
    "QTabBar::tab { background:#C0C0C0; color:#404040; padding:6px 16px; font-size:11.5pt;"
    "  border:1px solid #909090; border-bottom:none; border-radius:3px 3px 0 0; }"
    "QTabBar::tab:selected { background:#D6D6D6; color:#0000FF; font-weight:bold; }"
    "QLineEdit, QDoubleSpinBox, QSpinBox, QComboBox {"
    "  background:#FFFFFF; color:#0000CC; font-size:13pt;"
    "  border:1px solid #909090; border-radius:3px; padding:2px 5px; }"
    "QLineEdit:focus, QDoubleSpinBox:focus, QSpinBox:focus, QComboBox:focus {"
    "  border:2px solid #0000FF; }"
    "QCheckBox { color:#202020; font-size:12pt; }"
    "QRadioButton { color:#202020; font-size:12pt; }"
    "QPushButton { background:#E0E0E0; color:#202020; font-size:12pt;"
    "  border:1px solid #909090; border-radius:3px; padding:4px 10px; }"
    "QPushButton:pressed { background:#C0C0C0; }"
    "QLabel[badge=true] { background:#0000FF; color:#FFFFFF;"
    "  border-radius:3px; padding:1px 4px; font-size:9pt; }"
    // Sélecteurs préfixés par UnitEditor : plus spécifiques que les règles
    // de la feuille de style globale (TNC620 : QLineEdit/QLabel en 11pt)
    "UnitEditor QLabel { font-size:13pt; }"
    "UnitEditor QRadioButton, UnitEditor QCheckBox { font-size:13pt; }"
    "UnitEditor QLineEdit, UnitEditor QSpinBox, UnitEditor QDoubleSpinBox, UnitEditor QComboBox {"
    "  font-size:14pt; padding:3px 6px; }"
    "UnitEditor QTabBar::tab { font-size:12pt; padding:7px 16px; }"
    "UnitEditor QLabel[badge=true] { font-size:10pt; }"
);

BadgeG* UnitEditor::installBadgeG(QWidget *field, const QString &tooltip,
                                   std::function<void()> onReset)
{
    if (!field) return nullptr;
    QWidget *parent = field->parentWidget();
    auto *badge = new BadgeG(parent);
    badge->setToolTip(tooltip);
    badge->onReset = [this, badge, onReset]{
        if (onReset) onReset();
        badge->setHeritance(true);
        if (!m_syncing) emit dataChanged();
    };

    QLayout *pl = parent ? parent->layout() : nullptr;
    if (!pl) { badge->show(); return badge; }

    if (auto *fl = qobject_cast<QFormLayout*>(pl)) {
        int row; QFormLayout::ItemRole role;
        fl->getWidgetPosition(field, &row, &role);
        if (row >= 0) {
            auto *wrap = new QWidget(parent);
            auto *wl = new QHBoxLayout(wrap);
            wl->setContentsMargins(0,0,0,0); wl->setSpacing(6);
            fl->removeWidget(field);
            field->setParent(wrap);
            wl->addWidget(field, 1);
            wl->addWidget(badge, 0);
            fl->setWidget(row, role, wrap);
            return badge;
        }
    }
    if (auto *bl = qobject_cast<QBoxLayout*>(pl)) {
        int i = bl->indexOf(field);
        if (i >= 0) { bl->insertWidget(i + 1, badge); return badge; }
    }
    if (auto *gl = qobject_cast<QGridLayout*>(pl)) {
        int r, c, rs, cs;
        gl->getItemPosition(gl->indexOf(field), &r, &c, &rs, &cs);
        gl->addWidget(badge, r, c + cs);
        return badge;
    }
    badge->show();
    return badge;
}


// Bouton « I » à côté d'un saut de bride : incrémental = hauteur au-dessus
// du Z départ du bloc (au lieu d'une cote Z absolue)
QPushButton* UnitEditor::ajouterBoutonI(QLineEdit *f, BadgeG *badge)
{
    if (!f) return nullptr;
    auto *b = new QPushButton("I");
    b->setCheckable(true);
    b->setFixedSize(34, 30);
    b->setFocusPolicy(Qt::NoFocus);
    b->setToolTip(QString::fromUtf8("I : saut de bride au-dessus du Z départ du bloc\n(sinon : cote Z absolue)"));
    b->setStyleSheet("QPushButton{background:#FFFFFF;color:#555555;border:1px solid #808080;border-radius:4px;font-weight:bold;}"
                     "QPushButton:checked{background:#E08A00;color:#FFFFFF;border:1px solid #B06A00;}");
    QWidget *parent = f->parentWidget();
    QLayout *pl = parent ? parent->layout() : nullptr;
    if (auto *bl = qobject_cast<QBoxLayout*>(pl)) {
        bl->insertWidget(bl->indexOf(f) + 1, b);
    } else if (auto *gl = qobject_cast<QGridLayout*>(pl)) {
        int r, col, rs, cs;
        gl->getItemPosition(gl->indexOf(f), &r, &col, &rs, &cs);
        gl->addWidget(b, r, col + cs + 1);
    } else {
        b->setParent(parent); b->show();
    }
    connect(b, &QPushButton::clicked, this, [this, badge]{
        if (badge) badge->setHeritance(false);
        if (!m_syncing) emit dataChanged();
    });
    return b;
}

// Bouton « M » à côté d'un saut de bride : Z max machine (G53 Z0).
// Exclusif avec « I » ; la cote tapée est alors ignorée (champ grisé).
QPushButton* UnitEditor::ajouterBoutonM(QLineEdit *f, BadgeG *badge, QPushButton *boutonI)
{
    if (!f) return nullptr;
    auto *b = new QPushButton("M");
    b->setCheckable(true);
    b->setFixedSize(34, 30);
    b->setFocusPolicy(Qt::NoFocus);
    b->setToolTip(QString::fromUtf8("M : saut de bride en Z max machine (G53 Z0)\n"
                                    "en haut de la course Z, quelle que soit l'origine pièce"));
    b->setStyleSheet("QPushButton{background:#FFFFFF;color:#555555;border:1px solid #808080;border-radius:4px;font-weight:bold;}"
                     "QPushButton:checked{background:#185FA5;color:#FFFFFF;border:1px solid #0C447C;}");
    QWidget *parent = f->parentWidget();
    QLayout *pl = parent ? parent->layout() : nullptr;
    QWidget *apres = boutonI ? static_cast<QWidget*>(boutonI) : static_cast<QWidget*>(f);
    if (auto *bl = qobject_cast<QBoxLayout*>(pl)) {
        bl->insertWidget(bl->indexOf(apres) + 1, b);
    } else if (auto *gl = qobject_cast<QGridLayout*>(pl)) {
        int r, col, rs, cs;
        gl->getItemPosition(gl->indexOf(apres), &r, &col, &rs, &cs);
        gl->addWidget(b, r, col + cs + (apres == f ? 1 : 0));
    } else {
        b->setParent(parent); b->show();
    }
    connect(b, &QPushButton::toggled, this, [b, f, boutonI](bool on) {
        if (on && boutonI) { const QSignalBlocker s(boutonI); boutonI->setChecked(false); }
        f->setEnabled(!on);
        (void)b;
    });
    if (boutonI)
        connect(boutonI, &QPushButton::toggled, this, [b](bool on) {
            if (on && b->isChecked()) b->setChecked(false);
        });
    connect(b, &QPushButton::clicked, this, [this, badge]{
        if (badge) badge->setHeritance(false);
        if (!m_syncing) emit dataChanged();
    });
    return b;
}

void UnitEditor::setBlkFormHerited(bool origineDefinie, int origine,
                                    double zSautBride, double zLiaison,
                                    double zApproche,  double avanceLiaison)
{
    m_heritedOrigineDef    = origineDefinie;
    m_heritedOrigine       = origine;
    m_heritedSautBride     = zSautBride;
    m_heritedZLiaison      = zLiaison;
    m_heritedApproche      = zApproche;
    m_heritedAvanceLiaison = avanceLiaison;
}

void UnitEditor::applyStyleSheet()
{
    setStyleSheet(CSS);
    // Icônes des avances du Sommaire : 24 → 32 px
    for (QLabel *ico : {ui->lblSomDescente, ui->lblSomPendul, ui->lblSomAvance})
        if (ico) { ico->setMinimumSize(32, 32); ico->setMaximumSize(32, 32); }
    for (QLabel *lbl : {ui->lblSomTMode, ui->lblSomSMode,
                        ui->lblSomDescenteMode, ui->lblSomAvanceMode})
        lbl->setProperty("badge", false);
}

void UnitEditor::setReadOnly(bool ro)
{
    m_readOnly = ro;
    if (ro) {
        setStyleSheet(CSS +
                      "QLineEdit, QDoubleSpinBox, QSpinBox {"
                      "  background:#EBEBEB; color:#888888; border-color:#B0B0B0; }"
                      "QTabWidget::pane { background:#D6D6D6; }"
                      "QWidget { color:#6a7090; }");
    } else {
        setStyleSheet(CSS);
    }
    for (QLineEdit    *w : findChildren<QLineEdit*>())    w->setReadOnly(ro);
    for (QAbstractButton *w : findChildren<QAbstractButton*>()) w->setEnabled(!ro);
    for (QSpinBox     *w : findChildren<QSpinBox*>())     w->setReadOnly(ro);
    for (QDoubleSpinBox *w : findChildren<QDoubleSpinBox*>()) w->setReadOnly(ro);
}

void UnitEditor::refreshPmTabIndexes()
{
    m_trouTabIndex         = m_trouTabW         ? ui->tabWidget->indexOf(m_trouTabW)         : -1;
    m_contourTabIndex      = m_contourTabW      ? ui->tabWidget->indexOf(m_contourTabW)      : -1;
    m_fraisageTrouTabIndex = m_fraisageTrouTabW ? ui->tabWidget->indexOf(m_fraisageTrouTabW) : -1;
}

void UnitEditor::setBlockMode(BlockMode mode)
{
    prevoirMajSommaire();
    refreshPmTabIndexes();
    if (m_blockMode == mode) return;
    m_blockMode = mode;
    if (mode != FraisageTrou && m_filetMode) setFiletMode(0);
    majAlerteFraisageTrou();

    const bool isPocheVariant = (mode == Poche || mode == PocheRect || mode == PocheCirc);
    const bool isFraisageTrou = (mode == FraisageTrou);
    if (mode == Poche) m_blockMode = PocheRect;
    majLignePendul();

    int pmPocheIdx = -1;
    for (int i = 0; i < ui->tabWidget->count(); ++i)
        if (ui->tabWidget->widget(i) == ui->tabPMpoche)
            pmPocheIdx = i;

    int posIdx   = -1;
    int globIdx  = -1;
    for (int i = 0; i < ui->tabWidget->count(); ++i) {
        if (ui->tabWidget->widget(i) == ui->tabPosition)        posIdx  = i;
        if (ui->tabWidget->widget(i) == ui->tabDonneesGlobales) globIdx = i;
    }

    if (mode == Trou) {
        if (pmPocheIdx >= 0)              ui->tabWidget->setTabVisible(pmPocheIdx, false);
        if (m_trouTabIndex >= 0)          ui->tabWidget->setTabVisible(m_trouTabIndex, true);
        if (m_contourTabIndex >= 0)       ui->tabWidget->setTabVisible(m_contourTabIndex, false);
        if (m_fraisageTrouTabIndex >= 0)  ui->tabWidget->setTabVisible(m_fraisageTrouTabIndex, false);
        if (posIdx >= 0)                  ui->tabWidget->setTabVisible(posIdx, true);
        if (globIdx >= 0)                 ui->tabWidget->setTabVisible(globIdx, false);
    } else if (isFraisageTrou) {
        if (pmPocheIdx >= 0)              ui->tabWidget->setTabVisible(pmPocheIdx, false);
        if (m_trouTabIndex >= 0)          ui->tabWidget->setTabVisible(m_trouTabIndex, false);
        if (m_contourTabIndex >= 0)       ui->tabWidget->setTabVisible(m_contourTabIndex, false);
        if (m_fraisageTrouTabIndex >= 0)  ui->tabWidget->setTabVisible(m_fraisageTrouTabIndex, true);
        if (posIdx >= 0)                  ui->tabWidget->setTabVisible(posIdx, true);
        if (globIdx >= 0)                 ui->tabWidget->setTabVisible(globIdx, false);
    } else if (mode == Contour) {
        if (pmPocheIdx >= 0)         ui->tabWidget->setTabVisible(pmPocheIdx, false);
        if (m_trouTabIndex >= 0)     ui->tabWidget->setTabVisible(m_trouTabIndex, false);
        if (m_contourTabIndex >= 0)  ui->tabWidget->setTabVisible(m_contourTabIndex, true);
        if (m_fraisageTrouTabIndex >= 0) ui->tabWidget->setTabVisible(m_fraisageTrouTabIndex, false);
        if (posIdx >= 0)             ui->tabWidget->setTabVisible(posIdx, false);
        if (globIdx >= 0)            ui->tabWidget->setTabVisible(globIdx, false);
    } else {
        if (m_trouTabIndex >= 0)          ui->tabWidget->setTabVisible(m_trouTabIndex, false);
        if (m_contourTabIndex >= 0)       ui->tabWidget->setTabVisible(m_contourTabIndex, false);
        if (m_fraisageTrouTabIndex >= 0)  ui->tabWidget->setTabVisible(m_fraisageTrouTabIndex, false);
        if (pmPocheIdx >= 0)              ui->tabWidget->setTabVisible(pmPocheIdx, true);
        if (posIdx >= 0)                  ui->tabWidget->setTabVisible(posIdx, true);
        if (globIdx >= 0)                 ui->tabWidget->setTabVisible(globIdx, true);
        // Restaurer les labels et widgets modifiés par FraisageTrou
        if (ui->lblSomPasse)    ui->lblSomPasse->setText("Passe");
        if (ui->lblSomDescente) ui->lblSomDescente->setPixmap(QPixmap(":/unit/avance descente.png"));  // icône (un texte était tronqué en "sce")
        if (ui->lblCRayon)      ui->lblCRayon->setText("Rayon");
        if (ui->editPositionFichier) ui->editPositionFichier->setVisible(true);
        for (QSpinBox *sb : {ui->spinLigneNbPts, ui->spinGrilleNbX,
                             ui->spinGrilleNbY,  ui->spinCercleNbPts}) {
            if (sb) sb->setButtonSymbols(QAbstractSpinBox::UpDownArrows);
        }
        if (ui->frameDescente)  ui->frameDescente->setVisible(true);
        if (ui->lblSomDescenteMode) ui->lblSomDescenteMode->setVisible(true);
        if (ui->lblSomAvanceMode)   ui->lblSomAvanceMode->setVisible(true);
        if (ui->lblSomSMode)        ui->lblSomSMode->setVisible(true);
        if (m_somFtRbG0)   m_somFtRbG0->setVisible(false);
        if (m_somFtRbFpos) m_somFtRbFpos->setVisible(false);
        if (m_somFtRbF)    m_somFtRbF->setVisible(false);
        if (m_somFtRbFz)   m_somFtRbFz->setVisible(false);
        if (m_somFtRbRpm)  m_somFtRbRpm->setVisible(false);
        if (m_somFtRbVc)   m_somFtRbVc->setVisible(false);
        if (ui->editSomDescente) ui->editSomDescente->setEnabled(true);
        for (int i = 0; i < kFtSomPts; ++i)
            if (m_somFtPX[i]) {
                m_somFtPX[i]->setVisible(false);
                m_somFtPX[i]->parentWidget()->setVisible(false);
                if (m_somFtLbl[i]) m_somFtLbl[i]->setVisible(false);
            }
        if (m_somFtModeIcon) m_somFtModeIcon->setVisible(false);
        if (m_ftPointsPreview) m_ftPointsPreview->setVisible(false);
        if (ui->lblSomModelePts)  ui->lblSomModelePts->setVisible(true);
        if (ui->editSomModelePts) ui->editSomModelePts->setVisible(true);
    }

    // ── Hors Fraisage trou : ses champs Point 1..4, son aperçu et ses
    //  boutons F/Fz… ne doivent jamais rester affichés (ils montraient
    //  les positions du bloc précédent dans Perçage / Taraudage).
    if (!isFraisageTrou) {
        for (int i = 0; i < kFtSomPts; ++i)
            if (m_somFtPX[i]) {
                m_somFtPX[i]->parentWidget()->setVisible(false);
                if (m_somFtLbl[i]) m_somFtLbl[i]->setVisible(false);
            }
        if (m_somFtModeIcon)   m_somFtModeIcon->setVisible(false);
        if (m_ftPointsPreview) m_ftPointsPreview->setVisible(false);
        for (QWidget *w : std::initializer_list<QWidget*>{m_somFtRbG0, m_somFtRbFpos, m_somFtRbF,
                                                         m_somFtRbFz, m_somFtRbRpm, m_somFtRbVc})
            if (w) w->setVisible(false);
        if (mode == Trou) {
            if (ui->lblSomDescenteMode) ui->lblSomDescenteMode->setVisible(true);
            if (ui->lblSomAvanceMode)   ui->lblSomAvanceMode->setVisible(true);
            if (ui->lblSomSMode)        ui->lblSomSMode->setVisible(true);
            if (ui->editSomDescente)    ui->editSomDescente->setEnabled(true);
        }
    }

    // ── Contour : pas de positions ni de fichier de points ─────────
    //  Le contour porte sa propre géométrie (.cnt). Avant, en passant
    //  d'un Fraisage trou à un Contour, l'aperçu des positions, les
    //  champs Point 1..4 et « Modèle de points / fichier » restaient
    //  affichés dans le Sommaire.
    if (mode == Contour) {
        if (ui->lblSomPasse)    ui->lblSomPasse->setText("Passe");
        if (ui->lblSomDescente) ui->lblSomDescente->setPixmap(QPixmap(":/unit/avance descente.png"));  // icône (un texte était tronqué en "sce")
        if (ui->frameDescente)  ui->frameDescente->setVisible(true);
        if (ui->lblSomDescenteMode) ui->lblSomDescenteMode->setVisible(true);
        if (ui->lblSomAvanceMode)   ui->lblSomAvanceMode->setVisible(true);
        if (ui->lblSomSMode)        ui->lblSomSMode->setVisible(true);
        for (QWidget *w : std::initializer_list<QWidget*>{m_somFtRbG0, m_somFtRbFpos, m_somFtRbF,
                                                         m_somFtRbFz, m_somFtRbRpm, m_somFtRbVc})
            if (w) w->setVisible(false);
        if (ui->editSomDescente) ui->editSomDescente->setEnabled(true);
        for (int i = 0; i < kFtSomPts; ++i)
            if (m_somFtPX[i]) {
                m_somFtPX[i]->parentWidget()->setVisible(false);
                if (m_somFtLbl[i]) m_somFtLbl[i]->setVisible(false);
            }
        if (m_somFtModeIcon)      m_somFtModeIcon->setVisible(false);
        if (m_ftPointsPreview)    m_ftPointsPreview->setVisible(false);
        // Le champ « Modèle de points » devient le choix du CONTOUR :
        // un clic dessus propose Nouveau / Fichier .cnt / Éditer / DXF.
        if (ui->lblSomModelePts)  { ui->lblSomModelePts->setVisible(true);
                                    ui->lblSomModelePts->setText("Contour (cliquer pour choisir)"); }
        if (ui->editSomModelePts) { ui->editSomModelePts->setVisible(true);
                                    ui->editSomModelePts->setPlaceholderText("Aucun contour - cliquer ici"); }
        if (ui->editPositionFichier) ui->editPositionFichier->setVisible(false);
    } else if (ui->editSomModelePts) {
        ui->editSomModelePts->setPlaceholderText("Aucun fichier");
    }

    // Avance pendulaire : inutile en perçage → masquée en mode Trou,
    // visible pour Poche et Contour.
    setPendulVisible(mode != Trou && !isFraisageTrou);

    if (ui->frameAvance)  ui->frameAvance->setVisible(mode != Trou && !isFraisageTrou);

    if (ui->framePocheType)  ui->framePocheType->setVisible(false);

    if (isFraisageTrou) {
        // Sommaire FraisageTrou : Ø fini + profondeur + pas hélico + avance travail
        const QString rbStyle = R"(
            QRadioButton { color:#888; background:#222; border:1px solid #444;
                padding:1px 6px; border-radius:3px; font-size:10px; }
            QRadioButton::indicator { width:0; height:0; }
            QRadioButton:checked { color:#000; background:#A6CE39;
                border:1px solid #A6CE39; font-weight:bold; }
        )";
        if (ui->widgetDimRect)    ui->widgetDimRect->setVisible(false);
        if (ui->widgetDimCirc)    ui->widgetDimCirc->setVisible(true);
        if (ui->widgetPMRect)     ui->widgetPMRect->setVisible(false);
        if (ui->lblSomLongueur)   ui->lblSomLongueur->setVisible(false);
        if (ui->lblSomLargeur)    ui->lblSomLargeur->setVisible(false);
        if (ui->lblSomRayon)      ui->lblSomRayon->setVisible(false);
        if (ui->editSomLongueur)  ui->editSomLongueur->setVisible(false);
        if (ui->editSomLargeur)   ui->editSomLargeur->setVisible(false);
        if (ui->editSomRayon)     ui->editSomRayon->setVisible(false);
        if (ui->lblSomDiametre)   ui->lblSomDiametre->setText("Ø fini");
        if (ui->editSomDiametre)  ui->editSomDiametre->setVisible(true);
        if (ui->lblSomProfondeur) ui->lblSomProfondeur->setVisible(true);
        if (ui->editSomProfondeur)ui->editSomProfondeur->setVisible(true);
        if (ui->lblSomPasse)      { ui->lblSomPasse->setText("Pas hélico"); ui->lblSomPasse->setVisible(true); }
        if (ui->editSomPasse)     ui->editSomPasse->setVisible(true);
        if (ui->lblSomSurepLat)   ui->lblSomSurepLat->setVisible(false);
        if (ui->editSomSurepLat)  ui->editSomSurepLat->setVisible(false);
        if (ui->lblSomSurepProf)  ui->lblSomSurepProf->setVisible(false);
        if (ui->editSomSurepProf) ui->editSomSurepProf->setVisible(false);
        if (ui->frameAvance)      ui->frameAvance->setVisible(true);
        if (ui->frameDescente)    ui->frameDescente->setVisible(true);

        // ── Radios broche S (frameS) ──────────────────────────
        if (!m_somFtRbRpm) {
            m_somFtRbRpm = new QRadioButton("tr/min");
            m_somFtRbVc  = new QRadioButton("Vc");
            m_somFtRbRpm->setStyleSheet(rbStyle);
            m_somFtRbVc->setStyleSheet(rbStyle);
            m_somFtRbRpm->setChecked(true);
            auto *bgS2 = new QButtonGroup(this);
            bgS2->addButton(m_somFtRbRpm, 0);
            bgS2->addButton(m_somFtRbVc,  1);
            if (ui->layoutS) {
                if (ui->lblSomSMode) ui->lblSomSMode->setVisible(false);
                ui->layoutS->addWidget(m_somFtRbRpm);
                ui->layoutS->addWidget(m_somFtRbVc);
            }
            connect(m_somFtRbVc, &QRadioButton::toggled, this, [this](bool vc){
                if (m_blockMode == FraisageTrou) {
                    m_modeS = vc ? 1 : 0;
                    updateBadgeS();
                    if (m_ftRbVc) m_ftRbVc->setChecked(vc);
                    if (m_ftRbRpm) m_ftRbRpm->setChecked(!vc);
                }
            });
        }
        m_somFtRbRpm->setChecked(m_modeS == 0);
        m_somFtRbVc->setChecked(m_modeS == 1);
        m_somFtRbRpm->setVisible(true);
        m_somFtRbVc->setVisible(true);
        if (ui->lblSomSMode) ui->lblSomSMode->setVisible(false);

        // ── Radios positionnement (frameDescente) ─────────────
        if (!m_somFtRbG0) {
            m_somFtRbG0   = new QRadioButton("G0");
            m_somFtRbFpos = new QRadioButton("F");
            m_somFtRbG0->setStyleSheet(rbStyle);
            m_somFtRbFpos->setStyleSheet(rbStyle);
            auto *bgPos = new QButtonGroup(this);
            bgPos->addButton(m_somFtRbG0,   0);
            bgPos->addButton(m_somFtRbFpos, 1);
            // Insérer dans layoutDescente à la place du lblSomDescenteMode
            if (ui->layoutDescente) {
                if (ui->lblSomDescenteMode) ui->lblSomDescenteMode->setVisible(false);
                ui->layoutDescente->addWidget(m_somFtRbG0);
                ui->layoutDescente->addWidget(m_somFtRbFpos);
            }
            // Activer/désactiver le champ selon le radio

            connect(m_somFtRbG0, &QRadioButton::toggled, this, [this](bool g0){
                if (m_blockMode == FraisageTrou) {
                    m_posG0 = g0;
                    ui->editSomDescente->setPlaceholderText("mm/min");
                    caseRapide(ui->editSomDescente, g0);
                    // Synchro vers PM
                    if (!m_syncing) {
                        m_syncing = true;
                        if (m_ftRbLiaisonG0) m_ftRbLiaisonG0->setChecked(g0);
                        if (m_ftRbLiaisonF)  m_ftRbLiaisonF->setChecked(!g0);
                        m_syncing = false;
                    }
                }
            });
            // setChecked APRÈS le connect() — sinon le tout premier état
            // (G0 par défaut) ne déclenche jamais le handler ci-dessus,
            // et le champ reste avec son texte initial au lieu du
            // placeholder "G0 F-Rapide" (obligeant à recliquer F puis G0).
            m_somFtRbG0->setChecked(true);
        }
        m_somFtRbG0->setVisible(true);
        m_somFtRbFpos->setVisible(true);
        ui->editSomDescente->setPlaceholderText("mm/min");
        caseRapide(ui->editSomDescente, m_somFtRbG0->isChecked());

        // ── Radios avance travail (frameAvance) ───────────────
        if (!m_somFtRbF) {
            m_somFtRbF  = new QRadioButton("F");
            m_somFtRbFz = new QRadioButton("Fz");
            m_somFtRbF->setStyleSheet(rbStyle);
            m_somFtRbFz->setStyleSheet(rbStyle);
            m_somFtRbFz->setChecked(true);
            auto *bgAv = new QButtonGroup(this);
            bgAv->addButton(m_somFtRbF,  0);
            bgAv->addButton(m_somFtRbFz, 1);
            if (ui->layoutAvance) {
                if (ui->lblSomAvanceMode) ui->lblSomAvanceMode->setVisible(false);
                ui->layoutAvance->addWidget(m_somFtRbF);
                ui->layoutAvance->addWidget(m_somFtRbFz);
            }
            connect(m_somFtRbF,  &QRadioButton::toggled, this, [this](bool v){
                if (v && m_blockMode == FraisageTrou) { m_modeAvance=0; if(m_ftRbFmin) m_ftRbFmin->setChecked(true); updateBadgeAvance(); }
            });
            connect(m_somFtRbFz, &QRadioButton::toggled, this, [this](bool v){
                if (v && m_blockMode == FraisageTrou) { m_modeAvance=2; if(m_ftRbFz) m_ftRbFz->setChecked(true); updateBadgeAvance(); }
            });
        }
        m_somFtRbF->setVisible(true);
        m_somFtRbFz->setVisible(true);
        // unité affichée = celle du bouton choisi (Fz -> mm/dent, F -> mm/min)
        if (ui->lblSomAvanceUnit) ui->lblSomAvanceUnit->setText(Unites::texte(trf(m_somFtRbFz->isChecked() ? "mm/dent" : "mm/min")));
        if (ui->lblSomDescenteMode) ui->lblSomDescenteMode->setVisible(false);
        if (ui->lblSomAvanceMode)   ui->lblSomAvanceMode->setVisible(false);

        // ── Champ "Fichier de points" — TOUJOURS visible ──────────
        //  Nécessaire : c'est en cliquant dedans (focus) que le menu
        //  softkey "Nouveau/Fichier/Éditer/DXF" apparaît (comme pour
        //  tous les autres cycles). Le masquer supprimait l'accès à
        //  la création/ouverture d'un fichier .pnt.
        if (ui->lblSomModelePts)  ui->lblSomModelePts->setVisible(true);
        if (ui->editSomModelePts) ui->editSomModelePts->setVisible(true);

        // ── "Fichier de points" (onglet Position) masqué aussi ────
        //  Widget partagé au-dessus des pages Ligne/Grille/Cercle/
        //  Tableau — inutile ici, Point/Tableau étant gérés par nos
        //  champs dédiés, et Ligne/Grille/Cercle par leurs propres
        //  paramètres numériques.
        if (ui->editPositionFichier) ui->editPositionFichier->setVisible(false);

        // ── Flèches +/- retirées des Nb points/colonnes/lignes ────
        //  Saisie directe au clavier uniquement, plus cohérent avec
        //  le reste de l'UI (aucun autre champ n'a de flèches).
        for (QSpinBox *sb : {ui->spinLigneNbPts, ui->spinGrilleNbX,
                             ui->spinGrilleNbY,  ui->spinCercleNbPts}) {
            if (sb) sb->setButtonSymbols(QAbstractSpinBox::NoButtons);
        }

        // ── Icône du mode position actif, dupliquée dans le Sommaire ──
        if (!m_somFtModeIcon) {
            QLayout *parentLay2 = ui->editSomModelePts
                ? ui->editSomModelePts->parentWidget()->layout() : nullptr;
            if (auto *vbox2 = qobject_cast<QVBoxLayout*>(parentLay2)) {
                int idx2 = vbox2->indexOf(ui->editSomModelePts) + 1;
                m_somFtModeIcon = new QLabel;
                m_somFtModeIcon->setAlignment(Qt::AlignCenter);
                m_somFtModeIcon->setMinimumHeight(60);
                vbox2->insertWidget(idx2, m_somFtModeIcon);
            }
        }
        if (m_somFtModeIcon) m_somFtModeIcon->setVisible(true);

        // ── Aperçu graphique live des positions (tous modèles) ────
        //  Réutilise EXACTEMENT le même calcul que le générateur
        //  (FraisageTrouGenerator::computePositions) — l'aperçu ne
        //  peut donc jamais diverger du G-code réellement produit.
        if (!m_ftPointsPreview) {
            QLayout *parentLay3 = ui->editSomModelePts
                ? ui->editSomModelePts->parentWidget()->layout() : nullptr;
            if (auto *vbox3 = qobject_cast<QVBoxLayout*>(parentLay3)) {
                int idx3 = vbox3->indexOf(ui->editSomModelePts) + 1;
                m_ftPointsPreview = new PointsPreviewWidget;
                vbox3->insertWidget(idx3, m_ftPointsPreview);
            }
        }
        if (m_ftPointsPreview) {
            m_ftPointsPreview->setVisible(true);
            updateFtPointsPreview();
        }

        // ── Points 1..4 (Sommaire) — accès rapide ────────────────
        //  par défaut — c'est à l'opérateur de remplir, pas de
        //  "0.000" pré-rempli. Même style que la page Position
        //  dédiée ci-dessous (juste moins de lignes, pour la place).
        if (!m_somFtPX[0]) {
            QLayout *parentLay = ui->editSomModelePts
                ? ui->editSomModelePts->parentWidget()->layout() : nullptr;
            if (auto *vbox = qobject_cast<QVBoxLayout*>(parentLay)) {
                int insertIdx = vbox->indexOf(ui->editSomModelePts) + 1;
                for (int i = 0; i < kFtSomPts; ++i) {
                    auto *lbl = new QLabel(QString("Point %1").arg(i+1));
                    lbl->setStyleSheet("font-weight:bold;font-size:10px;color:#555;");
                    m_somFtLbl[i] = lbl;
                    auto *row = new QWidget;
                    auto *lay = new QHBoxLayout(row);
                    lay->setContentsMargins(0,0,0,0); lay->setSpacing(4);
                    m_somFtPX[i] = new QLineEdit; m_somFtPX[i]->setPlaceholderText("X");
                    m_somFtPY[i] = new QLineEdit; m_somFtPY[i]->setPlaceholderText("Y");
                    m_somFtPZ[i] = new QLineEdit; m_somFtPZ[i]->setPlaceholderText("Z");
                    lay->addWidget(new QLabel("X")); lay->addWidget(m_somFtPX[i]);
                    lay->addWidget(new QLabel("Y")); lay->addWidget(m_somFtPY[i]);
                    lay->addWidget(new QLabel("Z")); lay->addWidget(m_somFtPZ[i]);
                    vbox->insertWidget(insertIdx++, lbl);
                    vbox->insertWidget(insertIdx++, row);
                }
                auto ftPosDc = [this](){ if (!m_syncing) emit dataChanged(); };
                for (int i = 0; i < kFtSomPts; ++i)
                    for (QLineEdit *le : {m_somFtPX[i], m_somFtPY[i], m_somFtPZ[i]})
                        connect(le, &QLineEdit::textChanged, this, ftPosDc);
            }
        }

        // ── Onglet Position : page dédiée FraisageTrou — 10 points,
        //  même style. Remplace le mode "Tableau" générique (devenu
        //  redondant avec "Point" pour ce cycle).
        if (!m_ftPositionPage) {
            m_ftPositionPage = new QWidget;
            auto *pform = new QFormLayout(m_ftPositionPage);
            pform->setContentsMargins(8,8,8,8); pform->setSpacing(4);
            for (int i = 0; i < kFtPosPts; ++i) {
                auto *row = new QWidget;
                auto *lay = new QHBoxLayout(row);
                lay->setContentsMargins(0,0,0,0); lay->setSpacing(4);
                m_ftPosX[i] = new QLineEdit; m_ftPosX[i]->setPlaceholderText("X");
                m_ftPosY[i] = new QLineEdit; m_ftPosY[i]->setPlaceholderText("Y");
                m_ftPosZ[i] = new QLineEdit; m_ftPosZ[i]->setPlaceholderText("Z");
                lay->addWidget(new QLabel("X")); lay->addWidget(m_ftPosX[i]);
                lay->addWidget(new QLabel("Y")); lay->addWidget(m_ftPosY[i]);
                lay->addWidget(new QLabel("Z")); lay->addWidget(m_ftPosZ[i]);
                pform->addRow(QString("Point %1").arg(i+1), row);
            }
            auto *scroll = new QScrollArea;
            scroll->setWidget(m_ftPositionPage);
            scroll->setWidgetResizable(true);
            scroll->setFrameShape(QFrame::NoFrame);
            ui->stackPosition->addWidget(scroll);
            m_ftPositionPage = scroll;  // le widget inséré dans le stack est le scroll

            // Synchro bidirectionnelle Sommaire (4 pts) ↔ Position (10 pts, mêmes 4 premiers)
            for (int i = 0; i < kFtSomPts; ++i) {
                connect(m_somFtPX[i], &QLineEdit::textChanged, this, [this,i](const QString &v){
                    if (m_syncing) return; m_syncing=true; if(m_ftPosX[i]) m_ftPosX[i]->setText(v); m_syncing=false;
                });
                connect(m_somFtPY[i], &QLineEdit::textChanged, this, [this,i](const QString &v){
                    if (m_syncing) return; m_syncing=true; if(m_ftPosY[i]) m_ftPosY[i]->setText(v); m_syncing=false;
                });
                connect(m_somFtPZ[i], &QLineEdit::textChanged, this, [this,i](const QString &v){
                    if (m_syncing) return; m_syncing=true; if(m_ftPosZ[i]) m_ftPosZ[i]->setText(v); m_syncing=false;
                });
                connect(m_ftPosX[i], &QLineEdit::textChanged, this, [this,i](const QString &v){
                    if (m_syncing) return; m_syncing=true; if(m_somFtPX[i]) m_somFtPX[i]->setText(v); m_syncing=false;
                });
                connect(m_ftPosY[i], &QLineEdit::textChanged, this, [this,i](const QString &v){
                    if (m_syncing) return; m_syncing=true; if(m_somFtPY[i]) m_somFtPY[i]->setText(v); m_syncing=false;
                });
                connect(m_ftPosZ[i], &QLineEdit::textChanged, this, [this,i](const QString &v){
                    if (m_syncing) return; m_syncing=true; if(m_somFtPZ[i]) m_somFtPZ[i]->setText(v); m_syncing=false;
                });
            }
            auto ftPosDc2 = [this](){ if (!m_syncing) emit dataChanged(); };
            for (int i = 0; i < kFtPosPts; ++i)
                for (QLineEdit *le : {m_ftPosX[i], m_ftPosY[i], m_ftPosZ[i]})
                    connect(le, &QLineEdit::textChanged, this, ftPosDc2);
        }

        for (int i = 0; i < kFtSomPts; ++i) {
            if (m_somFtPX[i]) {
                m_somFtPX[i]->setVisible(true); m_somFtPX[i]->parentWidget()->setVisible(true);
                if (m_somFtLbl[i]) m_somFtLbl[i]->setVisible(true);
            }
        }

        return;

    }

    const bool isCirc = (m_blockMode == PocheCirc);

    if (isPocheVariant) {
        updatePocheTypeVisibility(isCirc);
        if (ui->lblSomLongueur)   ui->lblSomLongueur->setVisible(!isCirc);
        if (ui->lblSomLargeur)    ui->lblSomLargeur->setVisible(!isCirc);
        if (ui->lblSomRayon)      ui->lblSomRayon->setVisible(!isCirc);
        if (ui->editSomLongueur)  ui->editSomLongueur->setVisible(!isCirc);
        if (ui->editSomLargeur)   ui->editSomLargeur->setVisible(!isCirc);
        if (ui->editSomRayon)     ui->editSomRayon->setVisible(!isCirc);
        if (ui->lblSomDiametre)   ui->lblSomDiametre->setText("Diametre");
        if (ui->editSomDiametre)  ui->editSomDiametre->setVisible(isCirc);
        if (ui->lblSomProfondeur) ui->lblSomProfondeur->setVisible(true);
        if (ui->editSomProfondeur)ui->editSomProfondeur->setVisible(true);
        if (ui->lblSomPasse)      ui->lblSomPasse->setVisible(true);
        if (ui->editSomPasse)     ui->editSomPasse->setVisible(true);
        if (ui->lblSomSurepLat)   ui->lblSomSurepLat->setVisible(true);
        if (ui->editSomSurepLat)  ui->editSomSurepLat->setVisible(true);
        if (ui->lblSomSurepProf)  ui->lblSomSurepProf->setVisible(true);
        if (ui->editSomSurepProf) ui->editSomSurepProf->setVisible(true);
    } else if (mode == Trou) {
        // Perçage : le Sommaire permet la programmation rapide → on y garde
        // la Profondeur (synchronisée avec l'onglet PM Trou). Le diamètre
        // reste masqué : il vient de l'outil. L'avance travail (horizontale)
        // n'a pas de sens pour un foret → masquée ; seule l'avance descente
        // sert d'avance de perçage.
        if (ui->widgetDimRect)    ui->widgetDimRect->setVisible(false);
        if (ui->widgetPMRect)     ui->widgetPMRect->setVisible(false);
        if (ui->widgetDimCirc)    ui->widgetDimCirc->setVisible(false);
        if (ui->lblSomLongueur)   ui->lblSomLongueur->setVisible(false);
        if (ui->lblSomLargeur)    ui->lblSomLargeur->setVisible(false);
        if (ui->lblSomRayon)      ui->lblSomRayon->setVisible(false);
        if (ui->editSomLongueur)  ui->editSomLongueur->setVisible(false);
        if (ui->editSomLargeur)   ui->editSomLargeur->setVisible(false);
        if (ui->editSomRayon)     ui->editSomRayon->setVisible(false);
        if (ui->editSomDiametre)  ui->editSomDiametre->setVisible(false);
        if (ui->lblSomProfondeur) ui->lblSomProfondeur->setVisible(true);
        if (ui->editSomProfondeur)ui->editSomProfondeur->setVisible(true);
        if (ui->lblSomPasse)      ui->lblSomPasse->setVisible(false);
        if (ui->editSomPasse)     ui->editSomPasse->setVisible(false);
        if (ui->lblSomSurepLat)   ui->lblSomSurepLat->setVisible(false);
        if (ui->editSomSurepLat)  ui->editSomSurepLat->setVisible(false);
        if (ui->lblSomSurepProf)  ui->lblSomSurepProf->setVisible(false);
        if (ui->editSomSurepProf) ui->editSomSurepProf->setVisible(false);
    } else {
        if (ui->widgetDimRect)    ui->widgetDimRect->setVisible(false);
        if (ui->widgetDimCirc)    ui->widgetDimCirc->setVisible(false);
        if (ui->lblSomLongueur)   ui->lblSomLongueur->setVisible(false);
        if (ui->lblSomLargeur)    ui->lblSomLargeur->setVisible(false);
        if (ui->lblSomRayon)      ui->lblSomRayon->setVisible(false);
        if (ui->editSomLongueur)  ui->editSomLongueur->setVisible(false);
        if (ui->editSomLargeur)   ui->editSomLargeur->setVisible(false);
        if (ui->editSomRayon)     ui->editSomRayon->setVisible(false);
        if (ui->editSomDiametre)  ui->editSomDiametre->setVisible(false);
        if (ui->lblSomProfondeur) ui->lblSomProfondeur->setVisible(false);
        if (ui->editSomProfondeur)ui->editSomProfondeur->setVisible(false);
        if (ui->lblSomPasse)      ui->lblSomPasse->setVisible(false);
        if (ui->editSomPasse)     ui->editSomPasse->setVisible(false);
        if (ui->lblSomSurepLat)   ui->lblSomSurepLat->setVisible(false);
        if (ui->editSomSurepLat)  ui->editSomSurepLat->setVisible(false);
        if (ui->lblSomSurepProf)  ui->lblSomSurepProf->setVisible(false);
        if (ui->editSomSurepProf) ui->editSomSurepProf->setVisible(false);
    }
}

void UnitEditor::setupTrouTab()
{
    m_trouTab = new QWidget;
    auto *scroll = new QScrollArea;
    scroll->setWidget(m_trouTab);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *form = new QFormLayout(m_trouTab);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setSpacing(8);
    form->setContentsMargins(12, 12, 12, 12);

    auto secLabel = [](const QString &t) {
        auto *l = new QLabel(t);
        l->setStyleSheet("color:#3a8f34;font-size:15px;font-weight:700;letter-spacing:2px;padding-top:4px;");
        return l;
    };
    auto sepLine = []() {
        auto *f = new QFrame; f->setFrameShape(QFrame::HLine);
        f->setStyleSheet("QFrame{background:#c8ccd8;}"); return f;
    };

    form->addRow(secLabel("GÉOMÉTRIE"));
    m_trouProf = new QLineEdit("-20"); m_trouProf->setPlaceholderText("mm");
    m_trouTraversant = new QCheckBox("Traversant");
    form->addRow("Profondeur", m_trouProf);
    form->addRow("",           m_trouTraversant);
    m_trouForm = form;
    m_lignesPercage << m_trouTraversant;

    // ── TARAUDAGE (bloc Taraudage, façon cycle 209 TNC) ─────────
    //  Porte-taraud flottant : G84 (pas à droite) / G74 (pas à gauche).
    //  L'avance F = pas × S est calculée à la génération.
    {
        auto *s0 = sepLine(); auto *l0 = secLabel("TARAUDAGE");
        form->addRow(s0); form->addRow(l0);
        // 23/12/2026 : toutes les normes, métriques et pouces (Tarauds::normes())
        m_tarNorme = new QComboBox;
        for (const auto &n : Tarauds::normes()) m_tarNorme->addItem(trf(n.titre), n.code);
        m_tarTaraud = new QComboBox;
        m_tarTaraud->setMaxVisibleItems(20);
        m_tarTaraud->setProperty("uniteFixe", true);          // pas des tarauds : en mm
        remplirTarauds(0);
        m_tarPas = new QLineEdit("1.25"); m_tarPas->setPlaceholderText("mm");
        m_tarPas->setProperty("uniteFixe", true);            // le pas reste en mm (pouce : 25,4 / filets)
        m_tarGauche = new QCheckBox(QString::fromUtf8("Pas à gauche (G74, broche M4)"));
        m_tarPasse = new QLineEdit("0"); m_tarPasse->setPlaceholderText(QString::fromUtf8("mm — 0 = d'un coup"));
        auto *info = new QLabel(QString::fromUtf8(
            "Avance calculée : F = pas × S. Porte-taraud flottant. "
            "CNC12 : potentiomètre d'avance et FEED HOLD inactifs pendant le taraudage."));
        info->setWordWrap(true);
        info->setStyleSheet("color:#6a6f78;font-size:12px;");
        form->addRow("Norme", m_tarNorme);
        form->addRow("Taraud", m_tarTaraud);
        form->addRow("Pas de vis", m_tarPas);
        form->addRow("", m_tarGauche);
        form->addRow(QString::fromUtf8("Profondeur par passe (brise-copeaux)"), m_tarPasse);
        form->addRow(info);
        m_lignesTaraud << s0 << l0 << m_tarNorme << m_tarTaraud << m_tarPas << m_tarGauche << m_tarPasse << info;
        {   int a = 0, b = 0;                                    // M8 par défaut
            if (Tarauds::trouver("M8", a, b)) { m_tarNorme->setCurrentIndex(a); remplirTarauds(a); m_tarTaraud->setCurrentIndex(b); } }
        connect(m_tarNorme, &QComboBox::currentIndexChanged, this, [this](int i) {
            remplirTarauds(i);
            m_tarTaraud->setCurrentIndex(0);
            const double p = m_tarTaraud->itemData(0).toDouble();
            if (p > 0 && m_tarPas) { QSignalBlocker b(m_tarPas); m_tarPas->setText(QString::number(p, 'g', 10)); }
            emit dataChanged();
        });
        connect(m_tarTaraud, &QComboBox::currentIndexChanged, this, [this](int i) {
            const double p = m_tarTaraud->itemData(i).toDouble();
            if (p > 0 && m_tarPas) { QSignalBlocker b(m_tarPas); m_tarPas->setText(QString::number(p, 'g', 10)); }
            emit dataChanged();                                  // nom du bloc dans la liste
        });
        connect(m_tarPas, &QLineEdit::textEdited, this, [this](const QString &t) {
            // Pas tapé à la main : si ce n'est plus le pas ISO du taraud choisi -> « Pas libre »
            const double p = QString(t).replace(',', '.').toDouble();
            const int i = m_tarTaraud->currentIndex();
            if (std::fabs(m_tarTaraud->itemData(i).toDouble() - p) > 1e-6) {
                QSignalBlocker b(m_tarTaraud);
                m_tarTaraud->setCurrentIndex(m_tarTaraud->count() - 1);
            }
        });
        connect(m_tarGauche, &QCheckBox::toggled, this, [this](bool g) {
            (g ? ui->radioM04 : ui->radioM03)->setChecked(true);   // sens de broche affiché
        });
    }

    // Profondeur synchronisée entre l'onglet Sommaire (programmation rapide)
    // et l'onglet PM Trou (réglages détaillés). On modifie l'un, l'autre suit.
    connect(m_trouProf, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_syncing) return; m_syncing = true;
        if (ui->editSomProfondeur) ui->editSomProfondeur->setText(v);
        m_syncing = false;
    });
    connect(ui->editSomProfondeur, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_syncing) return; m_syncing = true;
        if (m_trouProf) m_trouProf->setText(v);
        m_syncing = false;
    });

    { auto *s1 = sepLine(); auto *l1 = secLabel("PASSES");
      form->addRow(s1); form->addRow(l1); m_lignesPasse << s1 << l1; }

    // Profondeur de passe — OBLIGATOIRE. Increment de plongee.
    // 0 ou vide => cycle incomplet (verifie a la generation).
    m_trouProfPasse = new QLineEdit("");
    m_trouProfPasse->setPlaceholderText(QString::fromUtf8("mm — 0 = d'un coup (G81), sinon débourrage G83"));
    form->addRow("Profondeur de passe", m_trouProfPasse);

    // Reduction de passe — la passe diminue de cette valeur a
    // chaque increment. 0 = passes constantes.
    m_trouReduction = new QLineEdit("0");
    m_trouReduction->setPlaceholderText("mm — 0 = passes constantes");
    form->addRow("Réduction de passe", m_trouReduction);

    // Passe minimale — plancher quand la reduction est active.
    m_trouPasseMin = new QLineEdit("0");
    m_trouPasseMin->setPlaceholderText("mm");
    form->addRow("Passe minimale", m_trouPasseMin);
    // 24/12/2026 : réduction, passe mini et brise-copeaux ne sont pas
    // utilisés par le G-code (G81 / G83 de CNC12) -> cachés
    m_lignesPasse << m_trouProfPasse;
    m_lignesInutiles << m_trouReduction << m_trouPasseMin;

    { auto *s2 = sepLine(); auto *l2 = secLabel("BRISE-COPEAUX");
      form->addRow(s2); form->addRow(l2); m_lignesInutiles << s2 << l2; }

    // Profondeur brise-copeaux — petit retrait casse-copeau tous
    // les X mm. 0 = pas de brise-copeaux.
    m_trouProfBrise = new QLineEdit("0");
    m_trouProfBrise->setPlaceholderText("mm — 0 = désactivé");
    form->addRow("Profondeur brise-copeaux", m_trouProfBrise);

    // Retrait brise-copeaux — valeur du petit recul. Defaut 0.2.
    m_trouRetraitBrise = new QLineEdit("0.2");
    m_trouRetraitBrise->setPlaceholderText("mm");
    form->addRow("Retrait brise-copeaux", m_trouRetraitBrise);
    m_lignesInutiles << m_trouProfBrise << m_trouRetraitBrise;

    {   auto *s3 = sepLine(); auto *l3 = secLabel("DIVERS");
        form->addRow(s3); form->addRow(l3); m_lignesTempo << s3 << l3; }

    // Temporisation en fond de percage (secondes). 0 = pas de pause.
    m_trouTempoFond = new QLineEdit("0");
    m_trouTempoFond->setPlaceholderText("s — 0 = pas de pause");
    form->addRow("Tempo fond", m_trouTempoFond);
    m_lignesTempo << m_trouTempoFond;

    form->addRow(sepLine());
    form->addRow(secLabel("SÉCURITÉS"));
    m_trouApproche = new QLineEdit("2"); m_trouApproche->setPlaceholderText("mm au-dessus du brut");
    m_trouSautBride = new QLineEdit("50"); m_trouSautBride->setPlaceholderText("mm");
    form->addRow("Approche",      m_trouApproche);
    form->addRow("Saut de bride", m_trouSautBride);

    m_trouZLiaison      = new QLineEdit("5");   m_trouZLiaison->setPlaceholderText("mm");
    m_trouAvanceLiaison = new QLineEdit("0");   m_trouAvanceLiaison->setPlaceholderText("mm/min (0=G0)");
    form->addRow("Z liaison",      m_trouZLiaison);
    form->addRow("Avance liaison", m_trouAvanceLiaison);
    m_lignesInutiles << m_trouAvanceLiaison;        // perçages : liaison toujours en G0
    m_trouEntreSB = new QCheckBox(QString::fromUtf8("Entre deux positions : remonter au saut de bride (brides)"));
    m_trouEntreSB->setToolTip(QString::fromUtf8("Coché : entre deux positions du bloc, l'outil remonte au saut de bride (au-dessus des brides).\nDécoché : il reste au Z liaison, juste au-dessus de la pièce, pour gagner du temps."));
    form->addRow(QString(), m_trouEntreSB);
    survolAide(this, m_trouEntreSB, "liaison_entre");
    survolAide(this, m_trouZLiaison, "h_liaison");
    connect(m_trouEntreSB, &QCheckBox::toggled, this, [this](bool){ emit helpRequested("liaison_entre"); if (!m_syncing) emit dataChanged(); });

    m_trouChkOrigine = new QCheckBox("Définir");
    m_trouCbOrigine  = new QComboBox;
    m_trouCbOrigine->addItems({"G54","G55","G56","G57","G58","G59"});
    m_trouCbOrigine->setEnabled(false);
    connect(m_trouChkOrigine, &QCheckBox::toggled, m_trouCbOrigine, &QComboBox::setEnabled);
    auto *trouOriginWrap = new QWidget;
    auto *trouOriginLay = new QHBoxLayout(trouOriginWrap);
    trouOriginLay->setContentsMargins(0,0,0,0); trouOriginLay->setSpacing(8);
    trouOriginLay->addWidget(m_trouChkOrigine);
    trouOriginLay->addWidget(m_trouCbOrigine);
    trouOriginLay->addStretch();
    form->addRow("N° origine", trouOriginWrap);

    m_bgTrouApproche = installBadgeG(m_trouApproche,
        QStringLiteral("Z approche — hérité du BLK FORM"),
        [this]{ if (m_trouApproche) m_trouApproche->setText(QString::number(m_heritedApproche)); });
    m_bgTrouSautBride = installBadgeG(m_trouSautBride,
        QStringLiteral("Z saut de bride — hérité du BLK FORM"),
        [this]{ if (m_trouSautBride) m_trouSautBride->setText(QString::number(m_heritedSautBride));
                if (m_iTrouSB) m_iTrouSB->setChecked(m_heritedSautBrideInc);
                if (m_mTrouSB) m_mTrouSB->setChecked(m_heritedSautBrideMachine); });
    m_iTrouSB = ajouterBoutonI(m_trouSautBride, m_bgTrouSautBride);
    m_mTrouSB = ajouterBoutonM(m_trouSautBride, m_bgTrouSautBride, m_iTrouSB);
    m_bgTrouZLiaison = installBadgeG(m_trouZLiaison,
        QStringLiteral("Z liaison — hérité du BLK FORM"),
        [this]{ if (m_trouZLiaison) m_trouZLiaison->setText(QString::number(m_heritedZLiaison)); });
    m_bgTrouAvanceLiaison = installBadgeG(m_trouAvanceLiaison,
        QStringLiteral("Avance liaison — héritée du BLK FORM"),
        [this]{ if (m_trouAvanceLiaison) m_trouAvanceLiaison->setText(QString::number(m_heritedAvanceLiaison)); });
    m_bgTrouOrigine = installBadgeG(trouOriginWrap,
        QStringLiteral("Numéro d'origine — hérité du BLK FORM"),
        [this]{
            if (m_trouChkOrigine) m_trouChkOrigine->setChecked(m_heritedOrigineDef);
            if (m_trouCbOrigine)  m_trouCbOrigine->setCurrentIndex(qBound(0, m_heritedOrigine, 5));
        });

    auto trouRedBadge = [this](BadgeG *b){ if (b) b->setHeritance(false); };
    connect(m_trouApproche,       &QLineEdit::textEdited, this, [this,trouRedBadge](const QString&){ trouRedBadge(m_bgTrouApproche); });
    connect(m_trouSautBride,      &QLineEdit::textEdited, this, [this,trouRedBadge](const QString&){ trouRedBadge(m_bgTrouSautBride); });
    connect(m_trouZLiaison,       &QLineEdit::textEdited, this, [this,trouRedBadge](const QString&){ trouRedBadge(m_bgTrouZLiaison); });
    connect(m_trouAvanceLiaison,  &QLineEdit::textEdited, this, [this,trouRedBadge](const QString&){ trouRedBadge(m_bgTrouAvanceLiaison); });
    connect(m_trouChkOrigine, &QCheckBox::toggled, this, [this,trouRedBadge](bool){ trouRedBadge(m_bgTrouOrigine); });
    connect(m_trouCbOrigine, qOverload<int>(&QComboBox::currentIndexChanged), this, [this,trouRedBadge](int){ trouRedBadge(m_bgTrouOrigine); });

    auto trouDc = [this](){ if (!m_syncing) emit dataChanged(); };
    connect(m_trouZLiaison,      &QLineEdit::textChanged, this, trouDc);
    connect(m_trouAvanceLiaison, &QLineEdit::textChanged, this, trouDc);
    connect(m_trouChkOrigine,    &QCheckBox::toggled,      this, [this,trouDc](bool){ trouDc(); });
    connect(m_trouCbOrigine,     qOverload<int>(&QComboBox::currentIndexChanged), this, [this,trouDc](int){ trouDc(); });

    int pmPocheIdx = -1;
    for (int i = 0; i < ui->tabWidget->count(); ++i)
        if (ui->tabWidget->widget(i) == ui->tabPMpoche)
            pmPocheIdx = i;
    int insertAt = (pmPocheIdx >= 0) ? pmPocheIdx + 1 : ui->tabWidget->count();
    m_trouTabIndex = ui->tabWidget->insertTab(insertAt, scroll, "PM Trou");
    m_trouTabW = scroll;
    ui->tabWidget->setTabVisible(m_trouTabIndex, false);
}

// ─────────────────────────────────────────────────────────────
//  setupContourTab — VERSION MODIFIÉE avec Plongée + Entrée + Sortie
// ─────────────────────────────────────────────────────────────
void UnitEditor::setupContourTab()
{
    m_contourTab = new QWidget;
    auto *scroll = new QScrollArea;
    scroll->setWidget(m_contourTab);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *form = new QFormLayout(m_contourTab);
    m_cntForm = form;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setSpacing(8);
    form->setContentsMargins(12, 12, 12, 12);

    auto secLabel = [](const QString &t) {
        auto *l = new QLabel(t);
        l->setStyleSheet("color:#3a8f34;font-size:15px;font-weight:700;"
                         "letter-spacing:2px;padding-top:4px;");
        return l;
    };
    auto sepLine = []() {
        auto *f = new QFrame; f->setFrameShape(QFrame::HLine);
        f->setStyleSheet("QFrame{background:#c8ccd8;}"); return f;
    };
    auto makeEdit = [](const QString &def, const QString &ph="") {
        auto *e = new QLineEdit(def);
        if (!ph.isEmpty()) e->setPlaceholderText(ph);
        return e;
    };

    // ── Mode d'usinage (Ebauche / Finition / Eb+Fin) ─────────
    //  Widget partage entre les 3 boutons radio. Determine quelles
    //  phases sont generees dans le NC (voir generateContour).
    m_modeUsinContour = new ModeUsinWidget(m_contourTab);
    form->addRow(m_modeUsinContour);
    connect(m_modeUsinContour, &ModeUsinWidget::modeChanged, this, [this](int m) {
        m_modeUsinContourValue = m;
        if (!m_syncing) emit dataChanged();
    });
    connect(m_modeUsinContour, &ModeUsinWidget::helpHover, this, &UnitEditor::helpRequested);

    // ── Géométrie ────────────────────────────────────────────
    form->addRow(secLabel("GÉOMÉTRIE"));
    m_cntZDepart    = makeEdit("0",  "mm"); form->addRow(QString::fromUtf8("Z départ"), m_cntZDepart);
    m_cntZDepart->setToolTip(QString::fromUtf8("Z de la surface où commence l'usinage (0 = dessus du brut). La profondeur se compte depuis ce Z."));
    m_cntProfondeur = makeEdit("-10", "mm"); form->addRow("Profondeur Z",    m_cntProfondeur);
    m_cntPasse      = makeEdit("3",  "mm"); form->addRow("Prof/passe",       m_cntPasse);
    m_cntSurepLat   = makeEdit("0.2","mm"); form->addRow("Surcote latérale", m_cntSurepLat);
    m_cntSurepProf  = makeEdit("0.1","mm"); form->addRow("Surcote fond",     m_cntSurepProf);
    m_cntPasseFin   = makeEdit("0",  "mm"); form->addRow("Passe finition",   m_cntPasseFin);
    auto dcCnt = [this](const QString&){ if(!m_syncing) emit dataChanged(); };
    for(auto *e : {m_cntZDepart,m_cntProfondeur,m_cntPasse,m_cntSurepLat,m_cntSurepProf,m_cntPasseFin})
        connect(e, &QLineEdit::textChanged, this, dcCnt);

    // ── Step-over % (recouvrement de l'ebauche adaptative) ───
    //  60% = passes Clipper espacees de 0.6 * diametre outil.
    //  Utilise uniquement en mode Ebauche ou Eb+Fin.
    m_cntStepOverPct = new QSpinBox;
    m_cntStepOverPct->setRange(10, 95);
    m_cntStepOverPct->setSuffix(" %");
    m_cntStepOverPct->setValue(60);
    m_cntStepOverPct->setToolTip("Recouvrement entre passes d'ebauche (% du diametre outil)");
    form->addRow("Step-over ebauche", m_cntStepOverPct);
    connect(m_cntStepOverPct, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int){ if(!m_syncing) emit dataChanged(); });

    // ── Mode fraisage uniquement (G40/G41/G42 supprimes) ──────
    //  La compensation est calculee par EazyNC (offset Clipper), pas par
    //  le controleur. Le NC est toujours en G40, donc plus de choix de
    //  correction a faire par l'utilisateur.
    form->addRow(sepLine());
    form->addRow(secLabel("FRAISAGE"));

    // Mode fraisage / correction de rayon / mode d'approche (façon UNIT 125)
    form->addRow(construireReglagesContour(m_cntPm, false));
    m_cntPm.mode[0]->setObjectName("cnt_rbAval");
    m_cntPm.mode[1]->setObjectName("cnt_rbOppo");

    // ── Stratégie de finition (Contour complet / Coins uniquement) ──
    //  Coins = rest machining : ne nettoie QUE les rayons concaves que
    //  l'outil precedent (defini dans Outil ebauche) n'a pas pu faire.
    form->addRow(sepLine());
    form->addRow(secLabel("FINITION"));

    auto *finBox = new QWidget;
    auto *finLay = new QHBoxLayout(finBox);
    finLay->setContentsMargins(0,0,0,0);
    m_cntRbFinitContour = new QRadioButton("Contour complet");
    m_cntRbFinitCoins   = new QRadioButton("Coins uniquement");
    m_cntRbFinitCoinsCont = new QRadioButton("Coins + contour");
    m_cntRbFinitCoinsCont->setObjectName("cnt_rbFinitCoinsCont");
    m_cntRbFinitCoinsCont->setToolTip(QString::fromUtf8(
        "Nettoie d'abord les coins que l'outil d'ébauche n'a pas pu faire,\npuis repasse tout le contour."));
    m_cntRbFinitContour->setChecked(true);
    m_cntRbFinitContour->setObjectName("cnt_rbFinitContour");
    m_cntRbFinitCoins->setObjectName("cnt_rbFinitCoins");
    finLay->addWidget(m_cntRbFinitContour);
    finLay->addWidget(m_cntRbFinitCoins);
    finLay->addWidget(m_cntRbFinitCoinsCont);
    form->addRow("Stratégie", finBox);

    m_cntLblToolEbauche = new QLabel("Outil ébauche");
    m_cntToolRefEbauche = makeEdit("", "T1, T2…");
    m_cntToolRefEbauche->setToolTip(
        "Reference de l'outil d'ebauche precedent (ex: T1).\n"
        "Utilise par 'Coins uniquement' pour calculer la zone residuelle.");
    form->addRow(m_cntLblToolEbauche, m_cntToolRefEbauche);
    // Active/desactive le champ outil selon strategie
    auto updFinitUi = [this]() {
        bool coins = (m_cntRbFinitCoins && m_cntRbFinitCoins->isChecked())
                  || (m_cntRbFinitCoinsCont && m_cntRbFinitCoinsCont->isChecked());
        if (!m_syncing) {   // même choix dans le Sommaire
            m_cntStrat = (m_cntRbFinitCoins && m_cntRbFinitCoins->isChecked()) ? 1
                       : (m_cntRbFinitCoinsCont && m_cntRbFinitCoinsCont->isChecked()) ? 2 : 0;
            if (m_somStrat) if (auto *b = m_somStrat->button(m_cntStrat)) {
                const bool sv = m_somSync; m_somSync = true; b->setChecked(true); m_somSync = sv;
            }
        }
        if (m_cntLblToolEbauche) m_cntLblToolEbauche->setEnabled(coins);
        if (m_cntToolRefEbauche) m_cntToolRefEbauche->setEnabled(coins);
    };
    updFinitUi();
    connect(m_cntRbFinitContour, &QRadioButton::toggled,
            this, [this,updFinitUi](bool){ updFinitUi(); if(!m_syncing) emit dataChanged(); });
    connect(m_cntRbFinitCoins, &QRadioButton::toggled,
            this, [this,updFinitUi](bool){ updFinitUi(); if(!m_syncing) emit dataChanged(); });
    connect(m_cntRbFinitCoinsCont, &QRadioButton::toggled,
            this, [this,updFinitUi](bool){ updFinitUi(); if(!m_syncing) emit dataChanged(); });
    connect(m_cntToolRefEbauche, &QLineEdit::textChanged,
            this, [this](const QString&){ if(!m_syncing) emit dataChanged(); });

    // ╔══════════════════════════════════════════════════════════╗
    // ║  NOUVEAU : PLONGÉE Z                                     ║
    // ╚══════════════════════════════════════════════════════════╝
    {   // section cachée : la plongée rapide est le choix F-rapide de l'avance de descente
        QWidget *sl = sepLine(); QWidget *st = secLabel("PLONGÉE Z");
        form->addRow(sl); form->addRow(st);
        sl->setVisible(false); st->setVisible(false);
    }
    {
        auto *box = new QWidget;
        auto *lay = new QHBoxLayout(box);
        lay->setContentsMargins(0,0,0,0); lay->setSpacing(8);
        m_cntRbPlongeeG0 = new QRadioButton("Rapide  G0");
        m_cntRbPlongeeF  = new QRadioButton("Avance  F descente");
        m_cntRbPlongeeG0->setChecked(true);
        m_cntRbPlongeeG0->setToolTip("Descente rapide G0 (point d'approche hors matiere)");
        m_cntRbPlongeeF->setToolTip("Descente G1 a l'avance F descente");
        lay->addWidget(m_cntRbPlongeeG0);
        lay->addWidget(m_cntRbPlongeeF);
        lay->addStretch();
        form->addRow("Plongée", box);
        // doublon du choix F-rapide de l'avance de descente (Sommaire) : caché
        box->setVisible(false);
        if (auto *lbl = form->labelForField(box)) lbl->setVisible(false);
        connect(m_cntRbPlongeeG0, &QRadioButton::toggled, this, [this](bool){ if(!m_syncing) emit dataChanged(); });
        connect(m_cntRbPlongeeF,  &QRadioButton::toggled, this, [this](bool){ if(!m_syncing) emit dataChanged(); });
    }

    // ── Sécurités ────────────────────────────────────────────
    form->addRow(sepLine());
    form->addRow(secLabel("SÉCURITÉS"));
    m_cntApproche   = makeEdit("2",  "mm"); form->addRow("Approche",      m_cntApproche);
    m_cntSautBride  = makeEdit("50", "mm"); form->addRow("Saut de bride", m_cntSautBride);

    m_cntZLiaison      = new QLineEdit("5");   m_cntZLiaison->setPlaceholderText("mm");
    m_cntAvanceLiaison = new QLineEdit("0");   m_cntAvanceLiaison->setPlaceholderText("mm/min (0=G0)");
    form->addRow("Z liaison",      m_cntZLiaison);
    form->addRow("Avance liaison", m_cntAvanceLiaison);

    m_cntChkOrigine = new QCheckBox("Définir");
    m_cntCbOrigine  = new QComboBox;
    m_cntCbOrigine->addItems({"G54","G55","G56","G57","G58","G59"});
    m_cntCbOrigine->setEnabled(false);
    connect(m_cntChkOrigine, &QCheckBox::toggled, m_cntCbOrigine, &QComboBox::setEnabled);
    auto *cntOriginWrap = new QWidget;
    auto *cntOriginLay = new QHBoxLayout(cntOriginWrap);
    cntOriginLay->setContentsMargins(0,0,0,0); cntOriginLay->setSpacing(8);
    cntOriginLay->addWidget(m_cntChkOrigine);
    cntOriginLay->addWidget(m_cntCbOrigine);
    cntOriginLay->addStretch();
    form->addRow("N° origine", cntOriginWrap);

    m_bgCntApproche = installBadgeG(m_cntApproche,
        QStringLiteral("Z approche — hérité du BLK FORM"),
        [this]{ if (m_cntApproche) m_cntApproche->setText(QString::number(m_heritedApproche)); });
    m_bgCntSautBride = installBadgeG(m_cntSautBride,
        QStringLiteral("Z saut de bride — hérité du BLK FORM"),
        [this]{ if (m_cntSautBride) m_cntSautBride->setText(QString::number(m_heritedSautBride));
                if (m_iCntSB) m_iCntSB->setChecked(m_heritedSautBrideInc);
                if (m_mCntSB) m_mCntSB->setChecked(m_heritedSautBrideMachine); });
    m_iCntSB = ajouterBoutonI(m_cntSautBride, m_bgCntSautBride);
    m_mCntSB = ajouterBoutonM(m_cntSautBride, m_bgCntSautBride, m_iCntSB);
    m_bgCntZLiaison = installBadgeG(m_cntZLiaison,
        QStringLiteral("Z liaison — hérité du BLK FORM"),
        [this]{ if (m_cntZLiaison) m_cntZLiaison->setText(QString::number(m_heritedZLiaison)); });
    m_bgCntAvanceLiaison = installBadgeG(m_cntAvanceLiaison,
        QStringLiteral("Avance liaison — héritée du BLK FORM"),
        [this]{ if (m_cntAvanceLiaison) m_cntAvanceLiaison->setText(QString::number(m_heritedAvanceLiaison)); });
    m_bgCntOrigine = installBadgeG(cntOriginWrap,
        QStringLiteral("Numéro d'origine — hérité du BLK FORM"),
        [this]{
            if (m_cntChkOrigine) m_cntChkOrigine->setChecked(m_heritedOrigineDef);
            if (m_cntCbOrigine)  m_cntCbOrigine->setCurrentIndex(qBound(0, m_heritedOrigine, 5));
        });

    auto cntRedBadge = [this](BadgeG *b){ if (b) b->setHeritance(false); };
    connect(m_cntApproche,       &QLineEdit::textEdited, this, [this,cntRedBadge](const QString&){ cntRedBadge(m_bgCntApproche); });
    connect(m_cntSautBride,      &QLineEdit::textEdited, this, [this,cntRedBadge](const QString&){ cntRedBadge(m_bgCntSautBride); });
    connect(m_cntZLiaison,       &QLineEdit::textEdited, this, [this,cntRedBadge](const QString&){ cntRedBadge(m_bgCntZLiaison); });
    connect(m_cntAvanceLiaison,  &QLineEdit::textEdited, this, [this,cntRedBadge](const QString&){ cntRedBadge(m_bgCntAvanceLiaison); });
    connect(m_cntChkOrigine, &QCheckBox::toggled, this, [this,cntRedBadge](bool){ cntRedBadge(m_bgCntOrigine); });
    connect(m_cntCbOrigine, qOverload<int>(&QComboBox::currentIndexChanged), this, [this,cntRedBadge](int){ cntRedBadge(m_bgCntOrigine); });

    auto cntDc = [this](){ if (!m_syncing) emit dataChanged(); };
    connect(m_cntZLiaison,      &QLineEdit::textChanged, this, cntDc);
    connect(m_cntAvanceLiaison, &QLineEdit::textChanged, this, cntDc);
    connect(m_cntChkOrigine,    &QCheckBox::toggled,      this, [this,cntDc](bool){ cntDc(); });
    connect(m_cntCbOrigine,     qOverload<int>(&QComboBox::currentIndexChanged), this, [this,cntDc](int){ cntDc(); });

    // ── Fichier contour ───────────────────────────────────────
    form->addRow(sepLine());
    form->addRow(secLabel("CONTOUR"));

    m_cntNomFichier = new QLabel("— aucun contour —");
    m_cntNomFichier->setStyleSheet(
        "color:#6688cc;font-style:italic;font-size:11px;padding:4px 0;");
    form->addRow("Fichier", m_cntNomFichier);

    auto *btnRow = new QWidget;
    auto *btnLay = new QHBoxLayout(btnRow);
    btnLay->setContentsMargins(0,0,0,0); btnLay->setSpacing(6);

    auto makeBtn = [](const QString &label, const QString &icon) {
        auto *b = new QPushButton(label);
        b->setStyleSheet(
            "QPushButton{background:#E0E8FF;color:#0000FF;"
            "border:1px solid #2a3a6a;border-radius:4px;padding:5px 12px;"
            "font-size:11px;}"
            "QPushButton:hover{background:#1e3255;}");
        Q_UNUSED(icon);
        return b;
    };

    auto *btnDessiner = makeBtn("✏  Dessiner", "");
    auto *btnImporter = makeBtn("📂  DXF", "");
    btnDessiner->setObjectName("cnt_btnDessiner");
    btnImporter->setObjectName("cnt_btnImporter");
    auto *btnOuvrir = makeBtn("📁  Ouvrir un .cnt", "");
    btnOuvrir->setObjectName("cnt_btnOuvrir");
    btnLay->addWidget(btnOuvrir);
    btnLay->addWidget(btnDessiner);
    btnLay->addWidget(btnImporter);
    m_cntBtn3D = makeBtn(QString::fromUtf8("🧊  Depuis le modèle 3D"), "");
    m_cntBtn3D->setObjectName("cnt_btnModele3D");
    m_cntBtn3D->setToolTip(QString::fromUtf8("Choisir le contour sur le modèle 3D (STEP ou STL) du BLK FORM"));
    btnLay->addWidget(m_cntBtn3D);
    connect(m_cntBtn3D, &QPushButton::clicked, this, &UnitEditor::contour3DDemande);
    connect(btnOuvrir, &QPushButton::clicked, this, &UnitEditor::openPointFile);
    form->addRow("", btnRow);
    m_cntBtnRow = btnRow;
    // Contournage 3D : à la place des boutons, le choix sur le STEP
    {
        m_cntStepRow = new QWidget;
        auto *hl = new QHBoxLayout(m_cntStepRow);
        hl->setContentsMargins(0, 0, 0, 0);
        auto *b = makeBtn(QString::fromUtf8("🧊  Choisir le contour sur le STEP"), "");
        b->setObjectName("cnt_btnStep");
        hl->addWidget(b);
        hl->addStretch();
        connect(b, &QPushButton::clicked, this, &UnitEditor::openStepContour);
        form->addRow("", m_cntStepRow);
        m_cntStepRow->setVisible(false);
    }

    connect(btnDessiner, &QPushButton::clicked, this, [this]{
        // Poche contour : on dessine la ligne choisie dans la liste (poche ou îlot)
        if (m_pocMode && m_pocTable && m_pocTable->currentRow() >= 0)
            if (auto *it = m_pocTable->item(m_pocTable->currentRow(), 0)) {
                const QString f = it->data(Qt::UserRole).toString();
                if (!f.isEmpty()) { emit openContourEditor(f, QFileInfo(f).completeBaseName()); return; }
            }
        emit openContourEditor(m_cntFilePath, m_cntName);
    });
    connect(btnImporter, &QPushButton::clicked, this, &UnitEditor::openDxfImport);

    for (auto *e : {m_cntProfondeur, m_cntPasse, m_cntSurepLat,
                    m_cntSurepProf, m_cntPasseFin,
                    m_cntApproche, m_cntSautBride})
        connect(e, &QLineEdit::textChanged, this, [this](const QString&){ emit dataChanged(); });

    // ╔══════════════════════════════════════════════════════════╗
    // ║  POCHE DE CONTOUR : ilots + plongee                       ║
    // ╚══════════════════════════════════════════════════════════╝
    {
        auto *sep = sepLine(); form->addRow(sep);
        auto *sec = secLabel("CONTOURS DE LA POCHE"); form->addRow(sec);
        m_pocTable = new QTableWidget(0, 4);
        m_pocTable->setHorizontalHeaderLabels({"Contour", "Type", "Z départ", "Profondeur"});
        m_pocTable->verticalHeader()->setDefaultSectionSize(32);
        m_pocTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
        for (int col = 1; col < 4; ++col)
            m_pocTable->horizontalHeader()->setSectionResizeMode(col, QHeaderView::ResizeToContents);
        m_pocTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_pocTable->setSelectionMode(QAbstractItemView::SingleSelection);
        m_pocTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_pocTable->setMinimumHeight(200);
        m_pocTable->setStyleSheet("QTableWidget{background:#fff;border:1px solid #c8ccd8;border-radius:6px;font-size:12px;}"
                                  "QTableWidget::item:selected{background:#dbe7fb;color:#000;}"
                                  "QHeaderView::section{background:#eceae6;border:none;padding:4px;font-size:11px;}");
        form->addRow(m_pocTable);
        auto *hint = new QLabel("Poche : Z départ 0 = profondeur totale depuis le dessus,  Z départ < 0 = profondeur depuis ce Z.\n"
                                "Îlot : Z départ = dessus de l'îlot, profondeur = hauteur.   L'ordre compte (calques).");
        hint->setStyleSheet("color:#6a7090;font-size:11px;");
        form->addRow(hint);
        // deux lignes de boutons : sinon le formulaire déborde à droite
        auto *bw = new QWidget; auto *bv = new QVBoxLayout(bw);
        bv->setContentsMargins(0,0,0,0); bv->setSpacing(4);
        auto *bl = new QHBoxLayout; bl->setSpacing(6);
        auto *bl2 = new QHBoxLayout; bl2->setSpacing(6);
        bv->addLayout(bl); bv->addLayout(bl2);
        auto *bAdd  = new QPushButton("+  Ajouter (.cnt)");
        auto *bDel  = new QPushButton("−  Retirer");
        auto *bUp   = new QPushButton("▲");
        auto *bDown = new QPushButton("▼");
        for (auto *b : {bAdd, bDel, bUp, bDown})
            b->setStyleSheet("QPushButton{background:#E0E8FF;color:#0000FF;border:1px solid #2a3a6a;"
                             "border-radius:4px;padding:5px 12px;font-size:11px;}");
        auto *bStep = new QPushButton(QString::fromUtf8("🧊  Depuis le modèle 3D"));
        bStep->setToolTip(QString::fromUtf8("Cliquer un contour sur le modèle 3D du BLK FORM (STEP ou STL) :\n"
                                            "sur un STL, les bords des surfaces planes (fond, dessus du cadre)\n"
                                            "sont proposés. Z départ et profondeur sont remplis tout seuls."));
        bStep->setStyleSheet("QPushButton{background:#E0E8FF;color:#0000FF;border:1px solid #2a3a6a;"
                             "border-radius:4px;padding:5px 12px;font-size:11px;}");
        connect(bStep, &QPushButton::clicked, this, &UnitEditor::openStepPoche);
        auto *bBrut = new QPushButton(QString::fromUtf8("▭  Brut (poche ouverte)"));
        bBrut->setToolTip(QString::fromUtf8("Poche ouverte : le rectangle du brut agrandi (la fraise sort du brut).\n"
                                            "Ajoutez ensuite l'îlot (ex. bord intérieur du cadre) depuis le modèle 3D :\n"
                                            "la profondeur de la poche prend celle de l'îlot."));
        bBrut->setStyleSheet(bStep->styleSheet());
        connect(bBrut, &QPushButton::clicked, this, &UnitEditor::pocheBrutDemande);
        // Nouveau contour dessiné : la 1re ligne est la poche, les suivantes des îlots
        auto *bNew = new QPushButton(QString::fromUtf8("✏  Nouveau (dessiner)"));
        bNew->setToolTip(QString::fromUtf8("Crée un nouveau contour .cnt (nom demandé) et ouvre l'éditeur.\n"
                                           "Ajouté à la liste : poche si la liste est vide, sinon îlot."));
        bNew->setStyleSheet(bStep->styleSheet());
        connect(bNew, &QPushButton::clicked, this, [this]{ emit createNewPointFile(); });
        bl->addWidget(bAdd); bl->addWidget(bNew); bl->addWidget(bDel); bl->addWidget(bUp); bl->addWidget(bDown); bl->addStretch();
        bl2->addWidget(bStep); bl2->addWidget(bBrut); bl2->addStretch();
        form->addRow("", bw);
        connect(bAdd, &QPushButton::clicked, this, [this]{
            QString dir = m_cntFilePath.isEmpty() ? QString() : QFileInfo(m_cntFilePath).absolutePath();
            const QString f1 = EazyFileDialog::ouvrir(this, "Contour .cnt fermé à ajouter", dir, {"cnt"}, "CNT");
            const QStringList fs = f1.isEmpty() ? QStringList() : QStringList{f1};
            for (const QString &f : fs) {
                PocEntry e; e.file = f;
                const auto cur = pocEntries();
                e.ilot = !cur.isEmpty();                       // 1er = poche, suivants = îlots par défaut
                e.profondeur = cur.isEmpty() ? (m_cntProfondeur ? std::fabs(m_cntProfondeur->text().replace(',', '.').toDouble()) : 10.0)
                                             : cur.first().profondeur;
                e.zDepart = cur.isEmpty() ? (m_cntZDepart ? m_cntZDepart->text().replace(',', '.').toDouble() : 0.0)
                                          : cur.first().zDepart;
                pocAddRow(e);
            }
            if (!fs.isEmpty() && !m_syncing) emit dataChanged();
        });
        connect(bDel, &QPushButton::clicked, this, [this]{
            const int r = m_pocTable->currentRow();
            if (r < 0) return;
            auto l = pocEntries(); l.removeAt(r); pocSetList(l);
            if (!m_syncing) emit dataChanged();
        });
        auto move = [this](int dir){
            const int r = m_pocTable->currentRow(), t = r + dir;
            auto l = pocEntries();
            if (r < 0 || t < 0 || t >= l.size()) return;
            std::swap(l[r], l[t]); pocSetList(l); m_pocTable->selectRow(t);
            if (!m_syncing) emit dataChanged();
        };
        connect(bUp,   &QPushButton::clicked, this, [move]{ move(-1); });
        connect(bDown, &QPushButton::clicked, this, [move]{ move(+1); });

        auto *sep2 = sepLine(); form->addRow(sep2);
        auto *sec2 = secLabel("PLONGÉE DANS LA MATIÈRE"); form->addRow(sec2);
        auto *pw = new QWidget; auto *pl = new QHBoxLayout(pw);
        pl->setContentsMargins(0,0,0,0); pl->setSpacing(8);
        m_pocRbDirecte = new QRadioButton("Directe");
        m_pocRbHelice  = new QRadioButton("Hélice");
        m_pocRbRampe   = new QRadioButton("Rampe");
        m_pocRbHelice->setChecked(true);
        m_pocRbDirecte->setToolTip("Plongée droite en avance de descente (fraise à coupe au centre ou avant-trou)");
        m_pocRbHelice->setToolTip("Descente en hélice, angle = angle de rampe de l'outil");
        m_pocRbRampe->setToolTip("Descente en rampe le long de la première passe");
        pl->addWidget(m_pocRbDirecte); pl->addWidget(m_pocRbHelice); pl->addWidget(m_pocRbRampe); pl->addStretch();
        form->addRow("Plongée", pw);

        m_pocChkEntree = new QCheckBox("Imposer le point (plongée directe)");
        form->addRow("Position d'entrée", m_pocChkEntree);
        auto *xw = new QWidget; auto *xl = new QHBoxLayout(xw);
        xl->setContentsMargins(0,0,0,0); xl->setSpacing(6);
        m_pocEntreeX = makeEdit("0", "X"); m_pocEntreeY = makeEdit("0", "Y");
        xl->addWidget(new QLabel("X")); xl->addWidget(m_pocEntreeX);
        xl->addWidget(new QLabel("Y")); xl->addWidget(m_pocEntreeY);
        form->addRow("Point X / Y", xw);
        auto updEntree = [this, xw]{
            const bool dir = m_pocRbDirecte->isChecked();
            m_pocChkEntree->setEnabled(dir);
            xw->setEnabled(dir && m_pocChkEntree->isChecked());
        };
        updEntree();
        for (auto *rb : {m_pocRbDirecte, m_pocRbHelice, m_pocRbRampe})
            connect(rb, &QRadioButton::toggled, this, [this, updEntree](bool){ updEntree(); if(!m_syncing) emit dataChanged(); });
        connect(m_pocChkEntree, &QCheckBox::toggled, this, [this, updEntree](bool){ updEntree(); if(!m_syncing) emit dataChanged(); });
        for (auto *e : {m_pocEntreeX, m_pocEntreeY})
            connect(e, &QLineEdit::textChanged, this, [this](const QString&){ if(!m_syncing) emit dataChanged(); });

        m_pocOnlyRows = {sep, sec, m_pocTable, hint, bw, sep2, sec2, pw, m_pocChkEntree, xw};

        // Lignes propres au contournage (masquees en mode poche)
        auto addSection = [&](const QString &title) {
            for (auto *l : m_contourTab->findChildren<QLabel*>())
                if (l->text() == title) {
                    m_cntOnlyRows << l;
                    int row = -1; QFormLayout::ItemRole role;
                    form->getWidgetPosition(l, &row, &role);
                    if (row > 0)
                        if (auto *it = form->itemAt(row - 1, QFormLayout::SpanningRole))
                            if (auto *w = it->widget()) if (qobject_cast<QFrame*>(w) && !qobject_cast<QLabel*>(w)) m_cntOnlyRows << w;
                }
        };
        addSection("FINITION");
        addSection("ENTRÉE MATIÈRE"); addSection("SORTIE MATIÈRE");
        m_cntOnlyRows << m_cntZDepart << m_cntProfondeur << m_cntNomFichier
                      << m_cntRbFinitContour->parentWidget()
                      << m_cntToolRefEbauche;

        // ── Sommaire du contour : tout se règle aussi ici (relié au PM) ──
        if (QLayout *lay = ui->lblSomModelePts ? ui->lblSomModelePts->parentWidget()->layout() : nullptr) {
            if (auto *vb = qobject_cast<QVBoxLayout*>(lay)) {
                int idx = vb->indexOf(ui->lblSomModelePts);
                m_somCntGeo = new QWidget;
                auto *f = new QFormLayout(m_somCntGeo);
                f->setContentsMargins(0, 4, 0, 4);
                f->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
                m_somCntZ     = new QLineEdit; m_somCntZ->setPlaceholderText("mm");
                m_somCntProf  = new QLineEdit; m_somCntProf->setPlaceholderText("mm");
                m_somCntPasse = new QLineEdit; m_somCntPasse->setPlaceholderText("mm");
                m_somCntSurep = new QLineEdit; m_somCntSurep->setPlaceholderText("mm");
                f->addRow(QString::fromUtf8("Z départ (surface)"), m_somCntZ);
                f->addRow(QString::fromUtf8("Profondeur"),         m_somCntProf);
                f->addRow(QString::fromUtf8("Prof. de passe"),     m_somCntPasse);
                f->addRow(QString::fromUtf8("Surép. latérale"),    m_somCntSurep);
                vb->insertWidget(idx, m_somCntGeo);
                vb->insertWidget(idx + 1, construireReglagesContour(m_cntSom, true));
                // Ressort : le champ « Contour » descend en bas de la page
                m_somCntRessort = new QWidget;
                m_somCntRessort->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
                vb->insertWidget(idx + 2, m_somCntRessort, 10);
            }
        }
        relierReglagesContour();
        setPocheContourMode(false);
    }

    // Molette : jamais de changement de valeur par accident (voir eventFilter)
    for (QWidget *root : {static_cast<QWidget*>(this), static_cast<QWidget*>(m_contourTab)}) {
        for (auto *w : root->findChildren<QAbstractSpinBox*>()) { w->setFocusPolicy(Qt::StrongFocus); w->installEventFilter(this); }
        for (auto *w : root->findChildren<QComboBox*>())        { w->setFocusPolicy(Qt::StrongFocus); w->installEventFilter(this); }
    }

    int insertAt = (m_trouTabIndex >= 0) ? m_trouTabIndex + 1
                                         : ui->tabWidget->count();
    m_contourTabIndex = ui->tabWidget->insertTab(insertAt, scroll, "PM Contour");
    m_contourTabW = scroll;
    ui->tabWidget->setTabVisible(m_contourTabIndex, false);
}



void UnitEditor::setupPlongeeIcons()
{
    static const QString paths[3] = {
        ":/options/plongee_helicoidale.png",
        ":/options/plongee_rampe.png",
        ":/options/plongee_directe.png"
    };
    QWidget *widgets[3] = { ui->iconHelicoidale, ui->iconRampe, ui->iconDirecte };
    for (int i = 0; i < 3; ++i) {
        QWidget *ph = widgets[i];
        if (!ph) continue;
        delete ph->layout();
        auto *lay = new QHBoxLayout(ph);
        lay->setContentsMargins(2, 2, 2, 2);
        auto *lbl = new QLabel(ph);
        lbl->setAlignment(Qt::AlignCenter);
        QPixmap px(paths[i]);
        if (!px.isNull()) {
            int w = qMax(ph->maximumWidth()  - 4, 32);
            int h = qMax(ph->maximumHeight() - 4, 32);
            lbl->setPixmap(px.scaled(w, h, Qt::KeepAspectRatio,
                                     Qt::SmoothTransformation));
        }
        lay->addWidget(lbl);
    }
}

static void applyIconToLabel(QLabel *lbl, const QString &path, int w, int h)
{
    if (!lbl) return;
    QPixmap px(path);
    if (px.isNull()) return;
    lbl->setPixmap(px.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    lbl->setAlignment(Qt::AlignCenter);
}

void UnitEditor::setupPositionnementWidget()
{
    caseRapide(ui->editGlobPositionnement, true);
    connect(ui->radioFRapide, &QRadioButton::toggled, this, [this](bool checked) {
        m_posG0 = checked;
        caseRapide(ui->editGlobPositionnement, checked);
        if (m_skContext == SK_POSITIONNEMENT) onGlobPositFocused();
    });
    connect(ui->radioFValeur, &QRadioButton::toggled, this, [this](bool checked) {
        m_posG0 = !checked;
        caseRapide(ui->editGlobPositionnement, !checked);
        if (checked) ui->editGlobPositionnement->setFocus();
        if (m_skContext == SK_POSITIONNEMENT) onGlobPositFocused();
    });
    connect(ui->radioFRapide, &QRadioButton::clicked, this, [this]() { onGlobPositFocused(); });
    connect(ui->radioFValeur, &QRadioButton::clicked, this, [this]() { onGlobPositFocused(); });
}

void UnitEditor::setupConnections()
{
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, &UnitEditor::onTabChanged);

    connect(ui->editSomT,          &QLineEdit::textChanged, this, &UnitEditor::onSomTChanged);
    connect(ui->editSomS,          &QLineEdit::textChanged, this, &UnitEditor::onSomSChanged);
    connect(ui->editSomDescente,   &QLineEdit::textChanged, this, &UnitEditor::onSomDescenteChanged);
    connect(ui->editSomAvance,     &QLineEdit::textChanged, this, &UnitEditor::onSomAvanceChanged);
    connect(ui->editSomLongueur,   &QLineEdit::textChanged, this, &UnitEditor::onSomLongueurChanged);
    connect(ui->editSomLargeur,    &QLineEdit::textChanged, this, &UnitEditor::onSomLargeurChanged);
    connect(ui->editSomRayon,      &QLineEdit::textChanged, this, &UnitEditor::onSomRayonChanged);
    connect(ui->editSomDiametre,   &QLineEdit::textChanged, this, &UnitEditor::onSomDiametreChanged);
    connect(ui->editSomProfondeur, &QLineEdit::textChanged, this, &UnitEditor::onSomProfondeurChanged);
    connect(ui->editSomPasse,      &QLineEdit::textChanged, this, &UnitEditor::onSomPasseChanged);
    connect(ui->editSomSurepLat,   &QLineEdit::textChanged, this, &UnitEditor::onSomSurepLatChanged);
    connect(ui->editSomSurepProf,  &QLineEdit::textChanged, this, &UnitEditor::onSomSurepProfChanged);

    connect(ui->editToolT,         &QLineEdit::textChanged, this, &UnitEditor::onToolTChanged);
    connect(ui->editToolS,         &QLineEdit::textChanged, this, &UnitEditor::onToolSChanged);
    connect(ui->editToolDescente,  &QLineEdit::textChanged, this, &UnitEditor::onToolDescenteChanged);
    connect(ui->editToolAvance,    &QLineEdit::textChanged, this, &UnitEditor::onToolAvanceChanged);

    connect(ui->editPMLongueur,   &QLineEdit::textChanged, this, [this](){ onPMChanged(); });
    connect(ui->editPMLargeur,    &QLineEdit::textChanged, this, [this](){ onPMChanged(); });
    connect(ui->editPMRayon,      &QLineEdit::textChanged, this, [this](){ onPMChanged(); });
    connect(ui->editPMDiametre,   &QLineEdit::textChanged, this, [this](){ onPMChanged(); });
    connect(ui->editPMProfondeur, &QLineEdit::textChanged, this, [this](){ onPMChanged(); });
    connect(ui->editPMPasse,      &QLineEdit::textChanged, this, [this](){ onPMChanged(); });
    connect(ui->editPMSurepLat,   &QLineEdit::textChanged, this, [this](){ onPMChanged(); });
    connect(ui->editPMSurepProf,  &QLineEdit::textChanged, this, [this](){ onPMChanged(); });

    connect(ui->btnTableauCreer,   &QPushButton::clicked, this, &UnitEditor::onCreerTableau);
    connect(ui->btnTableauInserer, &QPushButton::clicked, this, &UnitEditor::onInsererLignes);
    connect(ui->btnTableauAjouter, &QPushButton::clicked, this, &UnitEditor::onAjouterLignes);

    connect(ui->radioHelicoidale, &QRadioButton::clicked, this, [this](){ m_modePlongee=0; onPlongeeFocused(); if(!m_syncing) emit dataChanged(); });
    connect(ui->radioRampe,       &QRadioButton::clicked, this, [this](){ m_modePlongee=1; onPlongeeFocused(); if(!m_syncing) emit dataChanged(); });
    connect(ui->radioDirecte,     &QRadioButton::clicked, this, [this](){ m_modePlongee=2; onPlongeeFocused(); if(!m_syncing) emit dataChanged(); });
    connect(ui->radioAvalant,     &QRadioButton::clicked, this, [this](){ m_modeFraisage=0; onFraisageFocused(); if(!m_syncing) emit dataChanged(); });
    connect(ui->radioOpposition,  &QRadioButton::clicked, this, [this](){ m_modeFraisage=1; onFraisageFocused(); if(!m_syncing) emit dataChanged(); });

    auto dc = [this](){ if (!m_syncing) emit dataChanged(); };
    connect(ui->editSomT,           &QLineEdit::textChanged, this, dc);
    connect(ui->editSomS,           &QLineEdit::textChanged, this, dc);
    connect(ui->editSomDescente,    &QLineEdit::textChanged, this, dc);
    connect(ui->editSomAvance,      &QLineEdit::textChanged, this, dc);
    connect(ui->editSomLongueur,    &QLineEdit::textChanged, this, dc);
    connect(ui->editSomLargeur,     &QLineEdit::textChanged, this, dc);
    connect(ui->editSomProfondeur,  &QLineEdit::textChanged, this, dc);
    connect(ui->editSomPasse,       &QLineEdit::textChanged, this, dc);
    connect(ui->editSomSurepLat,    &QLineEdit::textChanged, this, dc);
    connect(ui->editSomSurepProf,   &QLineEdit::textChanged, this, dc);
    connect(ui->editToolFM1,        &QLineEdit::textChanged, this, dc);
    connect(ui->editToolFM2,        &QLineEdit::textChanged, this, dc);
    connect(ui->editToolDL,         &QLineEdit::textChanged, this, dc);
    connect(ui->editToolDR,         &QLineEdit::textChanged, this, dc);
    connect(ui->editToolDR2,        &QLineEdit::textChanged, this, dc);
    connect(ui->editPMPasseFin,     &QLineEdit::textChanged, this, dc);
    connect(ui->editPMSurepFinLat,  &QLineEdit::textChanged, this, dc);
    connect(ui->editPMSurepFinProf, &QLineEdit::textChanged, this, dc);
    connect(ui->editPMAvanceFin,    &QLineEdit::textChanged, this, dc);
    connect(ui->editPMAngulaire,    &QLineEdit::textChanged, this, dc);
    connect(ui->editGlobApproche,   &QLineEdit::textChanged, this, dc);
    connect(ui->editGlobSautBride,  &QLineEdit::textChanged, this, dc);
    connect(ui->editGlobPositionnement, &QLineEdit::textChanged, this, dc);
    connect(ui->editSomModelePts,   &QLineEdit::textChanged, this, dc);
    connect(ui->radioM03, &QRadioButton::toggled, this, dc);
    connect(ui->radioM04, &QRadioButton::toggled, this, dc);
    connect(ui->radioFRapide, &QRadioButton::toggled, this, dc);
    connect(ui->radioFValeur, &QRadioButton::toggled, this, dc);

    installLeEventFilters();

    setupBlkFormHeritedFields();
}

void UnitEditor::setupBlkFormHeritedFields()
{
    auto *form = ui->editGlobApproche->parentWidget()->findChild<QFormLayout*>("formGlobales");
    if (!form) {
        if (auto *pl = qobject_cast<QFormLayout*>(ui->editGlobApproche->parentWidget()->layout()))
            form = pl;
    }

    m_editGlobZLiaison = new QLineEdit("5.0");
    m_editGlobZLiaison->setObjectName("editGlobZLiaison");

    m_editGlobAvanceLiaison = new QLineEdit("0");
    m_editGlobAvanceLiaison->setObjectName("editGlobAvanceLiaison");
    m_editGlobAvanceLiaison->setPlaceholderText("mm/min (0=G0)");

    m_chkGlobOrigine = new QCheckBox("Définir");
    m_chkGlobOrigine->setObjectName("chkGlobOrigine");
    m_cbGlobOrigine = new QComboBox;
    m_cbGlobOrigine->setObjectName("cbGlobOrigine");
    m_cbGlobOrigine->addItems({"G54","G55","G56","G57","G58","G59"});
    m_cbGlobOrigine->setEnabled(false);
    connect(m_chkGlobOrigine, &QCheckBox::toggled,
            m_cbGlobOrigine, &QComboBox::setEnabled);

    auto *origineWrap = new QWidget;
    auto *origineLay = new QHBoxLayout(origineWrap);
    origineLay->setContentsMargins(0,0,0,0); origineLay->setSpacing(8);
    origineLay->addWidget(m_chkGlobOrigine);
    origineLay->addWidget(m_cbGlobOrigine);
    origineLay->addStretch();

    if (form) {
        form->addRow(new QLabel("Z liaison"),        m_editGlobZLiaison);
        form->addRow(new QLabel("Avance liaison"),   m_editGlobAvanceLiaison);
        m_globEntreSB = new QCheckBox(QString::fromUtf8("Entre deux positions : remonter au saut de bride (brides)"));
        m_globEntreSB->setToolTip(QString::fromUtf8("Coché : entre deux positions du bloc, l'outil remonte au saut de bride (au-dessus des brides).\nDécoché : il reste au Z liaison, juste au-dessus de la pièce, pour gagner du temps."));
        form->addRow(new QLabel(QString()), m_globEntreSB);
        survolAide(this, m_globEntreSB, "liaison_entre");
        survolAide(this, m_editGlobZLiaison, "h_liaison");
        connect(m_globEntreSB, &QCheckBox::toggled, this, [this](bool){ emit helpRequested("liaison_entre"); if (!m_syncing) emit dataChanged(); });
        form->addRow(new QLabel("Numéro d'origine"), origineWrap);
    }

    m_bgApproche = installBadgeG(ui->editGlobApproche,
        QStringLiteral("Z approche — hérité du BLK FORM"),
        [this]{ ui->editGlobApproche->setText(QString::number(m_heritedApproche)); });
    m_bgSautBride = installBadgeG(ui->editGlobSautBride,
        QStringLiteral("Z saut de bride — hérité du BLK FORM"),
        [this]{ ui->editGlobSautBride->setText(QString::number(m_heritedSautBride));
                if (m_iGlobSB) m_iGlobSB->setChecked(m_heritedSautBrideInc);
                if (m_mGlobSB) m_mGlobSB->setChecked(m_heritedSautBrideMachine); });
    m_iGlobSB = ajouterBoutonI(ui->editGlobSautBride, m_bgSautBride);
    m_mGlobSB = ajouterBoutonM(ui->editGlobSautBride, m_bgSautBride, m_iGlobSB);
    m_bgZLiaison = installBadgeG(m_editGlobZLiaison,
        QStringLiteral("Z liaison — hérité du BLK FORM"),
        [this]{ m_editGlobZLiaison->setText(QString::number(m_heritedZLiaison)); });
    m_bgAvanceLiaison = installBadgeG(m_editGlobAvanceLiaison,
        QStringLiteral("Avance de liaison — héritée du BLK FORM"),
        [this]{ m_editGlobAvanceLiaison->setText(QString::number(m_heritedAvanceLiaison)); });
    m_bgOrigine = installBadgeG(origineWrap,
        QStringLiteral("Numéro d'origine — hérité du BLK FORM"),
        [this]{
            m_chkGlobOrigine->setChecked(m_heritedOrigineDef);
            m_cbGlobOrigine->setCurrentIndex(qBound(0, m_heritedOrigine, 5));
        });

    connect(ui->editGlobApproche, &QLineEdit::textEdited, this, [this](const QString&){
        if (m_bgApproche) m_bgApproche->setHeritance(false);
    });
    connect(ui->editGlobSautBride, &QLineEdit::textEdited, this, [this](const QString&){
        if (m_bgSautBride) m_bgSautBride->setHeritance(false);
    });
    connect(m_editGlobZLiaison, &QLineEdit::textEdited, this, [this](const QString&){
        if (m_bgZLiaison) m_bgZLiaison->setHeritance(false);
    });
    connect(m_editGlobAvanceLiaison, &QLineEdit::textEdited, this, [this](const QString&){
        if (m_bgAvanceLiaison) m_bgAvanceLiaison->setHeritance(false);
    });
    connect(m_chkGlobOrigine, &QCheckBox::toggled, this, [this](bool){
        if (m_bgOrigine) m_bgOrigine->setHeritance(false);
    });
    connect(m_cbGlobOrigine, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int){
        if (m_bgOrigine) m_bgOrigine->setHeritance(false);
    });

    auto dc = [this](){ if (!m_syncing) emit dataChanged(); };
    connect(m_editGlobZLiaison,      &QLineEdit::textChanged, this, dc);
    connect(m_editGlobAvanceLiaison, &QLineEdit::textChanged, this, dc);
    connect(m_chkGlobOrigine,        &QCheckBox::toggled,      this, [this, dc](bool){ dc(); });
    connect(m_cbGlobOrigine,         qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this, dc](int){ dc(); });
}

void UnitEditor::installLeEventFilters()
{
    ui->editSomT->installEventFilter(this);
    ui->editToolT->installEventFilter(this);
    ui->editSomS->installEventFilter(this);
    ui->editToolS->installEventFilter(this);
    ui->editSomDescente->installEventFilter(this);
    ui->editSomPendul->installEventFilter(this);
    ui->editToolPendul->installEventFilter(this);
    ui->editToolDescente->installEventFilter(this);
    ui->editSomAvance->installEventFilter(this);
    ui->editToolAvance->installEventFilter(this);
    ui->editPMAvanceFin->installEventFilter(this);
    ui->editPMRayonES->installEventFilter(this);
    // Champs du contournage : aide animée au focus
    for (QWidget *w : std::initializer_list<QWidget*>{m_cntProfondeur, m_cntPasse, m_cntSurepLat,
                                                       m_cntSurepProf, m_cntPasseFin, m_cntStepOverPct,
                                                       // Sommaire du détourage / contournage : même aide
                                                       m_somCntZ, m_somCntProf, m_somCntPasse, m_somCntSurep})
        if (w) w->installEventFilter(this);
    ui->editGlobPositionnement->installEventFilter(this);
    ui->editSomModelePts->installEventFilter(this);
    ui->editPositionFichier->installEventFilter(this);

    ui->radioHelicoidale->installEventFilter(this);
    ui->radioRampe->installEventFilter(this);
    ui->radioDirecte->installEventFilter(this);
    ui->radioAvalant->installEventFilter(this);
    ui->radioOpposition->installEventFilter(this);
    ui->radioFRapide->installEventFilter(this);
    ui->radioFValeur->installEventFilter(this);

    const QList<QLineEdit*> numFields = {
        ui->editSomLongueur, ui->editSomLargeur, ui->editSomRayon,
        ui->editSomDiametre, ui->editSomProfondeur, ui->editSomPasse,
        ui->editSomSurepLat, ui->editSomSurepProf,
        ui->editPMLongueur,  ui->editPMLargeur,   ui->editPMRayon,
        ui->editPMDiametre,  ui->editPMProfondeur,ui->editPMPasse,
        ui->editPMSurepLat,  ui->editPMSurepProf,
        ui->editPMPasseFin,  ui->editPMAngulaire,
        ui->editPMSurepFinLat, ui->editPMSurepFinProf,
        ui->editGlobApproche,ui->editGlobSautBride,
        ui->editToolDL,      ui->editToolDR,      ui->editToolDR2,
        // Ligne / Grille / Cercle — jamais enregistrés jusqu'ici,
        // d'où l'obligation d'effacer avant de retaper.
        ui->editLigneP1X, ui->editLigneP1Y, ui->editLigneP2X, ui->editLigneP2Y,
        ui->editGrilleOX, ui->editGrilleOY, ui->editGrilleOZ,
        ui->editGrillePasX, ui->editGrillePasY,
        ui->editCercleCX, ui->editCercleCY, ui->editCercleZ,
        ui->editCercleRayon, ui->editCercleAngDep, ui->editCercleAngInc,
    };
    for (QLineEdit *le : numFields)
        le->installEventFilter(this);

    // Cercle de trous : l'incrément suit le nombre de trous (5 trous -> 72°),
    // sauf si on a saisi un cercle partiel (incrément × nombre ≠ 360).
    if (ui->spinCercleNbPts && ui->editCercleAngInc) {
        ui->spinCercleNbPts->setProperty("nbPrec", ui->spinCercleNbPts->value());
        connect(ui->spinCercleNbPts, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int n) {
            const int nPrec = qMax(1, ui->spinCercleNbPts->property("nbPrec").toInt());
            ui->spinCercleNbPts->setProperty("nbPrec", n);
            if (m_syncing || n < 1) return;
            const double inc = ui->editCercleAngInc->text().replace(',', '.').toDouble();
            const bool cercleComplet = std::fabs(inc) < 1e-9
                                    || std::fabs(std::fmod(std::fabs(inc), 360.0)) < 1e-6
                                    || std::fabs(std::fabs(inc) * nPrec - 360.0) < 0.01;
            if (cercleComplet)
                ui->editCercleAngInc->setText(QString::number(360.0 / n, 'g', 8));
        });
    }

    if (ui->spinGlobRecouvrement)
        connect(ui->spinGlobRecouvrement, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this](int){ emit helpRequested("recouvrement"); });
}

void UnitEditor::prevTab()
{
    int cur = ui->tabWidget->currentIndex();
    for (int i = cur - 1; i >= 0; --i) {
        if (ui->tabWidget->isTabVisible(i)) {
            ui->tabWidget->setCurrentIndex(i);
            return;
        }
    }
}

void UnitEditor::nextTab()
{
    int cur = ui->tabWidget->currentIndex();
    for (int i = cur + 1; i < ui->tabWidget->count(); ++i) {
        if (ui->tabWidget->isTabVisible(i)) {
            ui->tabWidget->setCurrentIndex(i);
            return;
        }
    }
}

bool UnitEditor::navGauche()
{
    const int cur = ui->tabWidget->currentIndex();
    for (int i = cur - 1; i >= 0; --i)
        if (ui->tabWidget->isTabVisible(i)) { ui->tabWidget->setCurrentIndex(i); return true; }
    return false;
}
bool UnitEditor::navDroite()
{
    const int cur = ui->tabWidget->currentIndex();
    for (int i = cur + 1; i < ui->tabWidget->count(); ++i)
        if (ui->tabWidget->isTabVisible(i)) { ui->tabWidget->setCurrentIndex(i); return true; }
    return false;
}

void UnitEditor::focusNextField() { focusNextChild(); }
void UnitEditor::focusPrevField() { focusPreviousChild(); }

void UnitEditor::keyPressEvent(QKeyEvent *event)
{
    if (event->modifiers() == Qt::NoModifier) {
        if (event->key() == Qt::Key_Left)  { prevTab();       return; }
        if (event->key() == Qt::Key_Right) { nextTab();       return; }
        if (event->key() == Qt::Key_Up)    { focusPrevField(); return; }
        if (event->key() == Qt::Key_Down)  { focusNextField(); return; }
    }
    QWidget::keyPressEvent(event);
}

bool UnitEditor::eventFilter(QObject *obj, QEvent *event)
{
    // ── Molette sur un champ numérique / une liste : on fait défiler
    //    la page au lieu de modifier la valeur (évite les erreurs de saisie)
    if (event->type() == QEvent::Wheel
        && (qobject_cast<QAbstractSpinBox*>(obj) || qobject_cast<QComboBox*>(obj))) {
        for (QWidget *p = static_cast<QWidget*>(obj)->parentWidget(); p; p = p->parentWidget())
            if (auto *sa = qobject_cast<QScrollArea*>(p)) {
                QCoreApplication::sendEvent(sa->verticalScrollBar(), event);
                break;
            }
        return true;
    }
    if (event->type() == QEvent::FocusIn) {
        // ── Sélection auto du contenu au focus (comportement global) ──
        //  Sans ça, l'opérateur doit effacer manuellement avant de
        //  retaper — la saisie doit directement écraser la valeur
        //  existante, comme sur un pupitre TNC. QTimer::singleShot(0,…)
        //  car selectAll() appelé pendant le FocusIn lui-même est parfois
        //  écrasé par le traitement interne du focus de Qt.
        if (auto *le = qobject_cast<QLineEdit*>(obj))
            QTimer::singleShot(0, le, [le]{ le->selectAll(); });

        // Vider le cadre AIDE : le champ qui prend le focus remet sa propre
        // aide juste après (sinon l'animation du champ précédent reste)
        emit helpRequested(QString());

        if (obj == ui->editSomT || obj == ui->editToolT) {
            onSomTFocused(); return false;
        }
        if (obj == ui->editSomS || obj == ui->editToolS) {
            onSomSFocused(); return false;   // 01/01/2027 : aussi le fraisage de trou (Données de coupe)
        }
        if (obj == ui->editSomDescente || obj == ui->editToolDescente) {
            if (m_blockMode != FraisageTrou) onSomDescFocused();
            emit helpRequested("avance_plongee");
            return false;
        }
        if (obj == ui->editSomPendul || obj == ui->editToolPendul) {
            onSomPendulFocused();
            emit helpRequested("avance_rampe");
            return false;
        }
        if (obj == ui->editSomAvance || obj == ui->editToolAvance) {
            onSomAvanceFocused();
            emit helpRequested("avance");
            return false;
        }
        if (obj == ui->editPMAvanceFin) {
            onPMAvanceFinFocused();
            emit helpRequested("avance");
            return false;
        }
        // Position angulaire : la rotation se fait autour du point coché
        if (obj == ui->editPMAngulaire) {
            emit helpRequested(QString("posang_%1").arg(m_posGroup ? m_posGroup->checkedId() : 5));
            return false;
        }
        // Contournage
        {
            const QString k = (obj == m_cntProfondeur || (m_somCntProf && obj == m_somCntProf)) ? "cnt_profondeur"
                            : (obj == m_cntPasse || (m_somCntPasse && obj == m_somCntPasse)) ? "cnt_passe"
                            : (obj == m_cntSurepLat || (m_somCntSurep && obj == m_somCntSurep)) ? "cnt_surep_lat"
                            : obj == m_cntSurepProf  ? "surep_fond"
                            : obj == m_cntPasseFin   ? "cnt_passe_fin"
                            : obj == m_cntStepOverPct ? "recouvrement" : QString();
            if (!k.isEmpty()) { emit helpRequested(k); return false; }
        }
        if (obj == ui->editGlobPositionnement) {
            onGlobPositFocused(); return false;
        }
        if (obj == ui->editSomModelePts || obj == ui->editPositionFichier) {
            onModelePtsFocused(); return false;
        }
        if (obj == ui->radioHelicoidale ||
            obj == ui->radioRampe       ||
            obj == ui->radioDirecte) {
            onPlongeeFocused();   // émet aussi l'aide animée du mode choisi
            return false;
        }
        if (obj == ui->radioAvalant || obj == ui->radioOpposition) {
            onFraisageFocused(); return false;
        }
        if (obj == ui->radioFRapide || obj == ui->radioFValeur) {
            onGlobPositFocused(); return false;
        }
        static const QHash<QObject*, QString> helpMap = {
                                                          {ui->editSomLongueur,   "longueur_largeur"},
                                                          {ui->editSomLargeur,    "longueur_largeur"},
                                                          {ui->editPMLongueur,    "longueur_largeur"},
                                                          {ui->editPMLargeur,     "longueur_largeur"},
                                                          {ui->editSomDiametre,   "diametre"},
                                                          {ui->editPMDiametre,    "diametre"},
                                                          {ui->editSomProfondeur, "profondeur"},
                                                          {ui->editPMProfondeur,  "profondeur"},
                                                          {ui->editSomPasse,      "prof_passe"},
                                                          {ui->editPMPasse,       "prof_passe"},
                                                          {ui->editSomSurepLat,   "surep_lat"},
                                                          {ui->editPMSurepLat,    "surep_lat"},
                                                          {ui->editSomSurepProf,  "surep_fond"},
                                                          {ui->editPMSurepProf,   "surep_fond"},
                                                          {ui->editSomRayon,      "rayon_angle"},
                                                          {ui->editPMRayon,       "rayon_angle"},
                                                          {ui->editPMPasseFin,   "passe_fin"},
                                                          {ui->editPMSurepFinLat, "surep_fin"},
                                                          {ui->editPMSurepFinProf,"surep_fin"},
                                                          {ui->editGlobApproche,  "approche"},
                                                          {ui->editGlobSautBride, "approche"},
                                                          {ui->editPMRayonES,     "rayon_es"},
                                                          };
        // Perçage / taraudage : pas d'animation à eux -> ne pas montrer celle
        // d'une poche (« la poche est vidée passe par passe ») sur la profondeur
        if (helpMap.contains(obj) && !(m_blockMode == Trou && helpMap.value(obj).startsWith("prof"))) {
            emit helpRequested(helpMap.value(obj));
        }
        emitDefaultContext();
        return false;
    }

    if (event->type() == QEvent::FocusOut) {
        QTimer::singleShot(100, this, [this]() {
            QWidget *fw = QApplication::focusWidget();
            if (!fw || !isAncestorOf(fw))
                emitDefaultContext();
        });
        return false;
    }

    if (event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent*>(event);
        auto *le = qobject_cast<QLineEdit*>(obj);

        if (le && ke->modifiers() == Qt::NoModifier) {
            if (ke->key() == Qt::Key_Left &&
                ((le->cursorPosition() == 0 && le->selectedText().isEmpty())
                 || (!le->text().isEmpty() && le->selectedText() == le->text()))) {
                if (!navGauche()) {                    // premier onglet : sortir du bloc
                    for (QWidget *a = parentWidget(); a; a = a->parentWidget()) {
                        if (a->metaObject()->indexOfMethod("navGauche()") < 0) continue;
                        bool fait = false;
                        QMetaObject::invokeMethod(a, "navGauche", Qt::DirectConnection, Q_RETURN_ARG(bool, fait));
                        if (fait) break;
                    }
                }
                return true;
            }
            if (ke->key() == Qt::Key_Right &&
                ((le->cursorPosition() == le->text().length() && le->selectedText().isEmpty())
                 || (!le->text().isEmpty() && le->selectedText() == le->text()))) {
                nextTab(); return true;
            }
            if (ke->key() == Qt::Key_Up)   { focusPrevField(); return true; }
            if (ke->key() == Qt::Key_Down) { focusNextField(); return true; }

            if ((ke->key() == Qt::Key_Period || ke->key() == Qt::Key_Comma)) {
                QString sel = le->selectedText(), txt = le->text();
                if (txt.isEmpty() || sel == txt) {
                    le->setText("0."); le->setCursorPosition(2); return true;
                }
            }
        }
    }

    return QWidget::eventFilter(obj, event);
}

void UnitEditor::onSomTFocused()
{
    // Simplifié : plus de choix "Par nom / Par numéro" — le champ T
    // reste toujours numérique (indispensable pour le G-code). Le
    // nom s'affiche automatiquement à côté une fois l'outil sélectionné.
    setSkContext(SK_TOOL, {"Sélectionner\ndans tableau"}, -1, "");
}
// 30/12/2026 : fenêtre Données de coupe -> S (tr/min) et F (avance de travail)
void UnitEditor::ouvrirDonneesCoupe()
{
    QString tRef = ui->editSomT ? ui->editSomT->text().trimmed() : QString();
    if (tRef.startsWith('T', Qt::CaseInsensitive)) tRef = tRef.mid(1);
    bool ok = false;
    const int ti = tRef.toInt(&ok);
    if (!ok || ti <= 0) {
        QMessageBox::information(this, trf("Données de coupe"), trf("Choisir d'abord l'outil du bloc (T)."));
        return;
    }
    // Opération proposée d'après le bloc et l'outil (modifiable dans la fenêtre)
    QString op = QStringLiteral("ebauche");
    if (const ToolData *td = ToolDatabase::instance().toolByT(ti)) {
        if (td->toolType == ToolData::Foret) op = "percage";
        else if (td->toolType == ToolData::Taraud) op = "taraudage";
        else if (td->toolType == ToolData::Alesoir) op = "alesage";
    }
    if (op == "ebauche") {
        if (m_rainModeOn) op = "rainurage";
        else if (m_surfMode) op = "surfacage";
    }
    DonneesCoupeDialog dlg(ti, op, this);
    if (dlg.exec() != QDialog::Accepted) return;
    // 30/12/2026 (Jb) : le bloc garde Vc et fz (ou fu) ; S et F sont calculés au
    // G-code, et affichés sous l'avance (majResultatCoupe)
    const ToolData *td = ToolDatabase::instance().toolByT(ti);
    const bool taraud = td && td->toolType == ToolData::Taraud;
    m_modeS = 1;
    ui->editSomS->setText(Unites::pouces() ? QString::number(dlg.vc() * Unites::PIEDS_PAR_METRE, 'f', 0)   // SFM
                                           : QString::number(dlg.vc(), 'f', 0));
    if (m_somFtRbVc) m_somFtRbVc->setChecked(true);
    if (m_ftRbVc) m_ftRbVc->setChecked(true);
    updateBadgeS();
    if (taraud) {
        if (td->pitch > 0) { m_modeAvance = 1; ui->editSomAvance->setText(Unites::nb(td->pitch, 3)); }
    } else if (dlg.avance() > 0) {
        m_modeAvance = dlg.modeAvance();                      // 2 = Fz, 1 = Fu
        ui->editSomAvance->setText(Unites::nb(dlg.avance(), 3));
    }
    if (m_blockMode == FraisageTrou && !taraud) {      // ce bloc n'a que F ou Fz
        if (m_modeAvance == 1 && td) {
            const int z = td->nbDents > 0 ? td->nbDents : 2;
            m_modeAvance = 2;
            ui->editSomAvance->setText(Unites::nb(dlg.avance() / z, 3));
        }
        if (m_ftRbFz) m_ftRbFz->setChecked(true);
    }
    updateBadgeAvance();
    majResultatCoupe();
    emit dataChanged();
}

// Sous l'avance du bloc : ce que donnent Vc / fz / fu en S et F, en rouge si la
// machine ne suit pas (broche hors plage, avance au-dessus de la vitesse maxi).
void UnitEditor::majResultatCoupe()
{
    if (!m_lblResultatCoupe) return;
    QString tRef = ui->editSomT ? ui->editSomT->text().trimmed() : QString();
    if (tRef.startsWith('T', Qt::CaseInsensitive)) tRef = tRef.mid(1);
    const ToolData *td = ToolDatabase::instance().toolByT(tRef.toInt());
    if ((m_modeS == 0 && m_modeAvance == 0) || !td || td->Routil <= 0) { m_lblResultatCoupe->hide(); return; }
    const bool po = Unites::pouces();
    const double D = 2.0 * td->Routil;
    const int z = td->nbDents > 0 ? td->nbDents : 2;
    const double vS = ui->editSomS->text().replace(',', '.').toDouble();
    const double vA = ui->editSomAvance->text().replace(',', '.').toDouble();
    double S = m_modeS == 1 ? 1000.0 * (po ? vS / Unites::PIEDS_PAR_METRE : vS) / (M_PI * D) : vS;
    bool hors = false;
    QStringList t, alerte;
    const double sMax = DonneesCoupe::brocheMaxi(), sMin = DonneesCoupe::brocheMini();
    if (m_modeS == 1 && S > 0) {
        t << QString::fromUtf8("S %1 tr/min").arg(S, 0, 'f', 0);
        if (sMax > 0 && S > sMax) { hors = true; alerte << trf("S au-dessus de la broche (maxi %1 tr/min) : baissez Vc.").arg(sMax, 0, 'f', 0); S = sMax; }
        if (sMin > 0 && S < sMin) { hors = true; alerte << trf("S sous la broche (mini %1 tr/min) : montez Vc.").arg(sMin, 0, 'f', 0); S = sMin; }
    }
    if (m_modeAvance == 1 || m_modeAvance == 2) {
        const double a = po ? vA * Unites::MM_PAR_POUCE : vA;           // mm/tour ou mm/dent
        const double F = (m_modeAvance == 1 ? a : a * z) * S;
        if (F > 0) {
            t << (po ? QString("F %1 in/min").arg(F / Unites::MM_PAR_POUCE, 0, 'f', 1) : QString("F %1 mm/min").arg(F, 0, 'f', 0));
            double v[3] = {0, 0, 0};
            MachineGeo::vitessesMaxi(v);
            double fMax = 0.0;
            for (int k = 0; k < 2; ++k) if (v[k] > 0) fMax = (fMax <= 0) ? v[k] : qMin(fMax, v[k]);
            if (fMax > 0 && F > fMax) {
                hors = true;
                alerte << trf("F hors capacité de la machine (maxi %1) : baissez %2 (ou Vc).")
                              .arg(po ? QString::number(fMax / Unites::MM_PAR_POUCE, 'f', 1) + " in/min" : QString::number(fMax, 'f', 0) + " mm/min",
                                   m_modeAvance == 1 ? QStringLiteral("fu") : QStringLiteral("fz"));
            }
        }
    }
    if (t.isEmpty()) { m_lblResultatCoupe->hide(); return; }
    QString txt = QString::fromUtf8("→ ") + t.join(QString::fromUtf8("  ·  ")) + trf(QString::fromUtf8("  (T%1, Ø%2, %3 dents)"))
                      .arg(td->T).arg(Unites::nb(D, 2)).arg(z);
    if (!alerte.isEmpty()) txt += "\n" + alerte.join("\n");
    m_lblResultatCoupe->setText(txt);
    m_lblResultatCoupe->setStyleSheet(hors ? "QLabel{color:#FFFFFF;background:#B42318;font-weight:bold;padding:3px 6px;border-radius:4px;}"
                                           : "QLabel{color:#2E5E1E;font-weight:bold;padding:2px 6px;}");
    m_lblResultatCoupe->show();
}

void UnitEditor::onSomSFocused()
{
    // 30/12/2026 : 3e softkey « Données de coupe » (matière pièce × outil -> S et F)
    static const QStringList labs = {"S  tr/min","Vc m/min","Données\nde coupe"};
    setSkContext(SK_SPINDLE, labs, m_modeS,
                 ui->editSomS->text() + (m_modeS==0?" tr/min":" m/min"));
}
// F-rapide : seulement pour les blocs qui prennent leur passe HORS matiere
// (Contour, Détourage, Surfaçage, Rainure ouverte)
bool UnitEditor::fmaxPossible() const
{
    return (m_blockMode == Contour && !m_pocMode) || m_surfMode || m_rainModeOn || m_tenModeOn;
}
void UnitEditor::onSomDescFocused()
{
    QStringList labs  = {"F","Fu","Fz"};
    QStringList units = {"mm/min","mm/tr","mm/dent"};
    if (fmaxPossible()) { labs << "F-rapide"; units << "mm/min"; }
    if (m_modeDescente >= labs.size()) m_modeDescente = 0;
    setSkContext(SK_DESCENTE, labs, m_modeDescente,
                 m_modeDescente == 3 ? QStringLiteral("F-rapide")
                                     : ui->editSomDescente->text()+" "+units[m_modeDescente]);
}
void UnitEditor::onSomAvanceFocused()
{
    if (m_blockMode == FraisageTrou) {     // ce bloc n'a que F ou Fz
        setSkContext(SK_AVANCE, {"F", "Fz", "Données\nde coupe"}, m_modeAvance == 2 ? 1 : 0,
                     ui->editSomAvance->text() + (m_modeAvance == 2 ? " mm/dent" : " mm/min"));
        return;
    }
    static const QStringList labs  = {"F","Fu","Fz","Données\nde coupe"};
    static const QStringList units = {"mm/min","mm/tr","mm/dent"};
    setSkContext(SK_AVANCE, labs, m_modeAvance,
                 ui->editSomAvance->text()+" "+units[m_modeAvance]);
}
void UnitEditor::onPMAvanceFinFocused()
{
    static const QStringList labs  = {"F","Fu","Fz"};
    static const QStringList units = {"mm/min","mm/tr","mm/dent"};
    setSkContext(SK_AVANCEFIN, labs, m_modeAvanceFin,
                 ui->editPMAvanceFin->text()+" "+units[m_modeAvanceFin]);
}
void UnitEditor::onGlobPositFocused()
{
    setSkContext(SK_POSITIONNEMENT, {"F rapide","F"}, m_posG0 ? 0 : 1,
                 m_posG0 ? "G0" : ui->editGlobPositionnement->text()+" mm/min");
}
void UnitEditor::onContourFileFocused()
{
    if (!m_cntStep.isEmpty()) {               // Contournage 3D : seulement le choix sur le STEP
        setSkContext(SK_CONTOUR_FILE, {QString::fromUtf8("Choisir STEP")}, -1, "");
        return;
    }
    setSkContext(SK_CONTOUR_FILE,
                 {"Nouveau .cnt","Fichier .cnt","Éditer .cnt","DXF"},
                 -1, "");
}

void UnitEditor::onModelePtsFocused()
{
    if (m_blockMode == Contour) {
        onContourFileFocused();
        return;
    }
    int stackIdx = ui->stackPosition ? posWidgetToMode(ui->stackPosition->currentWidget()) : -1;
    QStringList ptLabels = {"Nouveau", "Fichier", "Éditer", "DXF",
                            "Point", "Ligne", "Grille", "Cercle", "Cercle partiel", "Tableau"};
    if (m_blockMode == FraisageTrou) ptLabels.removeLast();  // fusionné avec "Point"
    setSkContext(SK_POINTS, ptLabels,
                 skIndexPosition(stackIdx) + 4,
                 stackIdx >= 0 ? PointFile::modeName((PointFile::Mode)stackIdx) : "");
}

void UnitEditor::onPlongeeFocused()
{
    static const QStringList labs = {"Hélicoïdale","Rampe","Directe"};
    static const QStringList desc = {"spirale","zigzag","direct"};
    setSkContext(SK_PLONGEE, labs, m_modePlongee, desc[m_modePlongee]);
    emit helpRequested(QString("plongee_%1").arg(m_modePlongee));
}
void UnitEditor::onFraisageFocused()
{
    static const QStringList labs = {"En avalant","En opposition"};
    static const QStringList desc = {"avalant","opposition"};
    setSkContext(SK_FRAISAGE, labs, m_modeFraisage, desc[m_modeFraisage]);
    emit helpRequested(QString("fraisage_%1").arg(m_modeFraisage));
}
void UnitEditor::emitDefaultContext()  { m_skContext=SK_NONE; emit softkeyContextChanged(SK_NONE,{},-1,""); }

void UnitEditor::setupToolSelectButton() { }


void UnitEditor::onFocusLost() { emitDefaultContext(); }

// Softkeys du bas remises en accord avec ce qui est affiché : appelé à
// chaque changement de bloc (sinon les softkeys d'un champ ou de l'onglet
// Position du bloc précédent restaient affichées).
void UnitEditor::actualiserSoftkeys()
{
    if (!isVisible()) { emitDefaultContext(); return; }
    QWidget *fw = QApplication::focusWidget();
    if (fw && isAncestorOf(fw) && fw->isVisible()) {
        // le curseur est dans un champ de ce bloc : on repart de zéro
        fw->clearFocus();
    }
    if (ui->tabWidget->currentWidget() == ui->tabPosition) {
        // après le FocusOut différé (100 ms) qui remet les softkeys par défaut
        QTimer::singleShot(150, this, [this]{
            if (isVisible() && ui->tabWidget->currentWidget() == ui->tabPosition) softkeysPosition();
        });
        return;
    }
    emitDefaultContext();
}

void UnitEditor::onTabChanged(int index)
{
    if (!m_readOnly)
        emit saveRequested();
    if (ui->tabWidget->widget(index) == ui->tabPosition) { softkeysPosition(); return; }
    emitDefaultContext();
}

void UnitEditor::softkeysPosition()
{
    {
        // Si un fichier de points est associé : mêmes softkeys que dans
        // le Sommaire (Nouveau/Fichier/Éditer/DXF + modes), pas juste
        // Point/Ligne/Grille/Cercle/Tableau — sinon ils étaient écrasés
        // dès l'arrivée sur cet onglet, avant même un clic dans le champ.
        const bool hasFile = ui->editPositionFichier &&
                             !ui->editPositionFichier->text().trimmed().isEmpty();
        if (hasFile) { onModelePtsFocused(); return; }
        int stackIdx = posWidgetToMode(ui->stackPosition->currentWidget());
        QStringList posLabels = {"Point", "Ligne", "Grille", "Cercle", "Cercle partiel", "Tableau"};
        if (m_blockMode == FraisageTrou) posLabels.removeLast();
        setSkContext(SK_POSITION_MODE, posLabels,
                     (stackIdx >= 0 && stackIdx <= 4) ? skIndexPosition(stackIdx) : -1,
                     "");
        return;
    }
}

void UnitEditor::setSkContext(SoftkeyContext ctx, QStringList labels,
                              int activeIndex, const QString &activeValue)
{
    m_skContext = ctx;
    emit softkeyContextChanged(ctx, labels, activeIndex, activeValue);
}

// ─────────────────────────────────────────────────────────────────
//  posModeToWidget / posWidgetToMode — conversion ROBUSTE mode↔page.
//  On ne se fie JAMAIS à l'ordre physique d'insertion dans le
//  QStackedWidget (setCurrentIndex/currentIndex()) : si ce dernier
//  diffère un jour de l'ordre supposé (Point/Ligne/Grille/Cercle/
//  Tableau), TOUT le mapping softkey↔page se décale silencieusement
//  (symptôme observé : chaque bouton affichait la page suivante).
//  On mappe explicitement par POINTEUR de widget, jamais par index.
// ─────────────────────────────────────────────────────────────────
QWidget* UnitEditor::posModeToWidget(int mode) const
{
    // FraisageTrou : "Point" (et "Tableau" pour rétrocompat des .enc
    // existants) pointent vers la page dédiée multi-points — le mode
    // "Tableau" générique est fusionné avec "Point" pour ce cycle.
    if (m_blockMode == FraisageTrou && (mode == 0 || mode == 4) && m_ftPositionPage)
        return m_ftPositionPage;
    switch (mode) {
    case 0: return ui->pagePositionPoint;
    case 1: return ui->pagePositionLigne;
    case 2: return ui->pagePositionGrille;
    case 3: return ui->pagePositionCercle;
    case 4: return ui->pagePositionTableau;
    default: return ui->pagePositionPoint;
    }
}

int UnitEditor::posWidgetToMode(QWidget *w) const
{
    if (m_blockMode == FraisageTrou && w == m_ftPositionPage) return 0;
    if (w == ui->pagePositionPoint)   return 0;
    if (w == ui->pagePositionLigne)   return 1;
    if (w == ui->pagePositionGrille)  return 2;
    if (w == ui->pagePositionCercle)  return 3;
    if (w == ui->pagePositionTableau) return 4;
    return 0;
}

void UnitEditor::goToPositionMode(int stackIndex)
{
    // Choisir explicitement un mode manuel (Point/Ligne/Grille/Cercle/
    // Tableau) abandonne tout fichier de points associé — sinon le nom
    // du fichier restait affiché EN PLUS de la page manuelle qu'on
    // vient de choisir (les deux ne doivent jamais coexister).
    if (ui->editSomModelePts)    ui->editSomModelePts->clear();
    if (ui->editPositionFichier) { ui->editPositionFichier->clear(); ui->editPositionFichier->setVisible(false); }
    if (m_ftPositionPage)        m_ftPositionPage->setVisible(true);

    for (int i = 0; i < ui->tabWidget->count(); ++i) {
        if (ui->tabWidget->widget(i) == ui->tabPosition) {
            ui->tabWidget->setCurrentIndex(i);
            break;
        }
    }
    ui->stackPosition->setCurrentWidget(posModeToWidget(stackIndex));
    if (stackIndex == 3) majCerclePartiel(true);
    updateSommairePosition();

    QStringList posLabels2 = {"Point", "Ligne", "Grille", "Cercle", "Cercle partiel", "Tableau"};
    if (m_blockMode == FraisageTrou) posLabels2.removeLast();
    setSkContext(SK_POSITION_MODE, posLabels2,
                 (stackIndex >= 0 && stackIndex <= 4) ? skIndexPosition(stackIndex) : -1,
                 "");
}

// ─────────────────────────────────────────────────────────────
//  majAlerteFraisageTrou — bandeau rouge au-dessus des onglets,
//  visible sur tous les onglets du bloc Fraisage de trou.
//  Mêmes contrôles que FraisageTrouGenerator (qui les écrit aussi
//  en commentaire dans le G-code) :
//   - fraise trop petite : Ø outil < (Ø fini − Ø avant-trou) / 2
//     → matière laissée au centre ;
//   - fraise trop grosse : l'arc d'amorce serait plus petit que
//     l'outil (même formule pMini > pMaxi que le générateur) ;
//   - Ø avant-trou ≥ Ø fini ;
//   - outil absent de la table (contrôle impossible).
// ─────────────────────────────────────────────────────────────
void UnitEditor::majAlerteFraisageTrou()
{
    if (!m_ftAlerte) {
        QWidget *parentW = ui->tabWidget ? ui->tabWidget->parentWidget() : nullptr;
        auto *box = parentW ? qobject_cast<QBoxLayout*>(parentW->layout()) : nullptr;
        if (!box) return;
        m_ftAlerte = new QLabel;
        m_ftAlerte->setWordWrap(true);
        m_ftAlerte->setStyleSheet("QLabel{background:#fde2e2;color:#a40000;"
                                  "border:2px solid #d00000;border-radius:4px;"
                                  "padding:6px 10px;font-weight:700;font-size:13px;}");
        m_ftAlerte->setVisible(false);
        box->insertWidget(qMax(0, box->indexOf(ui->tabWidget)), m_ftAlerte);
    }
    if (m_blockMode != FraisageTrou || !m_ftDiamFini) {
        m_ftAlerte->setVisible(false);
        return;
    }

    auto val = [](QLineEdit *le) { return le ? le->text().replace(',', '.').toDouble() : 0.0; };
    if (m_filetMode) {                     // fraisage de filet : contrôles propres (fraise, pas)
        QStringList msgs;
        const double D = val(m_ftDiamFini);
        QString tRef = ui->editSomT ? ui->editSomT->text().trimmed() : QString();
        if (tRef.startsWith('T', Qt::CaseInsensitive)) tRef = tRef.mid(1);
        bool ok = false;
        const int ti = tRef.toInt(&ok);
        const ToolData *td = (ok && ti > 0) ? ToolDatabase::instance().toolByT(ti) : nullptr;
        if (ok && ti > 0 && (!td || td->Routil <= 0))
            msgs << trf("Outil T%1 sans diamètre dans la table : le filetage ne peut pas être calculé").arg(ti);
        else if (td && m_filetMode == 1 && D > 0 && 2.0 * Unites::aff(td->Routil) >= D - 1e-3)
            msgs << trf("Fraise trop grosse : Ø%1 pour un filetage de Ø%2.")
                        .arg(2.0 * Unites::aff(td->Routil), 0, 'f', 2).arg(D, 0, 'f', 2);
        if (td && td->toolType != ToolData::FraiseFileter && td->Routil > 0)
            msgs << trf("T%1 n'est pas une fraise à fileter dans le tableau d'outils").arg(ti);
        if (msgs.isEmpty()) m_ftAlerte->setVisible(false);
        else {
            const QString ico = QString(QChar(0x26A0)) + " ";
            m_ftAlerte->setText(ico + msgs.join("\n" + ico));
            m_ftAlerte->setVisible(true);
        }
        return;
    }
    const double dFini   = val(m_ftDiamFini);
    const double dAvant  = val(m_ftDiamAvant);
    const double surep   = val(m_ftSurepLat);
    const int    modeFin = (m_ftRbModeEb && m_ftRbModeEb->isChecked()) ? 1
                         : (m_ftRbModeEbFin && m_ftRbModeEbFin->isChecked()) ? 2 : 0;

    QStringList msgs;
    if (dFini > 0 && dAvant >= dFini)
        msgs << trf("Ø avant-trou (%1) supérieur ou égal au Ø fini (%2)")
                    .arg(dAvant, 0, 'f', 2).arg(dFini, 0, 'f', 2);

    QString tRef = ui->editSomT ? ui->editSomT->text().trimmed() : QString();
    if (tRef.startsWith('T', Qt::CaseInsensitive)) tRef = tRef.mid(1);
    bool ok = false;
    const int ti = tRef.toInt(&ok);
    const ToolData *td = (ok && ti > 0) ? ToolDatabase::instance().toolByT(ti) : nullptr;
    if (ok && ti > 0 && (!td || td->Routil <= 0)) {
        msgs << trf("Outil T%1 sans diamètre dans la table : contrôle de la fraise impossible").arg(ti);
    } else if (td && dFini > 0) {
        const double rOutil = Unites::aff(td->Routil);          // table d'outils en mm -> unité affichée
        const double dOutil = 2.0 * rOutil;
        const double mini   = (dFini - dAvant) / 2.0;
        if (dOutil < mini - 1e-3)
            msgs << trf("Fraise trop petite : Ø%1, il faut au moins Ø%2 pour vider le centre "
                        "((Ø fini − Ø avant-trou) / 2). De la matière restera au centre.")
                        .arg(dOutil, 0, 'f', 2).arg(mini, 0, 'f', 2);
        const double rTrou = dFini / 2.0;
        const double pMaxi = qMax(0.0, rTrou - rOutil);
        const double pMini = qMax(0.0, 2.0 * rOutil + Unites::aff(0.1)
                                  - (modeFin != 0 ? qMax(rTrou - surep, 0.1) : rTrou));
        if (dOutil >= dFini - 1e-3)
            msgs << trf("Fraise trop grosse : Ø%1 pour un trou de Ø%2.")
                        .arg(dOutil, 0, 'f', 2).arg(dFini, 0, 'f', 2);
        else if (pMini > pMaxi + 1e-9)
            msgs << trf("Fraise trop grosse pour ce trou : l'arc d'entrée serait plus petit que l'outil.");
    }

    if (msgs.isEmpty()) {
        m_ftAlerte->setVisible(false);
    } else {
        const QString ico = QString(QChar(0x26A0)) + " ";
        m_ftAlerte->setText(ico + msgs.join("\n" + ico));
        m_ftAlerte->setVisible(true);
    }
}

void UnitEditor::updateFtPointsPreview()
{
    if (!m_ftPointsPreview || m_blockMode != FraisageTrou) return;
    // Réutilise EXACTEMENT le calcul du générateur — aucune divergence
    // possible entre l'aperçu affiché et le G-code réellement produit.
    FraisageTrouData d = saveFraisageTrou();
    m_ftPointsPreview->setPoints(FraisageTrouGenerator::computePositions(d));
}

void UnitEditor::updateSommairePosition()
{
    prevoirMajSommaire();
    if (!ui->lblSomModelePts) return;
    if (m_blockMode == Contour) {          // pas de positions pour un contour
        ui->lblSomModelePts->setText("Contour (cliquer pour choisir)");
        return;
    }
    int stackIdx = ui->stackPosition ? posWidgetToMode(ui->stackPosition->currentWidget()) : 0;
    const bool hasPtFile = ui->editSomModelePts && !ui->editSomModelePts->text().trimmed().isEmpty();

    if (ui->lblPositionModeActif) {
        using PF = PointFile;
        static const PF::Mode modes[] = {
            PF::ModePoint, PF::ModeLigne, PF::ModeGrille, PF::ModeCercle, PF::ModeTableau
        };
        if (stackIdx >= 0 && stackIdx < 5) {
            PF::Mode m = modes[stackIdx];
            // Icône dédiée "fichier de points" (même logo que l'explorateur
            // de fichiers) quand un .pnt est associé — sinon l'icône du mode
            // brut (Point/Ligne/...) laisse croire à tort que le motif vient
            // des champs directs plutôt que du fichier.
            QPixmap px(hasPtFile ? ":/unit/logo fichier de point.bmp" : PF::modeIcon(m));
            if (!px.isNull()) {
                QPixmap scaled = px.scaled(96, 59, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                ui->lblPositionModeActif->setPixmap(scaled);
                ui->lblPositionModeActif->setAlignment(Qt::AlignCenter);
                // Rafraîchissement immédiat — sans ça l'icône n'apparaît
                // qu'au prochain repaint naturel (ex: après un clic
                // ailleurs), pas tout de suite au changement de mode.
                ui->lblPositionModeActif->repaint();
                // Icône dupliquée dans le Sommaire (FraisageTrou)
                if (m_somFtModeIcon) {
                    m_somFtModeIcon->setPixmap(scaled);
                    m_somFtModeIcon->setAlignment(Qt::AlignCenter);
                    m_somFtModeIcon->repaint();
                }
            } else {
                QString txt = hasPtFile ? "Fichier" : PF::modeName(m);
                ui->lblPositionModeActif->setText(txt);
                ui->lblPositionModeActif->repaint();
                if (m_somFtModeIcon) {
                    m_somFtModeIcon->setText(txt);
                    m_somFtModeIcon->repaint();
                }
            }
        }
    }

    // Point 1..4 (Sommaire) : visibles UNIQUEMENT en mode "Point" ET
    // SANS fichier associé (stackIdx==0). Pour Ligne/Grille/Cercle/
    // Tableau, ils n'ont pas de sens (paramètres dans l'onglet Position)
    // — seule l'icône du mode reste affichée dans le Sommaire. Idem
    // quand un fichier .pnt est associé : la page affichée dans
    // stackPosition est alors le message "Positions gérées par le
    // fichier...", non reconnue par posWidgetToMode() qui retombe par
    // défaut sur 0 (Point) — d'où le hasPtFile explicite ci-dessous,
    // sinon le tableau restait affiché à tort en plus du fichier.
    if (m_blockMode == FraisageTrou) {
        bool isPointMode = (stackIdx == 0) && !hasPtFile;
        for (int i = 0; i < kFtSomPts; ++i) {
            if (m_somFtPX[i]) {
                m_somFtPX[i]->parentWidget()->setVisible(isPointMode);
                if (m_somFtLbl[i]) m_somFtLbl[i]->setVisible(isPointMode);
            }
        }
    }

    QString fichier = ui->editSomModelePts ? ui->editSomModelePts->text().trimmed() : "";
    if (!fichier.isEmpty()) {
        ui->lblSomModelePts->setText("Fichier de points : " + QFileInfo(fichier).fileName());
        return;
    }
    QString modeStr;
    switch (stackIdx) {
    case 0: modeStr = QString("Point  X%1 Y%2")
        .arg(ui->editPosX ? ui->editPosX->text() : "0")
            .arg(ui->editPosY ? ui->editPosY->text() : "0"); break;
    case 1: modeStr = QString("Ligne  %1 pts")
                      .arg(ui->spinLigneNbPts ? ui->spinLigneNbPts->value() : 1); break;
    case 2: modeStr = QString("Grille  %1x%2")
                      .arg(ui->spinGrilleNbX ? ui->spinGrilleNbX->value() : 1)
                      .arg(ui->spinGrilleNbY ? ui->spinGrilleNbY->value() : 1); break;
    case 3: modeStr = QString(m_cerclePartiel ? "Cercle partiel  %1 pts" : "Cercle  %1 pts")
                      .arg(ui->spinCercleNbPts ? ui->spinCercleNbPts->value() : 4); break;
    case 4: { int n = ui->tablePoints ? ui->tablePoints->rowCount() : 10;
        modeStr = QString("Tableau  %1 pts").arg(n); break; }
    default: modeStr = "—"; break;
    }
    ui->lblSomModelePts->setText("Modèle de points : " + modeStr);
}

void UnitEditor::onSoftkeyPressed(int index)
{
    switch (m_skContext) {
    case SK_TOOL:
        emit openToolTable(false);  // toujours par numéro maintenant
        break;
    case SK_SPINDLE:
        if (index == 2) { ouvrirDonneesCoupe(); onSomSFocused(); break; }
        m_modeS=index; updateBadgeS();
        if (m_blockMode == FraisageTrou && m_somFtRbVc && m_somFtRbRpm)
            (index == 1 ? m_somFtRbVc : m_somFtRbRpm)->setChecked(true);
        onSomSFocused(); break;
    case SK_DESCENTE:  m_modeDescente=index; updateBadgeDescente(); onSomDescFocused(); break;
    case SK_PENDUL:    m_modePendul=index;   updateBadgePendul();   onSomPendulFocused(); break;
    case SK_AVANCE:
        if (m_blockMode == FraisageTrou) {
            if (index == 2) { ouvrirDonneesCoupe(); onSomAvanceFocused(); break; }
            if (m_somFtRbF && m_somFtRbFz) (index == 1 ? m_somFtRbFz : m_somFtRbF)->setChecked(true);
            m_modeAvance = index == 1 ? 2 : 0; updateBadgeAvance(); onSomAvanceFocused(); break;
        }
        if (index == 3) { ouvrirDonneesCoupe(); onSomAvanceFocused(); break; }
        m_modeAvance=index; updateBadgeAvance(); onSomAvanceFocused(); break;
    case SK_AVANCEFIN: m_modeAvanceFin=index; onPMAvanceFinFocused(); break;
    case SK_PLONGEE:
        m_modePlongee=index;
        if(index==0) ui->radioHelicoidale->setChecked(true);
        else if(index==1) ui->radioRampe->setChecked(true);
        else ui->radioDirecte->setChecked(true);
        onPlongeeFocused(); break;
    case SK_FRAISAGE:
        m_modeFraisage=index;
        if(index==0) ui->radioAvalant->setChecked(true);
        else ui->radioOpposition->setChecked(true);
        onFraisageFocused(); break;
    case SK_POSITIONNEMENT:
        m_posG0=(index==0);
        if(index==0){ ui->radioFRapide->setChecked(true); caseRapide(ui->editGlobPositionnement, true); }
        else { ui->radioFValeur->setChecked(true); caseRapide(ui->editGlobPositionnement, false); ui->editGlobPositionnement->setFocus(); }
        onGlobPositFocused(); break;
    case SK_POINTS:
        switch(index){
        case 0: emit createNewPointFile(); break;
        case 1: emit openPointFile(); break;
        case 2: emit editPointFile(ui->editSomModelePts->text()); break;
        case 3: emit openDxfImport(); break;
        case 4: goToPositionMode(0); break;
        case 5: goToPositionMode(1); break;
        case 6: goToPositionMode(2); break;
        case 7: m_cerclePartiel = false; goToPositionMode(3); break;
        case 8: m_cerclePartiel = true;  goToPositionMode(3); break;
        case 9: goToPositionMode(4); break;
        } break;
    case SK_POSITION_MODE:
        // BUG CORRIGÉ : "index + 1" décalait tout d'un cran vers la
        // droite (Grille cliqué → Cercle activé). Les labels de ce
        // contexte sont {Point,Ligne,Grille,Cercle,Tableau} = index
        // 0..4 directement, sans offset.
        // {Point, Ligne, Grille, Cercle, Cercle partiel, Tableau}
        if (index == 3 || index == 4) m_cerclePartiel = (index == 4);
        goToPositionMode(index <= 3 ? index : index - 1);
        break;
    case SK_CONTOUR_FILE:
        if (!m_cntStep.isEmpty()) { if (index == 0) emit openStepContour(); break; }
        switch(index){
        case 0:
            // Nouveau .cnt : le nom est demandé d'abord (page Programme), puis l'éditeur s'ouvre
            emit createNewPointFile();
            break;
        case 1:
            emit openPointFile();
            break;
        case 2:
            emit openContourEditor(m_cntFilePath, m_cntName);
            break;
        case 3:
            emit openDxfImport();
            break;
        }
        break;
    default: break;
    }
}

void UnitEditor::updateBadgeS()
{
    static const QStringList labs  = {"S","Vc"};
    static const QStringList units = {"tr/min","m/min"};
    ui->lblSomSMode->setText(labs[m_modeS]);
    ui->lblSomSMode->setProperty("badge", m_modeS==1);
    ui->lblSomSUnit->setText(units[m_modeS]);
    ui->lblToolS->setText(m_modeS==0 ? "Vitesse broche S (tr/min)" : "Vitesse de coupe Vc (m/min)");
    style()->unpolish(ui->lblSomSMode); style()->polish(ui->lblSomSMode);
    majResultatCoupe();
}
void UnitEditor::updateBadgeDescente()
{
    static const QStringList labs  = {"F","Fu","Fz","F-rapide"};
    static const QStringList units = {"mm/min","mm/tr","mm/dent","mm/min"};
    if (m_modeDescente < 0 || m_modeDescente > 3 || (m_modeDescente == 3 && !fmaxPossible())) m_modeDescente = 0;
    ui->lblSomDescenteMode->setText(labs[m_modeDescente]);
    ui->lblSomDescenteUnit->setText(units[m_modeDescente]);
    ui->lblToolDescente->setText(QString("Avance plongée (%1)").arg(units[m_modeDescente]));
    style()->unpolish(ui->lblSomDescenteMode); style()->polish(ui->lblSomDescenteMode);

    // F-rapide : « F-rapide » écrit dans la case (au lieu d'un 0), case figée.
    const bool sync = m_syncing;
    m_syncing = true;
    caseRapide(ui->editSomDescente,  m_modeDescente == 3);
    caseRapide(ui->editToolDescente, m_modeDescente == 3);
    m_syncing = sync;
}
// ─────────────────────────────────────────────────────────────────────
//  setPendulVisible — affiche/masque l'avance pendulaire dans les deux
//  onglets concernés. Appelée par setBlockMode : masquée en mode Trou
//  (la plongée pendulaire n'a pas de sens en perçage), visible sinon.
// ─────────────────────────────────────────────────────────────────────
void UnitEditor::setPendulVisible(bool visible)
{
    // Onglet Sommaire : le pendulaire est dans le QFrame "framePendul"
    // (icône + champ + unité + label F) → on masque le frame entier.
    if (ui->framePendul)
        ui->framePendul->setVisible(visible);

    // Onglet Outil : QFormLayout "formTool". setRowVisible masque label
    // ET champ de la ligne d'un seul coup (Qt 6.4+).
    if (ui->formTool && ui->editToolPendul)
        ui->formTool->setRowVisible(ui->editToolPendul, visible);
}

void UnitEditor::updateBadgePendul()
{
    static const QStringList labs  = {"F","Fu","Fz"};
    static const QStringList units = {"mm/min","mm/tr","mm/dent"};
    ui->lblSomPendulMode->setText(labs[m_modePendul]);
    ui->lblSomPendulUnit->setText(units[m_modePendul]);
    ui->lblToolPendul->setText(QString("Avance rampe (%1)").arg(units[m_modePendul]));
    style()->unpolish(ui->lblSomPendulMode); style()->polish(ui->lblSomPendulMode);
}
void UnitEditor::updateBadgeAvance()
{
    static const QStringList labs  = {"F","Fu","Fz"};
    static const QStringList units = {"mm/min","mm/tr","mm/dent"};
    ui->lblSomAvanceMode->setText(labs[m_modeAvance]);
    ui->lblSomAvanceUnit->setText(Unites::texte(trf(units[m_modeAvance])));
    ui->lblToolAvance->setText(QString("Avance travail (%1)").arg(units[m_modeAvance]));
    style()->unpolish(ui->lblSomAvanceMode); style()->polish(ui->lblSomAvanceMode);
    majResultatCoupe();
}
void UnitEditor::updateBadgeAvanceFin() {}

void UnitEditor::setupPositionPocheGroup()
{
    m_posGroup = new QButtonGroup(this);
    m_posGroup->addButton(ui->btnPos1,1); m_posGroup->addButton(ui->btnPos2,2);
    m_posGroup->addButton(ui->btnPos3,3); m_posGroup->addButton(ui->btnPos4,4);
    m_posGroup->addButton(ui->btnPos5,5); m_posGroup->addButton(ui->btnPos6,6);
    m_posGroup->addButton(ui->btnPos7,7); m_posGroup->addButton(ui->btnPos8,8);
    m_posGroup->addButton(ui->btnPos9,9);
    m_posGroup->setExclusive(true);
    connect(m_posGroup, &QButtonGroup::idClicked, this, &UnitEditor::onPositionPocheClicked);

    // Choix réduits : les 4 coins et le centre (7 9 / 5 / 1 3).
    // Les milieux de côtés (2 4 6 8) restent lus dans les anciens
    // fichiers mais ne sont plus proposés.
    for (QAbstractButton *b : {ui->btnPos2, ui->btnPos4, ui->btnPos6, ui->btnPos8})
        if (b) b->setVisible(false);

    // La position angulaire vient APRÈS le point de la poche : on la
    // sort du formulaire commun et on la place sous le pavé.
    if (ui->formPMCommun && ui->editPMAngulaire && ui->layoutPMpoche && ui->widgetPositionPoche) {
        int r = -1; QFormLayout::ItemRole ro;
        ui->formPMCommun->getWidgetPosition(ui->editPMAngulaire, &r, &ro);
        if (r >= 0) {
            QFormLayout::TakeRowResult t = ui->formPMCommun->takeRow(r);
            delete t.labelItem; delete t.fieldItem;
            auto *w = new QWidget;
            auto *fl = new QFormLayout(w);
            fl->setContentsMargins(0, 4, 0, 0);
            ui->lblPMAngulaire->setText("Position angulaire (°)");
            ui->editPMAngulaire->setPlaceholderText("0 = pas de rotation");
            fl->addRow(ui->lblPMAngulaire, ui->editPMAngulaire);
            const int idx = ui->layoutPMpoche->indexOf(ui->widgetPositionPoche);
            ui->layoutPMpoche->insertWidget(idx + 1, w);
        }
    }
}
void UnitEditor::onTypeRectToggled(bool /*checked*/) { }
void UnitEditor::updatePocheTypeVisibility(bool isCirc)
{
    ui->widgetDimRect->setVisible(!isCirc); ui->widgetDimCirc->setVisible(isCirc);
    ui->widgetPMRect->setVisible(!isCirc);  ui->widgetPMCirc->setVisible(isCirc);
    // 01/01/2027 : une poche ronde est toujours donnée par son centre ; le
    // point 1-9 et la position angulaire n'y changent rien : cachés.
    if (m_blockMode == PocheCirc || m_blockMode == PocheRect) {
        const bool voir = (m_blockMode == PocheRect);
        for (QWidget *w : {static_cast<QWidget*>(ui->lblPMPositionPoche), static_cast<QWidget*>(ui->widgetPositionPoche),
                           static_cast<QWidget*>(ui->lblPMAngulaire), static_cast<QWidget*>(ui->editPMAngulaire)})
            if (w) w->setVisible(voir);
    }
}
void UnitEditor::onPositionPocheClicked(int id)
{
    // Aide : montre le point de référence coché sur la poche
    emit helpRequested(QString("posref_%1").arg(id));
    // 28/12/2026 : le numéro de position ne prévenait pas que le bloc avait
    // changé : schéma, Sommaire, aperçu et G-code gardaient l'ancien point.
    if (m_tenSchema) m_tenSchema->update();
    prevoirMajSommaire();
    if (!m_syncing) emit dataChanged();
}

void UnitEditor::onSomTChanged(const QString &v)        { if(m_syncing)return; m_syncing=true; ui->editToolT->setText(v); m_syncing=false; }
void UnitEditor::onSomSChanged(const QString &v)        { if(m_syncing)return; m_syncing=true; ui->editToolS->setText(v); m_syncing=false; }
void UnitEditor::onSomDescenteChanged(const QString &v) { if(m_syncing)return; m_syncing=true; ui->editToolDescente->setText(v); m_syncing=false; }
void UnitEditor::onSomPendulChanged(const QString &v)    { if(m_syncing)return; m_syncing=true; ui->editToolPendul->setText(v);    m_syncing=false; }
void UnitEditor::onSomPendulFocused()
{
    static const QStringList labs  = {"F","Fu","Fz"};
    static const QStringList units = {"mm/min","mm/tr","mm/dent"};
    setSkContext(SK_PENDUL, labs, m_modePendul,
                 ui->editSomPendul->text()+" "+units[m_modePendul]);
}
void UnitEditor::onSomAvanceChanged(const QString &v)   { if(m_syncing)return; m_syncing=true; ui->editToolAvance->setText(v); m_syncing=false; }
void UnitEditor::onSomLongueurChanged(const QString &v) { if(m_syncing)return; m_syncing=true; ui->editPMLongueur->setText(v); m_syncing=false; }
void UnitEditor::onSomLargeurChanged(const QString &v)  { if(m_syncing)return; m_syncing=true; ui->editPMLargeur->setText(v); m_syncing=false; }
void UnitEditor::onSomRayonChanged(const QString &v)    { if(m_syncing)return; m_syncing=true; ui->editPMRayon->setText(v); m_syncing=false; }
void UnitEditor::onSomDiametreChanged(const QString &v) { if(m_syncing)return; m_syncing=true; ui->editPMDiametre->setText(v); m_syncing=false; }
void UnitEditor::onSomProfondeurChanged(const QString &v){if(m_syncing)return; m_syncing=true; ui->editPMProfondeur->setText(v); m_syncing=false; }
void UnitEditor::onSomPasseChanged(const QString &v)    { if(m_syncing)return; m_syncing=true; ui->editPMPasse->setText(v); m_syncing=false; }
void UnitEditor::onSomSurepLatChanged(const QString &v) { if(m_syncing)return; m_syncing=true; ui->editPMSurepLat->setText(v); m_syncing=false; }
void UnitEditor::onSomSurepProfChanged(const QString &v){ if(m_syncing)return; m_syncing=true; ui->editPMSurepProf->setText(v); m_syncing=false; }
void UnitEditor::onToolTChanged(const QString &v)        { if(m_syncing)return; m_syncing=true; ui->editSomT->setText(v); m_syncing=false; }
void UnitEditor::onToolSChanged(const QString &v)        { if(m_syncing)return; m_syncing=true; ui->editSomS->setText(v); m_syncing=false; }
void UnitEditor::onToolDescenteChanged(const QString &v) { if(m_syncing)return; m_syncing=true; ui->editSomDescente->setText(v); m_syncing=false; }
void UnitEditor::onToolAvanceChanged(const QString &v)   { if(m_syncing)return; m_syncing=true; ui->editSomAvance->setText(v); m_syncing=false; }
void UnitEditor::onPMChanged()
{
    if (m_syncing) return; m_syncing = true;
    ui->editSomLongueur->setText(ui->editPMLongueur->text());
    ui->editSomLargeur->setText(ui->editPMLargeur->text());
    ui->editSomRayon->setText(ui->editPMRayon->text());
    ui->editSomDiametre->setText(ui->editPMDiametre->text());
    ui->editSomProfondeur->setText(ui->editPMProfondeur->text());
    ui->editSomPasse->setText(ui->editPMPasse->text());
    ui->editSomSurepLat->setText(ui->editPMSurepLat->text());
    ui->editSomSurepProf->setText(ui->editPMSurepProf->text());
    m_syncing = false;
}

void UnitEditor::onCreerTableau()
{
    int nb = ui->spinTableauNbPts->value();
    ui->tablePoints->blockSignals(true);
    ui->tablePoints->setRowCount(0);
    for (int i = 0; i < nb; ++i) {
        int r = ui->tablePoints->rowCount();
        ui->tablePoints->insertRow(r);
        ui->tablePoints->setItem(r,0,new QTableWidgetItem(QString::number(i+1)));
        ui->tablePoints->setItem(r,1,new QTableWidgetItem("0"));
        ui->tablePoints->setItem(r,2,new QTableWidgetItem("0"));
        ui->tablePoints->setItem(r,3,new QTableWidgetItem("0"));
    }
    ui->tablePoints->blockSignals(false);
    ui->stackPosition->setCurrentWidget(posModeToWidget(4));
}
void UnitEditor::onInsererLignes()
{
    int r = qMax(0, ui->tablePoints->currentRow());
    int nb = ui->spinTableauNbPts->value();
    ui->tablePoints->blockSignals(true);
    for(int i=0;i<nb;++i){
        ui->tablePoints->insertRow(r);
        ui->tablePoints->setItem(r,0,new QTableWidgetItem("?"));
        ui->tablePoints->setItem(r,1,new QTableWidgetItem("0"));
        ui->tablePoints->setItem(r,2,new QTableWidgetItem("0"));
        ui->tablePoints->setItem(r,3,new QTableWidgetItem("0"));
    }
    for(int row=0;row<ui->tablePoints->rowCount();++row) ui->tablePoints->item(row,0)->setText(QString::number(row+1));
    ui->tablePoints->blockSignals(false);
}
void UnitEditor::onAjouterLignes()
{
    int nb = ui->spinTableauNbPts->value();
    ui->tablePoints->blockSignals(true);
    for(int i=0;i<nb;++i){
        int r=ui->tablePoints->rowCount();
        ui->tablePoints->insertRow(r);
        ui->tablePoints->setItem(r,0,new QTableWidgetItem(QString::number(r+1)));
        ui->tablePoints->setItem(r,1,new QTableWidgetItem("0"));
        ui->tablePoints->setItem(r,2,new QTableWidgetItem("0"));
        ui->tablePoints->setItem(r,3,new QTableWidgetItem("0"));
    }
    ui->tablePoints->blockSignals(false);
}

void UnitEditor::load(const PocheData &d)
{
    if (m_blockMode != PocheRect && m_blockMode != PocheCirc)
        setBlockMode(PocheRect);
    m_syncing = true;

    m_modeUsinValue = d.modeUsin;
    if (m_modeUsin)
        m_modeUsin->setMode(d.modeUsin);

    ui->editSomT->setText(d.toolRef); ui->editToolT->setText(d.toolRef);
    m_toolByName = d.toolByName;
    ui->editSomS->setText(QString::number(d.spindleVal)); ui->editToolS->setText(QString::number(d.spindleVal));
    m_modeS = d.spindleByVc ? 1 : 0;
    ui->editSomDescente->setText(QString::number(d.descenteVal)); ui->editToolDescente->setText(QString::number(d.descenteVal));
    m_modeDescente = descIdx(d.descenteMode);
    ui->editSomPendul->setText(QString::number(d.pendulVal)); ui->editToolPendul->setText(QString::number(d.pendulVal));
    m_modePendul = d.pendulMode;
    ui->editSomAvance->setText(QString::number(d.avanceVal)); ui->editToolAvance->setText(QString::number(d.avanceVal));
    m_modeAvance = d.avanceMode;
    ui->editToolFM1->setText(d.fonctionM1); ui->editToolFM2->setText(d.fonctionM2);
    ui->editToolDL->setText(QString::number(d.DL)); ui->editToolDR->setText(QString::number(d.DR)); ui->editToolDR2->setText(QString::number(d.Routil2));
    (d.brocheCW ? ui->radioM03 : ui->radioM04)->setChecked(true);
    ui->editSomLongueur->setText(QString::number(d.longueur)); ui->editSomLargeur->setText(QString::number(d.largeur));
    ui->editSomRayon->setText(QString::number(d.rayonAngle)); ui->editSomDiametre->setText(QString::number(d.diametre));
    ui->editSomProfondeur->setText(profTxt(d.profondeur)); ui->editSomPasse->setText(QString::number(d.profPasse));
    ui->editSomSurepLat->setText(QString::number(d.surepLat)); ui->editSomSurepProf->setText(QString::number(d.surepProf));
    ui->editPMLongueur->setText(QString::number(d.longueur)); ui->editPMLargeur->setText(QString::number(d.largeur));
    ui->editPMRayon->setText(QString::number(d.rayonAngle)); ui->editPMDiametre->setText(QString::number(d.diametre));
    ui->editPMProfondeur->setText(profTxt(d.profondeur)); ui->editPMPasse->setText(QString::number(d.profPasse));
    ui->editPMSurepLat->setText(QString::number(d.surepLat)); ui->editPMSurepProf->setText(QString::number(d.surepProf));
    ui->editPMPasseFin->setText(QString::number(d.passeFinition)); ui->editPMAvanceFin->setText(QString::number(d.avanceFinition));
    if (qAbs(d.surepFinLat)  > 1e-9) ui->editPMSurepFinLat->setText(QString::number(d.surepFinLat));  else ui->editPMSurepFinLat->clear();
    if (qAbs(d.surepFinProf) > 1e-9) ui->editPMSurepFinProf->setText(QString::number(d.surepFinProf)); else ui->editPMSurepFinProf->clear();
    if (d.rayonEntreeSortie > 0.0001)
        ui->editPMRayonES->setText(QString::number(d.rayonEntreeSortie));
    else
        ui->editPMRayonES->clear();   // vide → rayon coin par défaut
    m_modeAvanceFin = d.avanceFinMode;
    ui->editPMAngulaire->setText(QString::number(d.posAngulaire));
    if (m_posGroup->button(d.positionPoche)) m_posGroup->button(d.positionPoche)->setChecked(true);
    ui->editSomModelePts->setText(d.fichierPoints); ui->editPositionFichier->setText(d.fichierPoints);

    ui->editPosX->setText(QString::number(d.posX));
    ui->editPosY->setText(QString::number(d.posY));
    if (m_editPosZ) m_editPosZ->setText(QString::number(d.posZ));

    if (ui->editLigneP1X) ui->editLigneP1X->setText(QString::number(d.ligneP1X));
    if (ui->editLigneP1Y) ui->editLigneP1Y->setText(QString::number(d.ligneP1Y));
    if (ui->editLigneP2X) ui->editLigneP2X->setText(QString::number(d.ligneP2X));
    if (ui->editLigneP2Y) ui->editLigneP2Y->setText(QString::number(d.ligneP2Y));
    if (ui->spinLigneNbPts) ui->spinLigneNbPts->setValue(d.ligneNbPts);

    if (ui->editGrilleOX)   ui->editGrilleOX->setText(QString::number(d.grilleOX));
    if (ui->editGrilleOY)   ui->editGrilleOY->setText(QString::number(d.grilleOY));
    if (ui->editGrilleOZ)   ui->editGrilleOZ->setText(QString::number(d.grilleOZ));
    if (ui->editGrillePasX) ui->editGrillePasX->setText(QString::number(d.grillePasX));
    if (ui->editGrillePasY) ui->editGrillePasY->setText(QString::number(d.grillePasY));
    if (ui->spinGrilleNbX)  ui->spinGrilleNbX->setValue(d.grilleNbX);
    if (ui->spinGrilleNbY)  ui->spinGrilleNbY->setValue(d.grilleNbY);

    if (ui->editCercleCX)    ui->editCercleCX->setText(QString::number(d.cercleCX));
    if (ui->editCercleCY)    ui->editCercleCY->setText(QString::number(d.cercleCY));
    if (ui->editCercleRayon) ui->editCercleRayon->setText(QString::number(d.cercleRayon));
    if (ui->editCercleZ)     ui->editCercleZ->setText(QString::number(d.cercleZ));
    if (ui->spinCercleNbPts) ui->spinCercleNbPts->setValue(d.cercleNbPts);
    if (ui->editCercleAngDep) ui->editCercleAngDep->setText(QString::number(d.cercleAngDep));
    if (ui->editCercleAngInc) ui->editCercleAngInc->setText(QString::number(d.cercleAngInc));
    deduireCerclePartiel();

    if (ui->tablePoints) {
        ui->tablePoints->blockSignals(true);
        const auto &pts = d.tableauPts.isEmpty()
                              ? QVector<PocheData::TableauPoint>(10)
                              : d.tableauPts;
        ui->tablePoints->setRowCount(0);
        for (int i = 0; i < pts.size(); ++i) {
            int r = ui->tablePoints->rowCount();
            ui->tablePoints->insertRow(r);
            ui->tablePoints->setItem(r, 0, new QTableWidgetItem(QString::number(i+1)));
            ui->tablePoints->setItem(r, 1, new QTableWidgetItem(QString::number(pts[i].x)));
            ui->tablePoints->setItem(r, 2, new QTableWidgetItem(QString::number(pts[i].y)));
            ui->tablePoints->setItem(r, 3, new QTableWidgetItem(QString::number(pts[i].z)));
        }
        ui->tablePoints->blockSignals(false);
    }

    if (ui->stackPosition) ui->stackPosition->setCurrentWidget(posModeToWidget(d.positionMode));
    updateSommairePosition();   // sinon « Modèle de points » gardait le texte du bloc précédent
    ui->editGlobApproche->setText(QString::number(d.approcheLocal  ? d.approche  : m_heritedApproche));
    ui->editGlobSautBride->setText(QString::number(d.sautBrideLocal ? d.sautBride : m_heritedSautBride));
    if (m_editGlobZLiaison)
        m_editGlobZLiaison->setText(QString::number(d.zLiaisonLocal ? d.zLiaison : m_heritedZLiaison));
    if (m_globEntreSB) m_globEntreSB->setChecked(d.entreSautBride);
    if (m_editGlobAvanceLiaison)
        m_editGlobAvanceLiaison->setText(QString::number(d.avanceLiaisonLocal ? d.avanceLiaison : m_heritedAvanceLiaison));
    if (m_chkGlobOrigine && m_cbGlobOrigine) {
        bool chk = d.origineLocal ? d.origineDefinie : m_heritedOrigineDef;
        int  org = d.origineLocal ? d.origine        : m_heritedOrigine;
        m_chkGlobOrigine->setChecked(chk);
        m_cbGlobOrigine->setCurrentIndex(qBound(0, org, 5));
    }
    if (m_bgApproche)      m_bgApproche->setHeritance(!d.approcheLocal);
    if (m_bgSautBride)     m_bgSautBride->setHeritance(!d.sautBrideLocal);
    if (m_iGlobSB) m_iGlobSB->setChecked(d.sautBrideLocal ? d.sautBrideInc : m_heritedSautBrideInc);
    if (m_mGlobSB) m_mGlobSB->setChecked(d.sautBrideLocal ? d.sautBrideMachine : m_heritedSautBrideMachine);
    if (m_bgZLiaison)      m_bgZLiaison->setHeritance(!d.zLiaisonLocal);
    if (m_bgAvanceLiaison) m_bgAvanceLiaison->setHeritance(!d.avanceLiaisonLocal);
    if (m_bgOrigine)       m_bgOrigine->setHeritance(!d.origineLocal);
    ui->spinGlobRecouvrement->setValue(d.recouvrement);
    if (m_surfBox) {                                    // surfaçage
        if (auto *b = m_surfStrat->button(d.surfStrategie == 3 ? 2 : qBound(0, d.surfStrategie, 4))) b->setChecked(true);
        for (int i = 0; i < 4; ++i) {
            const bool w = m_surfLim[i]->blockSignals(true);
            m_surfLim[i]->setChecked(d.surfLimites & (1 << i));
            m_surfLim[i]->blockSignals(w);
        }
        m_surfAppLat->setText(QString::number(d.surfApprocheLat));
        if (m_surfSchema) m_surfSchema->update();
    }
    if (m_rcBox) {                                      // rainure circulaire
        if (auto *b = m_rcRef->button(qBound(0, d.rcRef, 3))) b->setChecked(true);
        m_rcOuv->setText(QString::number(d.rcOuverture));
        m_rcInc->setText(QString::number(d.rcIncrement));
        m_rcNb->setText(QString::number(qMax(1, d.rcNombre)));
        if (m_rcSchema) m_rcSchema->update();
    }
    if (m_tenBox) {                                     // tenon rectangulaire
        m_tenBrutL->setText(d.tenBrutL > 0 ? QString::number(d.tenBrutL) : QString());
        m_tenBrutW->setText(d.tenBrutW > 0 ? QString::number(d.tenBrutW) : QString());
        m_tenAppLat->setText(QString::number(d.tenApprocheLat));
        if (auto *b = m_tenAngle->button(qBound(0, d.tenAngleType, 1))) b->setChecked(true);
        if (auto *b = m_tenApp->button(d.tenApproche)) b->setChecked(true);
        else m_tenApp->button(2)->setChecked(true);
        majTenonAngle();
        if (m_tenSchema) m_tenSchema->update();
    }
    if (m_rainBox) {                                    // rainure
        if (auto *b = m_rainMode->button(qBound(0, d.rainMode, 2))) b->setChecked(true);
        if (auto *b = m_rainCote->button(d.rainCoteOuvert == 0 ? 0 : 1)) b->setChecked(true);
        if (auto *b = m_rainRef->button(qBound(1, d.rainRef, 5))) b->setChecked(true);
        m_rainAppLat->setText(QString::number(d.rainApprocheLat));
        majRainure();
    }

    m_posG0 = d.positionnementG0;
    if (d.positionnementG0) {
        ui->radioFRapide->setChecked(true);
        caseRapide(ui->editGlobPositionnement, true);
    } else {
        ui->radioFValeur->setChecked(true);
        caseRapide(ui->editGlobPositionnement, false);
        ui->editGlobPositionnement->setText(QString::number(d.positionnementF));
    }

    m_modeFraisage = d.modeFraisage;
    (d.modeFraisage==0 ? ui->radioAvalant : ui->radioOpposition)->setChecked(true);

    m_modePlongee = d.modePlongee;
    switch(d.modePlongee){
    case 0: ui->radioHelicoidale->setChecked(true); break;
    case 1: ui->radioRampe->setChecked(true); break;
    default: ui->radioDirecte->setChecked(true); break;
    }

    updateBadgeS();
    updateBadgeDescente();
    updateBadgePendul();
    updateBadgeAvance();

    m_syncing = false;
    ui->tabWidget->setCurrentIndex(0);
}

PocheData UnitEditor::save() const
{
    PocheData d;

    d.toolRef        = ui->editSomT->text();       d.toolByName     = m_toolByName;
    d.spindleVal     = ui->editSomS->text().toDouble(); d.spindleByVc= (m_modeS==1);
    d.descenteVal    = ui->editSomDescente->text().toDouble(); d.descenteMode = descMode(m_modeDescente);
    d.pendulVal      = ui->editSomPendul->text().toDouble();  d.pendulMode   = m_modePendul;
    d.avanceVal      = ui->editSomAvance->text().toDouble(); d.avanceMode   = m_modeAvance;
    d.fonctionM1     = ui->editToolFM1->text();    d.fonctionM2     = ui->editToolFM2->text();
    d.DL             = ui->editToolDL->text().toDouble(); d.DR = ui->editToolDR->text().toDouble(); d.Routil2 = ui->editToolDR2->text().toDouble();
    d.brocheCW       = ui->radioM03->isChecked();
    d.isCirculaire   = (m_blockMode == PocheCirc);
    d.longueur       = ui->editSomLongueur->text().toDouble(); d.largeur   = ui->editSomLargeur->text().toDouble();
    d.rayonAngle     = ui->editSomRayon->text().toDouble();    d.diametre  = ui->editSomDiametre->text().toDouble();
    // Profondeur : « -20 » (habitude TNC) ou « 20 », c'est la même poche
    d.profondeur     = std::fabs(ui->editSomProfondeur->text().replace(',', '.').toDouble()); d.profPasse = ui->editSomPasse->text().toDouble();
    d.surepLat       = ui->editSomSurepLat->text().toDouble(); d.surepProf = ui->editSomSurepProf->text().toDouble();
    d.passeFinition  = ui->editPMPasseFin->text().toDouble();  d.avanceFinition = ui->editPMAvanceFin->text().toDouble();
    d.surepFinLat    = ui->editPMSurepFinLat->text().replace(',', '.').toDouble();
    d.surepFinProf   = ui->editPMSurepFinProf->text().replace(',', '.').toDouble();
    d.rayonEntreeSortie = ui->editPMRayonES->text().toDouble();   // 0 = rayon coin
    d.avanceFinMode  = m_modeAvanceFin;            d.posAngulaire   = ui->editPMAngulaire->text().toDouble();
    d.positionPoche  = m_posGroup->checkedId();    d.fichierPoints  = ui->editSomModelePts->text();
    if (m_surfBox) {                                    // surfaçage
        d.surfStrategie = qMax(0, m_surfStrat->checkedId());
        d.surfLimites = 0;
        for (int i = 0; i < 4; ++i) if (m_surfLim[i]->isChecked()) d.surfLimites |= (1 << i);
        d.surfApprocheLat = m_surfAppLat->text().replace(',', '.').toDouble();
    }
    if (m_rcBox) {                                      // rainure circulaire
        d.rcRef = qMax(0, m_rcRef->checkedId());
        d.rcOuverture = m_rcOuv->text().replace(',', '.').toDouble();
        d.rcIncrement = m_rcInc->text().replace(',', '.').toDouble();
        d.rcNombre = qMax(1, m_rcNb->text().trimmed().toInt());
    }
    if (m_tenBox) {                                     // tenon rectangulaire
        d.tenBrutL = m_tenBrutL->text().replace(',', '.').toDouble();
        d.tenBrutW = m_tenBrutW->text().replace(',', '.').toDouble();
        d.tenApprocheLat = m_tenAppLat->text().replace(',', '.').toDouble();
        d.tenAngleType   = qMax(0, m_tenAngle->checkedId());
        d.tenApproche    = m_tenApp->checkedId() > 0 ? m_tenApp->checkedId() : 2;
    }
    if (m_rainBox) {                                    // rainure
        d.rainMode = qMax(0, m_rainMode->checkedId());
        d.rainCoteOuvert = qMax(0, m_rainCote->checkedId());
        d.rainRef = qMax(1, m_rainRef->checkedId());
        d.rainApprocheLat = m_rainAppLat->text().replace(',', '.').toDouble();
    }

    d.modeUsin = m_modeUsin ? m_modeUsin->mode() : 0;

    d.posX           = ui->editPosX ? ui->editPosX->text().toDouble() : 0.0;
    d.posY           = ui->editPosY ? ui->editPosY->text().toDouble() : 0.0;
    d.posZ           = m_editPosZ ? m_editPosZ->text().toDouble() : 0.0;

    d.ligneP1X       = ui->editLigneP1X  ? ui->editLigneP1X->text().toDouble()  : 0.0;
    d.ligneP1Y       = ui->editLigneP1Y  ? ui->editLigneP1Y->text().toDouble()  : 0.0;
    d.ligneP2X       = ui->editLigneP2X  ? ui->editLigneP2X->text().toDouble()  : 0.0;
    d.ligneP2Y       = ui->editLigneP2Y  ? ui->editLigneP2Y->text().toDouble()  : 0.0;
    d.ligneNbPts     = ui->spinLigneNbPts ? ui->spinLigneNbPts->value()         : 1;

    d.grilleOX       = ui->editGrilleOX   ? ui->editGrilleOX->text().toDouble() : 0.0;
    d.grilleOY       = ui->editGrilleOY   ? ui->editGrilleOY->text().toDouble() : 0.0;
    d.grilleOZ       = ui->editGrilleOZ   ? ui->editGrilleOZ->text().toDouble() : 0.0;
    d.grillePasX     = ui->editGrillePasX ? ui->editGrillePasX->text().toDouble(): 0.0;
    d.grillePasY     = ui->editGrillePasY ? ui->editGrillePasY->text().toDouble(): 0.0;
    d.grilleNbX      = ui->spinGrilleNbX  ? ui->spinGrilleNbX->value()          : 1;
    d.grilleNbY      = ui->spinGrilleNbY  ? ui->spinGrilleNbY->value()          : 1;

    d.cercleCX       = ui->editCercleCX    ? ui->editCercleCX->text().toDouble()   : 0.0;
    d.cercleCY       = ui->editCercleCY    ? ui->editCercleCY->text().toDouble()   : 0.0;
    d.cercleRayon    = ui->editCercleRayon ? ui->editCercleRayon->text().toDouble(): 0.0;
    d.cercleZ        = ui->editCercleZ     ? ui->editCercleZ->text().toDouble()    : 0.0;
    d.cercleNbPts    = ui->spinCercleNbPts ? ui->spinCercleNbPts->value()          : 4;
    d.cercleAngDep   = ui->editCercleAngDep ? ui->editCercleAngDep->text().toDouble(): 0.0;
    d.cercleAngInc   = ui->editCercleAngInc ? ui->editCercleAngInc->text().toDouble(): 90.0;

    d.tableauPts.clear();
    if (ui->tablePoints) {
        for (int r = 0; r < ui->tablePoints->rowCount(); ++r) {
            PocheData::TableauPoint tp;
            tp.x = ui->tablePoints->item(r,1) ? ui->tablePoints->item(r,1)->text().toDouble() : 0.0;
            tp.y = ui->tablePoints->item(r,2) ? ui->tablePoints->item(r,2)->text().toDouble() : 0.0;
            tp.z = ui->tablePoints->item(r,3) ? ui->tablePoints->item(r,3)->text().toDouble() : 0.0;
            d.tableauPts << tp;
        }
    }
    if (d.tableauPts.isEmpty())
        d.tableauPts = QVector<PocheData::TableauPoint>(10);

    d.positionMode   = ui->stackPosition ? posWidgetToMode(ui->stackPosition->currentWidget()) : 4;
    d.approcheLocal       = m_bgApproche      ? !m_bgApproche->heritance()      : false;
    d.sautBrideLocal      = m_bgSautBride     ? !m_bgSautBride->heritance()     : false;
    d.sautBrideInc        = m_iGlobSB && m_iGlobSB->isChecked();
    d.sautBrideMachine   = m_mGlobSB && m_mGlobSB->isChecked();
    d.zLiaisonLocal       = m_bgZLiaison      ? !m_bgZLiaison->heritance()      : false;
    d.avanceLiaisonLocal  = m_bgAvanceLiaison ? !m_bgAvanceLiaison->heritance() : false;
    d.origineLocal        = m_bgOrigine       ? !m_bgOrigine->heritance()       : false;
    d.approche      = ui->editGlobApproche->text().toDouble();
    d.sautBride     = ui->editGlobSautBride->text().toDouble();
    if (m_editGlobZLiaison)      d.zLiaison      = m_editGlobZLiaison->text().toDouble();
    if (m_globEntreSB)           d.entreSautBride = m_globEntreSB->isChecked();
    if (m_editGlobAvanceLiaison) d.avanceLiaison = m_editGlobAvanceLiaison->text().toDouble();
    if (m_chkGlobOrigine) d.origineDefinie = m_chkGlobOrigine->isChecked();
    if (m_cbGlobOrigine)  d.origine        = m_cbGlobOrigine->currentIndex();
    d.recouvrement   = ui->spinGlobRecouvrement->value();
    d.positionnementG0 = m_posG0;
    d.positionnementF  = ui->editGlobPositionnement->text().toDouble();
    d.modeFraisage   = ui->radioAvalant->isChecked() ? 0 : 1;
    d.modePlongee    = ui->radioHelicoidale->isChecked() ? 0 : ui->radioRampe->isChecked() ? 1 : 2;

    return d;
}

void UnitEditor::load(const TrouData &d)
{
    setBlockMode(Trou);
    m_syncing = true;
    ui->editSomT->setText(d.toolRef); ui->editToolT->setText(d.toolRef);
    m_toolByName = d.toolByName;
    ui->editSomS->setText(QString::number(d.spindleVal)); ui->editToolS->setText(QString::number(d.spindleVal));
    m_modeS = d.spindleByVc ? 1 : 0;
    ui->editSomDescente->setText(QString::number(d.descenteVal)); ui->editToolDescente->setText(QString::number(d.descenteVal));
    m_modeDescente = descIdx(d.descenteMode);
    ui->editToolFM1->setText(d.fonctionM1); ui->editToolFM2->setText(d.fonctionM2);
    ui->editToolDL->setText(QString::number(d.DL)); ui->editToolDR->setText(QString::number(d.DR));
    (d.brocheCW ? ui->radioM03 : ui->radioM04)->setChecked(true);
    // Fichier de points (.pnt) partagé : affiché dans le Sommaire
    if (ui->editSomModelePts)    ui->editSomModelePts->setText(d.fichierPoints);
    if (ui->editPositionFichier) ui->editPositionFichier->setText(d.fichierPoints);
    if (m_trouProf)       m_trouProf->setText(profTxt(d.profondeur));
    // Le Sommaire aussi (le lien automatique est coupé pendant le chargement :
    // sinon il gardait la profondeur du bloc affiché avant)
    if (ui->editSomProfondeur) ui->editSomProfondeur->setText(profTxt(d.profondeur));
    if (m_trouTraversant) m_trouTraversant->setChecked(d.traversant);
    // Perçage profond — cycle unique, comportement pilote par les valeurs
    if (m_trouProfPasse)     m_trouProfPasse->setText(d.profPasse > 0 ? QString::number(d.profPasse) : QString());
    if (m_trouReduction)     m_trouReduction->setText(QString::number(d.reductionPasse));
    if (m_trouPasseMin)      m_trouPasseMin->setText(QString::number(d.passeMin));
    if (m_trouProfBrise)     m_trouProfBrise->setText(QString::number(d.profBriseCopeaux));
    if (m_trouRetraitBrise)  m_trouRetraitBrise->setText(QString::number(d.retraitBriseCopeaux));
    if (m_trouTempoFond)     m_trouTempoFond->setText(QString::number(d.tempoFond));
    // Taraudage
    m_trouCycle = d.cycle;
    if (m_tarTaraud && m_tarPas && m_tarGauche && m_tarPasse) {
        QSignalBlocker b1(m_tarTaraud), b2(m_tarPas), b3(m_tarGauche), b4(m_tarNorme);
        int iN = m_tarNorme->currentIndex(), iT = -1;
        const QString nom = (d.tarTaraud.isEmpty() && d.tarPas <= 0) ? QStringLiteral("M8") : d.tarTaraud;  // nouveau bloc : M8
        if (!Tarauds::trouver(nom, iN, iT)) iT = -1;
        m_tarNorme->setCurrentIndex(qMax(0, iN));
        remplirTarauds(qMax(0, iN));
        const int idx = iT >= 0 ? iT : m_tarTaraud->count() - 1;   // pas libre si inconnu
        m_tarTaraud->setCurrentIndex(idx);
        const double p = d.tarPas > 0 ? d.tarPas : m_tarTaraud->itemData(idx).toDouble();
        m_tarPas->setText(p > 0 ? QString::number(p, 'g', 10) : QString());
        m_tarGauche->setChecked(d.tarGauche);
        m_tarPasse->setText(QString::number(d.tarPasse));
        if (d.cycle == 3) (d.tarGauche ? ui->radioM04 : ui->radioM03)->setChecked(true);
    }
    majModeTaraudage();
    if (m_trouApproche)   m_trouApproche->setText(QString::number(d.approcheLocal  ? d.approche  : m_heritedApproche));
    if (m_trouSautBride)  m_trouSautBride->setText(QString::number(d.sautBrideLocal ? d.sautBride : m_heritedSautBride));
    if (m_trouZLiaison)
        m_trouZLiaison->setText(QString::number(d.zLiaisonLocal ? d.zLiaison : m_heritedZLiaison));
    if (m_trouEntreSB) m_trouEntreSB->setChecked(d.entreSautBride);
    if (m_trouAvanceLiaison)
        m_trouAvanceLiaison->setText(QString::number(d.avanceLiaisonLocal ? d.avanceLiaison : m_heritedAvanceLiaison));
    if (m_trouChkOrigine && m_trouCbOrigine) {
        bool chk = d.origineLocal ? d.origineDefinie : m_heritedOrigineDef;
        int  org = d.origineLocal ? d.origine        : m_heritedOrigine;
        m_trouChkOrigine->setChecked(chk);
        m_trouCbOrigine->setCurrentIndex(qBound(0, org, 5));
    }
    if (m_bgTrouApproche)      m_bgTrouApproche->setHeritance(!d.approcheLocal);
    if (m_bgTrouSautBride)     m_bgTrouSautBride->setHeritance(!d.sautBrideLocal);
    if (m_iTrouSB) m_iTrouSB->setChecked(d.sautBrideLocal ? d.sautBrideInc : m_heritedSautBrideInc);
    if (m_mTrouSB) m_mTrouSB->setChecked(d.sautBrideLocal ? d.sautBrideMachine : m_heritedSautBrideMachine);
    if (m_bgTrouZLiaison)      m_bgTrouZLiaison->setHeritance(!d.zLiaisonLocal);
    if (m_bgTrouAvanceLiaison) m_bgTrouAvanceLiaison->setHeritance(!d.avanceLiaisonLocal);
    if (m_bgTrouOrigine)       m_bgTrouOrigine->setHeritance(!d.origineLocal);

    // ── Rechargement complet de l'onglet Position ───────────────────
    //  Sans ça, un cycle save→load (déclenché par exemple par un
    //  changement d'outil) vide tous les champs point/ligne/grille/
    //  cercle. On recharge donc toutes les coordonnées, comme le fait
    //  load(PocheData).
    if (ui->editPosX)        ui->editPosX->setText(QString::number(d.posX));
    if (ui->editPosY)        ui->editPosY->setText(QString::number(d.posY));
    if (m_editPosZ)          m_editPosZ->setText(QString::number(d.posZ));
    if (ui->editLigneP1X)    ui->editLigneP1X->setText(QString::number(d.ligneP1X));
    if (ui->editLigneP1Y)    ui->editLigneP1Y->setText(QString::number(d.ligneP1Y));
    if (ui->editLigneP2X)    ui->editLigneP2X->setText(QString::number(d.ligneP2X));
    if (ui->editLigneP2Y)    ui->editLigneP2Y->setText(QString::number(d.ligneP2Y));
    if (ui->spinLigneNbPts)  ui->spinLigneNbPts->setValue(d.ligneNbPts);

    if (ui->editGrilleOZ)    ui->editGrilleOZ->setText(QString::number(d.grilleOZ));
    if (ui->editCercleZ)     ui->editCercleZ->setText(QString::number(d.cercleZ));
    if (ui->editGrilleOX)    ui->editGrilleOX->setText(QString::number(d.grilleOX));
    if (ui->editGrilleOY)    ui->editGrilleOY->setText(QString::number(d.grilleOY));
    if (ui->editGrillePasX)  ui->editGrillePasX->setText(QString::number(d.grillePasX));
    if (ui->editGrillePasY)  ui->editGrillePasY->setText(QString::number(d.grillePasY));
    if (ui->spinGrilleNbX)   ui->spinGrilleNbX->setValue(d.grilleNbX);
    if (ui->spinGrilleNbY)   ui->spinGrilleNbY->setValue(d.grilleNbY);

    if (ui->editCercleCX)    ui->editCercleCX->setText(QString::number(d.cercleCX));
    if (ui->editCercleCY)    ui->editCercleCY->setText(QString::number(d.cercleCY));
    if (ui->editCercleRayon) ui->editCercleRayon->setText(QString::number(d.cercleRayon));
    if (ui->spinCercleNbPts) ui->spinCercleNbPts->setValue(d.cercleNbPts);
    if (ui->editCercleAngDep)ui->editCercleAngDep->setText(QString::number(d.cercleAngDep));
    if (ui->editCercleAngInc) {                // 360 (ancienne valeur par défaut) = trous l'un sur l'autre
        double inc = d.cercleAngFin;
        if (d.cercleNbPts > 1 && (std::fabs(inc) < 1e-9 || std::fmod(std::fabs(inc), 360.0) < 1e-6)) inc = 360.0 / d.cercleNbPts;
        ui->editCercleAngInc->setText(QString::number(inc, 'g', 8));
    }
    if (ui->spinCercleNbPts) ui->spinCercleNbPts->setProperty("nbPrec", d.cercleNbPts);
    deduireCerclePartiel();

    if (ui->tablePoints) {                     // mode Tableau (avant : jamais rechargé)
        ui->tablePoints->blockSignals(true);
        ui->tablePoints->setRowCount(0);
        const int n = qMax(10, int(d.tableauPts.size()));
        for (int r = 0; r < n; ++r) {
            const PocheData::TableauPoint tp = r < d.tableauPts.size() ? d.tableauPts[r] : PocheData::TableauPoint{};
            ui->tablePoints->insertRow(r);
            ui->tablePoints->setItem(r, 0, new QTableWidgetItem(QString::number(r + 1)));
            ui->tablePoints->setItem(r, 1, new QTableWidgetItem(QString::number(tp.x)));
            ui->tablePoints->setItem(r, 2, new QTableWidgetItem(QString::number(tp.y)));
            ui->tablePoints->setItem(r, 3, new QTableWidgetItem(QString::number(tp.z)));
        }
        ui->tablePoints->blockSignals(false);
    }
    if (ui->stackPosition) ui->stackPosition->setCurrentWidget(posModeToWidget(d.positionMode));
    updateSommairePosition();
    m_posG0 = d.positionnementG0;
    if (d.positionnementG0) { ui->radioFRapide->setChecked(true); caseRapide(ui->editGlobPositionnement, true); }
    else { ui->radioFValeur->setChecked(true); caseRapide(ui->editGlobPositionnement, false); ui->editGlobPositionnement->setText(QString::number(d.positionnementF)); }
    updateBadgeS(); updateBadgeDescente(); updateBadgeAvance();
    m_syncing = false;
    ui->tabWidget->setCurrentIndex(0);
}

// Bloc Taraudage (cycle 3) : champs du taraudage visibles, ceux du perçage
// (traversant, passes, brise-copeaux du perçage) masqués ; l'inverse sinon.
void UnitEditor::majModeTaraudage()
{
    if (!m_trouForm) return;
    // m_trouCycle : 0 perçage, 1 débourrage, 3 taraudage, 4 alésage, 5 pointage
    const bool tar = (m_trouCycle == 3);
    for (QWidget *w : m_lignesPercage) if (w) m_trouForm->setRowVisible(w, !tar);
    for (QWidget *w : m_lignesTaraud)  if (w) m_trouForm->setRowVisible(w, tar);
    for (QWidget *w : m_lignesInutiles) if (w) m_trouForm->setRowVisible(w, false);
    const bool passe = (m_trouCycle == 0 || m_trouCycle == 1);
    for (QWidget *w : m_lignesPasse) if (w) m_trouForm->setRowVisible(w, passe);
    const bool tempo = (m_trouCycle == 3 || m_trouCycle == 5);
    for (QWidget *w : m_lignesTempo) if (w) m_trouForm->setRowVisible(w, tempo);
    if (m_trouTraversant) m_trouForm->setRowVisible(m_trouTraversant, m_trouCycle != 5 && !tar);
    prevoirMajSommaire();
}

TrouData UnitEditor::saveTrou() const
{
    TrouData d;
    d.toolRef      = ui->editSomT->text();           d.toolByName   = m_toolByName;
    d.spindleVal   = ui->editSomS->text().toDouble(); d.spindleByVc = (m_modeS==1);
    d.descenteVal  = ui->editSomDescente->text().toDouble(); d.descenteMode = descMode(m_modeDescente);
    d.fonctionM1   = ui->editToolFM1->text();        d.fonctionM2   = ui->editToolFM2->text();
    d.DL           = ui->editToolDL->text().toDouble(); d.DR = ui->editToolDR->text().toDouble();
    d.brocheCW     = ui->radioM03->isChecked();
    if (m_trouProf)      d.profondeur = std::fabs(m_trouProf->text().replace(',', '.').toDouble());
    if (m_trouTraversant) d.traversant = m_trouTraversant->isChecked();
    // Perçage profond — cycle unique
    if (m_trouProfPasse)     d.profPasse           = m_trouProfPasse->text().toDouble();
    if (m_trouReduction)     d.reductionPasse      = m_trouReduction->text().toDouble();
    if (m_trouPasseMin)      d.passeMin            = m_trouPasseMin->text().toDouble();
    if (m_trouProfBrise)     d.profBriseCopeaux    = m_trouProfBrise->text().toDouble();
    if (m_trouRetraitBrise)  d.retraitBriseCopeaux = m_trouRetraitBrise->text().toDouble();
    if (m_trouTempoFond)     d.tempoFond           = m_trouTempoFond->text().toDouble();
    d.cycle = m_trouCycle;
    if (m_tarTaraud && m_tarPas && m_tarGauche && m_tarPasse) {
        const int i = m_tarTaraud->currentIndex();
        d.tarTaraud = (i >= 0 && i < m_tarTaraud->count() - 1) ? m_tarTaraud->itemData(i, Qt::UserRole + 1).toString() : QString();
        d.tarPas    = m_tarPas->text().replace(',', '.').toDouble();
        d.tarGauche = m_tarGauche->isChecked();
        d.tarPasse  = m_tarPasse->text().replace(',', '.').toDouble();
        if (d.cycle == 3) d.brocheCW = !d.tarGauche;
    }
    if (m_trouApproche)  d.approche  = m_trouApproche->text().toDouble();
    if (m_trouSautBride) d.sautBride = m_trouSautBride->text().toDouble();
    if (m_trouZLiaison)      d.zLiaison      = m_trouZLiaison->text().toDouble();
    if (m_trouEntreSB)       d.entreSautBride = m_trouEntreSB->isChecked();
    if (m_trouAvanceLiaison) d.avanceLiaison = m_trouAvanceLiaison->text().toDouble();
    if (m_trouChkOrigine) d.origineDefinie = m_trouChkOrigine->isChecked();
    if (m_trouCbOrigine)  d.origine        = m_trouCbOrigine->currentIndex();
    d.approcheLocal      = m_bgTrouApproche      ? !m_bgTrouApproche->heritance()      : false;
    d.sautBrideLocal     = m_bgTrouSautBride     ? !m_bgTrouSautBride->heritance()     : false;
    d.sautBrideInc       = m_iTrouSB && m_iTrouSB->isChecked();
    d.sautBrideMachine   = m_mTrouSB && m_mTrouSB->isChecked();
    d.zLiaisonLocal      = m_bgTrouZLiaison      ? !m_bgTrouZLiaison->heritance()      : false;
    d.avanceLiaisonLocal = m_bgTrouAvanceLiaison ? !m_bgTrouAvanceLiaison->heritance() : false;
    d.origineLocal       = m_bgTrouOrigine       ? !m_bgTrouOrigine->heritance()       : false;
    d.positionnementG0 = m_posG0;
    d.positionnementF  = ui->editGlobPositionnement ? ui->editGlobPositionnement->text().toDouble() : 0.0;
    d.positionMode = ui->stackPosition ? posWidgetToMode(ui->stackPosition->currentWidget()) : 0;
    d.fichierPoints = ui->editSomModelePts ? ui->editSomModelePts->text().trimmed() : QString();
    d.posX      = ui->editPosX      ? ui->editPosX->text().toDouble()      : 0.0;
    d.posY      = ui->editPosY      ? ui->editPosY->text().toDouble()      : 0.0;
    d.posZ      = m_editPosZ        ? m_editPosZ->text().toDouble()        : 0.0;
    d.tableauPts.clear();                      // mode Tableau (avant : perdu -> un seul trou en X0 Y0)
    if (ui->tablePoints)
        for (int r = 0; r < ui->tablePoints->rowCount(); ++r) {
            PocheData::TableauPoint tp;
            tp.x = ui->tablePoints->item(r,1) ? ui->tablePoints->item(r,1)->text().toDouble() : 0.0;
            tp.y = ui->tablePoints->item(r,2) ? ui->tablePoints->item(r,2)->text().toDouble() : 0.0;
            tp.z = ui->tablePoints->item(r,3) ? ui->tablePoints->item(r,3)->text().toDouble() : 0.0;
            d.tableauPts << tp;
        }
    d.grilleOZ  = ui->editGrilleOZ  ? ui->editGrilleOZ->text().toDouble()  : 0.0;
    d.cercleZ   = ui->editCercleZ   ? ui->editCercleZ->text().toDouble()   : 0.0;
    d.ligneP1X  = ui->editLigneP1X  ? ui->editLigneP1X->text().toDouble()  : 0.0;
    d.ligneP1Y  = ui->editLigneP1Y  ? ui->editLigneP1Y->text().toDouble()  : 0.0;
    d.ligneP2X  = ui->editLigneP2X  ? ui->editLigneP2X->text().toDouble()  : 0.0;
    d.ligneP2Y  = ui->editLigneP2Y  ? ui->editLigneP2Y->text().toDouble()  : 0.0;
    d.ligneNbPts= ui->spinLigneNbPts? ui->spinLigneNbPts->value()          : 2;
    d.grilleOX  = ui->editGrilleOX  ? ui->editGrilleOX->text().toDouble()  : 0.0;
    d.grilleOY  = ui->editGrilleOY  ? ui->editGrilleOY->text().toDouble()  : 0.0;
    d.grillePasX= ui->editGrillePasX? ui->editGrillePasX->text().toDouble(): 0.0;
    d.grillePasY= ui->editGrillePasY? ui->editGrillePasY->text().toDouble(): 0.0;
    d.grilleNbX = ui->spinGrilleNbX ? ui->spinGrilleNbX->value()           : 1;
    d.grilleNbY = ui->spinGrilleNbY ? ui->spinGrilleNbY->value()           : 1;
    d.cercleCX  = ui->editCercleCX  ? ui->editCercleCX->text().toDouble()  : 0.0;
    d.cercleCY  = ui->editCercleCY  ? ui->editCercleCY->text().toDouble()  : 0.0;
    d.cercleRayon=ui->editCercleRayon?ui->editCercleRayon->text().toDouble(): 0.0;
    d.cercleNbPts=ui->spinCercleNbPts?ui->spinCercleNbPts->value()         : 4;
    d.cercleAngDep=ui->editCercleAngDep?ui->editCercleAngDep->text().toDouble():0.0;
    d.cercleAngFin=ui->editCercleAngInc?ui->editCercleAngInc->text().toDouble():360.0;
    return d;
}

void UnitEditor::setToolFromTable(const QString &ref, bool byName)
{
    m_toolByName = byName;
    ui->editSomT->setText(ref);
    ui->editToolT->setText(ref);  // BUG CORRIGÉ : l'onglet Tool restait
                                  // désynchronisé (jamais mis à jour ici)
}

void UnitEditor::rafraichirOutil()
{
    bool ok = false;
    const int t = ui->editSomT->text().trimmed().toInt(&ok);
    QString name;
    if (ok && t > 0)
        if (const ToolData *td = ToolDatabase::instance().toolByT(t)) name = td->description;
    if (m_lblSomToolName) m_lblSomToolName->setText(name);
    if (m_lblToolName)    m_lblToolName->setText(name);
}

void UnitEditor::applyToolData(const ToolData &tool)
{
    // Le champ T reste TOUJOURS numérique — c'est ce que le générateur
    // G-code lit (toolByT(T.toInt())) pour retrouver le rayon outil etc.
    // Le nom (description) n'est qu'un affichage complémentaire pour la
    // lisibilité opérateur — via tooltip — jamais utilisé comme référence.
    const QString numStr = QString::number(tool.T);
    ui->editSomT->setText(numStr);
    ui->editToolT->setText(numStr);
    const QString nameTxt = tool.description.isEmpty() ? "" : tool.description;
    if (m_lblToolName)    m_lblToolName->setText(nameTxt);
    if (m_lblSomToolName) m_lblSomToolName->setText(nameTxt);

    double S = (tool.spindleSpeed > 0) ? (double)tool.spindleSpeed : 0.0;
    // La vitesse du tableau ne remplace la saisie que si elle est vide :
    // une Vc déjà réglée (m/min) reste telle quelle.
    if (S > 0 && (ui->editSomS->text().trimmed().isEmpty() || ui->editSomS->text().toDouble() <= 0)) {
        ui->editSomS->setText(QString::number(qRound(S))); m_modeS=0; updateBadgeS();
    }
    if (S > 0 && (ui->editToolS->text().trimmed().isEmpty() || ui->editToolS->text().toDouble() <= 0))
        ui->editToolS->setText(QString::number(qRound(S)));
    ui->editToolDL->setText("0.000");
    ui->editToolDR->setText("0.000");
    ui->editToolDR2->setText(tool.Routil2>0 ? QString::number(Unites::aff(tool.Routil2),'f',4) : "0.000");
    // Sens CNC12 : 0 = arrêt (on ne touche pas), 1 = horaire (M3), 2 = anti-horaire (M4).
    // Avant : tout ce qui n'était pas 0 passait en M4 (même un outil horaire).
    if (tool.spindleDir == 1)      ui->radioM03->setChecked(true);
    else if (tool.spindleDir == 2) ui->radioM04->setChecked(true);
    m_toolByName = false;
}

void UnitEditor::setPointFile(const QString &path)
{
    ui->editSomModelePts->setText(path);
    ui->editPositionFichier->setText(path);
    // Rafraîchir tout de suite le label "Fichier de points : ..." et
    // l'aperçu — sans ça il faut fermer/rouvrir le bloc pour que le
    // Sommaire cesse d'afficher le mode générique ("Point X0 Y0").
    updateSommairePosition();
    if (m_blockMode == FraisageTrou) updateFtPointsPreview();
}

// ─────────────────────────────────────────────────────────────
//  load / save ContourData — VERSION MODIFIÉE
// ─────────────────────────────────────────────────────────────
void UnitEditor::load(const ContourData &d)
{
    m_cntTrace = d.traceSimple && d.typeCycle != 1;
    m_cntStrat = qBound(0, d.strategieFinition, 2);
    setBlockMode(Contour);
    m_syncing = true;
    construireSommaireExtras();
    if (m_somSurepFin) {
        const bool sv = m_somSync; m_somSync = true;
        m_somSurepFin->setText(d.surepFin   != 0 ? QString::number(d.surepFin)   : QString());
        m_somCorr    ->setText(d.correction != 0 ? QString::number(d.correction) : QString());
        m_somPasseFin->setText(d.passeFinition > 0 ? QString::number(d.passeFinition) : QString());
        m_somSync = sv;
    }
    if (m_modeUsinContour) m_modeUsinContour->setVisible(!m_cntTrace);

    ui->editSomT->setText(d.toolRef);    ui->editToolT->setText(d.toolRef);
    m_toolByName = d.toolByName;
    ui->editSomS->setText(QString::number(d.spindleVal));
    ui->editToolS->setText(QString::number(d.spindleVal));
    m_modeS = d.spindleByVc ? 1 : 0;
    ui->editSomDescente->setText(QString::number(d.descenteVal));
    ui->editToolDescente->setText(QString::number(d.descenteVal));
    m_modeDescente = descIdx(d.descenteMode);
    ui->editSomAvance->setText(QString::number(d.avanceVal));
    ui->editToolAvance->setText(QString::number(d.avanceVal));
    m_modeAvance = d.avanceMode;
    // Avance pendulaire : à remplir aussi, sinon le champ gardait la
    // valeur du bloc affiché juste avant (ex 250 d'une poche)
    ui->editSomPendul->setText(d.pendulVal > 0 ? QString::number(d.pendulVal) : QString());
    m_modePendul = d.pendulMode;
    ui->editToolFM1->setText(d.fonctionM1);
    ui->editToolFM2->setText(d.fonctionM2);
    ui->editToolDL->setText(QString::number(d.DL));
    ui->editToolDR->setText(QString::number(d.DR));
    ui->editToolDR2->setText(QString::number(d.Routil2));
    (d.brocheCW ? ui->radioM03 : ui->radioM04)->setChecked(true);

    if (m_cntProfondeur) m_cntProfondeur->setText(profTxt(d.profondeur));
    if (m_cntZDepart)    m_cntZDepart->setText(QString::number(d.origineZ));
    if (m_cntPasse)      m_cntPasse->setText(QString::number(d.profPasse));
    if (m_cntSurepLat)   m_cntSurepLat->setText(QString::number(d.surepLat));
    if (m_cntSurepProf)  m_cntSurepProf->setText(QString::number(d.surepProf));
    if (m_cntPasseFin)   m_cntPasseFin->setText(QString::number(d.passeFinition));

    // ── Mode d'usinage + step-over ──────────────────────────
    m_modeUsinContourValue = d.modeUsin;
    if (m_modeUsinContour) m_modeUsinContour->setMode(d.modeUsin);
    if (m_cntStepOverPct)  m_cntStepOverPct->setValue(qBound(10, d.stepOverPct, 95));
    if (m_cntApproche)   m_cntApproche->setText(QString::number(d.approcheLocal  ? d.approche  : m_heritedApproche));
    if (m_cntSautBride)  m_cntSautBride->setText(QString::number(d.sautBrideLocal ? d.sautBride : m_heritedSautBride));
    if (m_cntZLiaison)
        m_cntZLiaison->setText(QString::number(d.zLiaisonLocal ? d.zLiaison : m_heritedZLiaison));
    if (m_cntAvanceLiaison)
        m_cntAvanceLiaison->setText(QString::number(d.avanceLiaisonLocal ? d.avanceLiaison : m_heritedAvanceLiaison));
    if (m_cntChkOrigine && m_cntCbOrigine) {
        bool chk = d.origineLocal ? d.origineDefinie : m_heritedOrigineDef;
        int  org = d.origineLocal ? d.origine        : m_heritedOrigine;
        m_cntChkOrigine->setChecked(chk);
        m_cntCbOrigine->setCurrentIndex(qBound(0, org, 5));
    }
    if (m_bgCntApproche)      m_bgCntApproche->setHeritance(!d.approcheLocal);
    if (m_bgCntSautBride)     m_bgCntSautBride->setHeritance(!d.sautBrideLocal);
    if (m_iCntSB) m_iCntSB->setChecked(d.sautBrideLocal ? d.sautBrideInc : m_heritedSautBrideInc);
    if (m_mCntSB) m_mCntSB->setChecked(d.sautBrideLocal ? d.sautBrideMachine : m_heritedSautBrideMachine);
    if (m_bgCntZLiaison)      m_bgCntZLiaison->setHeritance(!d.zLiaisonLocal);
    if (m_bgCntAvanceLiaison) m_bgCntAvanceLiaison->setHeritance(!d.avanceLiaisonLocal);
    if (m_bgCntOrigine)       m_bgCntOrigine->setHeritance(!d.origineLocal);

    // ── Mode fraisage / correction / approche (façon UNIT 125) ──
    {
        const int mf = qBound(0, d.modeFraisage, 2);
        if (m_cntPm.mode[mf]) m_cntPm.mode[mf]->setChecked(true);
        int pos = d.positionOutil;
        if (pos == 0) pos = (d.modeFraisage == 1) ? 3 : 2;   // ancien « Auto / Extérieur » = même résultat
        const int ic = pos == 2 ? 0 : pos == 3 ? 1 : 2;     // RL / RR / R0
        if (m_cntPm.corr[ic]) m_cntPm.corr[ic]->setChecked(true);
        const int t = qBound(0, d.typeEntree, 2);
        const int ia = t == 1 ? 0 : t == 2 ? 1 : 2;          // arc / droite / perpendiculaire
        if (m_cntPm.app[ia]) m_cntPm.app[ia]->setChecked(true);
        if (m_cntPm.rayon) m_cntPm.rayon->setText(QString::number(d.paramEntree));
        if (m_cntPm.angle) m_cntPm.angle->setText(QString::number(d.angleApproche));
        if (m_cntPm.dist)  m_cntPm.dist->setText(QString::number(d.distAux));
        majApprocheContour();
    }
    // Recopie explicite vers le Sommaire (certains champs sont chargés
    // signaux bloqués, la liaison ne les voyait pas passer)
    {
        auto copie = [](QLineEdit *src, QLineEdit *dst){
            if (src && dst && dst->text() != src->text()) { const QSignalBlocker b(dst); dst->setText(src->text()); }
        };
        copie(m_cntZDepart, m_somCntZ);     copie(m_cntProfondeur, m_somCntProf);
        copie(m_cntPasse,   m_somCntPasse); copie(m_cntSurepLat,   m_somCntSurep);
        copie(m_cntPm.rayon, m_cntSom.rayon); copie(m_cntPm.angle, m_cntSom.angle); copie(m_cntPm.dist, m_cntSom.dist);
        for (int i = 0; i < 3; ++i) {
            if (m_cntPm.mode[i] && m_cntPm.mode[i]->isChecked() && m_cntSom.mode[i]) { const QSignalBlocker b(m_cntSom.mode[i]); m_cntSom.mode[i]->setChecked(true); }
            if (m_cntPm.corr[i] && m_cntPm.corr[i]->isChecked() && m_cntSom.corr[i]) { const QSignalBlocker b(m_cntSom.corr[i]); m_cntSom.corr[i]->setChecked(true); }
            if (m_cntPm.app[i]  && m_cntPm.app[i]->isChecked()  && m_cntSom.app[i])  { const QSignalBlocker b(m_cntSom.app[i]);  m_cntSom.app[i]->setChecked(true); }
        }
        majApprocheContour();
    }

    // ── Stratégie finition + outil ébauche ────────────────
    if (m_cntRbFinitContour) m_cntRbFinitContour->setChecked(d.strategieFinition == 0);
    if (m_cntRbFinitCoins)   m_cntRbFinitCoins  ->setChecked(d.strategieFinition == 1);
    if (m_cntRbFinitCoinsCont) m_cntRbFinitCoinsCont->setChecked(d.strategieFinition == 2);
    if (m_cntToolRefEbauche) m_cntToolRefEbauche->setText(d.toolRefEbauche);
    if (m_cntLblToolEbauche) m_cntLblToolEbauche->setEnabled(d.strategieFinition >= 1);
    if (m_cntToolRefEbauche) m_cntToolRefEbauche->setEnabled(d.strategieFinition >= 1);

    // (G40/G41/G42 supprimes de l'UI - voir saveContour qui force 40)

    // ── NOUVEAU : Plongée Z ─────────────────────────────────
    if (m_cntRbPlongeeG0) m_cntRbPlongeeG0->setChecked( d.plongeeRapide);
    if (m_cntRbPlongeeF)  m_cntRbPlongeeF ->setChecked(!d.plongeeRapide);

    // ── Poche de contour ──────────────────────────────────
    pocSetList(d.pocList);
    if (m_pocRbDirecte) m_pocRbDirecte->setChecked(d.pocPlongee == 0);
    if (m_pocRbHelice)  m_pocRbHelice ->setChecked(d.pocPlongee == 1);
    if (m_pocRbRampe)   m_pocRbRampe  ->setChecked(d.pocPlongee == 2);
    if (m_pocChkEntree) m_pocChkEntree->setChecked(d.entreeDefinie);
    if (m_pocEntreeX)   m_pocEntreeX->setText(QString::number(d.entreeX));
    if (m_pocEntreeY)   m_pocEntreeY->setText(QString::number(d.entreeY));
    setPocheContourMode(d.typeCycle == 1);
    if (m_modeUsinContour) m_modeUsinContour->setVisible(!m_cntTrace);
    prevoirMajSommaire();

    m_cntFilePath = d.contourFile;
    m_cntName     = d.contourName;
    m_cntStep     = d.step;
    majModeStep();
    if (m_cntNomFichier && !m_cntStep.isEmpty()) {
        // affiché par majModeStep
    } else if (m_cntNomFichier) {
        QString display;
        if (!d.contourFile.isEmpty())
            display = QFileInfo(d.contourFile).baseName();
        else if (!d.contourName.isEmpty())
            display = d.contourName;
        m_cntNomFichier->setText(display.isEmpty() ? "— aucun contour —" : display);
    }
    if (ui->editSomModelePts)
        ui->editSomModelePts->setText(d.contourFile.isEmpty() ? d.contourName
                                                              : QFileInfo(d.contourFile).fileName());
    if (!m_cntStep.isEmpty()) majModeStep();          // Contournage 3D : « STEP : n points »

    // Unités du Sommaire selon les modes chargés (avant : « tr/min » et
    // « mm/min » restaient affichés même en Vc et en avance par dent)
    updateBadgeS(); updateBadgeDescente(); updateBadgePendul(); updateBadgeAvance();
    m_syncing = false;
    ui->tabWidget->setCurrentIndex(0);
}

ContourData UnitEditor::saveContour() const
{
    ContourData d;
    // G40/G41/G42 supprimes de l'UI : compensation calculee par EazyNC (Clipper),
    // donc on force toujours G40 dans la struct (NC en G40, plus aucun G41/G42).
    d.correctionFraise = 40;
    // Correction de rayon : RL / RR / R0
    d.positionOutil = (m_cntPm.corr[1] && m_cntPm.corr[1]->isChecked()) ? 3
                    : (m_cntPm.corr[2] && m_cntPm.corr[2]->isChecked()) ? 1 : 2;

    d.toolRef      = ui->editSomT->text();
    d.toolByName   = m_toolByName;
    d.spindleVal   = ui->editSomS->text().toDouble();
    d.spindleByVc  = (m_modeS == 1);
    d.descenteVal  = ui->editSomDescente->text().toDouble();
    d.descenteMode = descMode(m_modeDescente);
    d.avanceVal    = ui->editSomAvance->text().toDouble();
    d.avanceMode   = m_modeAvance;
    // Avance pendulaire (rampe / helice) : n'etait pas enregistree -> perdue a l'Enreg.
    d.pendulVal    = ui->editSomPendul->text().toDouble();
    d.pendulMode   = m_modePendul;
    d.fonctionM1   = ui->editToolFM1->text();
    d.fonctionM2   = ui->editToolFM2->text();
    d.DL           = ui->editToolDL->text().toDouble();
    d.DR           = ui->editToolDR->text().toDouble();
    d.Routil2      = ui->editToolDR2->text().toDouble();
    d.brocheCW     = ui->radioM03->isChecked();

    if (m_cntProfondeur) d.profondeur   = std::fabs(m_cntProfondeur->text().replace(',', '.').toDouble());
    if (m_cntZDepart)    d.origineZ     = m_cntZDepart->text().toDouble();
    if (m_cntPasse)      d.profPasse    = m_cntPasse->text().toDouble();
    if (m_cntSurepLat)   d.surepLat     = m_cntSurepLat->text().toDouble();
    if (m_cntSurepProf)  d.surepProf    = m_cntSurepProf->text().toDouble();
    if (m_cntPasseFin)   d.passeFinition= m_cntPasseFin->text().toDouble();

    // ── Mode d'usinage + step-over ────────────────────────────
    d.modeUsin    = m_modeUsinContour ? m_modeUsinContour->mode() : 0;
    d.stepOverPct = m_cntStepOverPct  ? m_cntStepOverPct->value() : 60;
    if (m_cntApproche)  d.approche  = m_cntApproche->text().toDouble();
    if (m_cntSautBride) d.sautBride = m_cntSautBride->text().toDouble();
    if (m_cntZLiaison)      d.zLiaison      = m_cntZLiaison->text().toDouble();
    if (m_cntAvanceLiaison) d.avanceLiaison = m_cntAvanceLiaison->text().toDouble();
    if (m_cntChkOrigine) d.origineDefinie = m_cntChkOrigine->isChecked();
    if (m_cntCbOrigine)  d.origine        = m_cntCbOrigine->currentIndex();
    d.approcheLocal      = m_bgCntApproche      ? !m_bgCntApproche->heritance()      : false;
    d.sautBrideLocal     = m_bgCntSautBride     ? !m_bgCntSautBride->heritance()     : false;
    d.sautBrideInc       = m_iCntSB && m_iCntSB->isChecked();
    d.sautBrideMachine   = m_mCntSB && m_mCntSB->isChecked();
    d.zLiaisonLocal      = m_bgCntZLiaison      ? !m_bgCntZLiaison->heritance()      : false;
    d.avanceLiaisonLocal = m_bgCntAvanceLiaison ? !m_bgCntAvanceLiaison->heritance() : false;
    d.origineLocal       = m_bgCntOrigine       ? !m_bgCntOrigine->heritance()       : false;

    d.modeFraisage = (m_cntPm.mode[1] && m_cntPm.mode[1]->isChecked()) ? 1
                   : (m_cntPm.mode[2] && m_cntPm.mode[2]->isChecked() && !m_pocMode) ? 2 : 0;

    // ── NOUVEAU : Plongée Z ─────────────────────────────────
    d.plongeeRapide = (d.descenteMode == 4);     // F-rapide = descente hors matière en rapide

    // ── Mode d'approche (un seul réglage entrée + sortie) ───
    d.typeEntree = (m_cntPm.app[0] && m_cntPm.app[0]->isChecked()) ? 1
                 : (m_cntPm.app[1] && m_cntPm.app[1]->isChecked()) ? 2 : 0;
    d.typeSortie = d.typeEntree;
    if (m_cntPm.rayon) d.paramEntree = m_cntPm.rayon->text().replace(',', '.').toDouble();
    d.paramSortie = d.paramEntree;
    if (m_cntPm.angle) d.angleApproche = m_cntPm.angle->text().replace(',', '.').toDouble();
    if (m_cntPm.dist)  d.distAux       = m_cntPm.dist->text().replace(',', '.').toDouble();

    // ── Strategie finition + outil ebauche ─────────────────
    if (m_cntRbFinitCoins && m_cntRbFinitCoins->isChecked())              d.strategieFinition = 1;
    else if (m_cntRbFinitCoinsCont && m_cntRbFinitCoinsCont->isChecked()) d.strategieFinition = 2;
    else                                                                  d.strategieFinition = 0;
    if (m_cntToolRefEbauche) d.toolRefEbauche = m_cntToolRefEbauche->text().trimmed();

    // ── Bloc CONTOUR (tracé) ──────────────────────────────
    d.traceSimple = m_cntTrace && !m_pocMode;
    if (d.traceSimple) {
        d.strategieFinition = m_cntStrat;
        d.modeUsin = 1;                       // pas d'ébauche/finition séparées : tout dans le bloc
        auto val = [](QLineEdit *e) { return e ? e->text().replace(',', '.').toDouble() : 0.0; };
        d.surepFin   = qMax(0.0, val(m_somSurepFin));
        d.correction = val(m_somCorr);
    }

    d.contourFile = m_cntFilePath;
    d.contourName = m_cntName;
    d.step        = m_cntStep;

    // ── Poche de contour ──────────────────────────────────
    d.typeCycle = m_pocMode ? 1 : 0;
    if (m_pocMode) {
        d.pocList = pocEntries();
        // contour « principal » = 1re poche (nom du bloc, sim), profondeur = la plus profonde
        double pMax = 0; QString first;
        for (const PocEntry &e : d.pocList)
            if (!e.ilot) { pMax = qMax(pMax, e.profondeur); if (first.isEmpty()) first = e.file; }
        if (first.isEmpty() && !d.pocList.isEmpty()) first = d.pocList.first().file;
        d.contourFile = first;
        d.contourName = first.isEmpty() ? QString() : QFileInfo(first).baseName();
        if (pMax > 0) d.profondeur = pMax;
    }
    d.pocPlongee = (m_pocRbDirecte && m_pocRbDirecte->isChecked()) ? 0
                 : (m_pocRbRampe   && m_pocRbRampe->isChecked())   ? 2 : 1;
    d.entreeDefinie = m_pocChkEntree && m_pocChkEntree->isChecked();
    if (m_pocEntreeX) d.entreeX = m_pocEntreeX->text().toDouble();
    if (m_pocEntreeY) d.entreeY = m_pocEntreeY->text().toDouble();
    return d;
}

// ── Tableau poches / îlots ───────────────────────────────────
static double pocNum(const QLineEdit *e)
{ return e ? e->text().trimmed().replace(',', '.').toDouble() : 0.0; }

void UnitEditor::pocAddRow(const PocEntry &e)
{
    if (!m_pocTable) return;
    const int r = m_pocTable->rowCount();
    m_pocTable->insertRow(r);
    auto *it = new QTableWidgetItem(QFileInfo(e.file).baseName());
    it->setData(Qt::UserRole, e.file); it->setToolTip(e.file);
    m_pocTable->setItem(r, 0, it);
    // Type : 2 boutons radio (pas de liste deroulante -> la molette ne change rien)
    auto *tw = new QWidget; auto *tl = new QHBoxLayout(tw);
    tw->setMinimumWidth(150);
    tl->setContentsMargins(4,0,4,0); tl->setSpacing(6);
    auto *rbP = new QRadioButton("Poche"); auto *rbI = new QRadioButton("Îlot");
    rbP->setObjectName("poc_rbPoche"); rbI->setObjectName("poc_rbIlot");
    rbP->setFocusPolicy(Qt::NoFocus);  rbI->setFocusPolicy(Qt::NoFocus);
    auto *grp = new QButtonGroup(tw);  grp->addButton(rbP); grp->addButton(rbI);
    (e.ilot ? rbI : rbP)->setChecked(true);
    tl->addWidget(rbP); tl->addWidget(rbI);
    auto *ez = new QLineEdit(QString::number(e.zDepart));   ez->setMaximumWidth(70);
    auto *ep = new QLineEdit(profTxt(e.profondeur)); ep->setMaximumWidth(70);
    m_pocTable->setCellWidget(r, 1, tw);
    m_pocTable->setCellWidget(r, 2, ez);
    m_pocTable->setCellWidget(r, 3, ep);
    connect(rbI, &QRadioButton::toggled, this, [this](bool){ if (!m_syncing) emit dataChanged(); });
    for (auto *le : {ez, ep})
        connect(le, &QLineEdit::textChanged, this, [this](const QString&){ if (!m_syncing) emit dataChanged(); });
}

void UnitEditor::pocSetList(const QVector<PocEntry> &l)
{
    if (!m_pocTable) return;
    const bool was = m_syncing; m_syncing = true;
    m_pocTable->setRowCount(0);
    for (const PocEntry &e : l) pocAddRow(e);
    m_syncing = was;
}

QVector<PocEntry> UnitEditor::pocEntries() const
{
    QVector<PocEntry> l;
    if (!m_pocTable) return l;
    for (int r = 0; r < m_pocTable->rowCount(); ++r) {
        PocEntry e;
        if (auto *it = m_pocTable->item(r, 0)) e.file = it->data(Qt::UserRole).toString();
        if (auto *tw = m_pocTable->cellWidget(r, 1))
            if (auto *rbI = tw->findChild<QRadioButton*>("poc_rbIlot")) e.ilot = rbI->isChecked();
        e.zDepart    = pocNum(qobject_cast<QLineEdit*>(m_pocTable->cellWidget(r, 2)));
        e.profondeur = std::fabs(pocNum(qobject_cast<QLineEdit*>(m_pocTable->cellWidget(r, 3))));
        l << e;
    }
    return l;
}

void UnitEditor::setPocheContourMode(bool on)
{
    m_pocMode = on;
    auto show = [this](QWidget *w, bool v) {
        if (!w) return;
        w->setVisible(v);
        if (m_cntForm) if (auto *l = m_cntForm->labelForField(w)) l->setVisible(v);
    };
    for (auto *w : m_cntOnlyRows) show(w, !on);
    for (auto *w : m_pocOnlyRows) show(w, on);
    if (m_cntBtn3D) m_cntBtn3D->setVisible(!on);      // la poche a son propre bouton
    if (m_contourTabIndex >= 0)
        ui->tabWidget->setTabText(m_contourTabIndex, on ? "PM Poche contour" : "PM Contour");
    majLignePendul();
    prevoirMajSommaire();
}


// ═══════════════════════════════════════════════════════════════
//  Réglages du contour façon UNIT 125 (dessins EazyNC, pas ceux de
//  la commande) : mode fraisage, correction de rayon, mode d'approche.
// ═══════════════════════════════════════════════════════════════
// Petites images dessinées par EazyNC : type 0 = mode fraisage,
// 1 = correction de rayon, 2 = mode d'approche ; idx = choix 0..2
static QIcon iconeContour(int type, int idx)
{
    const int W = 58, H = 42;
    // Dessin en 4x : l'image reste nette même affichée en grand
    const int S = 4;
    QPixmap pm(W*S, H*S); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing); p.scale(S, S);
    const QColor matiere(150, 160, 175), trait(40, 70, 160), outil(225, 140, 20), fleche(30, 30, 30);
    auto flecheVers = [&](QPointF a, QPointF b){
        p.setPen(QPen(fleche, 2)); p.drawLine(a, b);
        QLineF l(b, a); l.setLength(6);
        QLineF l1 = l; l1.setAngle(l.angle() + 30); QLineF l2 = l; l2.setAngle(l.angle() - 30);
        p.drawLine(l1); p.drawLine(l2);
    };
    if (type == 0) {
        // Bloc de matière en bas, fraise (cercle) dessus, flèche d'avance
        p.fillRect(QRectF(4, 28, W-8, 9), matiere);
        p.setPen(QPen(outil.darker(130), 1.5)); p.setBrush(outil);
        p.drawEllipse(QPointF(W/2.0, 17), 9, 9);
        p.setPen(QPen(Qt::white, 2)); p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(W/2.0-5, 12, 10, 10), 30*16, 240*16);       // sens de rotation (M3)
        if (idx == 0) flecheVers(QPointF(W-8, 6), QPointF(W-24, 6));    // avalant : avance vers la gauche
        else if (idx == 1) flecheVers(QPointF(8, 6), QPointF(24, 6));   // opposition : vers la droite
        else { flecheVers(QPointF(W/2.0, 6), QPointF(W-6, 6)); flecheVers(QPointF(W/2.0, 6), QPointF(6, 6)); }
    } else if (type == 1) {
        // Trait du contour vertical (sens = vers le haut) et position de la fraise
        const double x = W/2.0;
        p.setPen(QPen(trait, 2.5)); p.drawLine(QPointF(x, 36), QPointF(x, 6));
        flecheVers(QPointF(x, 14), QPointF(x, 4));
        const double cx = idx == 0 ? x - 11 : idx == 1 ? x + 11 : x;
        p.setPen(QPen(outil.darker(130), 1.5)); p.setBrush(QColor(outil.red(), outil.green(), outil.blue(), 200));
        p.drawEllipse(QPointF(cx, 24), 9, 9);
    } else {
        // Contour (ligne grise) et trajet d'approche jusqu'au point de départ
        p.setPen(QPen(trait, 2.5)); p.drawLine(QPointF(30, 36), QPointF(30, 4));
        const QPointF dep(30, 14);
        p.setPen(QPen(outil.darker(120), 2, Qt::DashLine)); p.setBrush(Qt::NoBrush);
        if (idx == 0) {                     // arc tangent
            QPainterPath ar; ar.moveTo(8, 34); ar.quadTo(QPointF(30, 34), dep); p.drawPath(ar);
            p.setBrush(QColor(40, 160, 60)); p.setPen(Qt::NoPen); p.drawEllipse(QPointF(8, 34), 3, 3);
        } else if (idx == 1) {              // droite tangente (dans l'axe du contour)
            p.drawLine(QPointF(30, 38), dep);
            p.setBrush(QColor(40, 160, 60)); p.setPen(Qt::NoPen); p.drawEllipse(QPointF(30, 38), 3, 3);
        } else {                            // perpendiculaire
            p.drawLine(QPointF(8, 14), dep);
            p.setBrush(QColor(40, 160, 60)); p.setPen(Qt::NoPen); p.drawEllipse(QPointF(8, 14), 3, 3);
        }
        p.setBrush(QColor(220, 60, 40)); p.setPen(Qt::NoPen); p.drawEllipse(dep, 3, 3);
    }
    return QIcon(pm);
}

QWidget* UnitEditor::construireReglagesContour(CntReglages &c, bool compact)
{
    c.box = new QWidget;
    auto *v = new QVBoxLayout(c.box);
    v->setContentsMargins(0, 0, 0, 0); v->setSpacing(compact ? 4 : 8);
    auto ligne = [&](const QString &titre, QRadioButton *(&rb)[3], const QStringList &noms, int type) -> QWidget* {
        auto *w = new QWidget;
        auto *h = new QHBoxLayout(w); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(2);
        // Titre sur 2 lignes (étroit) : toute la largeur va aux images
        QString t = titre; const int sp = t.indexOf(' ');
        if (sp > 0) t[sp] = '\n';
        auto *l = new QLabel(t); l->setFixedWidth(compact ? 92 : 110);
        h->addWidget(l);
        for (int i = 0; i < 3; ++i) {
            rb[i] = new QRadioButton(noms[i]);
            rb[i]->setIcon(iconeContour(type, i));
            rb[i]->setIconSize(QSize(76, 55));
            // 3 colonnes de même largeur sur toutes les lignes : les choix
            // restent alignés et prennent toute la place disponible
            rb[i]->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            rb[i]->setMinimumWidth(150);
            h->addWidget(rb[i], 1);
        }
        v->addWidget(w);
        return w;
    };
    c.rowMode = ligne(QString::fromUtf8("Mode fraisage"), c.mode,
                      {QString::fromUtf8("Avalant"), QString::fromUtf8("Opposition"), QString::fromUtf8("Aller-retour")}, 0);
    c.mode[0]->setToolTip(QString::fromUtf8("Avalant (broche M3)"));
    c.mode[2]->setToolTip(QString::fromUtf8("Aller-retour : 1re passe dans le bon sens, puis on descend sur place\net la passe suivante revient dans l'autre sens (pas de rapide entre les passes)"));
    c.rowCorr = ligne(QString::fromUtf8("Correction de rayon"), c.corr,
                      {QString::fromUtf8("RL"), QString::fromUtf8("RR"), QString::fromUtf8("R0")}, 1);
    c.corr[0]->setToolTip(QString::fromUtf8("RL : fraise à gauche du trait dessiné"));
    c.corr[1]->setToolTip(QString::fromUtf8("RR : fraise à droite du trait dessiné"));
    c.corr[2]->setToolTip(QString::fromUtf8("R0 : centre fraise sur le trait (rainure, gravure)"));
    c.rowApp = ligne(QString::fromUtf8("Mode d'approche"), c.app,
                     {QString::fromUtf8("Arc tangent"), QString::fromUtf8("Droite tangente"), QString::fromUtf8("Perpendiculaire")}, 2);
    c.mode[0]->setChecked(true); c.corr[0]->setChecked(true); c.app[0]->setChecked(true);

    c.rowParams = new QWidget;
    auto *g = new QFormLayout(c.rowParams);
    g->setContentsMargins(0, 0, 0, 0); g->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    c.lRayon = new QLabel(QString::fromUtf8("Rayon d'approche"));
    c.lAngle = new QLabel(QString::fromUtf8("Angle au centre"));
    c.lDist  = new QLabel(QString::fromUtf8("Dist. point auxiliaire"));
    c.rayon = new QLineEdit("5");  c.rayon->setPlaceholderText("mm");
    c.angle = new QLineEdit("90"); c.angle->setPlaceholderText(QString::fromUtf8("°"));
    c.dist  = new QLineEdit("5");  c.dist->setPlaceholderText("mm");
    // Champ inutile pour le mode choisi : grisé, comme sur la commande
    for (QLineEdit *e : {c.rayon, c.angle, c.dist})
        e->setStyleSheet("QLineEdit:disabled{background:#d4d4d4;color:#909090;}");
    for (QLabel *l : {c.lRayon, c.lAngle, c.lDist})
        l->setStyleSheet("QLabel:disabled{color:#a0a0a0;}");
    g->addRow(c.lRayon, c.rayon); g->addRow(c.lAngle, c.angle); g->addRow(c.lDist, c.dist);
    v->addWidget(c.rowParams);
    return c.box;
}

// Les deux jeux de réglages (PM Contour et Sommaire) restent identiques :
// une modification d'un côté est recopiée de l'autre.
void UnitEditor::relierReglagesContour()
{
    auto relierRb = [this](QRadioButton *a, QRadioButton *b){
        if (!a || !b) return;
        connect(a, &QRadioButton::toggled, this, [this, b](bool on){
            if (on && !b->isChecked()) { const QSignalBlocker bl(b); b->setChecked(true); }
            if (on) { majApprocheContour(); if (!m_syncing) emit dataChanged(); }
        });
    };
    auto relierEdit = [this](QLineEdit *a, QLineEdit *b){
        if (!a || !b) return;
        connect(a, &QLineEdit::textChanged, this, [this, b](const QString &t){
            if (b->text() != t) { const QSignalBlocker bl(b); b->setText(t); }
            if (!m_syncing) emit dataChanged();
        });
    };
    for (int i = 0; i < 3; ++i) {
        relierRb(m_cntPm.mode[i], m_cntSom.mode[i]); relierRb(m_cntSom.mode[i], m_cntPm.mode[i]);
        relierRb(m_cntPm.corr[i], m_cntSom.corr[i]); relierRb(m_cntSom.corr[i], m_cntPm.corr[i]);
        relierRb(m_cntPm.app[i],  m_cntSom.app[i]);  relierRb(m_cntSom.app[i],  m_cntPm.app[i]);
    }
    relierEdit(m_cntPm.rayon, m_cntSom.rayon); relierEdit(m_cntSom.rayon, m_cntPm.rayon);
    relierEdit(m_cntPm.angle, m_cntSom.angle); relierEdit(m_cntSom.angle, m_cntPm.angle);
    relierEdit(m_cntPm.dist,  m_cntSom.dist);  relierEdit(m_cntSom.dist,  m_cntPm.dist);
    // Géométrie du Sommaire <-> PM Contour
    relierEdit(m_cntZDepart,    m_somCntZ);     relierEdit(m_somCntZ,     m_cntZDepart);
    relierEdit(m_cntProfondeur, m_somCntProf);  relierEdit(m_somCntProf,  m_cntProfondeur);
    relierEdit(m_cntPasse,      m_somCntPasse); relierEdit(m_somCntPasse, m_cntPasse);
    relierEdit(m_cntSurepLat,   m_somCntSurep); relierEdit(m_somCntSurep, m_cntSurepLat);
    majApprocheContour();
}

// Champs actifs selon le mode d'approche (comme la commande : arc = rayon +
// angle, droite tangente / perpendiculaire = point auxiliaire)
void UnitEditor::majApprocheContour()
{
    for (CntReglages *c : {&m_cntPm, &m_cntSom}) {
        if (!c->app[0]) continue;
        const bool arc = c->app[0]->isChecked();
        for (QWidget *w : {static_cast<QWidget*>(c->rayon), static_cast<QWidget*>(c->lRayon),
                           static_cast<QWidget*>(c->angle), static_cast<QWidget*>(c->lAngle)}) w->setEnabled(arc);
        for (QWidget *w : {static_cast<QWidget*>(c->dist), static_cast<QWidget*>(c->lDist)}) w->setEnabled(!arc);
        // Pendulaire : seulement pour le contournage (pas en poche de contour)
        if (c->mode[2]) c->mode[2]->setVisible(!m_pocMode);
        if (c->rowCorr) c->rowCorr->setVisible(!m_pocMode);
        if (c->rowApp)  c->rowApp->setVisible(!m_pocMode);
        if (c->rowParams) c->rowParams->setVisible(!m_pocMode);
    }
}

// L'avance pendulaire (rampe) ne sert pas dans le cycle Contour : l'outil
// entre toujours par le côté, hors matière. On cache la ligne.
void UnitEditor::majLignePendul()
{
    const bool v = !(m_blockMode == Contour && !m_pocMode);
    // Réglages du contour dans le Sommaire : seulement pour les blocs contour
    if (m_somCntGeo)  m_somCntGeo->setVisible(m_blockMode == Contour);
    if (m_cntSom.box) m_cntSom.box->setVisible(m_blockMode == Contour);
    if (m_somCntRessort) m_somCntRessort->setVisible(m_blockMode == Contour);
    majApprocheContour();
    QWidget *frame = ui->editSomPendul ? ui->editSomPendul->parentWidget() : nullptr;
    if (frame && frame->layout() && frame->layout()->objectName() == "layoutPendul") frame->setVisible(v);
    for (QWidget *w : {static_cast<QWidget*>(ui->lblSomPendul), static_cast<QWidget*>(ui->editSomPendul),
                       static_cast<QWidget*>(ui->lblSomPendulUnit), static_cast<QWidget*>(ui->lblSomPendulMode)})
        if (w) w->setVisible(v);
    if (ui->editToolPendul && ui->editToolPendul->parentWidget()) {
        for (QGridLayout *gl : ui->editToolPendul->parentWidget()->findChildren<QGridLayout*>()) {
            const int idx = gl->indexOf(ui->editToolPendul);
            if (idx < 0) continue;
            int r, c0, rs, cs; gl->getItemPosition(idx, &r, &c0, &rs, &cs);
            for (int k = 0; k < gl->columnCount(); ++k)
                if (QLayoutItem *it = gl->itemAtPosition(r, k)) if (it->widget()) it->widget()->setVisible(v);
        }
        ui->editToolPendul->setVisible(v);
        if (ui->lblToolPendul) ui->lblToolPendul->setVisible(v);
    }
}

void UnitEditor::setContourFile(const QString &path, const QString &name)
{
    if (m_pocMode && m_pocTable && !path.isEmpty()) {
        const auto cur = pocEntries();
        bool there = false;
        for (const PocEntry &e : cur) if (e.file == path) there = true;
        if (!there) {
            PocEntry e; e.file = path; e.ilot = !cur.isEmpty();
            // 1re ligne : Z départ et profondeur saisis dans le Sommaire
            // (avant : 0 / 10 en dur, différent de ce qui était affiché)
            auto lire = [](QLineEdit *le, double def) {
                if (!le || le->text().trimmed().isEmpty()) return def;
                bool ok = false; const double v = le->text().trimmed().replace(',', '.').toDouble(&ok);
                return ok ? v : def; };
            e.zDepart    = cur.isEmpty() ? lire(m_cntZDepart, 0.0) : cur.first().zDepart;
            e.profondeur = cur.isEmpty() ? std::fabs(lire(m_cntProfondeur, 10.0)) : cur.first().profondeur;
            pocAddRow(e);
        }
    }
    QString pathAff = path, nameAff = name;
    // Poche contour : le contour « principal » affiché reste la 1re ligne (la poche),
    // même quand on vient de créer ou de dessiner un îlot
    if (m_pocMode && m_pocTable && !path.isEmpty()) {
        const auto l = pocEntries();
        if (!l.isEmpty() && !l.first().file.isEmpty()) {
            pathAff = l.first().file; nameAff = QFileInfo(pathAff).completeBaseName();
        }
    }
    const QString &path_ = pathAff; const QString &name_ = nameAff;
    m_cntFilePath = path_;
    m_cntName     = name_;
    if (m_cntNomFichier) {
        QString display = path_.isEmpty() ? name_ : QFileInfo(path_).baseName();
        m_cntNomFichier->setText(display.isEmpty() ? "— aucun contour —" : display);
    }
    if (ui->editSomModelePts && m_blockMode == Contour) {
        const bool was = ui->editSomModelePts->blockSignals(true);
        ui->editSomModelePts->setText(path_.isEmpty() ? name_ : QFileInfo(path_).fileName());
        ui->editSomModelePts->blockSignals(was);
    }
    if (!m_syncing) emit dataChanged();
}


// ═══════════════════════════════════════════════════════════════
//  setupFraisageTrouTab — onglet PM Fraisage de trou
// ═══════════════════════════════════════════════════════════════
void UnitEditor::setupFraisageTrouTab()
{
    // ── Style radio vert TNC ──────────────────────────────────
    const QString rbStyle = R"(
        QRadioButton {
            color: #888; background: #222; border: 1px solid #444;
            padding: 2px 8px; border-radius: 3px; font-size: 11px;
        }
        QRadioButton::indicator { width: 0; height: 0; }
        QRadioButton:checked {
            color: #000; background: #A6CE39; border: 1px solid #A6CE39;
            font-weight: bold;
        }
    )";

    auto makeRb = [&](const QString &label) {
        auto *rb = new QRadioButton(label);
        rb->setStyleSheet(rbStyle);
        return rb;
    };

    auto rbRow = [&](std::initializer_list<QRadioButton*> rbs) {
        auto *w = new QWidget;
        auto *l = new QHBoxLayout(w);
        l->setContentsMargins(0,0,0,0); l->setSpacing(3);
        for (auto *rb : rbs) l->addWidget(rb);
        l->addStretch();
        return w;
    };

    auto fieldRow = [&](QLineEdit *le, QWidget *rbWidget) {
        auto *w = new QWidget;
        auto *l = new QHBoxLayout(w);
        l->setContentsMargins(0,0,0,0); l->setSpacing(6);
        l->addWidget(le, 1);
        l->addWidget(rbWidget);
        return w;
    };

    // Helper : connecter un champ au cadre AIDE (survol → helpRequested)
    auto installFieldHelp = [this](QWidget *w, const QString &key) {
        struct FieldHover : QObject {
            UnitEditor *ed; QString k;
            FieldHover(UnitEditor *e, const QString &key, QObject *p) : QObject(p), ed(e), k(key) {}
            bool eventFilter(QObject*, QEvent *ev) override {
                if (ev->type() == QEvent::Enter) emit ed->helpRequested(k);
                if (ev->type() == QEvent::Leave) emit ed->helpRequested(QString());
                return false;
            }
        };
        w->installEventFilter(new FieldHover(this, key, w));
    };

    m_ftTab = new QWidget;
    auto *scroll = new QScrollArea;
    scroll->setWidget(m_ftTab);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    auto *form = new QFormLayout(m_ftTab);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setSpacing(8);
    form->setContentsMargins(12, 12, 12, 12);

    auto secLabel = [](const QString &t) {
        auto *l = new QLabel(t);
        l->setStyleSheet("color:#3a8f34;font-size:15px;font-weight:700;"
                         "letter-spacing:2px;padding-top:4px;");
        return l;
    };
    auto sepLine = []() {
        auto *f = new QFrame; f->setFrameShape(QFrame::HLine);
        f->setStyleSheet("QFrame{background:#c8ccd8;}"); return f;
    };

    // ── BROCHE (widgets gardés pour synchro Sommaire, non affichés) ──
    m_ftS     = new QLineEdit; m_ftS->setPlaceholderText("valeur");
    m_ftRbRpm = makeRb("tr/min");
    m_ftRbVc  = makeRb("Vc");
    m_ftRbRpm->setChecked(true);
    auto *bgS = new QButtonGroup(this);
    bgS->addButton(m_ftRbRpm, 0); bgS->addButton(m_ftRbVc, 1);

    m_ftRbM3 = makeRb("M3 \u21B7"); m_ftRbM4 = makeRb("M4 \u21B6");
    m_ftRbM3->setChecked(true);
    auto *bgM = new QButtonGroup(this);
    bgM->addButton(m_ftRbM3, 0); bgM->addButton(m_ftRbM4, 1);
    // Section BROCHE retirée du PM (redondante avec le Sommaire) —
    // les widgets restent en mémoire pour les connects de synchro

    // ── GÉOMÉTRIE ─────────────────────────────────────────────
    form->addRow(secLabel("GÉOMÉTRIE"));
    m_ftDiamFini   = new QLineEdit("45");  m_ftDiamFini->setPlaceholderText("mm");
    m_ftDiamAvant  = new QLineEdit("10");  m_ftDiamAvant->setPlaceholderText("mm");
    m_ftProfondeur = new QLineEdit("-15");  m_ftProfondeur->setPlaceholderText("mm");
    m_ftPasHelic   = new QLineEdit("1.5"); m_ftPasHelic->setPlaceholderText("mm/tour");
    installFieldHelp(m_ftDiamFini,   "ft_diam_fini");
    installFieldHelp(m_ftDiamAvant,  "ft_diam_avant");
    installFieldHelp(m_ftProfondeur, "ft_profondeur");
    installFieldHelp(m_ftPasHelic,   "ft_pas_helico");
    form->addRow("Ø fini",         m_ftDiamFini);
    form->addRow("Ø avant-trou",   m_ftDiamAvant);
    form->addRow("Profondeur",     m_ftProfondeur);
    form->addRow("Pas hélicoïdal", m_ftPasHelic);
    m_ftForm = form;
    m_ftLignesTrou << m_ftDiamAvant << m_ftPasHelic;

    // ── FILETAGE (blocs Fraisage de filet, façon TNC 262 / 267) ──
    {
        auto *sep = sepLine(); auto *tit = secLabel("FILETAGE");
        form->addRow(sep); form->addRow(tit);
        m_filNorme = new QComboBox;
        for (const auto &n : Tarauds::normes()) m_filNorme->addItem(trf(n.titre), n.code);
        m_filChoix = new QComboBox;
        m_filChoix->setMaxVisibleItems(20);
        m_filChoix->setProperty("uniteFixe", true);
        Tarauds::remplirCombo(m_filChoix, 0);
        m_filPas = new QLineEdit("1.5"); m_filPas->setPlaceholderText("mm");
        m_filPas->setProperty("uniteFixe", true);        // le pas reste en mm (pouce : 25,4 / filets)
        m_filGauche = new QCheckBox(QString::fromUtf8("Pas à gauche"));
        auto *pasRow = new QWidget;
        {   auto *h = new QHBoxLayout(pasRow); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(8);
            h->addWidget(m_filPas, 1); h->addWidget(m_filGauche); }
        form->addRow(QString::fromUtf8("Norme"), m_filNorme);
        form->addRow(QString::fromUtf8("Filetage"), m_filChoix);
        form->addRow(QString::fromUtf8("Pas du filetage"), pasRow);

        // Nombre de filets de la fraise (Q355 de la TNC) : 1 = hélice continue,
        // plus = un tour par position, décalé de (filets × pas)
        m_filNb = new QLineEdit("1");
        m_filNb->setPlaceholderText(QString::fromUtf8("1 = fraise à un seul filet"));
        form->addRow(QString::fromUtf8("Filets de la fraise"), m_filNb);
        m_filInfo = new QLabel;
        m_filInfo->setWordWrap(true);
        m_filInfo->setStyleSheet("color:#2a5a9a;font-size:12px;");
        form->addRow(m_filInfo);
        m_filAvApp = new QLineEdit;
        m_filAvApp->setPlaceholderText(QString::fromUtf8("mm/min — vide = avance de fraisage"));
        form->addRow(QString::fromUtf8("Avance d'entrée en arc"), m_filAvApp);
        m_ftLignesFilet << sep << tit << m_filNorme << m_filChoix << pasRow << m_filNb << m_filInfo << m_filAvApp;

        // Chanfrein en tête (filetage extérieur, Q358 / Q359 / Q254)
        auto *sepC = sepLine(); auto *titC = secLabel(QString::fromUtf8("CHANFREIN EN TÊTE"));
        form->addRow(sepC); form->addRow(titC);
        m_filChProf = new QLineEdit("0");
        m_filChProf->setPlaceholderText(QString::fromUtf8("mm — 0 = pas de chanfrein"));
        m_filChDecal = new QLineEdit("0");
        m_filChDecal->setPlaceholderText(QString::fromUtf8("mm"));
        m_filChAv = new QLineEdit;
        m_filChAv->setPlaceholderText(QString::fromUtf8("mm/min — vide = avance de fraisage"));
        form->addRow(QString::fromUtf8("Profondeur du chanfrein"), m_filChProf);
        form->addRow(QString::fromUtf8("Décalage vers la pièce"), m_filChDecal);
        form->addRow(QString::fromUtf8("Avance du chanfrein"), m_filChAv);
        m_ftLignesChanfrein << sepC << titC << m_filChProf << m_filChDecal << m_filChAv;

        for (QWidget *w : {static_cast<QWidget*>(m_filNorme), static_cast<QWidget*>(m_filChoix),
                           static_cast<QWidget*>(m_filPas)})
            installFieldHelp(w, "fil_cotes");
        installFieldHelp(m_filGauche, "fil_gauche");
        installFieldHelp(m_filNb, "fil_nb");
        installFieldHelp(m_filAvApp, "fil_entree");
        for (QWidget *w : {m_filChProf, m_filChDecal, m_filChAv}) installFieldHelp(w, "fil_chanfrein");

        connect(m_filNorme, &QComboBox::currentIndexChanged, this, [this](int i) {
            Tarauds::remplirCombo(m_filChoix, i);
            if (m_syncing) return;
            m_filChoix->setCurrentIndex(0);
            emit m_filChoix->currentIndexChanged(0);
        });
        connect(m_filChoix, &QComboBox::currentIndexChanged, this, [this](int i) {
            if (m_syncing || i < 0) return;
            const double pas = m_filChoix->itemData(i).toDouble();
            const double dMm = m_filChoix->itemData(i, Qt::UserRole + 2).toDouble();
            if (pas > 0) {
                m_filPas->setText(QString::number(pas, 'g', 10));
                if (dMm > 0 && m_ftDiamFini) m_ftDiamFini->setText(QString::number(Unites::aff(dMm), 'g', 6));
            }
            majFiletInfo();
            emit dataChanged();
        });
        connect(m_filPas, &QLineEdit::textEdited, this, [this](const QString &t) {
            // pas tapé à la main : s'il ne correspond plus au filetage choisi -> « Pas libre »
            const double p = QString(t).replace(',', '.').toDouble();
            if (std::fabs(m_filChoix->currentData().toDouble() - p) > 1e-6) {
                QSignalBlocker b(m_filChoix);
                m_filChoix->setCurrentIndex(m_filChoix->count() - 1);
            }
        });
        connect(m_filGauche, &QCheckBox::toggled, this, [this](bool) { majFiletInfo(); if (!m_syncing) emit dataChanged(); });
        for (QLineEdit *le : {m_filPas, m_filNb, m_filAvApp, m_filChProf, m_filChDecal, m_filChAv})
            connect(le, &QLineEdit::textChanged, this, [this](const QString &) {
                majFiletInfo();
                if (!m_syncing) emit dataChanged();
            });
        for (QLineEdit *le : {m_ftDiamFini, m_ftProfondeur, ui->editSomT})
            if (le) connect(le, &QLineEdit::textChanged, this, [this](const QString &) { majFiletInfo(); });
        // Outil choisi : « Filets de la fraise » repris du tableau d'outils
        connect(ui->editSomT, &QLineEdit::textChanged, this, [this](const QString &t0) {
            if (!m_filetMode || m_syncing || !m_filNb) return;
            QString t = t0.trimmed();
            if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
            const ToolData *td = ToolDatabase::instance().toolByT(t.toInt());
            if (td && td->toolType == ToolData::FraiseFileter)
                m_filNb->setText(QString::number(qMax(1, td->nbFilets)));
        });
        for (QWidget *w : m_ftLignesFilet + m_ftLignesChanfrein) form->setRowVisible(w, false);
    }

    auto *sepFin = sepLine();
    form->addRow(sepFin);
    // ── FINITION ──────────────────────────────────────────────
    auto *titFin = secLabel("FINITION");
    form->addRow(titFin);
    m_ftLignesTrou << sepFin << titFin;

    // Mode : Fin seule / Ébauche seule / Ébauche + Finition
    // Créer les boutons Mode avec icône + texte sous l'image
    // On utilise un widget conteneur : icône (QLabel) + texte + QRadioButton invisible
    auto makeModeBtn = [&](const QString &iconPath, const QString &label) -> QRadioButton* {
        auto *rb = new QRadioButton;
        rb->setStyleSheet(
            "QRadioButton { border:0; background:transparent; }"
            "QRadioButton::indicator { width:0; height:0; }"
        );
        // Wrapper visuel cliquable
        auto *wrap = new QWidget;
        wrap->setCursor(Qt::PointingHandCursor);
        auto *lay = new QVBoxLayout(wrap);
        lay->setContentsMargins(6,6,6,6); lay->setSpacing(4);
        auto *ico = new QLabel;
        QPixmap px(iconPath);
        if (!px.isNull())
            ico->setPixmap(px.scaled(ModeUsinWidget::kIconW, ModeUsinWidget::kIconH,
                                     Qt::KeepAspectRatio, Qt::SmoothTransformation));
        ico->setAlignment(Qt::AlignCenter);
        auto *txt = new QLabel(label);
        txt->setAlignment(Qt::AlignCenter);
        txt->setStyleSheet("font-size:11pt;color:#404040;");
        lay->addWidget(ico);
        lay->addWidget(txt);
        // Style du wrapper selon état du radio
        wrap->setProperty("modeBtn", true);
        wrap->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        wrap->setMinimumWidth(ModeUsinWidget::kTuileMinW);
        wrap->setMaximumWidth(ModeUsinWidget::kTuileMaxW);
        wrap->setStyleSheet(
            "QWidget[modeBtn=true] { border:none; border-bottom:3px solid transparent;"
            "background:transparent;  }"
        );
        // Clic sur le wrapper → cocher le radio
        QObject::connect(rb, &QRadioButton::toggled, wrap, [wrap, txt](bool checked){
            wrap->setStyleSheet(checked
                ? "QWidget[modeBtn=true]{border:none;border-bottom:3px solid #A6CE39;"
                  "background:rgba(166,206,57,0.12);}"
                : "QWidget[modeBtn=true]{border:none;border-bottom:3px solid transparent;"
                  "background:transparent;}");
            txt->setStyleSheet(checked
                ? "font-size:11pt;font-weight:bold;color:#2E4A00;"
                : "font-size:11pt;color:#404040;");
        });
        // Installer event filter pour capturer le clic sur le wrap
        struct ClickFilter : QObject {
            QRadioButton *rb;
            ClickFilter(QRadioButton *r, QObject *p) : QObject(p), rb(r) {}
            bool eventFilter(QObject*, QEvent *e) override {
                if (e->type() == QEvent::MouseButtonRelease) { rb->setChecked(true); return true; }
                return false;
            }
        };
        wrap->installEventFilter(new ClickFilter(rb, rb));
        ico->installEventFilter(new ClickFilter(rb, rb));
        txt->installEventFilter(new ClickFilter(rb, rb));

        // Hover → aide contextuelle via event filter Enter
        struct HoverFilter : QObject {
            UnitEditor *editor; QString key;
            HoverFilter(UnitEditor *e, const QString &k, QObject *p)
                : QObject(p), editor(e), key(k) {}
            bool eventFilter(QObject*, QEvent *ev) override {
                if (ev->type() == QEvent::Enter)
                    emit editor->helpRequested(key);
                if (ev->type() == QEvent::Leave)
                    emit editor->helpRequested(QString());
                return false;
            }
        };
        QString helpKey = "mode_" + QString(label).toLower().replace("+","_").replace(" ","_");
        wrap->installEventFilter(new HoverFilter(this, helpKey, rb));
        rb->setParent(wrap);  // ownership
        return rb;
    };

    m_ftRbModeFin  = makeModeBtn(":/unit/finition.png",         "Finition");
    m_ftRbModeEb   = makeModeBtn(":/unit/ebauche.png",          "Ebauche");
    m_ftRbModeEbFin= makeModeBtn(":/unit/ebauche finition.png", "Eb+Fin");
    // Style avec icône visible — plus grand
    // Style identique à ModeUsinWidget (cycles poche)
    m_ftRbModeFin->setChecked(true);
    auto *bgMode = new QButtonGroup(this);
    bgMode->addButton(m_ftRbModeFin,   0);
    bgMode->addButton(m_ftRbModeEb,    1);
    bgMode->addButton(m_ftRbModeEbFin, 2);
    // Row Mode : afficher les wrappers visuels (pas les radios eux-mêmes)
    {
        auto *modeWrap = new QWidget;
        auto *modeLay  = new QHBoxLayout(modeWrap);
        modeLay->setContentsMargins(0,0,0,0); modeLay->setSpacing(8);
        // Les wrappers sont les parents des radios (créés dans makeModeBtn)
        modeLay->addWidget(m_ftRbModeFin->parentWidget(), 1);
        modeLay->addWidget(m_ftRbModeEb->parentWidget(), 1);
        modeLay->addWidget(m_ftRbModeEbFin->parentWidget(), 1);
        form->addRow("Mode", modeWrap);
        m_ftLignesTrou << modeWrap;
    }

    m_ftSurepLat = new QLineEdit("0"); m_ftSurepLat->setPlaceholderText("mm");
    m_ftPasseFin = new QLineEdit("0"); m_ftPasseFin->setPlaceholderText("mm");
    installFieldHelp(m_ftSurepLat, "ft_surep_lat");
    installFieldHelp(m_ftPasseFin, "ft_passe_fin");
    form->addRow("Surépaisseur lat.", m_ftSurepLat);
    form->addRow("Passe finition",    m_ftPasseFin);
    m_ftLignesTrou << m_ftSurepLat << m_ftPasseFin;

    // Mode descente de la passe finition (Eb+Fin uniquement)
    m_ftRbDescenteHelico = makeRb("Hélicoïdale");
    m_ftRbDescenteDirecte = makeRb("Directe");
    m_ftRbDescenteHelico->setChecked(true);
    m_ftRbDescenteHelico->setToolTip("Recommandé si la fraise a une faible longueur de coupe (LU)");
    m_ftRbDescenteDirecte->setToolTip("Possible seulement si la LU de l'outil couvre toute la profondeur");
    auto *bgDescFin = new QButtonGroup(this);
    bgDescFin->addButton(m_ftRbDescenteHelico, 0);
    bgDescFin->addButton(m_ftRbDescenteDirecte, 1);
    {
        QWidget *rowDescFin = rbRow({m_ftRbDescenteHelico, m_ftRbDescenteDirecte});
        form->addRow("Descente finition", rowDescFin);
        m_ftLignesTrou << rowDescFin;
    }

    // Activer surep/passe selon le mode
    auto updateFinMode = [this]{
        bool hasEb  = m_ftRbModeEb  && (m_ftRbModeEb->isChecked()  || (m_ftRbModeEbFin && m_ftRbModeEbFin->isChecked()));
        bool hasFin = m_ftRbModeEbFin && m_ftRbModeEbFin->isChecked();
        bool directe = m_ftRbDescenteDirecte && m_ftRbDescenteDirecte->isChecked();
        if (m_ftSurepLat) m_ftSurepLat->setEnabled(hasEb);
        // Passe finition inutilisée en descente directe (on utilise Z approche)
        if (m_ftPasseFin) m_ftPasseFin->setEnabled(hasFin && !directe);
        if (m_ftRbDescenteHelico)  m_ftRbDescenteHelico->setEnabled(hasFin);
        if (m_ftRbDescenteDirecte) m_ftRbDescenteDirecte->setEnabled(hasFin);
    };
    connect(m_ftRbModeFin,   &QRadioButton::toggled, this, updateFinMode);
    connect(m_ftRbModeEb,    &QRadioButton::toggled, this, updateFinMode);
    connect(m_ftRbModeEbFin, &QRadioButton::toggled, this, updateFinMode);
    connect(m_ftRbDescenteHelico,  &QRadioButton::toggled, this, updateFinMode);
    connect(m_ftRbDescenteDirecte, &QRadioButton::toggled, this, updateFinMode);
    updateFinMode();

    form->addRow(sepLine());
    // ── AVANCE ────────────────────────────────────────────────
    form->addRow(secLabel("AVANCE"));
    m_ftAvance  = new QLineEdit("0.08");
    m_ftRbFmin  = makeRb("F");
    m_ftRbFz    = makeRb("Fz");
    m_ftRbFz->setChecked(true);
    auto *bgF = new QButtonGroup(this);
    bgF->addButton(m_ftRbFmin, 0);
    bgF->addButton(m_ftRbFz,   2);
    form->addRow("Avance de travail", fieldRow(m_ftAvance, rbRow({m_ftRbFmin, m_ftRbFz})));
    installFieldHelp(m_ftAvance, "avance");

    // Avance plongée — distincte de l'avance de contournage (avant :
    // dupliquée depuis m_ftAvance, impossible de mettre une plongée
    // plus prudente qu'un tour de finition).
    m_ftDescente     = new QLineEdit("0.05");
    m_ftRbFminDesc   = makeRb("F");
    m_ftRbFzDesc     = makeRb("Fz");
    m_ftRbFzDesc->setChecked(true);
    auto *bgFDesc = new QButtonGroup(this);
    bgFDesc->addButton(m_ftRbFminDesc, 0);
    bgFDesc->addButton(m_ftRbFzDesc,   2);
    form->addRow("Avance plongée", fieldRow(m_ftDescente, rbRow({m_ftRbFminDesc, m_ftRbFzDesc})));
    installFieldHelp(m_ftDescente, "avance_plongee");
    // Fraisage de trou : une seule avance de travail (24/12/2026) — la ligne
    // ne sert qu'au fraisage de filet (avance de descente)
    m_ftLignesFiletAussi << m_ftDescente->parentWidget();

    form->addRow(sepLine());
    // ── SENS ──────────────────────────────────────────────────
    form->addRow(secLabel("SENS"));
    m_ftRbAvalant    = makeRb("Avalant");
    m_ftRbOpposition = makeRb("Opposition");
    m_ftRbAvalant->setChecked(true);
    auto *bgSens = new QButtonGroup(this);
    bgSens->addButton(m_ftRbAvalant,    0);
    bgSens->addButton(m_ftRbOpposition, 1);
    for (QRadioButton *rb : {m_ftRbAvalant, m_ftRbOpposition}) {     // gros et lisibles
        rb->setStyleSheet(rbStyle + "QRadioButton{font-size:15px;padding:8px 22px;}");
        rb->setMinimumHeight(38);
    }
    form->addRow("Sens fraisage", rbRow({m_ftRbAvalant, m_ftRbOpposition}));

    form->addRow(sepLine());
    // ── SÉCURITÉS ─────────────────────────────────────────────
    form->addRow(secLabel("SÉCURITÉS"));
    m_ftApproche     = new QLineEdit("2");  m_ftApproche->setPlaceholderText("mm");
    m_ftSautBride    = new QLineEdit("50"); m_ftSautBride->setPlaceholderText("mm");
    m_ftZLiaison     = new QLineEdit("5");  m_ftZLiaison->setPlaceholderText("mm");
    m_ftAvanceLiaison= new QLineEdit();  m_ftAvanceLiaison->setPlaceholderText("mm/min");
    m_ftRbLiaisonG0  = makeRb("G0");
    m_ftRbLiaisonF   = makeRb("F");
    m_ftRbLiaisonG0->setChecked(true);
    auto *bgLiaison = new QButtonGroup(this);
    bgLiaison->addButton(m_ftRbLiaisonG0, 0);
    bgLiaison->addButton(m_ftRbLiaisonF,  1);
    // État initial appliqué explicitement (G0 par défaut) — sans ça
    // le champ restait "0" (texte non vide → placeholder invisible)
    // tant qu'on n'avait pas cliqué F puis G0 pour forcer un rafraîchissement.
    m_ftAvanceLiaison->setPlaceholderText("mm/min");
    caseRapide(m_ftAvanceLiaison, true);
    connect(m_ftRbLiaisonF, &QRadioButton::toggled, this, [this](bool f){
        if (m_ftAvanceLiaison) {
            caseRapide(m_ftAvanceLiaison, !f);
        }
    });

    form->addRow("Approche",       m_ftApproche);
    form->addRow("Saut de bride",  m_ftSautBride);
    // Aide animée : descente de finition, sens, sécurités
    installFieldHelp(m_ftRbDescenteHelico,  "ft_desc_helico");
    installFieldHelp(m_ftRbDescenteDirecte, "ft_desc_directe");
    installFieldHelp(m_ftRbAvalant,         "fraisage_0");
    installFieldHelp(m_ftRbOpposition,      "fraisage_1");
    installFieldHelp(m_ftApproche,          "approche");
    installFieldHelp(m_ftSautBride,         "approche");
    form->addRow("Z liaison",      m_ftZLiaison);
    form->addRow("Positionnement", fieldRow(m_ftAvanceLiaison,
                                   rbRow({m_ftRbLiaisonG0, m_ftRbLiaisonF})));

    // ── Badges G ─────────────────────────────────────────────
    m_bgFtApproche = installBadgeG(m_ftApproche,
        "Z approche hérité BLK FORM",
        [this]{ if (m_ftApproche) m_ftApproche->setText(QString::number(m_heritedApproche)); });
    m_bgFtSautBride = installBadgeG(m_ftSautBride,
        "Z saut de bride hérité BLK FORM",
        [this]{ if (m_ftSautBride) m_ftSautBride->setText(QString::number(m_heritedSautBride));
                if (m_iFtSB) m_iFtSB->setChecked(m_heritedSautBrideInc);
                if (m_mFtSB) m_mFtSB->setChecked(m_heritedSautBrideMachine); });
    m_iFtSB = ajouterBoutonI(m_ftSautBride, m_bgFtSautBride);
    m_mFtSB = ajouterBoutonM(m_ftSautBride, m_bgFtSautBride, m_iFtSB);
    m_bgFtZLiaison = installBadgeG(m_ftZLiaison,
        "Z liaison hérité BLK FORM",
        [this]{ if (m_ftZLiaison) m_ftZLiaison->setText(QString::number(m_heritedZLiaison)); });
    m_bgFtAvanceLiaison = installBadgeG(m_ftAvanceLiaison,
        "Avance liaison héritée BLK FORM",
        [this]{ if (m_ftAvanceLiaison) m_ftAvanceLiaison->setText(QString::number(m_heritedAvanceLiaison)); });
    m_bgFtOrigine = nullptr; // Origine non affichée dans PM FraisageTrou

    auto redBadge = [this](BadgeG *b){ if (b) b->setHeritance(false); };
    connect(m_ftApproche,      &QLineEdit::textEdited, this, [=](const QString&){ redBadge(m_bgFtApproche); });
    connect(m_ftSautBride,     &QLineEdit::textEdited, this, [=](const QString&){ redBadge(m_bgFtSautBride); });
    connect(m_ftZLiaison,      &QLineEdit::textEdited, this, [=](const QString&){ redBadge(m_bgFtZLiaison); });
    connect(m_ftAvanceLiaison, &QLineEdit::textEdited, this, [=](const QString&){ redBadge(m_bgFtAvanceLiaison); });

    // 30/12/2026 (Jb) : sous l'avance, ce que donnent Vc et fz (S et F), en rouge
    // si la machine ne suit pas
    if (ui->frameAvance && ui->frameAvance->parentWidget()) {
        if (auto *lay = qobject_cast<QBoxLayout*>(ui->frameAvance->parentWidget()->layout())) {
            const int idx = lay->indexOf(ui->frameAvance);
            if (idx >= 0) {
                m_lblResultatCoupe = new QLabel(ui->frameAvance->parentWidget());
                m_lblResultatCoupe->setWordWrap(true);
                m_lblResultatCoupe->hide();
                lay->insertWidget(idx + 1, m_lblResultatCoupe);
            }
        }
    }
    for (QLineEdit *e : { ui->editSomS, ui->editSomAvance, ui->editSomT })
        if (e) connect(e, &QLineEdit::textChanged, this, [this](const QString &){ majResultatCoupe(); });

    // ── SYNCHROS Sommaire ↔ PM ────────────────────────────────
    // S
    connect(ui->editSomS, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (m_ftS) m_ftS->setText(v); m_syncing = false;
    });
    connect(m_ftS, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (ui->editSomS) ui->editSomS->setText(v); m_syncing = false;
    });
    // S mode
    connect(m_ftRbVc, &QRadioButton::toggled, this, [this](bool vc){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_modeS = vc ? 1 : 0; updateBadgeS();
    });
    // M3/M4
    connect(m_ftRbM3, &QRadioButton::toggled, this, [this](bool m3){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true;
        (m3 ? ui->radioM03 : ui->radioM04)->setChecked(true);
        m_syncing = false;
    });
    connect(ui->radioM03, &QRadioButton::toggled, this, [this](bool m3){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true;
        if (m_ftRbM3) m_ftRbM3->setChecked(m3);
        if (m_ftRbM4) m_ftRbM4->setChecked(!m3);
        m_syncing = false;
    });
    // Ø fini
    connect(ui->editSomDiametre, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (m_ftDiamFini) m_ftDiamFini->setText(v); m_syncing = false;
    });
    connect(m_ftDiamFini, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (ui->editSomDiametre) ui->editSomDiametre->setText(v); m_syncing = false;
    });
    // Profondeur
    connect(ui->editSomProfondeur, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (m_ftProfondeur) m_ftProfondeur->setText(v); m_syncing = false;
    });
    connect(m_ftProfondeur, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (ui->editSomProfondeur) ui->editSomProfondeur->setText(v); m_syncing = false;
    });
    // Pas hélico
    connect(ui->editSomPasse, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (m_ftPasHelic) m_ftPasHelic->setText(v); m_syncing = false;
    });
    connect(m_ftPasHelic, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (ui->editSomPasse) ui->editSomPasse->setText(v); m_syncing = false;
    });
    // Avance
    connect(ui->editSomAvance, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (m_ftAvance) m_ftAvance->setText(v); m_syncing = false;
    });
    connect(m_ftAvance, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (ui->editSomAvance) ui->editSomAvance->setText(v); m_syncing = false;
    });
    // Mode avance radios → m_modeAvance
    connect(m_ftRbFmin, &QRadioButton::toggled, this, [this](bool v){ if (v && m_blockMode==FraisageTrou) m_modeAvance=0; });
    connect(m_ftRbFz,   &QRadioButton::toggled, this, [this](bool v){ if (v && m_blockMode==FraisageTrou) m_modeAvance=2; });

    // Avance positionnement : editSomDescente ↔ m_ftAvanceLiaison
    connect(ui->editSomDescente, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (m_ftAvanceLiaison) m_ftAvanceLiaison->setText(v); m_syncing = false;
    });
    connect(m_ftAvanceLiaison, &QLineEdit::textChanged, this, [this](const QString &v){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true; if (ui->editSomDescente) ui->editSomDescente->setText(v); m_syncing = false;
    });
    // Mode G0/F : Sommaire ↔ PM (connecté après création des widgets dans setBlockMode)
    // On connecte via m_ftRbLiaisonG0/F → m_somFtRbG0/Fpos
    connect(m_ftRbLiaisonG0, &QRadioButton::toggled, this, [this](bool g0){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true;
        if (m_somFtRbG0)   m_somFtRbG0->setChecked(g0);
        if (m_somFtRbFpos) m_somFtRbFpos->setChecked(!g0);
        m_syncing = false;
    });
    connect(m_ftRbLiaisonF, &QRadioButton::toggled, this, [this](bool f){
        if (m_blockMode != FraisageTrou || m_syncing) return;
        m_syncing = true;
        if (m_somFtRbFpos) m_somFtRbFpos->setChecked(f);
        if (m_somFtRbG0)   m_somFtRbG0->setChecked(!f);
        m_syncing = false;
    });

    // ── dataChanged ───────────────────────────────────────────
    auto ftDc = [this](){ if (!m_syncing) emit dataChanged(); };
    for (QLineEdit *le : {m_ftS, m_ftDiamFini, m_ftDiamAvant, m_ftProfondeur,
                          m_ftPasHelic, m_ftSurepLat, m_ftPasseFin, m_ftAvance,
                          m_ftDescente,
                          m_ftApproche, m_ftSautBride, m_ftZLiaison, m_ftAvanceLiaison})
        connect(le, &QLineEdit::textChanged, this, ftDc);
    for (QRadioButton *rb : {m_ftRbRpm, m_ftRbVc, m_ftRbM3, m_ftRbM4,
                              m_ftRbModeFin, m_ftRbModeEb, m_ftRbModeEbFin,
                              m_ftRbFmin, m_ftRbFz,
                              m_ftRbFminDesc, m_ftRbFzDesc,
                              m_ftRbAvalant, m_ftRbOpposition,
                              m_ftRbLiaisonG0, m_ftRbLiaisonF,
                              m_ftRbDescenteHelico, m_ftRbDescenteDirecte})
        connect(rb, &QRadioButton::toggled, this, ftDc);
    if (m_ftChkOrigine) connect(m_ftChkOrigine, &QCheckBox::toggled, this, ftDc);
    if (m_ftCbOrigine)  connect(m_ftCbOrigine, qOverload<int>(&QComboBox::currentIndexChanged), this, ftDc);

    // ── Bandeau d'alerte fraise (mis à jour à chaque changement) ──
    for (QLineEdit *le : {m_ftDiamFini, m_ftDiamAvant, m_ftSurepLat, ui->editSomT, ui->editToolT})
        if (le) connect(le, &QLineEdit::textChanged, this, [this]{ majAlerteFraisageTrou(); });
    for (QRadioButton *rb : {m_ftRbModeFin, m_ftRbModeEb, m_ftRbModeEbFin})
        if (rb) connect(rb, &QRadioButton::toggled, this, [this]{ majAlerteFraisageTrou(); });

    // ── Insérer l'onglet ──────────────────────────────────────
    int insertAt = ui->tabWidget->count();
    if (m_trouTabIndex >= 0) insertAt = m_trouTabIndex + 1;
    m_fraisageTrouTabIndex = ui->tabWidget->insertTab(insertAt, scroll, "PM Fraisage trou");
    m_fraisageTrouTabW = scroll;
    refreshPmTabIndexes();
    ui->tabWidget->setTabVisible(m_fraisageTrouTabIndex, false);
}

// ═══════════════════════════════════════════════════════════════
//  load / save FraisageTrouData — VERSION COMPLÈTE
// ═══════════════════════════════════════════════════════════════
void UnitEditor::loadFraisageTrou(const FraisageTrouData &d)
{
    m_fraisageTrouData = d;
    m_syncing = true;  // bloquer dataChanged pendant le chargement

    // ── Sommaire commun ───────────────────────────────────────
    ui->editSomT->setText(d.toolRef);
    ui->editToolT->setText(d.toolRef);   // 01/01/2027 : onglet Tool (restait vide)
    m_toolByName = d.toolByName;
    ui->editSomS->setText(QString::number(d.spindleVal, 'f', 0));
    ui->editToolS->setText(QString::number(d.spindleVal, 'f', 0));   // idem : S vide dans Tool
    m_modeS = d.spindleByVc ? 1 : 0;
    updateBadgeS();
    (d.brocheCW ? ui->radioM03 : ui->radioM04)->setChecked(true);
    // Positionnement (G0/F) — PAS d.descenteVal (ancien concept
    // "avance descente hélice", plus utilisé dans ce cycle). Le champ
    // editSomDescente est réutilisé ici pour le mode G0/F liaison,
    // vidé + placeholder si G0, valeur affichée si F.
    {
        bool posG0 = (d.avanceLiaison <= 0.0);
        if (m_somFtRbG0)   m_somFtRbG0->setChecked(posG0);
        if (m_somFtRbFpos) m_somFtRbFpos->setChecked(!posG0);
        ui->editSomDescente->setPlaceholderText("mm/min");
        caseRapide(ui->editSomDescente, false);
        if (!posG0) ui->editSomDescente->setText(QString::number(d.avanceLiaison, 'f', 3));
        caseRapide(ui->editSomDescente, posG0);
    }
    m_modeDescente = descIdx(d.descenteMode);
    ui->editToolFM1->setText(d.fonctionM1);
    ui->editToolFM2->setText(d.fonctionM2);

    // Tableau de points — charge les 10 positions dans les champs
    // dédiés (page Position) et les 4 premières dans le Sommaire.
    // Vides si 0/0/0 (convention "point inactif").
    {
        auto fmtCell = [](double v) -> QString {
            return (qAbs(v) > 1e-9) ? QString::number(v, 'f', 3) : QString();
        };
        m_syncing = true;
        for (int r = 0; r < kFtPosPts; ++r) {
            double x=0, y=0, z=0;
            if (r < d.tableauPts.size()) {
                x = d.tableauPts[r].x; y = d.tableauPts[r].y; z = d.tableauPts[r].z;
            }
            if (m_ftPosX[r]) m_ftPosX[r]->setText(fmtCell(x));
            if (m_ftPosY[r]) m_ftPosY[r]->setText(fmtCell(y));
            if (m_ftPosZ[r]) m_ftPosZ[r]->setText(fmtCell(z));
            if (r < kFtSomPts) {
                if (m_somFtPX[r]) m_somFtPX[r]->setText(fmtCell(x));
                if (m_somFtPY[r]) m_somFtPY[r]->setText(fmtCell(y));
                if (m_somFtPZ[r]) m_somFtPZ[r]->setText(fmtCell(z));
            }
        }
        m_syncing = false;
    }

    // Fichier de points associé (.pnt réutilisable, comme les .cnt) —
    // DOIT être peuplé AVANT updateSommairePosition() ci-dessous, sinon
    // le label "Modèle de points" ne voit pas encore le fichier et
    // affiche le mode générique ("Point X0 Y0") au lieu du nom réel.
    if (ui->editSomModelePts) ui->editSomModelePts->setText(d.fichierPoints);
    if (ui->editPositionFichier) ui->editPositionFichier->setText(d.fichierPoints);

    // Forcer l'onglet Position sur la page dédiée FraisageTrou
    // (mode 0=Point → m_ftPositionPage via posModeToWidget, avec
    // redirection spécifique m_blockMode==FraisageTrou déjà en place)
    if (ui->stackPosition && m_ftPositionPage)
        ui->stackPosition->setCurrentWidget(posModeToWidget(d.positionMode));
    updateSommairePosition();  // icône visible dès l'ouverture du bloc, sans clic
    updateFtPointsPreview();   // aperçu graphique à jour dès l'ouverture
    // Rafraîchissement DIFFÉRÉ d'une frame — au moment de l'appel ci-
    // dessus, l'onglet Sommaire vient tout juste d'être (re)construit et
    // n'est pas encore réellement affiché à l'écran, donc le repaint()
    // immédiat ne se voit pas ; il fallait changer d'onglet et revenir
    // pour que ça se rafraîchisse. Même correctif que le selectAll()
    // différé utilisé ailleurs dans ce fichier.
    QTimer::singleShot(0, this, [this]{ updateSommairePosition(); updateFtPointsPreview(); });

    // ── Un fichier ET des champs directs ne doivent JAMAIS coexister
    //  visuellement — sinon on voit une "Grille" fantôme dans l'onglet
    //  Position alors que seul le fichier est réellement utilisé par
    //  le générateur. Si un fichier est associé : on masque tout le
    //  contenu direct (Point/Ligne/Grille/Cercle) et l'onglet Position
    //  affiche juste un message.
    const bool hasFile = !d.fichierPoints.trimmed().isEmpty();
    if (m_ftPositionPage) m_ftPositionPage->setVisible(!hasFile);
    // "Fichier de points" (au-dessus de stackPosition) : caché par
    // défaut pour FraisageTrou (Point/Tableau ont leurs propres champs,
    // Ligne/Grille/Cercle les leurs) — mais réaffiché dès qu'un fichier
    // .pnt est réellement associé, pour voir le nom ET pouvoir cliquer
    // dedans (softkeys Nouveau/Fichier/Éditer/DXF), sans repasser par
    // le Sommaire.
    if (ui->editPositionFichier) ui->editPositionFichier->setVisible(hasFile);
    if (!m_lblPositionFichierActif) {
        m_lblPositionFichierActif = new QLabel(
            "Positions gérées par le fichier de points ci-dessus.\n"
            "Clique dedans pour changer/éditer le fichier.");
        m_lblPositionFichierActif->setAlignment(Qt::AlignCenter);
        m_lblPositionFichierActif->setStyleSheet("color:#606060;font-size:11pt;padding:40px;");
        m_lblPositionFichierActif->setWordWrap(true);
        if (ui->stackPosition) ui->stackPosition->addWidget(m_lblPositionFichierActif);
    }
    if (hasFile && ui->stackPosition) {
        ui->stackPosition->setCurrentWidget(m_lblPositionFichierActif);
    }
    // Sommaire : Point 1..4 masqués aussi quand un fichier est actif
    for (int i = 0; i < kFtSomPts; ++i) {
        if (m_somFtPX[i]) {
            m_somFtPX[i]->parentWidget()->setVisible(!hasFile && m_somFtPX[i]->parentWidget()->isVisible());
        }
    }


    // ── Ligne / Grille / Cercle — champs partagés avec les autres
    //  cycles (ui->editLigneP1X, editGrilleOX, editCercleCX, etc.),
    //  jusqu'ici jamais chargés/sauvés pour FraisageTrou : seuls
    //  Point/Tableau fonctionnaient.
    if (ui->editLigneP1X) ui->editLigneP1X->setText(QString::number(d.ligneP1X,'f',3));
    if (ui->editLigneP1Y) ui->editLigneP1Y->setText(QString::number(d.ligneP1Y,'f',3));
    if (ui->editLigneP2X) ui->editLigneP2X->setText(QString::number(d.ligneP2X,'f',3));
    if (ui->editLigneP2Y) ui->editLigneP2Y->setText(QString::number(d.ligneP2Y,'f',3));
    if (ui->spinLigneNbPts) ui->spinLigneNbPts->setValue(d.ligneNbPts);

    if (ui->editGrilleOX)   ui->editGrilleOX->setText(QString::number(d.grilleOX,'f',3));
    if (ui->editGrilleOY)   ui->editGrilleOY->setText(QString::number(d.grilleOY,'f',3));
    if (ui->editGrilleOZ)   ui->editGrilleOZ->setText(QString::number(d.grilleOZ,'f',3));
    if (ui->editGrillePasX) ui->editGrillePasX->setText(QString::number(d.grillePasX,'f',3));
    if (ui->editGrillePasY) ui->editGrillePasY->setText(QString::number(d.grillePasY,'f',3));
    if (ui->spinGrilleNbX)  ui->spinGrilleNbX->setValue(d.grilleNbX);
    if (ui->spinGrilleNbY)  ui->spinGrilleNbY->setValue(d.grilleNbY);

    if (ui->editCercleCX)    ui->editCercleCX->setText(QString::number(d.cercleCX,'f',3));
    if (ui->editCercleCY)    ui->editCercleCY->setText(QString::number(d.cercleCY,'f',3));
    if (ui->editCercleZ)     ui->editCercleZ->setText(QString::number(d.cercleZ,'f',3));
    // Rayon stocké en interne, affiché en DIAMÈTRE pour FraisageTrou
    // (un plan de perçage cote quasi toujours en Ø, pas en rayon).
    if (ui->editCercleRayon) ui->editCercleRayon->setText(QString::number(d.cercleRayon * 2.0,'f',3));
    if (ui->lblCRayon)       ui->lblCRayon->setText("Diamètre");
    if (ui->spinCercleNbPts) ui->spinCercleNbPts->setValue(d.cercleNbPts);
    if (ui->editCercleAngDep)ui->editCercleAngDep->setText(QString::number(d.cercleAngDep,'f',3));
    if (ui->editCercleAngInc)ui->editCercleAngInc->setText(QString::number(d.cercleAngInc,'f',3));
    deduireCerclePartiel();

    // Sommaire : Ø fini → champ Diamètre, Profondeur → champ Profondeur
    if (ui->editSomDiametre)  ui->editSomDiametre->setText(QString::number(d.diametreFini, 'f', 3));
    if (ui->editSomProfondeur)ui->editSomProfondeur->setText(profTxt(d.profondeur));
    if (ui->editSomPasse)     ui->editSomPasse->setText(QString::number(d.pasHelicoidal,   'f', 3));
    if (ui->editSomAvance)    ui->editSomAvance->setText(QString::number(d.avanceVal,       'f', 3));

    // ── Onglet PM Fraisage trou ───────────────────────────────
    if (!m_ftDiamFini) return;
    m_syncing = true;
    m_ftDiamFini->setText(QString::number(d.diametreFini,  'f', 3));
    m_ftDiamAvant->setText(QString::number(d.diametreAvant,'f', 3));
    m_ftProfondeur->setText(profTxt(d.profondeur));
    m_ftPasHelic->setText(QString::number(d.pasHelicoidal, 'f', 3));
    m_ftSurepLat->setText(QString::number(d.surepLat,      'f', 3));
    m_ftPasseFin->setText(QString::number(d.passeFinition, 'f', 3));
    if (m_ftDescente) m_ftDescente->setText(QString::number(d.descenteVal, 'f', 3));
    if (d.descenteMode == 0) { if (m_ftRbFminDesc) m_ftRbFminDesc->setChecked(true); }
    else                     { if (m_ftRbFzDesc)   m_ftRbFzDesc->setChecked(true);   }
    (d.spindleByVc ? m_ftRbVc : m_ftRbRpm)->setChecked(true);
    (d.brocheCW    ? m_ftRbM3 : m_ftRbM4)->setChecked(true);
    // Mode finition
    switch (d.modeFin) {
        case 1:  if (m_ftRbModeEb)    m_ftRbModeEb->setChecked(true);    break;
        case 2:  if (m_ftRbModeEbFin) m_ftRbModeEbFin->setChecked(true); break;
        default: if (m_ftRbModeFin)   m_ftRbModeFin->setChecked(true);   break;
    }
    // Mode descente finition
    (d.descenteFinDirecte ? m_ftRbDescenteDirecte : m_ftRbDescenteHelico)->setChecked(true);
    // Sens
    (d.modeFraisage == 0 ? m_ftRbAvalant : m_ftRbOpposition)->setChecked(true);
    // Avance mode
    switch (d.avanceMode) {
        case 0: if (m_ftRbFmin) m_ftRbFmin->setChecked(true); break;
        case 1: if (m_ftRbFz)   m_ftRbFz->setChecked(true);   break;  // mm/tr → Fz par défaut
        default:if (m_ftRbFz)   m_ftRbFz->setChecked(true);   break;
    }
    // Liaison mode
    (d.avanceLiaison > 0 ? m_ftRbLiaisonF : m_ftRbLiaisonG0)->setChecked(true);
    (d.modeFraisage == 0 ? m_ftRbAvalant : m_ftRbOpposition)->setChecked(true);
    m_ftApproche->setText(QString::number(d.approche,      'f', 3));
    m_ftSautBride->setText(QString::number(d.sautBride,    'f', 3));
    m_ftZLiaison->setText(QString::number(d.zLiaison,      'f', 3));
    m_ftAvanceLiaison->setText(QString::number(d.avanceLiaison,'f', 3));
    if (m_ftChkOrigine) m_ftChkOrigine->setChecked(d.origineDefinie);
    if (m_ftCbOrigine)  m_ftCbOrigine->setCurrentIndex(qBound(0, d.origine, 5));
    // Badges G
    if (m_bgFtApproche)      m_bgFtApproche->setHeritance(!d.approcheLocal);
    if (m_bgFtSautBride)     m_bgFtSautBride->setHeritance(!d.sautBrideLocal);
    if (m_iFtSB) m_iFtSB->setChecked(d.sautBrideLocal ? d.sautBrideInc : m_heritedSautBrideInc);
    if (m_mFtSB) m_mFtSB->setChecked(d.sautBrideLocal ? d.sautBrideMachine : m_heritedSautBrideMachine);
    if (m_bgFtZLiaison)      m_bgFtZLiaison->setHeritance(!d.zLiaisonLocal);
    if (m_bgFtAvanceLiaison) m_bgFtAvanceLiaison->setHeritance(!d.avanceLiaisonLocal);
    if (m_bgFtOrigine)       m_bgFtOrigine->setHeritance(!d.origineLocal);
    // Fraisage de filet
    if (m_filNorme && m_filChoix && m_filPas) {
        int iN = m_filNorme->currentIndex(), iT = -1;
        if (!Tarauds::trouver(d.filNom, iN, iT)) iT = -1;
        m_filNorme->setCurrentIndex(qMax(0, iN));
        Tarauds::remplirCombo(m_filChoix, qMax(0, iN));
        m_filChoix->setCurrentIndex(iT >= 0 ? iT : m_filChoix->count() - 1);
        m_filPas->setText(QString::number(d.filPas, 'g', 10));
        m_filGauche->setChecked(d.filGauche);
        m_filNb->setText(QString::number(d.filMode == 1 ? 1 : qMax(1, d.filNbFilets)));
        auto vide0 = [](double v) { return v > 1e-9 ? QString::number(v, 'g', 8) : QString(); };
        m_filAvApp->setText(vide0(d.filAvApproche));
        m_filChProf->setText(QString::number(d.filChProf, 'g', 8));
        m_filChDecal->setText(QString::number(d.filChDecal, 'g', 8));
        m_filChAv->setText(vide0(d.filChAvance));
    }
    m_syncing = false;
    majFiletInfo();
    majAlerteFraisageTrou();
}

FraisageTrouData UnitEditor::saveFraisageTrou() const
{
    FraisageTrouData d = m_fraisageTrouData;

    // Bloquer les signaux pendant la lecture pour éviter les boucles
    const_cast<UnitEditor*>(this)->m_syncing = true;
    struct SyncGuard { bool &b; ~SyncGuard(){ b=false; } }
        sg{const_cast<UnitEditor*>(this)->m_syncing};

    // ── Sommaire commun ───────────────────────────────────────
    d.toolRef     = ui->editSomT->text();
    d.toolByName  = m_toolByName;
    d.spindleVal  = ui->editSomS->text().toDouble();
    d.spindleByVc = (m_modeS == 1);
    d.brocheCW    = ui->radioM03->isChecked();
    d.fonctionM1  = ui->editToolFM1->text();
    d.fonctionM2  = ui->editToolFM2->text();

    // Tableau de points (10 positions) → d.tableauPts, depuis les
    // champs dédiés de la page Position.
    {
        d.tableauPts.resize(kFtPosPts);
        for (int r = 0; r < kFtPosPts; ++r) {
            auto val = [](QLineEdit *le) {
                return (le && !le->text().trimmed().isEmpty()) ? le->text().toDouble() : 0.0;
            };
            d.tableauPts[r].x = val(m_ftPosX[r]);
            d.tableauPts[r].y = val(m_ftPosY[r]);
            d.tableauPts[r].z = val(m_ftPosZ[r]);
        }
        d.posX = d.tableauPts[0].x;
        d.posY = d.tableauPts[0].y;
        d.posZ = d.tableauPts[0].z;
    }

    // Mode de position actif (Point/Ligne/Grille/Cercle/Tableau) —
    // jamais sauvegardé jusqu'ici, donc toujours relu comme 0=Point.
    if (ui->stackPosition)
        d.positionMode = posWidgetToMode(ui->stackPosition->currentWidget());
    if (ui->editSomModelePts) d.fichierPoints = ui->editSomModelePts->text();

    // Ligne / Grille / Cercle — mêmes champs partagés que les autres
    // cycles, jamais lus jusqu'ici pour FraisageTrou.
    if (ui->editLigneP1X) d.ligneP1X = ui->editLigneP1X->text().toDouble();
    if (ui->editLigneP1Y) d.ligneP1Y = ui->editLigneP1Y->text().toDouble();
    if (ui->editLigneP2X) d.ligneP2X = ui->editLigneP2X->text().toDouble();
    if (ui->editLigneP2Y) d.ligneP2Y = ui->editLigneP2Y->text().toDouble();
    if (ui->spinLigneNbPts) d.ligneNbPts = ui->spinLigneNbPts->value();

    if (ui->editGrilleOX)   d.grilleOX   = ui->editGrilleOX->text().toDouble();
    if (ui->editGrilleOY)   d.grilleOY   = ui->editGrilleOY->text().toDouble();
    if (ui->editGrilleOZ)   d.grilleOZ   = ui->editGrilleOZ->text().toDouble();
    if (ui->editGrillePasX) d.grillePasX = ui->editGrillePasX->text().toDouble();
    if (ui->editGrillePasY) d.grillePasY = ui->editGrillePasY->text().toDouble();
    if (ui->spinGrilleNbX)  d.grilleNbX  = ui->spinGrilleNbX->value();
    if (ui->spinGrilleNbY)  d.grilleNbY  = ui->spinGrilleNbY->value();

    if (ui->editCercleCX) d.cercleCX = ui->editCercleCX->text().toDouble();
    if (ui->editCercleCY) d.cercleCY = ui->editCercleCY->text().toDouble();
    if (ui->editCercleZ)  d.cercleZ  = ui->editCercleZ->text().toDouble();
    // Champ affiché en DIAMÈTRE pour FraisageTrou → converti en rayon
    // pour le stockage interne (même convention que les autres cycles).
    if (ui->editCercleRayon) d.cercleRayon = ui->editCercleRayon->text().toDouble() / 2.0;
    if (ui->spinCercleNbPts) d.cercleNbPts = ui->spinCercleNbPts->value();
    if (ui->editCercleAngDep) d.cercleAngDep = ui->editCercleAngDep->text().toDouble();
    if (ui->editCercleAngInc) d.cercleAngInc = ui->editCercleAngInc->text().toDouble();

    // ── Onglet PM Fraisage trou ───────────────────────────────
    if (!m_ftDiamFini) return d;
    d.diametreFini  = m_ftDiamFini->text().toDouble();
    d.diametreAvant = m_ftDiamAvant->text().toDouble();
    d.profondeur    = std::fabs(m_ftProfondeur->text().replace(',', '.').toDouble());
    d.pasHelicoidal = m_ftPasHelic->text().toDouble();
    d.surepLat      = m_ftSurepLat->text().toDouble();
    d.passeFinition = m_ftPasseFin->text().toDouble();
    d.avanceVal     = m_ftAvance ? m_ftAvance->text().toDouble() : 0;
    d.avanceMode    = m_ftRbFmin && m_ftRbFmin->isChecked() ? 0 : 2;
    // Avance de plongée hélicoïdale — désormais son propre champ,
    // indépendant de l'avance de contournage (Fix validation 07/2026).
    d.descenteVal   = m_ftDescente ? m_ftDescente->text().toDouble() : d.avanceVal;
    d.descenteMode  = (m_ftRbFminDesc && m_ftRbFminDesc->isChecked()) ? 0 : 2;
    d.modeFraisage  = m_ftRbOpposition && m_ftRbOpposition->isChecked() ? 1 : 0;
    d.modeFin       = m_ftRbModeEb     && m_ftRbModeEb->isChecked()     ? 1 :
                      m_ftRbModeEbFin  && m_ftRbModeEbFin->isChecked()  ? 2 : 0;
    d.descenteFinDirecte = m_ftRbDescenteDirecte && m_ftRbDescenteDirecte->isChecked();
    d.spindleByVc   = m_ftRbVc  && m_ftRbVc->isChecked();
    d.brocheCW      = !(m_ftRbM4 && m_ftRbM4->isChecked());
    d.avanceLiaison = m_ftAvanceLiaison ? m_ftAvanceLiaison->text().toDouble() : 0;
    d.approche      = m_ftApproche->text().toDouble();
    d.sautBride     = m_ftSautBride->text().toDouble();
    d.zLiaison      = m_ftZLiaison->text().toDouble();
    d.avanceLiaison = m_ftAvanceLiaison->text().toDouble();
    d.origineDefinie= m_ftChkOrigine ? m_ftChkOrigine->isChecked() : false;
    d.origine       = m_ftCbOrigine  ? m_ftCbOrigine->currentIndex() : 0;
    d.approcheLocal      = m_bgFtApproche      ? !m_bgFtApproche->heritance()      : false;
    d.sautBrideLocal     = m_bgFtSautBride     ? !m_bgFtSautBride->heritance()     : false;
    d.sautBrideInc       = m_iFtSB && m_iFtSB->isChecked();
    d.sautBrideMachine   = m_mFtSB && m_mFtSB->isChecked();
    d.zLiaisonLocal      = m_bgFtZLiaison      ? !m_bgFtZLiaison->heritance()      : false;
    d.avanceLiaisonLocal = m_bgFtAvanceLiaison ? !m_bgFtAvanceLiaison->heritance() : false;
    d.origineLocal       = m_bgFtOrigine       ? !m_bgFtOrigine->heritance()       : false;
    if (m_filetMode && m_filPas) {
        auto nb = [](QLineEdit *le) { return le ? le->text().replace(',', '.').toDouble() : 0.0; };
        const int i = m_filChoix->currentIndex();
        d.filNom        = (i >= 0 && m_filChoix->itemData(i).toDouble() > 0)
                          ? m_filChoix->itemData(i, Qt::UserRole + 1).toString() : QString();
        d.filPas        = std::fabs(nb(m_filPas));
        d.filGauche     = m_filGauche->isChecked();
        d.filNbFilets   = qMax(1, int(nb(m_filNb)));
        d.filMode       = d.filNbFilets <= 1 ? 1 : 2;
        d.filAvApproche = qMax(0.0, nb(m_filAvApp));
        d.filChProf     = qMax(0.0, nb(m_filChProf));
        d.filChDecal    = nb(m_filChDecal);
        d.filChAvance   = qMax(0.0, nb(m_filChAv));
    }
    return d;
}


// ── Contournage 3D : contour pris sur le STEP ─────────────────────────
void UnitEditor::majModeStep()
{
    const bool st = !m_cntStep.isEmpty();
    if (m_cntBtnRow)  m_cntBtnRow->setVisible(!st);
    if (m_cntStepRow) m_cntStepRow->setVisible(st);
    if (!st || !m_cntNomFichier) return;
    const int n = m_cntStep["pts"].toArray().size();
    m_cntNomFichier->setText(n < 2 ? QString::fromUtf8("— contour à choisir sur le STEP —")
        : QString::fromUtf8("STEP %1 — contour %2, %3 points")
              .arg(QFileInfo(m_cntStep["fichier"].toString()).fileName(),
                   m_cntStep["ferme"].toBool(true) ? QString::fromUtf8("fermé") : QString::fromUtf8("ouvert"))
              .arg(n));
    if (ui->editSomModelePts) {
        const bool was = ui->editSomModelePts->blockSignals(true);
        ui->editSomModelePts->setText(n < 2 ? QString::fromUtf8("STEP : à choisir") : QString::fromUtf8("STEP : %1 points").arg(n));
        ui->editSomModelePts->blockSignals(was);
    }
}

void UnitEditor::setStepContour(const QJsonObject &step, double zDepart, double profondeur)
{
    m_cntStep = step;
    m_cntName = QString::fromUtf8("Contour 3D");
    m_cntFilePath.clear();
    if (m_cntZDepart)    m_cntZDepart->setText(QString::number(zDepart));
    if (m_cntProfondeur) m_cntProfondeur->setText(QString::number(profondeur));
    majModeStep();
    emit dataChanged();
}

void UnitEditor::setZContour(double zDepart, double profondeur)
{
    if (m_cntZDepart)    m_cntZDepart->setText(QString::number(zDepart));
    if (m_cntProfondeur) m_cntProfondeur->setText(QString::number(profondeur));
    if (!m_syncing) emit dataChanged();
}

// ═══════════════════════ SURFAÇAGE (cycle 233) ═══════════════════════
//  Même page que la poche rectangulaire : coin de départ (position) +
//  1er et 2e côté SIGNÉS, profondeur, passes, surépaisseurs. En plus :
//  stratégie (5 icônes), limites côté par côté, approche latérale.
namespace {
// Petit dessin du rectangle : coin de départ, sens des côtés, parois
class SchemaSurfacage : public QWidget {
public:
    std::function<void(double &, double &, int &, int &)> lire;
    explicit SchemaSurfacage(QWidget *p = nullptr) : QWidget(p) { setMinimumSize(220, 150); }
protected:
    void paintEvent(QPaintEvent *) override {
        double L = 60, W = 20; int lim = 0, strat = 0;
        if (lire) lire(L, W, lim, strat);
        if (std::fabs(L) < 1e-6) L = 60; if (std::fabs(W) < 1e-6) W = 20;
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor(250, 250, 250));
        const double sx = (width() - 60) / std::fabs(L), sy = (height() - 64) / std::fabs(W);
        const double k = qMin(sx, sy);
        const double w = std::fabs(L) * k, h = std::fabs(W) * k;
        const QRectF r((width() - w) / 2, (height() - 16 - h) / 2, w, h);
        p.setPen(QPen(QColor(90, 90, 90), 1)); p.setBrush(QColor(225, 232, 240)); p.drawRect(r);
        // parois : murs hachurés contre le côté choisi
        for (int i = 0; i < 4; ++i) {
            if (!(lim & (1 << i))) continue;
            const double e = 10;
            QRectF z;
            switch (i) {
            case 0:  z = QRectF(r.left() - e, r.top() - e, e, r.height() + 2 * e); break;
            case 1:  z = QRectF(r.right(), r.top() - e, e, r.height() + 2 * e); break;
            case 2:  z = QRectF(r.left() - e, r.bottom(), r.width() + 2 * e, e); break;
            default: z = QRectF(r.left() - e, r.top() - e, r.width() + 2 * e, e); break;
            }
            p.setPen(QPen(QColor(40, 40, 40), 1)); p.setBrush(QColor(0x4A, 0x4F, 0x55)); p.drawRect(z);
            p.save(); p.setClipRect(z); p.setPen(QPen(QColor(150, 150, 150), 1));
            for (double x = z.left() - z.height(); x < z.right(); x += 5)
                p.drawLine(QPointF(x, z.bottom()), QPointF(x + z.height(), z.top()));
            p.restore();
        }
        // coin de départ (point programmé) et sens des côtés
        const QPointF c(L > 0 ? r.left() : r.right(), W > 0 ? r.bottom() : r.top());
        p.setPen(QPen(QColor(20, 120, 220), 2)); p.setBrush(Qt::NoBrush);
        p.drawEllipse(c, 5, 5);
        p.setPen(QPen(QColor(20, 120, 220), 1.5));
        const QPointF ex = c + QPointF(L > 0 ? 28 : -28, 0), ey = c + QPointF(0, W > 0 ? -28 : 28);
        p.drawLine(c, ex); p.drawLine(c, ey);
        QFont f = p.font(); f.setPointSize(8); p.setFont(f);
        p.drawText(ex + QPointF(L > 0 ? 3 : -38, 4), L > 0 ? TRF("1er +") : TRF("1er −"));
        p.drawText(ey + QPointF(-14, W > 0 ? -3 : 12), W > 0 ? TRF("2e +") : TRF("2e −"));
        p.setPen(QColor(80, 80, 80));
        p.drawText(QRectF(0, height() - 16, width(), 16), Qt::AlignCenter,
                   TRF("hachuré = paroi   ●  = point programmé"));
    }
};

// Icône d'une stratégie (lignes rouges, comme les dessins du 233)
QIcon iconeStrategie(int s)
{
    QPixmap pm(64, 44); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
    const QRectF r(12, 6, 40, 32);
    p.setPen(QPen(QColor(110, 110, 110), 1)); p.setBrush(QColor(240, 236, 228)); p.drawRect(r);
    QPen pr(QColor(210, 30, 30), 1.6); QPen pd(QColor(210, 30, 30), 1.2, Qt::DashLine);
    const double y[3] = {10, 22, 34};
    auto fleche = [&](QPointF a, QPointF b) {
        p.setPen(pr); p.drawLine(a, b);
        const QPointF d = (b - a) / std::hypot(b.x() - a.x(), b.y() - a.y());
        const QPointF m = (a + b) / 2, n(-d.y(), d.x());
        QPolygonF t; t << m + d * 4 << m - d * 3 + n * 3 << m - d * 3 - n * 3;
        p.setBrush(QColor(210, 30, 30)); p.drawPolygon(t); p.setBrush(Qt::NoBrush);
    };
    switch (s) {
    case 0:   // aller-retour, retour dehors
        fleche(QPointF(4, y[2]), QPointF(60, y[2])); p.drawLine(QPointF(60, y[2]), QPointF(60, y[1]));
        fleche(QPointF(60, y[1]), QPointF(4, y[1]));  p.drawLine(QPointF(4, y[1]), QPointF(4, y[0]));
        fleche(QPointF(4, y[0]), QPointF(60, y[0])); break;
    case 1:   // aller-retour, en bord
        fleche(QPointF(4, y[2]), QPointF(52, y[2])); p.drawLine(QPointF(52, y[2]), QPointF(52, y[1]));
        fleche(QPointF(52, y[1]), QPointF(12, y[1])); p.drawLine(QPointF(12, y[1]), QPointF(12, y[0]));
        fleche(QPointF(12, y[0]), QPointF(60, y[0])); break;
    case 2:   // un sens, retour dehors
        for (int i = 2; i >= 0; --i) fleche(QPointF(4, y[i]), QPointF(60, y[i]));
        p.setPen(pd); p.drawLine(QPointF(60, y[2]), QPointF(4, y[1])); p.drawLine(QPointF(60, y[1]), QPointF(4, y[0])); break;
    case 3:   // un sens, retour en bord
        for (int i = 2; i >= 0; --i) fleche(QPointF(4, y[i]), QPointF(52, y[i]));   // descente hors matière, fin au bord
        p.setPen(pd); p.drawLine(QPointF(52, y[2]), QPointF(4, y[1])); p.drawLine(QPointF(52, y[1]), QPointF(4, y[0])); break;
    default:  // escargot
        p.setPen(pr);
        p.drawLine(QPointF(4, 38), QPointF(16, 38)); p.drawLine(QPointF(16, 38), QPointF(16, 10));
        p.drawLine(QPointF(16, 10), QPointF(48, 10)); p.drawLine(QPointF(48, 10), QPointF(48, 32));
        p.drawLine(QPointF(48, 32), QPointF(24, 32)); p.drawLine(QPointF(24, 32), QPointF(24, 18));
        fleche(QPointF(24, 18), QPointF(40, 18)); break;
    }
    return QIcon(pm);
}
} // namespace

// Icône d'une paroi (limite) : vue de dessus, mur hachuré sur le côté choisi
QIcon iconeParoi(int cote)
{
    QPixmap pm(64, 44); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
    const QRectF r(16, 10, 32, 24);
    p.setPen(QPen(QColor(110, 110, 110), 1)); p.setBrush(QColor(225, 232, 240)); p.drawRect(r);
    const double e = 8;
    QRectF z;
    switch (cote) {
    case 0:  z = QRectF(r.left() - e, r.top() - 4, e, r.height() + 8); break;   // X−
    case 1:  z = QRectF(r.right(), r.top() - 4, e, r.height() + 8); break;      // X+
    case 2:  z = QRectF(r.left() - 4, r.bottom(), r.width() + 8, e); break;     // Y−
    default: z = QRectF(r.left() - 4, r.top() - e, r.width() + 8, e); break;    // Y+
    }
    p.setPen(QPen(QColor(40, 40, 40), 1)); p.setBrush(QColor(0x4A, 0x4F, 0x55)); p.drawRect(z);
    p.save(); p.setClipRect(z); p.setPen(QPen(QColor(150, 150, 150), 1));
    for (double x = z.left() - z.height(); x < z.right(); x += 4)
        p.drawLine(QPointF(x, z.bottom()), QPointF(x + z.height(), z.top()));
    p.restore();
    return QIcon(pm);
}

void UnitEditor::construireSurfacage()
{
    if (m_surfBox || !ui->layoutPMpoche) return;
    m_surfBox = new QWidget;
    auto *v = new QVBoxLayout(m_surfBox);
    v->setContentsMargins(0, 6, 0, 0);
    auto *titre = new QLabel(QString::fromUtf8("SURFAÇAGE"));
    titre->setStyleSheet("font-weight:bold;color:#404040;letter-spacing:2px;");
    v->addWidget(titre);

    // stratégie
    v->addWidget(new QLabel(QString::fromUtf8("Stratégie")));
    auto *hs = new QHBoxLayout; hs->setSpacing(4);
    m_surfStrat = new QButtonGroup(this);
    static const char *bulles[] = {"Aller-retour, changement de ligne à l'extérieur",
                                   "Aller-retour, changement de ligne en bord de surface",
                                   "Un seul sens, retour en rapide à l'extérieur",
                                   "Un seul sens, fin de ligne en bord, redescente toujours hors matière",
                                   "Escargot de l'extérieur vers le centre"};
    for (int i = 0; i < 5; ++i) {
        if (i == 3) continue;     // mode 3 (un sens, fin en bord) supprimé : identique au mode 2
        auto *b = new QToolButton;
        b->setCheckable(true);
        b->setIcon(iconeStrategie(i)); b->setIconSize(QSize(64, 44));
        b->setToolTip(QString::fromUtf8(bulles[i]));
        b->setStyleSheet("QToolButton{border:1px solid #b0b0b0;border-radius:3px;background:white;}"
                         "QToolButton:checked{border:2px solid #2a7ad5;background:#dceaff;}");
        m_surfStrat->addButton(b, i);
        hs->addWidget(b);
    }
    hs->addStretch();
    v->addLayout(hs);
    m_surfStrat->button(0)->setChecked(true);

    // limites
    v->addWidget(new QLabel(QString::fromUtf8("Parois (limites) — un côté au moins reste libre")));
    auto *hl = new QHBoxLayout; hl->setSpacing(4);
    static const char *noms[] = {"X−", "X+", "Y−", "Y+"};
    for (int i = 0; i < 4; ++i) {
        m_surfLim[i] = new QToolButton;
        m_surfLim[i]->setCheckable(true);
        m_surfLim[i]->setText(QString::fromUtf8(noms[i]));
        m_surfLim[i]->setIcon(iconeParoi(i));
        m_surfLim[i]->setIconSize(QSize(64, 44));
        m_surfLim[i]->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        m_surfLim[i]->setMinimumSize(72, 66);
        m_surfLim[i]->setStyleSheet("QToolButton{border:1px solid #b0b0b0;border-radius:3px;background:white;font-weight:bold;}"
                                    "QToolButton:checked{border:2px solid #c82828;background:#ffd9d9;color:#a00000;}");
        hl->addWidget(m_surfLim[i]);
    }
    hl->addStretch();
    v->addLayout(hl);


    auto *sch = new SchemaSurfacage;
    sch->lire = [this](double &L, double &W, int &lim, int &st) {
        L = ui->editPMLongueur->text().replace(',', '.').toDouble();
        W = ui->editPMLargeur->text().replace(',', '.').toDouble();
        lim = 0;
        for (int i = 0; i < 4; ++i) if (m_surfLim[i] && m_surfLim[i]->isChecked()) lim |= (1 << i);
        st = m_surfStrat ? qMax(0, m_surfStrat->checkedId()) : 0;
    };
    m_surfSchema = sch;
    v->addWidget(sch);

    auto *f = new QFormLayout;
    m_surfAppLat = new QLineEdit("2");
    f->addRow(QString::fromUtf8("Approche latérale (côté libre)"), m_surfAppLat);
    v->addLayout(f);

    auto chg = [this]{ if (m_surfSchema) m_surfSchema->update(); if (!m_syncing) emit dataChanged(); };
    connect(m_surfStrat, &QButtonGroup::idClicked, this, [this, chg](int id){
        emit helpRequested(QString("surf_strat_%1").arg(id)); chg(); });
    // aide animée au survol
    {
        struct Survol : QObject {
            UnitEditor *ed; QString k;
            Survol(UnitEditor *e, const QString &key, QObject *p) : QObject(p), ed(e), k(key) {}
            bool eventFilter(QObject*, QEvent *ev) override {
                if (ev->type() == QEvent::Enter || ev->type() == QEvent::FocusIn) emit ed->helpRequested(k);
                return false;
            }
        };
        for (int i = 0; i < 5; ++i)
            if (auto *b = m_surfStrat->button(i))
                b->installEventFilter(new Survol(this, QString("surf_strat_%1").arg(i), b));
        for (int i = 0; i < 4; ++i)
            m_surfLim[i]->installEventFilter(new Survol(this, "surf_limites", m_surfLim[i]));
        m_surfAppLat->installEventFilter(new Survol(this, "surf_app_lat", m_surfAppLat));
    }
    for (int i = 0; i < 4; ++i)
        connect(m_surfLim[i], &QToolButton::toggled, this, [this, i, chg](bool on){
            if (on) {                                     // 4 parois : refusé (on entre par un côté libre)
                int n = 0; for (int k = 0; k < 4; ++k) if (m_surfLim[k]->isChecked()) ++n;
                if (n > 3) { const bool w = m_surfLim[i]->blockSignals(true); m_surfLim[i]->setChecked(false); m_surfLim[i]->blockSignals(w); return; }
            }
            chg();
        });
    connect(m_surfAppLat, &QLineEdit::textChanged, this, [chg](const QString &){ chg(); });
    connect(ui->editPMLongueur, &QLineEdit::textChanged, this, [this](const QString &){ if (m_surfSchema) m_surfSchema->update(); });
    connect(ui->editPMLargeur,  &QLineEdit::textChanged, this, [this](const QString &){ if (m_surfSchema) m_surfSchema->update(); });

    ui->layoutPMpoche->insertWidget(1, m_surfBox);
    m_surfBox->setVisible(false);
}

// ═══════════════════════════════════════════════════════════════
//  RAINURE
// ═══════════════════════════════════════════════════════════════
namespace {
// Dessin d'une rainure vue de dessus dans r (axe horizontal).
//  mode 0 fermée, 1 ouverte (côté cote : 0 gauche, 1 droite), 2 ouverte des deux côtés
void dessinRainure(QPainter &p, const QRectF &r, int mode, int cote, int ref, bool cotes)
{
    p.setRenderHint(QPainter::Antialiasing);
    const QColor matiere(0xB8, 0xBE, 0xC6), vide(0xF4, 0xF6, 0xF8), bord(0x40, 0x40, 0x40);
    const double h = r.height(), b = h * 0.5 * 0.62;           // demi-largeur rainure
    const double yc = r.center().y();
    const double marge = qMin(h * 0.45, r.width() * 0.12);
    // extrémités de la rainure ; un bout ouvert est au bord de la pièce
    const double xa = r.left() + marge, xb = r.right() - marge;
    const bool ouvG = (mode == 2) || (mode == 1 && cote == 0);
    const bool ouvD = (mode == 2) || (mode == 1 && cote == 1);
    QRectF piece(ouvG ? xa : r.left(), r.top(), (ouvD ? xb : r.right()) - (ouvG ? xa : r.left()), r.height());
    p.setPen(QPen(bord, 1)); p.setBrush(matiere); p.drawRect(piece);
    p.save(); p.setClipRect(piece); p.setPen(QPen(QColor(0x90, 0x96, 0x9E), 1));
    for (double x = piece.left() - h; x < piece.right(); x += 6) p.drawLine(QPointF(x, piece.bottom()), QPointF(x + h, piece.top()));
    p.restore();
    // la rainure (prolongée hors de la pièce du côté ouvert)
    const double ga = ouvG ? r.left() : xa, gb = ouvD ? r.right() : xb;
    QPainterPath sl;
    sl.moveTo(ouvG ? ga : ga + b, yc - b);
    sl.lineTo(ouvD ? gb : gb - b, yc - b);
    if (!ouvD) sl.arcTo(QRectF(gb - 2 * b, yc - b, 2 * b, 2 * b), 90, -180); else sl.lineTo(gb, yc + b);
    sl.lineTo(ouvG ? ga : ga + b, yc + b);
    if (!ouvG) sl.arcTo(QRectF(ga, yc - b, 2 * b, 2 * b), 270, -180); else sl.lineTo(ga, yc - b);
    sl.closeSubpath();
    p.setPen(QPen(bord, 1.2)); p.setBrush(vide); p.drawPath(sl);
    if (ouvG || ouvD) {                                        // bords de pièce sur la rainure ouverte
        p.setPen(QPen(bord, 1.2));
        if (ouvG) { p.drawLine(QPointF(xa, r.top()), QPointF(xa, yc - b)); p.drawLine(QPointF(xa, yc + b), QPointF(xa, r.bottom())); }
        if (ouvD) { p.drawLine(QPointF(xb, r.top()), QPointF(xb, yc - b)); p.drawLine(QPointF(xb, yc + b), QPointF(xb, r.bottom())); }
    }
    // axe
    p.setPen(QPen(QColor(0x80, 0x80, 0x80), 0.8, Qt::DashDotLine));
    p.drawLine(QPointF(r.left(), yc), QPointF(r.right(), yc));
    // points de référence
    const double xr[5] = {xa, xa + b, (xa + xb) / 2, xb - b, xb};
    if (ref >= 1 && ref <= 5) {
        p.setPen(QPen(QColor(0xC8, 0x28, 0x28), 1.5)); p.setBrush(QColor(0xC8, 0x28, 0x28));
        p.drawEllipse(QPointF(xr[ref - 1], yc), 3.2, 3.2);
    }
    if (cotes) {
        QFont f = p.font(); f.setPointSizeF(8); f.setBold(true); p.setFont(f);
        for (int i = 0; i < 5; ++i) {
            if (i + 1 != ref) {
                p.setPen(QPen(QColor(0x2A, 0x7A, 0xD5), 1)); p.setBrush(Qt::white);
                p.drawEllipse(QPointF(xr[i], yc), 2.6, 2.6);
            }
            p.setPen(QColor(0x2A, 0x7A, 0xD5));
            p.drawText(QRectF(xr[i] - 8, yc + b + 3, 16, 13), Qt::AlignCenter, QString::number(i + 1));
        }
    }
}

QIcon iconeRainure(int mode, int cote, int ref)
{
    QPixmap pm(72, 40); pm.fill(Qt::transparent);
    QPainter p(&pm);
    dessinRainure(p, QRectF(3, 6, 66, 28), mode, cote, ref, false);
    return QIcon(pm);
}

class SchemaRainure : public QWidget {
public:
    std::function<void(int &, int &, int &)> lire;
    explicit SchemaRainure(QWidget *p = nullptr) : QWidget(p) { setMinimumSize(220, 110); }
protected:
    void paintEvent(QPaintEvent *) override {
        int mode = 0, cote = 1, ref = 3;
        if (lire) lire(mode, cote, ref);
        QPainter p(this);
        p.fillRect(rect(), Qt::white);
        const QRectF r(16, 8, width() - 32, qMin(70.0, height() - 40.0));
        dessinRainure(p, r, mode, cote, ref, true);
        QFont f = p.font(); f.setPointSizeF(7.5); p.setFont(f);
        p.setPen(QColor(0x50, 0x50, 0x50));
        p.drawText(QRectF(0, height() - 14, width(), 12), Qt::AlignCenter,
                   TRF("●  point de référence  —  gris = matière"));
    }
};
} // namespace

void UnitEditor::construireRainure()
{
    if (m_rainBox) return;
    m_rainBox = new QWidget;
    auto *v = new QVBoxLayout(m_rainBox);
    v->setContentsMargins(0, 6, 0, 0);
    auto *titre = new QLabel(QString::fromUtf8("RAINURE"));
    titre->setStyleSheet("font-weight:bold;color:#404040;letter-spacing:2px;");
    v->addWidget(titre);
    const QString style = "QToolButton{border:1px solid #b0b0b0;border-radius:3px;background:white;}"
                          "QToolButton:checked{border:2px solid #2a7ad5;background:#dceaff;}";

    // type
    v->addWidget(new QLabel(QString::fromUtf8("Type de rainure")));
    auto *hm = new QHBoxLayout; hm->setSpacing(4);
    m_rainMode = new QButtonGroup(this);
    static const char *nomsMode[] = {"Fermée", "Ouverte 1 côté", "Ouverte 2 côtés"};
    for (int i = 0; i < 3; ++i) {
        auto *b = new QToolButton;
        b->setCheckable(true);
        b->setIcon(iconeRainure(i, 1, -1)); b->setIconSize(QSize(72, 40));
        b->setText(QString::fromUtf8(nomsMode[i]));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setMinimumSize(96, 66);
        b->setStyleSheet(style);
        m_rainMode->addButton(b, i);
        hm->addWidget(b);
    }
    hm->addStretch();
    v->addLayout(hm);

    // côté ouvert
    m_rainCoteRow = new QWidget;
    auto *hc = new QHBoxLayout(m_rainCoteRow); hc->setContentsMargins(0, 0, 0, 0); hc->setSpacing(4);
    hc->addWidget(new QLabel(QString::fromUtf8("Côté ouvert")));
    m_rainCote = new QButtonGroup(this);
    static const char *nomsCote[] = {"Gauche", "Droite"};
    for (int i = 0; i < 2; ++i) {
        auto *b = new QToolButton;
        b->setCheckable(true);
        b->setIcon(iconeRainure(1, i, -1)); b->setIconSize(QSize(72, 40));
        b->setText(QString::fromUtf8(nomsCote[i]));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setMinimumSize(96, 66);
        b->setStyleSheet(style);
        m_rainCote->addButton(b, i);
        hc->addWidget(b);
    }
    hc->addStretch();
    v->addWidget(m_rainCoteRow);

    // point de référence
    v->addWidget(new QLabel(QString::fromUtf8("Point de référence (sur l'axe)")));
    auto *hr = new QHBoxLayout; hr->setSpacing(4);
    m_rainRef = new QButtonGroup(this);
    static const char *bullesRef[] = {"Extrémité gauche", "Centre de l'arrondi gauche", "Centre de la rainure",
                                      "Centre de l'arrondi droit", "Extrémité droite"};
    for (int i = 1; i <= 5; ++i) {
        auto *b = new QToolButton;
        b->setCheckable(true);
        b->setIconSize(QSize(72, 40));
        b->setText(QString::number(i));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setToolTip(QString::fromUtf8(bullesRef[i - 1]));
        b->setMinimumSize(80, 70);
        b->setStyleSheet(style);
        m_rainRef->addButton(b, i);
        hr->addWidget(b);
    }
    hr->addStretch();
    v->addLayout(hr);

    auto *sch = new SchemaRainure;
    sch->lire = [this](int &mo, int &co, int &re) {
        mo = m_rainMode ? qMax(0, m_rainMode->checkedId()) : 0;
        co = m_rainCote ? qMax(0, m_rainCote->checkedId()) : 1;
        re = m_rainRef ? qMax(1, m_rainRef->checkedId()) : 3;
    };
    m_rainSchema = sch;
    v->addWidget(sch);

    m_rainAppRow = new QWidget;
    auto *f = new QFormLayout(m_rainAppRow); f->setContentsMargins(0, 0, 0, 0);
    m_rainAppLat = new QLineEdit("2");
    f->addRow(QString::fromUtf8("Approche latérale (côté ouvert)"), m_rainAppLat);
    v->addWidget(m_rainAppRow);

    m_rainMode->button(0)->setChecked(true);
    m_rainCote->button(1)->setChecked(true);
    m_rainRef->button(3)->setChecked(true);

    auto chg = [this]{ majRainure(); if (!m_syncing) emit dataChanged(); };
    connect(m_rainMode, &QButtonGroup::idClicked, this, [this, chg](int id){
        emit helpRequested(QString("rain_mode_%1").arg(id)); chg(); });
    connect(m_rainCote, &QButtonGroup::idClicked, this, [this, chg](int){
        emit helpRequested("rain_mode_1"); chg(); });
    connect(m_rainRef, &QButtonGroup::idClicked, this, [this, chg](int){
        emit helpRequested("rain_ref"); chg(); });
    connect(m_rainAppLat, &QLineEdit::textChanged, this, [chg](const QString &){ chg(); });
    {
        struct Survol : QObject {
            UnitEditor *ed; QString k;
            Survol(UnitEditor *e, const QString &key, QObject *p) : QObject(p), ed(e), k(key) {}
            bool eventFilter(QObject*, QEvent *ev) override {
                if (ev->type() == QEvent::Enter || ev->type() == QEvent::FocusIn) emit ed->helpRequested(k);
                return false;
            }
        };
        for (int i = 0; i < 3; ++i)
            m_rainMode->button(i)->installEventFilter(new Survol(this, QString("rain_mode_%1").arg(i), m_rainMode->button(i)));
        for (int i = 0; i < 2; ++i)
            m_rainCote->button(i)->installEventFilter(new Survol(this, "rain_mode_1", m_rainCote->button(i)));
        for (int i = 1; i <= 5; ++i)
            m_rainRef->button(i)->installEventFilter(new Survol(this, "rain_ref", m_rainRef->button(i)));
        m_rainAppLat->installEventFilter(new Survol(this, "rain_app_lat", m_rainAppLat));
    }
    ui->layoutPMpoche->insertWidget(1, m_rainBox);
    m_rainBox->setVisible(false);
    majRainure();
}

// Icônes des points de référence et visibilité selon le type
void UnitEditor::majRainure()
{
    if (!m_rainBox) return;
    const int mo = qMax(0, m_rainMode->checkedId());
    const int co = qMax(0, m_rainCote->checkedId());
    for (int i = 1; i <= 5; ++i)
        if (auto *b = m_rainRef->button(i)) b->setIcon(iconeRainure(mo, co, i));
    m_rainCoteRow->setVisible(mo == 1);
    m_rainAppRow->setVisible(mo != 0);
    if (m_rainSchema) m_rainSchema->update();
    prevoirMajSommaire();
}

void UnitEditor::setRainureMode(bool on)
{
    if (on) construireRainure();
    m_rainModeOn = on;
    prevoirMajSommaire();
    if (m_rainBox) m_rainBox->setVisible(on);
    if (!on) {
        // la page poche reprend ses champs (le surfaçage a déjà remis ses libellés)
        for (QWidget *w : {static_cast<QWidget*>(ui->lblPMRayon), static_cast<QWidget*>(ui->editPMRayon),
                           static_cast<QWidget*>(ui->lblSomRayon), static_cast<QWidget*>(ui->editSomRayon)})
            if (w) w->setVisible(true);
        return;
    }
    if (ui->lblPMLongueur)  ui->lblPMLongueur->setText(QString::fromUtf8("Longueur (bout à bout)"));
    if (ui->lblPMLargeur)   ui->lblPMLargeur->setText(QString::fromUtf8("Largeur de rainure"));
    if (ui->lblSomLongueur) ui->lblSomLongueur->setText(QString::fromUtf8("Longueur"));
    if (ui->lblSomLargeur)  ui->lblSomLargeur->setText(QString::fromUtf8("Largeur"));
    // rayon des bouts = largeur / 2 ; la position est choisie par les 5 points
    for (QWidget *w : {static_cast<QWidget*>(ui->lblPMRayon), static_cast<QWidget*>(ui->editPMRayon),
                       static_cast<QWidget*>(ui->lblSomRayon), static_cast<QWidget*>(ui->editSomRayon),
                       static_cast<QWidget*>(ui->lblPMRayonES), static_cast<QWidget*>(ui->editPMRayonES),
                       static_cast<QWidget*>(ui->lblPMPositionPoche), static_cast<QWidget*>(ui->widgetPositionPoche)})
        if (w) w->setVisible(false);
    for (QWidget *w : {static_cast<QWidget*>(ui->lblPMAngulaire), static_cast<QWidget*>(ui->editPMAngulaire)})
        if (w) w->setVisible(true);
    for (int i = 0; i < ui->tabWidget->count(); ++i)
        if (ui->tabWidget->widget(i) == ui->tabPMpoche)
            ui->tabWidget->setTabText(i, QString::fromUtf8("PM rainure"));
}

// ═══════════════════════════════════════════════════════════════
//  RAINURE CIRCULAIRE (cycle 254)
// ═══════════════════════════════════════════════════════════════
namespace {
// Rainure en arc vue de dessus dans r ; ref = point mis en évidence (0..3), -1 aucun
void dessinRainureCirc(QPainter &p, const QRectF &r, double ouvDeg, int ref, bool cotes)
{
    p.setRenderHint(QPainter::Antialiasing);
    const QColor matiere(0xB8, 0xBE, 0xC6), vide(0xF4, 0xF6, 0xF8), bord(0x40, 0x40, 0x40);
    const double ouv = qBound(10.0, std::fabs(ouvDeg), 300.0);
    const double rp = qMin(r.width(), r.height()) * 0.36, b = rp * 0.22;
    const QPointF c = r.center() + QPointF(0, r.height() * 0.06);
    const double a0 = 90 - ouv / 2, a1 = 90 + ouv / 2;
    auto pt = [&](double rr, double a) { const double t = qDegreesToRadians(a); return QPointF(c.x() + rr * std::cos(t), c.y() - rr * std::sin(t)); };
    p.setPen(QPen(bord, 1)); p.setBrush(matiere); p.drawRect(r);
    QPainterPath s;
    const double ro = rp + b, ri = rp - b;
    s.moveTo(pt(ro, a0));
    s.arcTo(QRectF(c.x() - ro, c.y() - ro, 2 * ro, 2 * ro), a0, a1 - a0);
    const QPointF e1 = pt(rp, a1), e0 = pt(rp, a0);
    s.arcTo(QRectF(e1.x() - b, e1.y() - b, 2 * b, 2 * b), a1, 180);
    s.arcTo(QRectF(c.x() - ri, c.y() - ri, 2 * ri, 2 * ri), a1, -(a1 - a0));
    s.arcTo(QRectF(e0.x() - b, e0.y() - b, 2 * b, 2 * b), a0 + 180, 180);
    s.closeSubpath();
    p.setPen(QPen(bord, 1.2)); p.setBrush(vide); p.drawPath(s);
    p.setPen(QPen(QColor(0x80, 0x80, 0x80), 0.8, Qt::DashDotLine)); p.setBrush(Qt::NoBrush);
    p.drawArc(QRectF(c.x() - rp, c.y() - rp, 2 * rp, 2 * rp), int((a0 - 12) * 16), int((a1 - a0 + 24) * 16));
    p.drawLine(c + QPointF(-4, 0), c + QPointF(4, 0)); p.drawLine(c + QPointF(0, -4), c + QPointF(0, 4));
    const QPointF pts[4] = {c, e0, pt(rp, 90), e1};
    if (cotes) {
        QFont f = p.font(); f.setPointSizeF(8); f.setBold(true); p.setFont(f);
        for (int i = 0; i < 4; ++i) {
            if (i != ref) { p.setPen(QPen(QColor(0x2A, 0x7A, 0xD5), 1)); p.setBrush(Qt::white); p.drawEllipse(pts[i], 2.6, 2.6); }
            p.setPen(QColor(0x2A, 0x7A, 0xD5));
            const QPointF off = (i == 0) ? QPointF(0, 11) : QPointF(0, -b - 8);
            p.drawText(QRectF(pts[i].x() - 8 + off.x(), pts[i].y() - 6 + off.y(), 16, 12), Qt::AlignCenter, QString::number(i));
        }
    }
    if (ref >= 0 && ref <= 3) {
        p.setPen(QPen(QColor(0xC8, 0x28, 0x28), 1.5)); p.setBrush(QColor(0xC8, 0x28, 0x28));
        p.drawEllipse(pts[ref], 3.2, 3.2);
    }
}

QIcon iconeRainureCirc(int ref)
{
    QPixmap pm(56, 44); pm.fill(Qt::transparent);
    QPainter p(&pm);
    dessinRainureCirc(p, QRectF(2, 2, 52, 40), 120, ref, false);
    return QIcon(pm);
}

class SchemaRainureCirc : public QWidget {
public:
    std::function<void(double &, int &)> lire;
    explicit SchemaRainureCirc(QWidget *p = nullptr) : QWidget(p) { setMinimumSize(220, 130); }
protected:
    void paintEvent(QPaintEvent *) override {
        double ouv = 90; int ref = 0;
        if (lire) lire(ouv, ref);
        QPainter p(this);
        p.fillRect(rect(), Qt::white);
        const double h = qMin(110.0, height() - 22.0);
        dessinRainureCirc(p, QRectF((width() - h * 1.6) / 2, 4, h * 1.6, h), ouv, ref, true);
        QFont f = p.font(); f.setPointSizeF(7.5); p.setFont(f);
        p.setPen(QColor(0x50, 0x50, 0x50));
        p.drawText(QRectF(0, height() - 14, width(), 12), Qt::AlignCenter,
                   TRF("●  point de référence  —  gris = matière"));
    }
};
} // namespace

void UnitEditor::construireRainureCirc()
{
    if (m_rcBox) return;
    m_rcBox = new QWidget;
    auto *v = new QVBoxLayout(m_rcBox);
    v->setContentsMargins(0, 6, 0, 0);
    auto *titre = new QLabel(TRF("RAINURE CIRCULAIRE"));
    titre->setStyleSheet("font-weight:bold;color:#404040;letter-spacing:2px;");
    v->addWidget(titre);
    const QString style = "QToolButton{border:1px solid #b0b0b0;border-radius:3px;background:white;}"
                          "QToolButton:checked{border:2px solid #2a7ad5;background:#dceaff;}";
    v->addWidget(new QLabel(TRF("Point de référence (position X / Y)")));
    auto *hr = new QHBoxLayout; hr->setSpacing(4);
    m_rcRef = new QButtonGroup(this);
    static const char *bulles[] = {"Centre du cercle", "Centre de l'arrondi de départ",
                                   "Milieu de la rainure", "Centre de l'arrondi de fin"};
    for (int i = 0; i <= 3; ++i) {
        auto *b = new QToolButton;
        b->setCheckable(true);
        b->setIcon(iconeRainureCirc(i)); b->setIconSize(QSize(56, 44));
        b->setText(QString::number(i));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setToolTip(trf(QString::fromUtf8(bulles[i])));
        b->setMinimumSize(72, 70);
        b->setStyleSheet(style);
        m_rcRef->addButton(b, i);
        hr->addWidget(b);
    }
    hr->addStretch();
    v->addLayout(hr);

    auto *sch = new SchemaRainureCirc;
    sch->lire = [this](double &ouv, int &ref) {
        ouv = m_rcOuv ? m_rcOuv->text().replace(',', '.').toDouble() : 90.0;
        ref = m_rcRef ? qMax(0, m_rcRef->checkedId()) : 0;
    };
    m_rcSchema = sch;
    v->addWidget(sch);

    auto *f = new QFormLayout; f->setContentsMargins(0, 0, 0, 0);
    m_rcOuv = new QLineEdit("90");
    m_rcInc = new QLineEdit("0");
    m_rcNb  = new QLineEdit("1");
    m_rcOuv->setPlaceholderText(TRF("+ sens trigo, − sens horaire"));
    f->addRow(TRF("Angle d'ouverture (°)"), m_rcOuv);
    f->addRow(TRF("Incrément angulaire (°)"), m_rcInc);
    f->addRow(TRF("Nombre d'usinages"), m_rcNb);
    v->addLayout(f);
    m_rcRef->button(0)->setChecked(true);

    auto chg = [this]{ if (m_rcSchema) m_rcSchema->update(); prevoirMajSommaire(); if (!m_syncing) emit dataChanged(); };
    connect(m_rcRef, &QButtonGroup::idClicked, this, [this, chg](int){ emit helpRequested("rc_ref"); chg(); });
    for (QLineEdit *le : {m_rcOuv, m_rcInc, m_rcNb})
        connect(le, &QLineEdit::textChanged, this, [chg](const QString &){ chg(); });
    {
        struct Survol : QObject {
            UnitEditor *ed; QString k;
            Survol(UnitEditor *e, const QString &key, QObject *p) : QObject(p), ed(e), k(key) {}
            bool eventFilter(QObject*, QEvent *ev) override {
                if (ev->type() == QEvent::Enter || ev->type() == QEvent::FocusIn) emit ed->helpRequested(k);
                return false;
            }
        };
        for (int i = 0; i <= 3; ++i)
            m_rcRef->button(i)->installEventFilter(new Survol(this, "rc_ref", m_rcRef->button(i)));
        m_rcOuv->installEventFilter(new Survol(this, "rc_angles", m_rcOuv));
        m_rcInc->installEventFilter(new Survol(this, "rc_repet", m_rcInc));
        m_rcNb->installEventFilter(new Survol(this, "rc_repet", m_rcNb));
    }
    ui->layoutPMpoche->insertWidget(1, m_rcBox);
    m_rcBox->setVisible(false);
}

void UnitEditor::setRainureCircMode(bool on)
{
    if (on) construireRainureCirc();
    const bool etait = m_rcModeOn;
    m_rcModeOn = on;
    prevoirMajSommaire();
    if (m_rcBox) m_rcBox->setVisible(on);
    if (!on) {
        if (etait && ui->lblPMAngulaire) ui->lblPMAngulaire->setText(trf(QString::fromUtf8("Position angulaire (°)")));
        return;
    }
    if (ui->lblPMLongueur)  ui->lblPMLongueur->setText(trf(QString::fromUtf8("Ø cercle primitif")));
    if (ui->lblPMLargeur)   ui->lblPMLargeur->setText(trf(QString::fromUtf8("Largeur de rainure")));
    if (ui->lblSomLongueur) ui->lblSomLongueur->setText(trf(QString::fromUtf8("Ø primitif")));
    if (ui->lblSomLargeur)  ui->lblSomLargeur->setText(trf(QString::fromUtf8("Largeur")));
    if (ui->lblPMAngulaire) ui->lblPMAngulaire->setText(trf(QString::fromUtf8("Angle de départ (°)")));
    for (QWidget *w : {static_cast<QWidget*>(ui->lblPMRayon), static_cast<QWidget*>(ui->editPMRayon),
                       static_cast<QWidget*>(ui->lblSomRayon), static_cast<QWidget*>(ui->editSomRayon),
                       static_cast<QWidget*>(ui->lblPMRayonES), static_cast<QWidget*>(ui->editPMRayonES),
                       static_cast<QWidget*>(ui->lblPMPositionPoche), static_cast<QWidget*>(ui->widgetPositionPoche)})
        if (w) w->setVisible(false);
    for (QWidget *w : {static_cast<QWidget*>(ui->lblPMAngulaire), static_cast<QWidget*>(ui->editPMAngulaire)})
        if (w) w->setVisible(true);
    for (int i = 0; i < ui->tabWidget->count(); ++i)
        if (ui->tabWidget->widget(i) == ui->tabPMpoche)
            ui->tabWidget->setTabText(i, trf(QString::fromUtf8("PM rainure circ.")));
    Unites::adapterTextes(m_rcBox);
}

void UnitEditor::setSurfacageMode(bool on)
{
    if (on) construireSurfacage();
    m_surfMode = on;
    prevoirMajSommaire();
    if (m_surfBox) m_surfBox->setVisible(on);
    // la page poche rect sert de base : libellés du 233, champs inutiles cachés
    if (ui->lblPMLongueur) ui->lblPMLongueur->setText(on ? QString::fromUtf8("1er côté (± X)") : QString::fromUtf8("Longueur de poche"));
    if (ui->lblPMLargeur)  ui->lblPMLargeur->setText(on ? QString::fromUtf8("2e côté (± Y)") : QString::fromUtf8("Largeur de poche"));
    if (ui->lblPMRayon)    ui->lblPMRayon->setText(on ? QString::fromUtf8("Rayon d'angle (parois)") : QString::fromUtf8("Rayon angle"));
    if (ui->lblSomLongueur) ui->lblSomLongueur->setText(on ? QString::fromUtf8("1er côté ±") : QString::fromUtf8("Longueur"));
    if (ui->lblSomLargeur)  ui->lblSomLargeur->setText(on ? QString::fromUtf8("2e côté ±") : QString::fromUtf8("Largeur"));
    for (QWidget *w : {static_cast<QWidget*>(ui->lblPMAngulaire), static_cast<QWidget*>(ui->editPMAngulaire),
                       static_cast<QWidget*>(ui->lblPMRayonES), static_cast<QWidget*>(ui->editPMRayonES),
                       static_cast<QWidget*>(ui->lblPMPositionPoche), static_cast<QWidget*>(ui->widgetPositionPoche)})
        if (w) w->setVisible(!on && m_blockMode != PocheCirc);   // poche ronde : centre seulement
    for (int i = 0; i < ui->tabWidget->count(); ++i)
        if (ui->tabWidget->widget(i) == ui->tabPMpoche)
            ui->tabWidget->setTabText(i, on ? QString::fromUtf8("PM surfaçage") : QString::fromUtf8("PM poche"));
}

// ═══════════════════════════════════════════════════════════════
//  TENON RECTANGULAIRE (cycle 256, 24/12/2026)
//  Même page que la poche rectangulaire : longueur / largeur / rayon
//  d'angle / point de référence / angle = le tenon fini. En plus : les
//  cotes du brut (centré sur le tenon) et l'approche latérale.
// ═══════════════════════════════════════════════════════════════
namespace {
class SchemaTenon : public QWidget {
public:
    std::function<void(double &, double &, double &, double &, double &)> lire;
    std::function<int()> typeAngle;                    // 0 rayon, 1 chanfrein
    std::function<int()> approche;                     // pavé 1..9 (sauf 5)
    explicit SchemaTenon(QWidget *p = nullptr) : QWidget(p) { setMinimumSize(260, 200); }
protected:
    void paintEvent(QPaintEvent *) override {
        double L = 40, W = 30, BL = 50, BW = 40, rc = 0;
        if (lire) lire(L, W, BL, BW, rc);
        if (L <= 0) L = 40;
        if (W <= 0) W = 30;
        BL = qMax(BL, L); BW = qMax(BW, W);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);
        const double zoneW = width() - 70.0, zoneH = height() - 46.0;
        const double k = qMin(zoneW / BL, zoneH / BW);
        const QPointF c(width() / 2.0 + 6, 14 + zoneH / 2.0);
        const QRectF brut(c.x() - BL * k / 2, c.y() - BW * k / 2, BL * k, BW * k);
        const QRectF ten(c.x() - L * k / 2, c.y() - W * k / 2, L * k, W * k);
        // matière à enlever (brut) puis le tenon fini
        p.setPen(QPen(QColor(0x90, 0x90, 0x90), 1, Qt::DashLine));
        p.setBrush(QBrush(QColor(0xE6, 0xC2, 0x8C), Qt::BDiagPattern));
        p.drawRect(brut);
        p.setPen(QPen(QColor(0x40, 0x40, 0x40), 1.4));
        p.setBrush(QColor(0xB8, 0xBE, 0xC6));
        const double r = qMin(rc * k, qMin(ten.width(), ten.height()) / 2);
        if (typeAngle && typeAngle() == 1 && r > 0.5) {               // chanfrein
            QPolygonF pg;
            pg << QPointF(ten.left() + r, ten.top()) << QPointF(ten.right() - r, ten.top())
               << QPointF(ten.right(), ten.top() + r) << QPointF(ten.right(), ten.bottom() - r)
               << QPointF(ten.right() - r, ten.bottom()) << QPointF(ten.left() + r, ten.bottom())
               << QPointF(ten.left(), ten.bottom() - r) << QPointF(ten.left(), ten.top() + r);
            p.drawPolygon(pg);
        } else {
            p.drawRoundedRect(ten, r, r);
        }
        // position d'approche : l'outil hors du brut
        {
            const int a = approche ? approche() : 2;
            const int col = (a - 1) % 3, lig = (a - 1) / 3;          // 1 2 3 en bas, 7 8 9 en haut
            const double fx = col == 0 ? -1 : (col == 1 ? 0 : 1);
            const double fy = lig == 0 ? 1 : (lig == 1 ? 0 : -1);      // écran : y vers le bas
            const double ro = 7;
            const QPointF o(c.x() + fx * (brut.width() / 2 + ro + 3) , c.y() + fy * (brut.height() / 2 + ro + 3));
            p.setPen(QPen(QColor(0xC0, 0x60, 0x00), 1.3));
            p.setBrush(QColor(0xFF, 0xC8, 0x60));
            p.drawEllipse(o, ro, ro);
        }
        // cotes
        QFont f = p.font(); f.setPointSizeF(7.5); f.setBold(true); p.setFont(f);
        auto coteH = [&](double y, double x0, double x1, const QString &t, const QColor &col) {
            p.setPen(QPen(col, 1));
            p.drawLine(QPointF(x0, y), QPointF(x1, y));
            p.drawLine(QPointF(x0, y - 3), QPointF(x0, y + 3)); p.drawLine(QPointF(x1, y - 3), QPointF(x1, y + 3));
            p.drawText(QRectF(x0, y - 14, x1 - x0, 12), Qt::AlignCenter, t);
        };
        auto coteV = [&](double x, double y0, double y1, const QString &t, const QColor &col) {
            p.setPen(QPen(col, 1));
            p.drawLine(QPointF(x, y0), QPointF(x, y1));
            p.drawLine(QPointF(x - 3, y0), QPointF(x + 3, y0)); p.drawLine(QPointF(x - 3, y1), QPointF(x + 3, y1));
            p.save(); p.translate(x - 4, (y0 + y1) / 2); p.rotate(-90);
            p.drawText(QRectF(-40, -12, 80, 12), Qt::AlignCenter, t); p.restore();
        };
        const QColor bleu(0x2A, 0x7A, 0xD5), brun(0xA0, 0x60, 0x20);
        coteH(brut.bottom() + 14, brut.left(), brut.right(), trf(QString::fromUtf8("brut")), brun);
        coteV(brut.left() - 10, brut.top(), brut.bottom(), trf(QString::fromUtf8("brut")), brun);
        coteH(ten.top() + 13, ten.left(), ten.right(), trf(QString::fromUtf8("tenon")), bleu);
        coteV(ten.right() - 8, ten.top(), ten.bottom(), trf(QString::fromUtf8("tenon")), bleu);
        f.setBold(false); p.setFont(f);
        p.setPen(QColor(0x50, 0x50, 0x50));
        p.drawText(QRectF(0, height() - 12, width(), 12), Qt::AlignCenter,
                   trf(QString::fromUtf8("hachuré = matière enlevée  —  gris = tenon")));
    }
};
} // namespace

void UnitEditor::construireTenon()
{
    if (m_tenBox) return;
    m_tenBox = new QWidget;
    auto *v = new QVBoxLayout(m_tenBox);
    v->setContentsMargins(0, 6, 0, 0);
    auto *titre = new QLabel(trf(QString::fromUtf8("BRUT DU TENON")));
    titre->setStyleSheet("font-weight:bold;color:#404040;letter-spacing:2px;");
    v->addWidget(titre);
    auto *sch = new SchemaTenon;
    auto val = [](QLineEdit *le) { return le ? le->text().replace(',', '.').toDouble() : 0.0; };
    sch->lire = [this, val](double &L, double &W, double &BL, double &BW, double &rc) {
        L = val(ui->editPMLongueur); W = val(ui->editPMLargeur);
        BL = val(m_tenBrutL); BW = val(m_tenBrutW); rc = val(ui->editPMRayon);
    };
    m_tenSchema = sch;
    v->addWidget(sch);
    auto *f = new QFormLayout; f->setContentsMargins(0, 0, 0, 0);
    m_tenBrutL = new QLineEdit;
    m_tenBrutW = new QLineEdit;
    m_tenAppLat = new QLineEdit("2");
    m_tenBrutL->setPlaceholderText(trf(QString::fromUtf8("plus grand que le tenon")));
    m_tenBrutW->setPlaceholderText(trf(QString::fromUtf8("plus grand que le tenon")));
    f->addRow(trf(QString::fromUtf8("Longueur du brut")), m_tenBrutL);
    f->addRow(trf(QString::fromUtf8("Largeur du brut")), m_tenBrutW);
    f->addRow(trf(QString::fromUtf8("Approche latérale (hors du brut)")), m_tenAppLat);
    v->addLayout(f);
    // Angles du tenon : rayon ou chanfrein (la valeur est dans « Rayon / Chanfrein »)
    {
        auto *h = new QHBoxLayout; h->setContentsMargins(0, 4, 0, 0);
        h->addWidget(new QLabel(trf(QString::fromUtf8("Angles du tenon"))));
        m_tenAngle = new QButtonGroup(this); m_tenAngle->setExclusive(true);
        const QString st = "QPushButton{padding:5px 16px;font-size:13px;}"
                           "QPushButton:checked{background:#A6CE39;color:#000;font-weight:bold;}";
        for (int i = 0; i < 2; ++i) {
            auto *b = new QPushButton(trf(QString::fromUtf8(i == 0 ? "Rayon" : "Chanfrein")));
            b->setCheckable(true); b->setStyleSheet(st);
            m_tenAngle->addButton(b, i); h->addWidget(b);
        }
        m_tenAngle->button(0)->setChecked(true);
        h->addStretch(1);
        v->addLayout(h);
    }
    // Position d'approche : 8 boutons autour du brut (pavé 7 8 9 / 4 6 / 1 2 3)
    {
        auto *h = new QHBoxLayout; h->setContentsMargins(0, 4, 0, 0);
        h->addWidget(new QLabel(trf(QString::fromUtf8("Position d'approche"))));
        auto *g = new QWidget; auto *grid = new QGridLayout(g);
        grid->setContentsMargins(0, 0, 0, 0); grid->setSpacing(3);
        m_tenApp = new QButtonGroup(this); m_tenApp->setExclusive(true);
        const QString st = "QPushButton{min-width:30px;min-height:24px;font-size:12px;}"
                           "QPushButton:checked{background:#FFC860;font-weight:bold;}";
        const struct { int id, r, c; } pos[] = {{7,0,0},{8,0,1},{9,0,2},{4,1,0},{6,1,2},{1,2,0},{2,2,1},{3,2,2}};
        for (const auto &ps : pos) {
            auto *b = new QPushButton(QString::number(ps.id));
            b->setCheckable(true); b->setStyleSheet(st);
            m_tenApp->addButton(b, ps.id); grid->addWidget(b, ps.r, ps.c);
        }
        auto *mil = new QLabel(trf(QString::fromUtf8("tenon")));
        mil->setAlignment(Qt::AlignCenter); mil->setStyleSheet("color:#666;font-size:10px;");
        grid->addWidget(mil, 1, 1);
        m_tenApp->button(2)->setChecked(true);
        h->addWidget(g);
        auto *aide = new QLabel(trf(QString::fromUtf8("la fraise descend hors du brut\nà cet endroit, puis tourne\nautour du tenon")));
        aide->setStyleSheet("color:#666;font-size:10px;");
        h->addWidget(aide, 1);
        v->addLayout(h);
    }
    sch->typeAngle = [this]{ return m_tenAngle ? qMax(0, m_tenAngle->checkedId()) : 0; };
    sch->approche  = [this]{ return m_tenApp ? qMax(1, m_tenApp->checkedId()) : 2; };
    auto chg = [this]{ if (m_tenSchema) m_tenSchema->update(); prevoirMajSommaire(); if (!m_syncing) emit dataChanged(); };
    for (QLineEdit *le : {m_tenBrutL, m_tenBrutW, m_tenAppLat})
        connect(le, &QLineEdit::textChanged, this, [chg](const QString &){ chg(); });
    connect(m_tenAngle, &QButtonGroup::idClicked, this, [this, chg](int){ majTenonAngle(); chg();
        emit helpRequested("ten_cotes"); });
    connect(m_tenApp, &QButtonGroup::idClicked, this, [this, chg](int){ chg(); emit helpRequested("ten_app_lat"); });
    for (QLineEdit *le : {ui->editPMLongueur, ui->editPMLargeur, ui->editPMRayon})
        if (le) connect(le, &QLineEdit::textChanged, this, [this](const QString &){ if (m_tenSchema) m_tenSchema->update(); });
    {
        struct Survol : QObject {
            UnitEditor *ed; QString k;
            Survol(UnitEditor *e, const QString &key, QObject *p) : QObject(p), ed(e), k(key) {}
            bool eventFilter(QObject*, QEvent *ev) override {
                if (ev->type() == QEvent::Enter || ev->type() == QEvent::FocusIn) emit ed->helpRequested(k);
                return false;
            }
        };
        m_tenBrutL->installEventFilter(new Survol(this, "ten_brut", m_tenBrutL));
        m_tenBrutW->installEventFilter(new Survol(this, "ten_brut", m_tenBrutW));
        m_tenAppLat->installEventFilter(new Survol(this, "ten_app_lat", m_tenAppLat));
    }
    ui->layoutPMpoche->insertWidget(1, m_tenBox);
    m_tenBox->setVisible(false);
    Unites::adapterTextes(m_tenBox);
}

void UnitEditor::setTenonMode(bool on)
{
    if (on) construireTenon();
    const bool etait = m_tenModeOn;
    m_tenModeOn = on;
    prevoirMajSommaire();
    if (m_tenBox) m_tenBox->setVisible(on);
    if (!on && etait && ui->lblSomRayon) ui->lblSomRayon->setText(trf(QString::fromUtf8("Rayon angle")));
    // la descente se fait hors matière : pas de mode de plongée ni d'avance pendulaire
    for (QWidget *w : {static_cast<QWidget*>(ui->lblGlobModePlongee), static_cast<QWidget*>(ui->widgetModePlongee)})
        if (w && (on || etait)) w->setVisible(!on);
    if (!on) return;
    setPendulVisible(false);
    if (ui->lblPMLongueur)  ui->lblPMLongueur->setText(trf(QString::fromUtf8("Longueur du tenon")));
    if (ui->lblPMLargeur)   ui->lblPMLargeur->setText(trf(QString::fromUtf8("Largeur du tenon")));
    majTenonAngle();
    if (ui->lblSomLongueur) ui->lblSomLongueur->setText(trf(QString::fromUtf8("Long. tenon")));
    if (ui->lblSomLargeur)  ui->lblSomLargeur->setText(trf(QString::fromUtf8("Larg. tenon")));
    for (int i = 0; i < ui->tabWidget->count(); ++i)
        if (ui->tabWidget->widget(i) == ui->tabPMpoche)
            ui->tabWidget->setTabText(i, trf(QString::fromUtf8("PM tenon")));
    if (m_tenSchema) m_tenSchema->update();
}

// Libellés « rayon » ou « chanfrein » des angles du tenon
void UnitEditor::majTenonAngle()
{
    if (!m_tenModeOn) return;
    const bool chf = m_tenAngle && m_tenAngle->checkedId() == 1;
    if (ui->lblPMRayon)  ui->lblPMRayon->setText(trf(QString::fromUtf8(chf ? "Chanfrein des angles (côté)" : "Rayon d'angle du tenon")));
    if (ui->lblSomRayon) ui->lblSomRayon->setText(trf(QString::fromUtf8(chf ? "Chanfrein" : "Rayon angle")));
    if (m_tenSchema) m_tenSchema->update();
    prevoirMajSommaire();
}

// Liste des tarauds de la norme choisie, puis « Pas libre »
void UnitEditor::remplirTarauds(int iNorme)
{
    Tarauds::remplirCombo(m_tarTaraud, iNorme);
}

// ═══════════════════════════════════════════════════════════════
//  Fraisage de filet (24/12/2026) — même éditeur que le fraisage de
//  trou, avec la section FILETAGE à la place de FINITION.
//  mode : 0 fraisage de trou · 1 filet intérieur · 2 filet extérieur
// ═══════════════════════════════════════════════════════════════
void UnitEditor::setFiletMode(int mode)
{
    m_filetMode = qBound(0, mode, 2);
    const bool fil = m_filetMode != 0;
    if (!m_ftForm) return;
    for (QWidget *w : std::as_const(m_ftLignesTrou))      m_ftForm->setRowVisible(w, !fil);
    for (QWidget *w : std::as_const(m_ftLignesFilet))     m_ftForm->setRowVisible(w, fil);
    for (QWidget *w : std::as_const(m_ftLignesChanfrein)) m_ftForm->setRowVisible(w, m_filetMode == 2);
    auto lab = [this](QWidget *w, const char *t) {
        if (!w) return;
        if (auto *l = qobject_cast<QLabel*>(m_ftForm->labelForField(w))) l->setText(trf(QString::fromUtf8(t)));
    };
    lab(m_ftDiamFini, fil ? "Ø nominal du filetage" : "Ø fini");
    lab(m_ftProfondeur, fil ? "Profondeur filetée" : "Profondeur");
    if (m_ftAvance)   lab(m_ftAvance->parentWidget(),   fil ? "Avance de fraisage" : "Avance de travail");
    if (m_ftDescente) lab(m_ftDescente->parentWidget(), "Avance de descente");
    for (QWidget *w : std::as_const(m_ftLignesFiletAussi)) m_ftForm->setRowVisible(w, fil);
    if (m_fraisageTrouTabW && ui->tabWidget) {
        const int i = ui->tabWidget->indexOf(m_fraisageTrouTabW);
        if (i >= 0) ui->tabWidget->setTabText(i, trf(QString::fromUtf8(
            m_filetMode == 1 ? "PM Filet int." : m_filetMode == 2 ? "PM Filet ext." : "PM Fraisage trou")));
    }
    if (m_blockMode == FraisageTrou) {
        if (ui->lblSomDiametre) ui->lblSomDiametre->setText(trf(QString::fromUtf8(fil ? "Ø nominal" : "Ø fini")));
        if (ui->lblSomPasse)    ui->lblSomPasse->setVisible(!fil);
        if (ui->editSomPasse)   ui->editSomPasse->setVisible(!fil);
    }
    majFiletInfo();
    majAlerteFraisageTrou();
    prevoirMajSommaire();
}

// Ligne d'explication sous « Fraise à fileter » : trajectoire et tours
void UnitEditor::majFiletInfo()
{
    if (!m_filInfo || !m_filetMode) return;
    auto val = [](QLineEdit *le) { return le ? le->text().replace(',', '.').toDouble() : 0.0; };
    const double D = Unites::mm(val(m_ftDiamFini));
    const double pas = std::fabs(val(m_filPas));
    const double prof = std::fabs(Unites::mm(val(m_ftProfondeur)));
    QString tRef = ui->editSomT ? ui->editSomT->text().trimmed() : QString();
    if (tRef.startsWith('T', Qt::CaseInsensitive)) tRef = tRef.mid(1);
    bool ok = false;
    const int ti = tRef.toInt(&ok);
    const ToolData *td = (ok && ti > 0) ? ToolDatabase::instance().toolByT(ti) : nullptr;
    const int nbF = qMax(1, int(val(m_filNb)));
    QStringList l;
    if (td && td->Routil > 0 && D > 0) {
        const double R = td->Routil + td->DR;
        const double dTraj = m_filetMode == 2 ? D + 2 * R : D - 2 * R;
        if (dTraj <= 0.1)
            l << trf(QString::fromUtf8("Fraise T%1 Ø%2 trop grosse pour ce filetage")).arg(ti).arg(Unites::nb(2 * td->Routil));
        else
            l << trf(QString::fromUtf8("Centre de la fraise sur un cercle de Ø%1")).arg(Unites::nb(dTraj));
        if (td->nbFilets > 1 && td->pitch > 0 && pas > 0 && std::fabs(td->pitch - pas) > 1e-6)
            l << trf(QString::fromUtf8("Attention : la fraise T%1 est au pas %2, le filetage au pas %3"))
                     .arg(ti).arg(td->pitch).arg(pas);
        if (td->toolType == ToolData::FraiseFileter)
            l << (td->nbFilets > 1 ? trf(QString::fromUtf8("Fraise T%1 : %2 filets au pas %3")).arg(ti).arg(td->nbFilets).arg(td->pitch)
                                   : trf(QString::fromUtf8("Fraise T%1 : un seul filet")).arg(ti));
    } else if (ok && ti > 0) {
        l << trf(QString::fromUtf8("Outil T%1 sans diamètre dans le tableau : trajectoire impossible à calculer")).arg(ti);
    }
    if (pas > 0 && prof > 0) {
        if (nbF <= 1)
            l << trf(QString::fromUtf8("%1 tour(s) d'hélice, sans s'arrêter")).arg(qMax(1, int(std::ceil(prof / pas - 1e-9))));
        else {
            const int tours = qMax(1, int(std::ceil(prof / (nbF * pas) - 1e-9)));
            l << (tours == 1 ? trf(QString::fromUtf8("Un seul tour : la fraise couvre toute la profondeur"))
                             : trf(QString::fromUtf8("%1 tours, la fraise remonte de %2 mm entre deux tours")).arg(tours).arg(nbF * pas));
        }
    }
    m_filInfo->setText(l.join("\n"));
    if (m_somFilInfo) m_somFilInfo->setText(l.join("\n"));
}

int UnitEditor::outilCourant() const
{
    QString t = ui->editSomT ? ui->editSomT->text().trimmed() : QString();
    if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
    return t.toInt();
}

// ─────────────────────────────────────────────────────────────
//  Cercle complet / cercle partiel (24/12/2026)
//  Même page de positions. Cercle complet : pas d'incrément affiché,
//  les points sont répartis sur le tour (incrément = 360 / nombre).
//  Cercle partiel : l'incrément se saisit (arc de trous).
// ─────────────────────────────────────────────────────────────
int UnitEditor::skIndexPosition(int stackIdx) const
{
    if (stackIdx == 3) return m_cerclePartiel ? 4 : 3;
    if (stackIdx == 4) return 5;
    return stackIdx;
}

void UnitEditor::deduireCerclePartiel()
{
    if (!ui->spinCercleNbPts || !ui->editCercleAngInc) return;
    const int n = ui->spinCercleNbPts->value();
    const double inc = ui->editCercleAngInc->text().replace(',', '.').toDouble();
    m_cerclePartiel = n > 1 && std::fabs(inc) > 1e-9 && std::fmod(std::fabs(inc), 360.0) > 1e-6
                      && std::fabs(std::fabs(inc) * n - 360.0) > 0.01;
    majCerclePartiel(false);
}

void UnitEditor::majCerclePartiel(bool choixUtilisateur)
{
    if (!ui->editCercleAngInc) return;
    if (ui->lblCAngInc) ui->lblCAngInc->setVisible(m_cerclePartiel);
    ui->editCercleAngInc->setVisible(m_cerclePartiel);
    if (!choixUtilisateur || !ui->spinCercleNbPts) return;
    const int n = qMax(1, ui->spinCercleNbPts->value());
    if (!m_cerclePartiel) {                              // complet : réparti sur le tour
        ui->editCercleAngInc->setText(QString::number(360.0 / n, 'g', 8));
    } else {                                             // partiel : on part d'un arc de 90°
        const double inc = ui->editCercleAngInc->text().replace(',', '.').toDouble();
        if (std::fabs(std::fabs(inc) * n - 360.0) < 0.01 || std::fabs(inc) < 1e-9)
            ui->editCercleAngInc->setText(QString::number(n > 1 ? 90.0 / (n - 1) : 90.0, 'g', 8));
        ui->editCercleAngInc->setFocus();
        ui->editCercleAngInc->selectAll();
    }
}
