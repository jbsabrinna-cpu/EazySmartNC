#include "donneescoupe.h"
#include "machinegeo.h"
#include "tooldatabase.h"
#include <cmath>
#include <memory>
#include "translator.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDateTime>
#include <QtMath>
#include <algorithm>
#include <QStandardItemModel>

namespace DonneesCoupe {

// ─── Matières ─────────────────────────────────────────────────
const QVector<MatierePiece> &matieresPiece()
{
    static const QVector<MatierePiece> l = {
        { "acier_doux",    "Acier doux (S235, C35…)",            "P" },
        { "acier_allie",   "Acier allié (42CrMo4…)",             "P" },
        { "acier_outil",   "Acier à outils recuit",              "P" },
        { "inox",          "Inox (304, 316…)",                   "M" },
        { "fonte",         "Fonte (grise, GS)",                  "K" },
        { "alu",           "Aluminium (alliages laminés)",       "N" },
        { "alu_fonderie",  "Aluminium de fonderie (Si)",         "N" },
        { "laiton",        "Laiton, bronze",                     "N" },
        { "cuivre",        "Cuivre",                             "N" },
        { "titane",        "Titane",                             "S" },
        { "superalliage",  "Superalliage (Inconel…)",            "S" },
        { "acier_trempe",  "Acier trempé (45-55 HRC)",           "H" },
        { "bois_tendre",   "Bois tendre (sapin, pin…)",          "B" },
        { "bois_dur",      "Bois dur (chêne, hêtre…)",           "B" },
        { "mdf",           "MDF, aggloméré",                     "B" },
        { "contreplaque",  "Contreplaqué",                       "B" },
        { "plastique",     "Plastique dur (PMMA, PVC, PC)",      "O" },
        { "plastique_mou", "Plastique souple (POM, PE, PA)",     "O" },
        { "composite",     "Composite fibres (verre, carbone)",  "O" },
        { "alu_composite", "Panneau alu composite (Dibond)",     "O" },
    };
    return l;
}

const QVector<MatiereOutil> &matieresOutil()
{
    static const QVector<MatiereOutil> l = {
        { "hss",         "Acier rapide (HSS)" },
        { "hssco",       "Acier rapide cobalt (HSS-Co)" },
        { "carbure",     "Carbure non revêtu" },
        { "carbure_rev", "Carbure revêtu" },
        { "cermet",      "Cermet" },
        { "ceramique",   "Céramique" },
        { "cbn",         "CBN" },
        { "pcd",         "Diamant (PCD)" },
    };
    return l;
}

const QVector<Operation> &operations()
{
    // kVc, kFz : facteurs sur les valeurs d'ébauche (contournage / poche)
    static const QVector<Operation> l = {
        { "ebauche",   "Ébauche (contournage, poche)", 1.00, 1.00 },
        { "finition",  "Finition",                     1.15, 0.60 },
        { "rainurage", "Rainurage pleine fraise",      0.80, 0.70 },
        { "surfacage", "Surfaçage",                    1.10, 1.00 },
        { "percage",   "Perçage",                      0.80, 1.00 },
        { "alesage",   "Alésage",                      0.50, 1.00 },
        { "taraudage", "Taraudage",                    0.35, 0.00 },
    };
    return l;
}
QString nomOperation(const QString &code)
{
    for (const auto &o : operations()) if (o.code == code) return trf(o.nom);
    return QString();
}

QString nomMatierePiece(const QString &code)
{
    for (const auto &m : matieresPiece()) if (m.code == code) return trf(m.nom);
    return QString();
}
QString nomMatiereOutil(const QString &code)
{
    for (const auto &m : matieresOutil()) if (m.code == code) return trf(m.nom);
    return QString();
}
QString groupePiece(const QString &code)
{
    for (const auto &m : matieresPiece()) if (m.code == code) return m.groupe;
    return QString();
}
QString nomGroupe(const QString &g)
{
    if (g == "P") return trf("P — aciers");
    if (g == "M") return trf("M — inox");
    if (g == "K") return trf("K — fontes");
    if (g == "N") return trf("N — alu et non-ferreux");
    if (g == "S") return trf("S — titane et superalliages");
    if (g == "H") return trf("H — aciers trempés");
    if (g == "B") return trf("Bois");
    if (g == "O") return trf("Plastiques et composites");
    return QString();
}

static QString s_matCourante;
void    setMatierePieceCourante(const QString &code) { s_matCourante = code; }
QString matierePieceCourante() { return s_matCourante; }
static double s_bMin = 0, s_bMax = 0;
void   setBrocheMaxi(double tmin, double tmax)
{
    s_bMax = (tmax > 100 && tmax < 200000) ? tmax : 0.0;
    s_bMin = (tmin > 0 && tmin < s_bMax) ? tmin : 0.0;
}
double brocheMaxi() { return s_bMax; }
double brocheMini() { return s_bMin; }

// ─── Tableau de départ ────────────────────────────────────────
//  Vc (m/min) en acier rapide, carbure non revêtu, carbure revêtu ;
//  avance par dent = coef × Ø, bornée (fraise carbure ; HSS × 0,7).
//  Valeurs prudentes de départ, à ajuster sur la machine.
struct Ligne { const char *code; double hss, carb, carbRev, coefFz, fzMax; };
static const Ligne TABLE[] = {
    { "acier_doux",     30, 120, 180, 0.006, 0.15 },
    { "acier_allie",    20,  90, 140, 0.005, 0.12 },
    { "acier_outil",    15,  70, 110, 0.004, 0.10 },
    { "inox",           15,  70, 100, 0.004, 0.10 },
    { "fonte",          20,  90, 130, 0.006, 0.15 },
    { "alu",           150, 400, 400, 0.008, 0.20 },
    { "alu_fonderie",  100, 250, 300, 0.007, 0.18 },
    { "laiton",         60, 200, 250, 0.007, 0.15 },
    { "cuivre",         50, 150, 200, 0.006, 0.12 },
    { "titane",         10,  45,  60, 0.004, 0.08 },
    { "superalliage",    5,  25,  35, 0.003, 0.06 },
    { "acier_trempe",    0,  50,  80, 0.002, 0.05 },
    { "bois_tendre",   300, 600, 600, 0.015, 0.40 },
    { "bois_dur",      250, 500, 500, 0.012, 0.30 },
    { "mdf",           200, 500, 500, 0.012, 0.30 },
    { "contreplaque",  250, 500, 500, 0.012, 0.30 },
    { "plastique",     150, 300, 300, 0.012, 0.25 },
    { "plastique_mou", 200, 400, 400, 0.015, 0.30 },
    { "composite",       0, 150, 200, 0.004, 0.08 },
    { "alu_composite", 200, 400, 400, 0.010, 0.20 },
};

static const Ligne *ligne(const QString &code)
{
    for (const Ligne &l : TABLE) if (code == QLatin1String(l.code)) return &l;
    return nullptr;
}

Proposition proposer(const QString &matPiece, const ToolData &outil, const QString &operation)
{
    Proposition p;
    const double D = outil.Routil > 0 ? 2.0 * outil.Routil : 10.0;
    const Ligne *l = ligne(matPiece);
    if (!l) { p.remarque = trf("Choisir la matière de la pièce."); return p; }
    const QString g = groupePiece(matPiece);
    const QString m = outil.matiere.isEmpty() ? QStringLiteral("carbure_rev") : outil.matiere;
    const bool ferreux = (g == "P" || g == "M" || g == "K" || g == "S" || g == "H");
    double vc = 0, fzF = 1.0;
    if (m == "hss" || m == "hssco") {
        vc = l->hss * (m == "hssco" ? 1.25 : 1.0);
        fzF = 0.7;
        if (vc <= 0) p.remarque = trf("Acier rapide déconseillé pour cette matière : prendre du carbure.");
    } else if (m == "carbure") {
        vc = l->carb;
    } else if (m == "carbure_rev") {
        vc = l->carbRev;
    } else if (m == "cermet") {
        vc = l->carbRev * ((g == "P" || g == "K" || g == "M") ? 1.2 : 1.0);
        if (!(g == "P" || g == "K" || g == "M")) p.remarque = trf("Cermet : fait pour les aciers et les fontes.");
    } else if (m == "ceramique") {
        if (g == "K") vc = 500; else if (matPiece == "superalliage") vc = 200; else if (g == "H") vc = 150;
        else { vc = l->carbRev; p.remarque = trf("Céramique : fontes, superalliages et aciers trempés seulement."); }
        fzF = 0.6;
    } else if (m == "cbn") {
        if (g == "H") vc = 150; else if (g == "K") vc = 600;
        else { vc = l->carbRev; p.remarque = trf("CBN : aciers trempés et fontes seulement."); }
        fzF = 0.5;
    } else if (m == "pcd") {
        if (ferreux) { vc = l->carbRev; p.remarque = trf("Diamant (PCD) déconseillé sur les métaux ferreux."); }
        else if (matPiece == "alu") vc = 1500;
        else if (matPiece == "alu_fonderie") vc = 800;
        else if (g == "N") vc = l->carbRev * 1.5;
        else vc = l->carbRev * 2.0;
    } else {
        vc = l->carbRev;
    }
    if (vc <= 0) vc = l->carb;
    double fz = qBound(0.01, l->coefFz * D, l->fzMax) * fzF;
    // Opération : ébauche, finition, rainurage…
    for (const auto &op : operations())
        if (op.code == operation) { vc *= op.kVc; fz *= op.kFz; break; }
    p.ok = true; p.vc = vc; p.fz = fz;
    p.source = trf("tableau de départ, %1 (à ajuster)").arg(nomOperation(operation));
    return p;
}

double fzCorrigee(double fz, const ToolData &outil)
{
    // Amincissement du copeau : copeau h = fz · sin κr -> pour garder h, fz / sin κr
    if (outil.plaquettes && outil.angleAttaque > 10.0 && outil.angleAttaque < 89.0)
        return fz / qSin(qDegreesToRadians(outil.angleAttaque));
    return fz;
}

Resultat calculer(double vc, double fz, const ToolData &outil)
{
    Resultat r;
    const double D = outil.Routil > 0 ? 2.0 * outil.Routil : 0.0;
    if (D <= 0 || vc <= 0) { r.note = trf("Ø de l'outil inconnu : le renseigner dans le tableau d'outils."); return r; }
    double s = 1000.0 * vc / (M_PI * D);
    if (brocheMaxi() > 0 && s > brocheMaxi()) { s = brocheMaxi(); r.sLimitee = true; }
    if (brocheMini() > 0 && s < brocheMini()) { s = brocheMini(); r.sLimitee = true; }
    r.s = qRound(s);
    if (outil.toolType == ToolData::Taraud) {
        r.f = outil.pitch > 0 ? r.s * outil.pitch : 0;
        if (outil.pitch <= 0) r.note = trf("Pas du taraud inconnu.");
        return r;
    }
    const int z = outil.nbDents > 0 ? outil.nbDents : 2;
    const double fzp = fzCorrigee(fz, outil);
    r.f = qRound(fzp * z * r.s);
    // 30/12/2026 (Jb) : avance hors capacité de la machine (vitesse maxi de X/Y,
    // config CNC12) : signalée en rouge, rien n'est changé tout seul.
    {
        double v[3] = {0, 0, 0};
        MachineGeo::vitessesMaxi(v);
        double fMax = 0.0;
        for (int a = 0; a < 2; ++a) if (v[a] > 0) fMax = (fMax <= 0) ? v[a] : qMin(fMax, v[a]);
        r.fMax = fMax;
        if (fMax > 0 && r.f > fMax) r.hors = true;     // signalé, pas corrigé : à l'utilisateur de baisser fz ou Vc
    }
    if (fzp != fz)
        r.note = trf("Avance par dent programmée %1 mm (angle d'attaque %2°, copeau aminci).")
                     .arg(fzp, 0, 'f', 3).arg(outil.angleAttaque, 0, 'f', 0);
    else if (outil.plaquettes && outil.angleAttaque <= 10.0)
        r.note = trf("Plaquettes rondes : l'avance dépend de la profondeur de passe, à corriger.");
    return r;
}

// ─── Mes valeurs ──────────────────────────────────────────────
QJsonObject ValeurUtilisateur::versJson() const
{
    QJsonObject o;
    o["matPiece"] = matPiece; o["matOutil"] = matOutil; o["operation"] = operation; o["nomOutil"] = nomOutil;
    o["typeOutil"] = typeOutil; o["plaquettes"] = plaquettes; o["diametre"] = diametre;
    o["vc"] = vc; o["fz"] = fz; o["note"] = note; o["date"] = date;
    return o;
}
ValeurUtilisateur ValeurUtilisateur::depuisJson(const QJsonObject &o)
{
    ValeurUtilisateur v;
    v.matPiece = o["matPiece"].toString(); v.matOutil = o["matOutil"].toString();
    v.operation = o["operation"].toString();
    v.nomOutil = o["nomOutil"].toString(); v.typeOutil = o["typeOutil"].toInt();
    v.plaquettes = o["plaquettes"].toBool(); v.diametre = o["diametre"].toDouble();
    v.vc = o["vc"].toDouble(); v.fz = o["fz"].toDouble();
    v.note = o["note"].toString(); v.date = o["date"].toString();
    return v;
}
QString fichierValeurs()
{
    // Dans Documents : gardé d'une version d'EazySmartNC à l'autre
    const QString d = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/EazyNC";
    QDir().mkpath(d);
    return d + "/donnees_coupe.json";
}
QVector<ValeurUtilisateur> lireValeurs()
{
    QVector<ValeurUtilisateur> v;
    QFile f(fichierValeurs());
    if (!f.open(QIODevice::ReadOnly)) return v;
    for (const QJsonValue &x : QJsonDocument::fromJson(f.readAll()).object()["valeurs"].toArray())
        v << ValeurUtilisateur::depuisJson(x.toObject());
    return v;
}
bool ecrireValeurs(const QVector<ValeurUtilisateur> &v)
{
    QJsonArray a;
    for (const auto &x : v) a << x.versJson();
    QJsonObject root; root["valeurs"] = a; root["version"] = 1;
    QFile f(fichierValeurs());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    return f.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) > 0;
}

} // namespace DonneesCoupe

// ═══════════════════════════════════════════════════════════════
//  Fenêtre
// ═══════════════════════════════════════════════════════════════
using namespace DonneesCoupe;

static ToolData outilCourant(int T, const QComboBox *cbOutil)
{
    ToolData d;
    if (const ToolData *t = ToolDatabase::instance().toolByT(T)) d = *t;
    if (d.matiere.isEmpty() && cbOutil) d.matiere = cbOutil->currentData().toString();
    return d;
}

DonneesCoupeDialog::DonneesCoupeDialog(int numeroOutil, const QString &operation, QWidget *parent)
    : QDialog(parent), m_T(numeroOutil)
{
    setWindowTitle(trf("Données de coupe"));
    setMinimumSize(760, 640);
    setStyleSheet("QDialog{background:#F4F5F2;} QLabel{color:#252A25;}"
                  "QDoubleSpinBox,QComboBox,QLineEdit{font-size:11pt;padding:3px;}");
    auto *v = new QVBoxLayout(this);
    v->setSpacing(10);

    auto titre = [](const QString &t) {
        auto *l = new QLabel(t);
        l->setStyleSheet("font-weight:bold;font-size:10pt;color:#4A6A1A;letter-spacing:1px;");
        return l;
    };

    // ── Pièce et outil ──
    v->addWidget(titre(trf("PIÈCE ET OUTIL")));
    auto *g = new QGridLayout;
    g->addWidget(new QLabel(trf("Matière de la pièce")), 0, 0);
    m_cbPiece = new QComboBox;
    QString groupe;
    for (const auto &m : matieresPiece()) {
        if (m.groupe != groupe) {
            groupe = m.groupe;
            m_cbPiece->addItem(QString::fromUtf8("── %1 ──").arg(nomGroupe(groupe)));
            if (auto *mod = qobject_cast<QStandardItemModel*>(m_cbPiece->model()))
                if (auto *it = mod->item(m_cbPiece->count() - 1)) it->setEnabled(false);
        }
        m_cbPiece->addItem(trf(m.nom), m.code);
    }
    const int iCour = m_cbPiece->findData(matierePieceCourante());
    m_cbPiece->setCurrentIndex(iCour >= 0 ? iCour : -1);
    m_cbPiece->setPlaceholderText(trf("choisir…"));
    g->addWidget(m_cbPiece, 0, 1);
    g->addWidget(new QLabel(trf("Outil")), 1, 0);
    m_lblOutil = new QLabel;
    m_lblOutil->setWordWrap(true);
    m_lblOutil->setStyleSheet("font-weight:bold;");
    g->addWidget(m_lblOutil, 1, 1);
    g->addWidget(new QLabel(trf("Matière de l'outil")), 2, 0);
    m_cbOutil = new QComboBox;
    for (const auto &m : matieresOutil()) m_cbOutil->addItem(trf(m.nom), m.code);
    g->addWidget(m_cbOutil, 2, 1);
    g->addWidget(new QLabel(trf("Opération")), 3, 0);
    m_cbOperation = new QComboBox;
    for (const auto &op : operations()) m_cbOperation->addItem(trf(op.nom), op.code);
    { const int io = m_cbOperation->findData(operation); m_cbOperation->setCurrentIndex(io >= 0 ? io : 0); }
    g->addWidget(m_cbOperation, 3, 1);
    g->setColumnStretch(1, 1);
    v->addLayout(g);

    const ToolData *t = ToolDatabase::instance().toolByT(m_T);
    if (t) {
        QString txt = QString("T%1").arg(t->T);
        if (!t->description.isEmpty()) txt += QString::fromUtf8(" · ") + t->description;
        txt += QString::fromUtf8("  —  Ø %1 mm, Z = %2").arg(2.0 * t->Routil, 0, 'g', 6).arg(t->nbDents);
        if (t->plaquettes) {
            txt += trf(", à plaquettes");
            if (!t->plaqDesignation.isEmpty()) txt += " " + t->plaqDesignation;
            txt += t->angleAttaque > 10 ? QString::fromUtf8(" %1°").arg(t->angleAttaque, 0, 'f', 0) : trf(" rondes");
        }
        m_lblOutil->setText(txt);
        const int im = m_cbOutil->findData(t->matiere.isEmpty() ? QStringLiteral("carbure_rev") : t->matiere);
        if (im >= 0) m_cbOutil->setCurrentIndex(im);
        // Matière déjà dans le tableau d'outils : on la montre sans la changer ici
        m_cbOutil->setEnabled(t->matiere.isEmpty());
        if (!t->matiere.isEmpty()) m_cbOutil->setToolTip(trf("Matière lue dans le tableau d'outils."));
    } else {
        m_lblOutil->setText(trf("T%1 : pas dans le tableau d'outils").arg(m_T));
    }

    // ── Vitesse de coupe et avance ──
    v->addWidget(titre(trf("VITESSE DE COUPE ET AVANCE")));
    auto *g2 = new QGridLayout;
    g2->addWidget(new QLabel(trf("Vitesse de coupe Vc")), 0, 0);
    m_vc = new QDoubleSpinBox; m_vc->setRange(0, 5000); m_vc->setDecimals(0); m_vc->setSuffix(" m/min");
    g2->addWidget(m_vc, 0, 1);
    m_cbModeAv = new QComboBox;
    m_cbModeAv->addItem(trf("Avance par dent fz"));
    m_cbModeAv->addItem(trf("Avance par tour fu"));
    g2->addWidget(m_cbModeAv, 1, 0);
    m_fz = new QDoubleSpinBox; m_fz->setRange(0, 50); m_fz->setDecimals(3); m_fz->setSingleStep(0.005); m_fz->setSuffix(" mm");
    g2->addWidget(m_fz, 1, 1);
    m_lblSource = new QLabel;
    m_lblSource->setStyleSheet("color:#6B746B;font-style:italic;");
    m_lblSource->setWordWrap(true);
    g2->addWidget(m_lblSource, 0, 2, 2, 1);
    g2->setColumnStretch(2, 1);
    v->addLayout(g2);
    m_lblResultat = new QLabel;
    m_lblResultat->setWordWrap(true);
    m_lblResultat->setStyleSheet("QLabel{background:#1E2A1E;color:#E8F0D0;font-size:15pt;font-weight:bold;"
                                 "border-radius:6px;padding:10px 14px;}");
    v->addWidget(m_lblResultat);
    auto *bDepart = new QPushButton(trf("Reprendre les valeurs de départ"));
    auto *hr = new QHBoxLayout; hr->addWidget(bDepart); hr->addStretch(1);
    v->addLayout(hr);

    // ── Mes valeurs ──
    v->addWidget(titre(trf("MES VALEURS ENREGISTRÉES")));
    auto *hf = new QHBoxLayout;
    m_filtrePiece = new QCheckBox(trf("même matière de pièce"));
    m_filtreOutil = new QCheckBox(trf("même matière d'outil"));
    m_filtreOp    = new QCheckBox(trf("même opération"));
    m_filtreDiam  = new QCheckBox(trf("Ø proche (± 30 %)"));
    for (QCheckBox *c : { m_filtrePiece, m_filtreOutil, m_filtreOp }) c->setChecked(true);
    for (QCheckBox *c : { m_filtrePiece, m_filtreOutil, m_filtreOp, m_filtreDiam }) hf->addWidget(c);
    hf->addStretch(1);
    v->addLayout(hf);
    m_table = new QTableWidget(0, 7);
    m_table->setHorizontalHeaderLabels({ trf("Pièce"), trf("Outil"), trf("Opération"), QString::fromUtf8("Ø"), "Vc", "fz", trf("Note") });
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->verticalHeader()->hide();
    v->addWidget(m_table, 1);
    auto *hb = new QHBoxLayout;
    auto *bUtiliser = new QPushButton(trf("Utiliser"));
    auto *bSuppr = new QPushButton(trf("Supprimer"));
    m_note = new QLineEdit;
    m_note->setPlaceholderText(trf("note (ex. bon état de surface, à sec…)"));
    auto *bEnreg = new QPushButton(trf("Enregistrer dans mes valeurs"));
    hb->addWidget(bUtiliser); hb->addWidget(bSuppr); hb->addSpacing(20);
    hb->addWidget(m_note, 1); hb->addWidget(bEnreg);
    v->addLayout(hb);

    // ── Boutons ──
    auto *sep = new QFrame; sep->setFrameShape(QFrame::HLine); v->addWidget(sep);
    auto *hbt = new QHBoxLayout;
    auto *bAnnuler = new QPushButton(trf("Annuler"));
    auto *bAppliquer = new QPushButton(trf("Appliquer au bloc (Vc et fz)"));
    bAppliquer->setStyleSheet("QPushButton{background:#5BA02A;color:white;font-weight:bold;font-size:11pt;"
                              "padding:8px 20px;border-radius:5px;}");
    bAppliquer->setDefault(true);
    hbt->addStretch(1); hbt->addWidget(bAnnuler); hbt->addWidget(bAppliquer);
    v->addLayout(hbt);

    m_valeurs = lireValeurs();

    connect(m_cbPiece, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int){ proposer(); remplirMesValeurs(); });
    connect(m_cbOutil, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int){ proposer(); remplirMesValeurs(); });
    connect(m_cbOperation, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int){ proposer(); remplirMesValeurs(); });
    connect(m_vc, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double){ recalculer(); });
    connect(m_fz, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double){ recalculer(); });
    // fz <-> fu : la valeur est convertie (fu = fz x nombre de dents), le résultat ne change pas
    {
        auto prec = std::make_shared<int>(0);
        connect(m_cbModeAv, qOverload<int>(&QComboBox::currentIndexChanged), this, [this, prec, bAppliquer](int m) {
            const int z = nbDents();
            const double v = m_fz->value();
            const QSignalBlocker b(m_fz);
            m_fz->setValue(m == *prec ? v : (m == 1 ? v * z : v / z));
            *prec = m;
            bAppliquer->setText(m == 1 ? trf("Appliquer au bloc (Vc et fu)") : trf("Appliquer au bloc (Vc et fz)"));
            recalculer();
        });
    }
    connect(bDepart, &QPushButton::clicked, this, [this]{ proposer(); });
    for (QCheckBox *c : { m_filtrePiece, m_filtreOutil, m_filtreOp, m_filtreDiam })
        connect(c, &QCheckBox::toggled, this, [this](bool){ remplirMesValeurs(); });
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int r, int){ utiliserValeur(r); });
    connect(bUtiliser, &QPushButton::clicked, this, [this]{ utiliserValeur(m_table->currentRow()); });
    connect(bSuppr, &QPushButton::clicked, this, [this]{
        const int r = m_table->currentRow();
        if (r < 0 || r >= m_lignes.size()) return;
        if (QMessageBox::question(this, trf("Supprimer"), trf("Supprimer cette valeur de mes valeurs ?")) != QMessageBox::Yes) return;
        m_valeurs.remove(m_lignes[r]);
        ecrireValeurs(m_valeurs);
        remplirMesValeurs();
    });
    connect(bEnreg, &QPushButton::clicked, this, [this]{
        const QString mp = m_cbPiece->currentData().toString();
        if (mp.isEmpty() || m_vc->value() <= 0) {
            QMessageBox::information(this, trf("Données de coupe"), trf("Choisir la matière de la pièce et une Vc avant d'enregistrer."));
            return;
        }
        const ToolData o = outilCourant(m_T, m_cbOutil);
        ValeurUtilisateur u;
        u.matPiece = mp; u.matOutil = o.matiere; u.nomOutil = o.description;
        u.operation = m_cbOperation->currentData().toString();
        u.typeOutil = int(o.toolType); u.plaquettes = o.plaquettes; u.diametre = 2.0 * o.Routil;
        u.vc = m_vc->value(); u.fz = fzEff(); u.note = m_note->text().trimmed();
        u.date = QDateTime::currentDateTime().toString("dd/MM/yyyy");
        m_valeurs << u;
        if (!ecrireValeurs(m_valeurs))
            QMessageBox::warning(this, trf("Données de coupe"), trf("Impossible d'écrire %1").arg(fichierValeurs()));
        m_note->clear();
        remplirMesValeurs();
    });
    connect(bAnnuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(bAppliquer, &QPushButton::clicked, this, [this]{
        recalculer();
        if (m_s <= 0) { QMessageBox::information(this, trf("Données de coupe"), trf("Pas de vitesse calculée.")); return; }
        if (auto mp = m_cbPiece->currentData().toString(); !mp.isEmpty() && matierePieceCourante().isEmpty())
            setMatierePieceCourante(mp);
        accept();
    });

    proposer();
    remplirMesValeurs();
    // Une de mes valeurs pour la même matière et un Ø à ± 10 % : elle passe avant
    if (!m_lignes.isEmpty()) {
        const ToolData o = outilCourant(m_T, m_cbOutil);
        const double D = 2.0 * o.Routil;
        const auto &u = m_valeurs[m_lignes.first()];
        if (D > 0 && qAbs(u.diametre - D) <= 0.1 * D && u.matPiece == m_cbPiece->currentData().toString()
            && u.operation == m_cbOperation->currentData().toString()) {
            m_table->selectRow(0);
            utiliserValeur(0);
        }
    }
}

void DonneesCoupeDialog::proposer()
{
    const ToolData o = outilCourant(m_T, m_cbOutil);
    const Proposition p = DonneesCoupe::proposer(m_cbPiece->currentData().toString(), o,
                                                 m_cbOperation->currentData().toString());
    // fu par défaut pour forets et alésoirs (avance donnée par tour), fz sinon
    {
        const QString op = m_cbOperation->currentData().toString();
        const bool parTour = o.toolType == ToolData::Foret || o.toolType == ToolData::Alesoir || op == "percage" || op == "alesage";
        const QSignalBlocker b(m_cbModeAv);
        m_cbModeAv->setCurrentIndex(parTour ? 1 : 0);
    }
    { const QSignalBlocker b1(m_vc); m_vc->setValue(p.vc); }
    setFzAff(p.fz);
    QString src = p.ok ? trf("Source : %1.").arg(p.source) : QString();
    if (!p.remarque.isEmpty()) src += (src.isEmpty() ? "" : "\n") + QString::fromUtf8("⚠ ") + p.remarque;
    m_lblSource->setText(src);
    m_fz->setEnabled(o.toolType != ToolData::Taraud && m_cbOperation->currentData().toString() != "taraudage");
    recalculer();
}

void DonneesCoupeDialog::recalculer()
{
    const ToolData o = outilCourant(m_T, m_cbOutil);
    const Resultat r = calculer(m_vc->value(), fzEff(), o);
    m_s = r.s; m_f = r.f;
    // Ce que donneront Vc et fz : S et F (le bloc garde Vc et fz)
    QString t = QString("—");
    if (r.s > 0) {
        const QString av = m_cbModeAv->currentIndex() == 1
            ? QString("fu %1").arg(m_fz->value(), 0, 'f', 3)
            : QString("fz %1 × %2").arg(m_fz->value(), 0, 'f', 3).arg(nbDents());
        t = QString::fromUtf8("Vc %1 → S %2 tr/min      %3 → F %4 mm/min")
                .arg(m_vc->value(), 0, 'f', 0).arg(r.s, 0, 'f', 0).arg(av).arg(r.f, 0, 'f', 0);
    }
    const bool rouge = r.hors;
    m_lblResultat->setStyleSheet(QString("QLabel{background:%1;color:%2;font-size:15pt;font-weight:bold;"
                                         "border-radius:6px;padding:10px 14px;}")
                                     .arg(rouge ? "#7A1010" : "#1E2A1E", rouge ? "#FFE8A0" : "#E8F0D0"));
    if (r.hors) t += "\n" + trf("F %1 mm/min : hors capacité de la machine (maxi %2 mm/min). Baissez fz (ou Vc).")
                               .arg(r.f, 0, 'f', 0).arg(r.fMax, 0, 'f', 0);
    if (r.sLimitee) t += "\n" + trf("S bornée à la broche de la machine (%1 – %2 tr/min).")
                               .arg(brocheMini(), 0, 'f', 0).arg(brocheMaxi(), 0, 'f', 0);
    if (!r.note.isEmpty()) t += "\n" + r.note;
    m_lblResultat->setText(t);
}

void DonneesCoupeDialog::remplirMesValeurs()
{
    const ToolData o = outilCourant(m_T, m_cbOutil);
    const QString mp = m_cbPiece->currentData().toString();
    const double D = 2.0 * o.Routil;
    m_table->setRowCount(0);
    m_lignes.clear();
    // les plus proches en Ø d'abord
    QVector<int> idx;
    for (int i = 0; i < m_valeurs.size(); ++i) {
        const auto &u = m_valeurs[i];
        if (m_filtrePiece->isChecked() && !mp.isEmpty() && u.matPiece != mp) continue;
        if (m_filtreOutil->isChecked() && !o.matiere.isEmpty() && u.matOutil != o.matiere) continue;
        if (m_filtreOp->isChecked() && u.operation != m_cbOperation->currentData().toString()) continue;
        if (m_filtreDiam->isChecked() && D > 0 && (u.diametre < 0.7 * D || u.diametre > 1.3 * D)) continue;
        idx << i;
    }
    std::sort(idx.begin(), idx.end(), [&](int a, int b) {
        return qAbs(m_valeurs[a].diametre - D) < qAbs(m_valeurs[b].diametre - D);
    });
    for (int i : idx) {
        const auto &u = m_valeurs[i];
        const int r = m_table->rowCount();
        m_table->insertRow(r);
        QString outil = nomMatiereOutil(u.matOutil);
        if (!u.nomOutil.isEmpty()) outil = u.nomOutil + (outil.isEmpty() ? "" : " · " + outil);
        const QStringList c = { nomMatierePiece(u.matPiece), outil, nomOperation(u.operation), QString::number(u.diametre, 'g', 6),
                                QString::number(u.vc, 'f', 0), QString::number(u.fz, 'f', 3),
                                u.note + (u.date.isEmpty() ? "" : "  (" + u.date + ")") };
        for (int k = 0; k < c.size(); ++k) m_table->setItem(r, k, new QTableWidgetItem(c[k]));
        m_lignes << i;
    }
}

void DonneesCoupeDialog::utiliserValeur(int ligne)
{
    if (ligne < 0 || ligne >= m_lignes.size()) return;
    const auto &u = m_valeurs[m_lignes[ligne]];
    // Vc et fz gardées, S et F recalculées pour le Ø de cet outil
    { const QSignalBlocker b1(m_vc); m_vc->setValue(u.vc); }
    setFzAff(u.fz);
    m_lblSource->setText(trf("Source : mes valeurs (%1).").arg(u.note.isEmpty() ? u.date : u.note));
    recalculer();
}

// ── Vc / fz (ou fu) pour le bloc (30/12/2026) ─────────────────
int DonneesCoupeDialog::nbDents() const
{
    const ToolData o = outilCourant(m_T, m_cbOutil);
    return o.nbDents > 0 ? o.nbDents : 2;
}
double DonneesCoupeDialog::fzEff() const
{
    return m_cbModeAv && m_cbModeAv->currentIndex() == 1 ? m_fz->value() / nbDents() : m_fz->value();
}
void DonneesCoupeDialog::setFzAff(double fz)
{
    const QSignalBlocker b(m_fz);
    m_fz->setValue(m_cbModeAv && m_cbModeAv->currentIndex() == 1 ? fz * nbDents() : fz);
    recalculer();
}
double DonneesCoupeDialog::vc() const { return m_vc->value(); }
double DonneesCoupeDialog::avance() const
{
    // avance PROGRAMMÉE (copeau aminci si angle d'attaque < 90°, plaquettes)
    const ToolData o = outilCourant(m_T, m_cbOutil);
    const double fzp = fzCorrigee(fzEff(), o);
    return modeAvance() == 1 ? fzp * nbDents() : fzp;
}
int    DonneesCoupeDialog::modeAvance() const { return m_cbModeAv && m_cbModeAv->currentIndex() == 1 ? 1 : 2; }
