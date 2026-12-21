#include "originesdialog.h"
#include "translator.h"
#include "centroidbridgewrapper.h"

#include <QApplication>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QSaveFile>
#include <QGuiApplication>
#include <QScreen>
#include <QTimer>
#include <QEvent>
#include <QSettings>

namespace {
enum Col { C_NO, C_CODE, C_DOC, C_X, C_Y, C_Z, C_SPC, C_LOCK, C_NB };

const char *STYLE = R"(
QDialog { background: #d8dadd; }
QLabel#dlgTitle { font-family: 'IBM Plex Mono', monospace; font-size: 16px; font-weight: 700;
                  color: #1a3a6a; letter-spacing: 3px; }
QLabel { color: #1c2024; font-size: 13px; background: transparent; }
QLabel#lblEtat { font-family: 'IBM Plex Mono', monospace; font-size: 12px; color: #5a6068; }
QLabel#lblInfo { font-family: 'IBM Plex Mono', monospace; font-size: 13px; color: #1c2024;
                 background: #eceef0; border: 1px solid #b4b8be; border-radius: 4px; padding: 6px 10px; }
QTableWidget { background: #f4f5f6; alternate-background-color: #e9ebee; color: #1c2024;
               border: 1px solid #a8acb2; font-family: 'IBM Plex Mono', monospace; font-size: 15px;
               gridline-color: #c2c6cc; selection-background-color: #2b5fb8; selection-color: #ffffff; outline: none; }
QTableWidget::item { padding: 4px 10px; }
QHeaderView::section { background: #c4c8ce; color: #2a2e34; border: none; border-right: 1px solid #aab0b8;
                       border-bottom: 1px solid #9aa0a8; font-family: 'IBM Plex Mono', monospace;
                       font-size: 12px; font-weight: 700; letter-spacing: 1px; padding: 8px 10px; }
QPushButton { background: #e4e6e9; border: 1px solid #9aa0a8; border-radius: 5px; color: #1c2024;
              font-family: 'IBM Plex Mono', monospace; font-size: 12px; font-weight: 700;
              padding: 6px 8px; min-height: 52px; }
QPushButton:hover { background: #d2d6db; }
QPushButton:pressed { background: #c0c4ca; }
QPushButton#btnFin { background: #d6ecd2; border: 1px solid #3a8f34; color: #246c1f; }
)";

QString nombre(double v, int dec = 4)
{
    if (qAbs(v) < 1e-9) return QString();          // case vide : axe pas défini (comme le TNC)
    return QString("%1%2").arg(v >= 0 ? "+" : "").arg(v, 0, 'f', dec);
}

// Question Oui / Non dans la langue d'EazyNC (les boutons standard de Qt restent en anglais)
bool demander(QWidget *parent, const QString &titre, const QString &texte)
{
    QMessageBox mb(QMessageBox::Question, titre, texte, QMessageBox::NoButton, parent);
    QPushButton *oui = mb.addButton(TRF("Oui"), QMessageBox::YesRole);
    mb.addButton(TRF("Non"), QMessageBox::NoRole);
    mb.setDefaultButton(oui);
    mb.exec();
    return mb.clickedButton() == oui;
}
} // namespace

// ═══════════════════════════════════════════════════════════════
//  OriginesStore
// ═══════════════════════════════════════════════════════════════
OriginesStore &OriginesStore::instance()
{
    static OriginesStore s;
    return s;
}

OriginesStore::OriginesStore()
{
    for (int i = 0; i < 18; ++i) m_o[i].no = i + 1;
    load();
}

QString OriginesStore::code(int no)
{
    if (no >= 1 && no <= 6) return QString("G%1").arg(53 + no);
    if (no >= 7 && no <= 18) return QString("E%1").arg(no);
    return QString("?");
}

QString OriginesStore::libelle(int no) const
{
    if (no < 1 || no > 18) return QString();
    const QString d = at(no).doc.trimmed();
    return d.isEmpty() ? code(no) : code(no) + QString::fromUtf8(" · ") + d;
}

QString OriginesStore::chemin() const
{
    return QApplication::applicationDirPath() + "/origines.json";
}

void OriginesStore::load()
{
    QFile f(chemin());
    if (!f.open(QIODevice::ReadOnly)) return;
    const QJsonObject racine = QJsonDocument::fromJson(f.readAll()).object();
    m_releve = QDateTime::fromString(racine.value("releve").toString(), Qt::ISODate);
    for (const QJsonValue &jv : racine.value("origines").toArray()) {
        const QJsonObject o = jv.toObject();
        const int no = o.value("no").toInt();
        if (no < 1 || no > 18) continue;
        OrigineEazy &e = m_o[no - 1];
        e.doc    = o.value("doc").toString();
        e.locked = o.value("locked").toBool();
        e.v[0]   = o.value("x").toDouble();
        e.v[1]   = o.value("y").toDouble();
        e.v[2]   = o.value("z").toDouble();
        e.spc    = o.value("spc").toDouble();
        e.rotInactive = o.value("rotInactive").toBool();
        e.spcSuspendu = o.value("spcSuspendu").toDouble();
        e.lu     = false;                    // dernier relevé, pas une lecture en direct
    }
}

void OriginesStore::save() const
{
    QJsonArray arr;
    for (const OrigineEazy &e : m_o) {
        QJsonObject o;
        o["no"] = e.no; o["code"] = code(e.no);
        o["doc"] = e.doc; o["locked"] = e.locked;
        o["x"] = e.v[0]; o["y"] = e.v[1]; o["z"] = e.v[2]; o["spc"] = e.spc;
        if (e.rotInactive) { o["rotInactive"] = true; o["spcSuspendu"] = e.spcSuspendu; }
        arr.append(o);
    }
    QJsonObject racine;
    racine["releve"] = m_releve.toString(Qt::ISODate);
    racine["note"] = QString::fromUtf8("X Y Z SPC : copie du dernier relevé CNC12 (CNC12 reste la référence)");
    racine["origines"] = arr;
    QSaveFile f(chemin());
    if (!f.open(QIODevice::WriteOnly)) return;
    f.write(QJsonDocument(racine).toJson(QJsonDocument::Indented));
    f.commit();
}

bool OriginesStore::relire(CentroidBridgeWrapper *bridge)
{
    if (!bridge || !bridge->connecte()) {
        for (OrigineEazy &e : m_o) e.lu = false;
        return false;
    }
    bool toutLu = true;
    for (OrigineEazy &e : m_o) {
        double v[3];
        if (bridge->lireOrigine(e.no, v)) {
            e.v[0] = v[0]; e.v[1] = v[1]; e.v[2] = v[2];
            e.lu = true;
        } else { e.lu = false; toutLu = false; }
        double a = 0.0;
        if (bridge->lireAngleCsr(e.no, a)) e.spc = a;
    }
    m_releve = QDateTime::currentDateTime();
    save();
    return toutLu;
}

bool OriginesStore::relireUne(CentroidBridgeWrapper *bridge, int no)
{
    if (!bridge || !bridge->connecte() || no < 1 || no > 18) return false;
    OrigineEazy &e = at(no);
    double v[3];
    if (!bridge->lireOrigine(no, v)) return false;
    e.v[0] = v[0]; e.v[1] = v[1]; e.v[2] = v[2];
    e.lu = true;
    double a = 0.0;
    if (bridge->lireAngleCsr(no, a)) e.spc = a;
    save();
    return true;
}

// ═══════════════════════════════════════════════════════════════
//  OriginesDialog
// ═══════════════════════════════════════════════════════════════
OriginesDialog::OriginesDialog(CentroidBridgeWrapper *bridge, bool choixSeul, QWidget *parent)
    : QDialog(parent), m_bridge(bridge), m_choixSeul(choixSeul)
{
    setWindowTitle(TRF("Gestion des points d'origine — EazyNC"));
    setWindowFlag(Qt::Window);
    setMinimumSize(1100, 650);
    if (QScreen *scr = QGuiApplication::primaryScreen()) resize(scr->availableGeometry().size());
    setStyleSheet(STYLE);
    construire();
    OriginesStore::instance().relire(m_bridge);
    remplir();
    // Se placer sur l'origine active
    const int act = m_bridge ? m_bridge->wcsActif() : 0;
    m_table->selectRow((act >= 1 ? act : 1) - 1);
    QTimer::singleShot(0, this, [this] { showMaximized(); });
}

void OriginesDialog::construire()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 14, 16, 10);
    root->setSpacing(10);

    auto *haut = new QHBoxLayout;
    auto *titre = new QLabel(m_choixSeul ? TRF("CHOIX DE L'ORIGINE PIÈCE") : TRF("GESTION DES POINTS D'ORIGINE"));
    titre->setObjectName("dlgTitle");
    haut->addWidget(titre);
    haut->addStretch(1);
    m_lblEtat = new QLabel;
    m_lblEtat->setObjectName("lblEtat");
    haut->addWidget(m_lblEtat);
    root->addLayout(haut);

    m_table = new QTableWidget(18, C_NB);
    m_table->setHorizontalHeaderLabels({ TRF("NO"), TRF("Code"), TRF("Doc"), "X", "Y", "Z", "SPC", TRF("Locked") });
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(40);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    // Largeurs calculées ici (pas de « Stretch » Qt : mal réparti en Release) :
    // NO, Code, Doc, SPC, Locked fixes, X / Y / Z se partagent le reste.
    m_table->horizontalHeader()->setMinimumSectionSize(40);   // le style Windows 11 (Release) impose sinon un minimum énorme
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_table->viewport()->installEventFilter(this);
    m_table->installEventFilter(this);
    QTimer::singleShot(0, this, [this] { poserLargeurs(); });
    root->addWidget(m_table, 1);

    m_lblInfo = new QLabel;
    m_lblInfo->setObjectName("lblInfo");
    m_lblInfo->setWordWrap(true);
    root->addWidget(m_lblInfo);

    auto *bar = new QHBoxLayout;
    bar->setSpacing(6);
    auto bouton = [&](const QString &t) {
        auto *b = new QPushButton(t);
        b->setAutoDefault(false);
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        bar->addWidget(b, 1);
        return b;
    };

    if (m_choixSeul) {
        auto *bChoisir = bouton(TRF("Utiliser\ncette origine"));
        connect(bChoisir, &QPushButton::clicked, this, [this] {
            if (ligne() < 1) return;
            m_choisie = ligne();
            accept();
        });
        connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int r, int) {
            m_choisie = r + 1;
            accept();
        });
        bar->addStretch(3);
    } else {
        auto *bAct = bouton(TRF("Activer"));
        connect(bAct, &QPushButton::clicked, this, &OriginesDialog::activer);

        m_btnMemo = bouton(TRF("Mémoriser\npt d'orig."));
        auto *menu = new QMenu(m_btnMemo);
        menu->addAction(TRF("X Y Z (tous les axes)"), this, [this] { memoriser(7); });
        menu->addAction("X", this, [this] { memoriser(1); });
        menu->addAction("Y", this, [this] { memoriser(2); });
        menu->addAction("Z", this, [this] { memoriser(4); });
        connect(m_btnMemo, &QPushButton::clicked, this, [this, menu] {
            menu->popup(m_btnMemo->mapToGlobal(QPoint(0, -menu->sizeHint().height())));
        });

        auto *bCor = bouton(TRF("Corriger\npt d'origine"));
        connect(bCor, &QPushButton::clicked, this, &OriginesDialog::corriger);

        auto *bEdit = bouton(TRF("Éditer\nchamp actuel"));
        connect(bEdit, &QPushButton::clicked, this, [this] {
            editerChamp(ligne(), m_table->currentColumn());
        });
        connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int r, int c) {
            editerChamp(r + 1, c);
        });

        auto *bCop = bouton(TRF("Copier\nvers…"));
        connect(bCop, &QPushButton::clicked, this, &OriginesDialog::copierVers);

        auto *bLock = bouton(TRF("Verrouiller /\nDéverrouiller"));
        connect(bLock, &QPushButton::clicked, this, &OriginesDialog::basculerLock);

        auto *bRel = bouton(TRF("Relire\nCNC12"));
        connect(bRel, &QPushButton::clicked, this, [this] {
            const bool ok = OriginesStore::instance().relire(m_bridge);
            remplir();
            info(ok ? TRF("✓  Origines relues dans CNC12")
                    : TRF("⚠  CNC12 n'est pas connecté : valeurs du dernier relevé"), !ok);
        });
    }

    auto *bFin = bouton(TRF("Fin"));
    bFin->setObjectName("btnFin");
    connect(bFin, &QPushButton::clicked, this, &QDialog::reject);
    root->addLayout(bar);

    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this] {
        const int no = ligne();
        if (no < 1) return;
        const OrigineEazy &e = OriginesStore::instance().at(no);
        QString t = QString("%1  %2").arg(no).arg(OriginesStore::code(no));
        if (!e.doc.isEmpty()) t += "  " + e.doc;
        if (e.locked) t += TRF("  ·  verrouillée");
        if (m_choixSeul) t += TRF("  ·  double-clic ou « Utiliser cette origine »");
        else t += TRF("  ·  double-clic sur une case pour la modifier");
        info(t);
    });
}

void OriginesDialog::poserLargeurs()
{
    if (!m_table) return;
    const int fixes[] = { 60, 80, 300, 0, 0, 0, 120, 90 };
    int reste = m_table->viewport()->width();
    for (int w : fixes) reste -= w;
    const int xyz = qMax(110, reste / 3);
    for (int col = 0; col < C_NB; ++col)
        m_table->setColumnWidth(col, (col >= C_X && col <= C_Z) ? xyz : fixes[col]);
}

bool OriginesDialog::eventFilter(QObject *o, QEvent *e)
{
    if (e->type() == QEvent::Resize || e->type() == QEvent::Show)
        QTimer::singleShot(0, this, [this] { poserLargeurs(); });
    return QDialog::eventFilter(o, e);
}

void OriginesDialog::remplir()
{
    const OriginesStore &st = OriginesStore::instance();
    const int act = m_bridge ? m_bridge->wcsActif() : 0;
    const bool direct = m_bridge && m_bridge->connecte();
    m_lblEtat->setText(direct
        ? TRF("CNC12 connecté · valeurs machine du zéro pièce")
        : TRF("CNC12 non connecté · dernier relevé : %1")
              .arg(st.dernierReleve().isValid() ? st.dernierReleve().toString("dd/MM/yyyy HH:mm") : TRF("aucun")));

    for (int no = 1; no <= 18; ++no) {
        const OrigineEazy &e = st.at(no);
        const int r = no - 1;
        auto item = [&](int c, const QString &t, Qt::Alignment al) {
            auto *it = m_table->item(r, c);
            if (!it) { it = new QTableWidgetItem; m_table->setItem(r, c, it); }
            it->setText(t);
            it->setTextAlignment(al | Qt::AlignVCenter);
            return it;
        };
        item(C_NO, QString::number(no), Qt::AlignRight);
        item(C_CODE, OriginesStore::code(no), Qt::AlignLeft);
        item(C_DOC, e.doc, Qt::AlignRight);
        for (int a = 0; a < 3; ++a) item(C_X + a, nombre(e.v[a]), Qt::AlignRight);
        item(C_SPC, e.rotInactive ? QString("(%1)").arg(nombre(e.spcSuspendu, 4))
                                  : (qAbs(e.spc) < 1e-9 ? QString("+0") : nombre(e.spc, 4)), Qt::AlignRight);
        item(C_LOCK, e.locked ? QString::fromUtf8("🔒") : QString(), Qt::AlignCenter);
        // Origine active : fond vert clair ; valeurs pas lues en direct : grisées
        const QColor fond = (no == act) ? QColor("#cfe8c8") : QColor();
        const QColor texte = e.lu ? QColor("#1c2024") : QColor("#7a8088");
        for (int c = 0; c < C_NB; ++c) {
            QTableWidgetItem *it = m_table->item(r, c);
            it->setBackground(fond.isValid() ? QBrush(fond) : QBrush());
            it->setForeground(texte);
            QFont f = it->font(); f.setBold(no == act); it->setFont(f);
        }
    }
}

int OriginesDialog::ligne() const
{
    const auto sel = m_table->selectionModel()->selectedRows();
    return sel.isEmpty() ? 0 : sel.first().row() + 1;
}

void OriginesDialog::info(const QString &t, bool erreur)
{
    m_lblInfo->setStyleSheet(erreur ? "QLabel#lblInfo{color:#a02020;border-color:#d08080;background:#f8e8e8;}" : QString());
    m_lblInfo->setText(t);
}

bool OriginesDialog::cnc12Pret()
{
    if (m_bridge && m_bridge->connecte()) return true;
    info(TRF("⚠  CNC12 n'est pas connecté : impossible de modifier les origines"), true);
    return false;
}

bool OriginesDialog::verifierModifiable(int no)
{
    if (no < 1) { info(TRF("Sélectionnez une origine"), true); return false; }
    if (OriginesStore::instance().at(no).locked) {
        info(TRF("⚠  Origine %1 verrouillée : déverrouillez-la d'abord").arg(no), true);
        return false;
    }
    return true;
}

QString OriginesDialog::texteErreur(int rc) const
{
    if (rc == 7)   return TRF("CNC12 refuse : programme ou IMD en cours");
    if (rc == -1)  return TRF("CNC12 n'est pas connecté");
    if (rc == -98) return TRF("CNC12 ne répond pas comme prévu (valeur non écrite)");
    if (rc == -99) return TRF("CNC12 n'a pas exécuté l'écriture : revenez à l'écran principal de CNC12 (pas dans un menu) et recommencez");
    if (rc == -5)  return TRF("fichier temporaire impossible à écrire");
    return TRF("refus de CNC12 (code %1)").arg(rc);
}

void OriginesDialog::activer()
{
    const int no = ligne();
    if (no < 1 || !cnc12Pret()) return;
    const int rc = m_bridge->activerWcs(no);
    QTimer::singleShot(400, this, [this, no, rc] {
        remplir();
        if (rc == 0 && m_bridge->wcsActif() == no)
            info(TRF("✓  Origine active : %1").arg(OriginesStore::instance().libelle(no)));
        else
            info(TRF("⚠  Activation refusée : %1").arg(texteErreur(rc == 0 ? -99 : rc)), true);
    });
}

void OriginesDialog::memoriser(int axes)
{
    const int no = ligne();
    if (!verifierModifiable(no) || !cnc12Pret()) return;
    QString lst;
    for (int a = 0; a < 3; ++a) if (axes & (1 << a)) lst += QString(lst.isEmpty() ? "" : " ") + "XYZ"[a];
    const QString pos = QString("X %1   Y %2   Z %3")
                            .arg(m_bridge->getMachineDro(0), 0, 'f', 3)
                            .arg(m_bridge->getMachineDro(1), 0, 'f', 3)
                            .arg(m_bridge->getMachineDro(2), 0, 'f', 3);
    if (!demander(this, TRF("Mémoriser le point d'origine"),
            TRF("Mettre la position actuelle de l'outil comme zéro pièce\n"
                "de l'origine %1 (%2), axes : %3 ?\n\nPosition machine : %4")
                .arg(no).arg(OriginesStore::code(no)).arg(lst).arg(pos))) return;
    QVector<CentroidBridgeWrapper::EcritureOrigine> liste;
    for (int a = 0; a < 3; ++a) {
        if (!(axes & (1 << a))) continue;
        double v = 0.0;
        if (!m_bridge->positionPourOrigine(a, v)) {
            info(TRF("⚠  Position de l'axe %1 illisible").arg("XYZ"[a]), true);
            return;
        }
        liste.append({ no, a, v });
    }
    const int rc = m_bridge->ecrireOrigines(liste);
    QStringList erreurs;
    if (rc != 0) erreurs << texteErreur(rc);
    OriginesStore::instance().relire(m_bridge);
    remplir();
    if (erreurs.isEmpty()) info(TRF("✓  Origine %1 : position actuelle mémorisée (%2)").arg(no).arg(lst));
    else info(QString::fromUtf8("⚠  ") + erreurs.join("  ·  "), true);
}

void OriginesDialog::corriger()
{
    const int no = ligne();
    if (!verifierModifiable(no) || !cnc12Pret()) return;
    QDialog d(this);
    d.setWindowTitle(TRF("Corriger le point d'origine"));
    auto *f = new QFormLayout(&d);
    auto *cbAxe = new QComboBox; cbAxe->addItems({ "X", "Y", "Z" });
    if (m_table->currentColumn() >= C_X && m_table->currentColumn() <= C_Z)
        cbAxe->setCurrentIndex(m_table->currentColumn() - C_X);
    auto *sp = new QDoubleSpinBox; sp->setRange(-1000, 1000); sp->setDecimals(4); sp->setSingleStep(0.01);
    f->addRow(TRF("Origine"), new QLabel(QString("%1  %2").arg(no).arg(OriginesStore::code(no))));
    f->addRow(TRF("Axe"), cbAxe);
    f->addRow(TRF("Correction (mm)"), sp);
    auto *bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    f->addRow(bb);
    connect(bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec() != QDialog::Accepted || qAbs(sp->value()) < 1e-9) return;
    const int a = cbAxe->currentIndex();
    OriginesStore::instance().relire(m_bridge);
    const double ancien = OriginesStore::instance().at(no).v[a];
    const double nouveau = ancien + sp->value();
    const int rc = m_bridge->ecrireOrigine(no, a, nouveau);
    OriginesStore::instance().relire(m_bridge);
    remplir();
    if (rc == 0) info(TRF("✓  Origine %1 %2 : %3 → %4").arg(no).arg("XYZ"[a])
                          .arg(ancien, 0, 'f', 4).arg(nouveau, 0, 'f', 4));
    else info(QString::fromUtf8("⚠  ") + texteErreur(rc), true);
}

void OriginesDialog::editerChamp(int no, int col)
{
    if (no < 1) { info(TRF("Sélectionnez une origine"), true); return; }
    OriginesStore &st = OriginesStore::instance();
    OrigineEazy &e = st.at(no);
    if (col == C_LOCK) { basculerLock(); return; }
    if (col == C_DOC) {
        if (!verifierModifiable(no)) return;
        bool ok = false;
        const QString t = QInputDialog::getText(this, TRF("Nom de l'origine"),
                                                TRF("Doc (16 caractères max) :"), QLineEdit::Normal, e.doc, &ok);
        if (!ok) return;
        e.doc = t.left(16).trimmed();
        st.save();
        remplir();
        info(TRF("✓  Nom de l'origine %1 enregistré").arg(no));
        return;
    }
    if (col == C_X || col == C_Y || col == C_Z || col == C_SPC) {
        if (!verifierModifiable(no) || !cnc12Pret()) return;
        const bool angle = (col == C_SPC);
        const double actuel = angle ? (e.rotInactive ? e.spcSuspendu : e.spc) : e.v[col - C_X];
        bool ok = false;
        const double v = QInputDialog::getDouble(this,
            angle ? TRF("Rotation de base (SPC)") : TRF("Origine %1 — axe %2").arg(no).arg("XYZ"[col - C_X]),
            angle ? TRF("Angle (degrés) :") : TRF("Position machine du zéro pièce (mm) :"),
            actuel, angle ? -360 : -100000, angle ? 360 : 100000, 4, &ok);
        if (!ok || qAbs(v - actuel) < 1e-9) return;
        if (angle && e.rotInactive) {               // 3D ROT inactif : on change l'angle mis de côté
            e.spcSuspendu = v;
            st.save();
            remplir();
            info(TRF("✓  Origine %1 : angle mis de côté (3D ROT inactif)").arg(no));
            return;
        }
        const int rc = angle ? m_bridge->ecrireAngleCsr(no, v) : m_bridge->ecrireOrigine(no, col - C_X, v);
        st.relire(m_bridge);
        remplir();
        if (rc == 0) info(TRF("✓  Origine %1 modifiée").arg(no));
        else info(QString::fromUtf8("⚠  ") + texteErreur(rc), true);
        return;
    }
    info(TRF("Choisissez une case Doc, X, Y, Z ou SPC"), true);
}

void OriginesDialog::copierVers()
{
    const int src = ligne();
    if (src < 1) { info(TRF("Sélectionnez l'origine à copier"), true); return; }
    if (!cnc12Pret()) return;
    bool ok = false;
    const int dst = QInputDialog::getInt(this, TRF("Copier l'origine"),
                                         TRF("Copier l'origine %1 (%2) vers l'origine n° :").arg(src).arg(OriginesStore::code(src)),
                                         src < 18 ? src + 1 : 1, 1, 18, 1, &ok);
    if (!ok || dst == src) return;
    if (!verifierModifiable(dst)) return;
    OriginesStore &st = OriginesStore::instance();
    st.relire(m_bridge);
    const OrigineEazy s = st.at(src);
    const OrigineEazy &d = st.at(dst);
    const bool vide = qAbs(d.v[0]) < 1e-9 && qAbs(d.v[1]) < 1e-9 && qAbs(d.v[2]) < 1e-9
                     && qAbs(d.spc) < 1e-9 && d.doc.isEmpty();
    if (!vide && !demander(this, TRF("Copier l'origine"),
            TRF("L'origine %1 (%2) n'est pas vide.\nL'écraser avec l'origine %3 ?")
                .arg(dst).arg(OriginesStore::code(dst)).arg(src))) return;
    QStringList erreurs;
    const int rc = m_bridge->ecrireOrigines({ { dst, 0, s.v[0] }, { dst, 1, s.v[1] },
                                              { dst, 2, s.v[2] }, { dst, 3, s.spc } });
    if (rc != 0) erreurs << texteErreur(rc);
    st.at(dst).doc = s.doc;
    st.relire(m_bridge);
    remplir();
    m_table->selectRow(dst - 1);
    if (erreurs.isEmpty()) info(TRF("✓  Origine %1 copiée vers l'origine %2").arg(src).arg(dst));
    else info(QString::fromUtf8("⚠  ") + erreurs.join("  ·  "), true);
}

void OriginesDialog::basculerLock()
{
    const int no = ligne();
    if (no < 1) return;
    OriginesStore &st = OriginesStore::instance();
    st.at(no).locked = !st.at(no).locked;
    st.save();
    remplir();
    info(st.at(no).locked ? TRF("🔒  Origine %1 verrouillée").arg(no) : TRF("Origine %1 déverrouillée").arg(no));
}

// ═══════════════════════════════════════════════════════════════
//  Rot3DDialog
// ═══════════════════════════════════════════════════════════════

bool Rot3DDialog::manuelActif()
{
    return QSettings("EazyNC", "EazyNC").value("rot3d/manuel", false).toBool();
}

void Rot3DDialog::setManuelActif(bool on)
{
    QSettings("EazyNC", "EazyNC").setValue("rot3d/manuel", on);
}

Rot3DDialog::Rot3DDialog(CentroidBridgeWrapper *bridge, QWidget *parent)
    : QDialog(parent), m_bridge(bridge)
{
    setWindowTitle(TRF("3D ROT — rotation de base"));
    setStyleSheet(STYLE);
    setMinimumWidth(560);
    OriginesStore &st = OriginesStore::instance();
    const bool cnc = m_bridge && m_bridge->connecte();
    const int no = cnc ? m_bridge->wcsActif() : 0;
    st.relireUne(m_bridge, no);

    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(18, 14, 18, 12);
    v->setSpacing(10);
    auto *titre = new QLabel(TRF("INCLIN. PLAN D'USINAGE (3D ROT)"));
    titre->setObjectName("dlgTitle");
    v->addWidget(titre);

    auto *f = new QFormLayout;
    f->setHorizontalSpacing(18);
    f->setVerticalSpacing(10);
    auto *lblOrig = new QLabel(no >= 1 ? QString("%1  %2").arg(no).arg(st.libelle(no)) : TRF("— (CNC12 non connecté)"));
    f->addRow(TRF("Origine active"), lblOrig);

    auto actifInactif = [](bool actif) {
        auto *cb = new QComboBox;
        cb->addItems({ TRF("Actif"), TRF("Inactif") });
        cb->setCurrentIndex(actif ? 0 : 1);
        cb->setMinimumWidth(180);
        return cb;
    };
    const OrigineEazy e = no >= 1 ? st.at(no) : OrigineEazy();
    auto *cbExec = actifInactif(!e.rotInactive);
    f->addRow(TRF("Exécution de programme"), cbExec);
    auto *cbMan = actifInactif(manuelActif());
    f->addRow(TRF("Mode Manuel"), cbMan);

    auto *sp = new QDoubleSpinBox;
    sp->setRange(-360, 360); sp->setDecimals(4); sp->setSuffix(QString::fromUtf8(" °"));
    sp->setValue(e.rotInactive ? e.spcSuspendu : e.spc);
    sp->setMinimumWidth(180);
    f->addRow("SPC", sp);
    v->addLayout(f);

    auto *trait = new QFrame; trait->setFrameShape(QFrame::HLine); v->addWidget(trait);
    auto *fm = new QFormLayout;
    fm->addRow(TRF("Superpos. manivelle"), new QLabel(TRF("Axes de la pièce si Mode Manuel actif (PLC EazyNC)")));
    v->addLayout(fm);
    // 21/12/2026 : avec le PLC EazyNC, jog ET manivelle suivent l'angle
    auto *note = new QLabel(TRF("Mode Manuel actif : le jog (VCP, clavier, boutons EazyNC) et la manivelle suivent l'angle de la pièce, "
                                "fins de course contrôlées (X et Y s'arrêtent ensemble). Il faut le PLC EazyNC (dossier PLC de la version)."));
    note->setWordWrap(true);
    note->setStyleSheet("QLabel{color:#5a6068;font-size:12px;}");
    v->addWidget(note);

    auto *msg = new QLabel; msg->setObjectName("lblInfo"); msg->setWordWrap(true); msg->hide();
    v->addWidget(msg);

    auto *bb = new QHBoxLayout;
    auto *bOk = new QPushButton(TRF("OK")); bOk->setObjectName("btnFin");
    auto *bAnn = new QPushButton(TRF("Annuler"));
    bOk->setAutoDefault(false); bAnn->setAutoDefault(false);
    bb->addWidget(bOk, 1); bb->addStretch(2); bb->addWidget(bAnn, 1);
    v->addLayout(bb);
    connect(bAnn, &QPushButton::clicked, this, &QDialog::reject);

    if (no < 1) { cbExec->setEnabled(false); sp->setEnabled(false); }
    connect(bOk, &QPushButton::clicked, this, [=] {
        setManuelActif(cbMan->currentIndex() == 0);
        if (no < 1) { accept(); return; }
        OriginesStore &s = OriginesStore::instance();
        OrigineEazy &o = s.at(no);
        const bool actif = cbExec->currentIndex() == 0;
        const double angle = sp->value();
        if (o.locked && (actif != !o.rotInactive || qAbs(angle - (o.rotInactive ? o.spcSuspendu : o.spc)) > 5e-5)) {
            msg->setText(TRF("⚠  Origine %1 verrouillée (Gestion pt origine)").arg(no));
            msg->show();
            return;
        }
        const double versCnc = actif ? angle : 0.0;
        int rc = 0;
        if (qAbs(versCnc - o.spc) > 5e-5) rc = m_bridge->ecrireAngleCsr(no, versCnc);   // pas de réécriture arrondie
        if (rc != 0) {
            msg->setText(QString::fromUtf8("⚠  ") + (rc == -99
                ? TRF("CNC12 n'a pas exécuté l'écriture : revenez à l'écran principal de CNC12 (pas dans un menu) et recommencez")
                : TRF("refus de CNC12 (code %1)").arg(rc)));
            msg->show();
            return;
        }
        o.rotInactive = !actif;
        o.spcSuspendu = actif ? 0.0 : angle;
        s.relireUne(m_bridge, no);          // relit et enregistre origines.json
        accept();
    });
}
