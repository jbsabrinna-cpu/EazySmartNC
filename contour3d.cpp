#pragma execution_character_set("utf-8")
#include "contour3d.h"
#include "cadview3d.h"
#include "contourelement.h"
#include "decoupe3d.h"
#include "clipper2/clipper.h"
#include <QDialog>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QButtonGroup>
#include <QListWidget>
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include <QRegularExpression>
#include <cmath>
#include <algorithm>

using namespace Clipper2Lib;

namespace Contour3D {

Repere repere(const QJsonObject &m)
{
    Repere r;
    const QString f = m["fichier"].toString();
    if (f.isEmpty()) { r.erreur = QString::fromUtf8("Aucun STEP dans le BLK FORM (onglet Modèle 3D)."); return r; }
    if (!m["verrou"].toBool()) { r.erreur = QString::fromUtf8("L'origine du modèle 3D n'est pas figée dans le BLK FORM."); return r; }
    r.doc = CadImporter::load(f);
    if (r.doc.mesh.isEmpty()) { r.erreur = QString::fromUtf8("STEP illisible : ") + f; return r; }
    r.orient = Orientation3D::depuis(m["orient"].toArray());
    CadDocument dm = r.doc;
    r.orient.appliquer(dm);
    for (int k = 0; k < 3; ++k) { r.pMin[k] = dm.bbMin[k]; r.pMax[k] = dm.bbMax[k]; }
    Usinage3DGenerator::origineEtBrut(m, r.pMin, r.pMax, r.o, r.bMin, r.bMax);
    r.ok = true;
    return r;
}

QJsonArray versJson(const QVector<QVector3D> &pts)
{
    QJsonArray a;
    for (const QVector3D &p : pts)
        a.append(QJsonArray{std::round(p.x() * 1e5) / 1e5, std::round(p.y() * 1e5) / 1e5, std::round(p.z() * 1e5) / 1e5});
    return a;
}

QVector<QVector3D> depuisJson(const QJsonArray &a)
{
    QVector<QVector3D> v;
    for (const QJsonValue &x : a) {
        const QJsonArray p = x.toArray();
        if (p.size() == 3) v << QVector3D(float(p[0].toDouble()), float(p[1].toDouble()), float(p[2].toDouble()));
    }
    return v;
}

QVector3D versPiece(const Repere &r, const QVector3D &pStep)
{
    const QVector3D q = r.orient.versMachine(pStep);
    return QVector3D(float(q.x() - r.o[0]), float(q.y() - r.o[1]), float(q.z() - r.o[2]));
}

void zParDefaut(const Repere &r, const QVector<QVector3D> &pts, double &zDepart, double &profondeur)
{
    zDepart = r.bMax[2] - r.o[2];                   // dessus du brut, repère pièce
    double zb = 1e30;
    for (const QVector3D &p : pts) zb = qMin(zb, double(versPiece(r, p).z()));
    if (zb > 1e29) zb = r.pMin[2] - r.o[2];
    profondeur = std::round((zDepart - zb) * 1000.0) / 1000.0;
}

QVector<QVector3D> contourExterieur(const Repere &r)
{
    QVector<QVector3D> out;
    CadDocument dm = r.doc;
    r.orient.appliquer(dm);
    const double zb = r.pMin[2] + 1e-3;
    const QVector<Couche3D> c = Decoupe3D::couchesAuxNiveaux(dm.mesh, {qMakePair(zb, false)});
    if (c.isEmpty()) return out;
    const Contour2D *best = nullptr; double aMax = 0;
    for (const Contour2D &ct : c.first().ombre) {
        double a = 0;
        for (int i = 0; i < ct.size(); ++i) a += ct[i].x() * ct[(i + 1) % ct.size()].y() - ct[(i + 1) % ct.size()].x() * ct[i].y();
        if (std::fabs(a) > aMax) { aMax = std::fabs(a); best = &ct; }
    }
    if (!best || best->size() < 3) return out;
    Contour2D ct = *best;
    double a = 0;
    for (int i = 0; i < ct.size(); ++i) a += ct[i].x() * ct[(i + 1) % ct.size()].y() - ct[(i + 1) % ct.size()].x() * ct[i].y();
    if (a > 0) std::reverse(ct.begin(), ct.end());   // horaire vu de dessus : RL = fraise dehors
    for (const QPointF &p : ct) out << r.orient.versModele(QVector3D(float(p.x()), float(p.y()), float(r.pMin[2])));
    if (!out.isEmpty()) out << out.first();
    return out;
}

QString ecrireCnt(const Repere &r, const QJsonObject &step, const QString &nom, QString *erreur)
{
    const QVector<QVector3D> pts = depuisJson(step["pts"].toArray());
    if (pts.size() < 2) { if (erreur) *erreur = QString::fromUtf8("aucun contour choisi sur le STEP"); return QString(); }
    PathD p;
    for (const QVector3D &q : pts) { const QVector3D v = versPiece(r, q); p.push_back(PointD(v.x(), v.y())); }
    const bool ferme = step["ferme"].toBool(true) && p.size() > 2
                       && std::hypot(p.front().x - p.back().x, p.front().y - p.back().y) < 0.01;
    if (ferme) p.pop_back();
    p = SimplifyPath(p, 0.002, ferme);                      // points du maillage : allégés à 2 µm
    if (p.size() < 2) { if (erreur) *erreur = QString::fromUtf8("contour trop petit"); return QString(); }
    ContourFile cf;
    cf.name = nom;
    const size_t n = p.size() + (ferme ? 1 : 0);
    for (size_t i = 0; i < n; ++i) {
        const PointD &q = p[i % p.size()];
        ContourElement e; e.type = ContourElement::L;
        e.x2 = std::round(q.x * 1e4) / 1e4; e.y2 = std::round(q.y * 1e4) / 1e4;
        cf.elements << e;
    }
    const QString dossier = QDir::tempPath() + "/eazync_contour3d";
    QDir().mkpath(dossier);
    QString nf = nom; nf.replace(QRegularExpression("[^A-Za-z0-9_-]"), "_");
    const QString chemin = dossier + "/" + nf + ".cnt";
    if (!cf.save(chemin)) { if (erreur) *erreur = QString::fromUtf8("écriture impossible : ") + chemin; return QString(); }
    return chemin;
}

// ─────────────────────────────── Fenêtre de choix ───────────────────────────────
bool choisir(QWidget *parent, const Repere &r, QJsonObject &step)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(QString::fromUtf8("Choisir le contour sur le modèle 3D"));
    auto *lay = new QHBoxLayout(&dlg);
    lay->setContentsMargins(4, 4, 4, 4);
    auto *v = new CadView3D(&dlg);
    lay->addWidget(v, 1);

    auto *pan = new QWidget; pan->setFixedWidth(300);
    auto *pl = new QVBoxLayout(pan);
    const QString st = "QPushButton{font-size:11pt;padding:8px;} QRadioButton{font-size:11pt;} QLabel{font-size:10pt;}";
    pan->setStyleSheet(st);
    auto *rbF = new QRadioButton(QString::fromUtf8("Contour fermé\n(un clic = toute la boucle)"));
    auto *rbO = new QRadioButton(QString::fromUtf8("Contour ouvert\n(arête par arête)"));
    pl->addWidget(rbF); pl->addWidget(rbO);
    auto *bExt = new QPushButton(QString::fromUtf8("Contour extérieur de la pièce"));
    auto *bInv = new QPushButton(QString::fromUtf8("⇄  Inverser le sens"));
    auto *bDer = new QPushButton(QString::fromUtf8("Retirer la dernière"));
    auto *bVid = new QPushButton(QString::fromUtf8("Vider"));
    pl->addWidget(bExt); pl->addWidget(bInv); pl->addWidget(bDer); pl->addWidget(bVid);
    // Contours fermés à Z constant (bords des plats et coupes d'un STL...) : choix par niveau
    pl->addWidget(new QLabel(QString::fromUtf8("Contours par niveau (clic = choisir) :")));
    auto *listeNiv = new QListWidget; listeNiv->setMaximumHeight(170);
    pl->addWidget(listeNiv);
    pl->addWidget(new QLabel(QString::fromUtf8("Arêtes (décocher = la chaîne s'arrête avant) :")));
    auto *liste = new QListWidget; pl->addWidget(liste, 1);
    auto *info = new QLabel; info->setWordWrap(true); pl->addWidget(info);
    auto *aide = new QLabel(QString::fromUtf8("D vert = départ, flèches jaunes = sens d'usinage.\n"
                                              "Avec RL et un contour extérieur en sens horaire, la fraise est dehors en avalant (M3)."));
    aide->setWordWrap(true); aide->setStyleSheet("color:#555;font-size:9pt;");
    pl->addWidget(aide);
    auto *bOk = new QPushButton(QString::fromUtf8("✔  Valider"));
    bOk->setStyleSheet("QPushButton{background:#2e8b3a;color:white;font-weight:bold;font-size:12pt;padding:10px;}");
    auto *bAnn = new QPushButton(QString::fromUtf8("Annuler"));
    pl->addWidget(bOk); pl->addWidget(bAnn);
    lay->addWidget(pan);

    QApplication::setOverrideCursor(Qt::WaitCursor);
    v->setDocument(r.doc);
    QApplication::restoreOverrideCursor();
    v->setAxesMachine(r.orient.axe(0), r.orient.axe(1), r.orient.axe(2));
    {   // origine + brut (repère du STEP)
        const QVector3D o = r.orient.versModele(QVector3D(float(r.o[0]), float(r.o[1]), float(r.o[2])));
        const QVector3D a = r.orient.versModele(QVector3D(float(r.bMin[0]), float(r.bMin[1]), float(r.bMin[2])));
        const QVector3D b = r.orient.versModele(QVector3D(float(r.bMax[0]), float(r.bMax[1]), float(r.bMax[2])));
        v->setRepere(o, QVector3D(qMin(a.x(), b.x()), qMin(a.y(), b.y()), qMin(a.z(), b.z())),
                        QVector3D(qMax(a.x(), b.x()), qMax(a.y(), b.y()), qMax(a.z(), b.z())));
    }

    // contour fermé : sens horaire vu de dessus pour une boucle extérieure,
    // trigo pour un trou (RL = fraise du côté de la matière enlevée, en avalant)
    bool reglage = false;
    auto orienterFerme = [&]{
        if (!rbF->isChecked() || reglage) return;
        const QVector<QVector3D> c = v->chaine();
        if (c.size() < 4) return;
        PathD p;
        for (const QVector3D &q : c) { const QVector3D m = r.orient.versMachine(q); p.push_back(PointD(m.x(), m.y())); }
        const double a = Area(p);
        // matière juste à l'intérieur ? (point à 0,3 mm à gauche/droite du milieu du 1er segment)
        bool trou = false;
        {
            const PointD &p0 = p[0], &p1 = p[1];
            double dx = p1.x - p0.x, dy = p1.y - p0.y; const double L = std::hypot(dx, dy);
            if (L > 1e-9) {
                dx /= L; dy /= L;
                const double s = a > 0 ? 1.0 : -1.0;          // intérieur = à gauche si trigo
                const double tx = (p0.x + p1.x) / 2 - dy * 0.3 * s, ty = (p0.y + p1.y) / 2 + dx * 0.3 * s;
                CadDocument dm = r.doc; r.orient.appliquer(dm);
                bool matiere = false;
                for (int t = 0; t + 17 < dm.mesh.size() && !matiere; t += 18) {
                    const float *m = dm.mesh.constData() + t;
                    const double x1 = m[0], y1 = m[1], x2 = m[6], y2 = m[7], x3 = m[12], y3 = m[13];
                    const double d = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3);
                    if (std::fabs(d) < 1e-12) continue;
                    const double l1 = ((y2 - y3) * (tx - x3) + (x3 - x2) * (ty - y3)) / d;
                    const double l2 = ((y3 - y1) * (tx - x3) + (x1 - x3) * (ty - y3)) / d;
                    if (l1 >= 0 && l2 >= 0 && l1 + l2 <= 1) matiere = true;
                }
                trou = !matiere;
            }
        }
        const bool veutTrigo = trou;
        if ((a > 0) != veutTrigo) { reglage = true; v->chaineInverser(); reglage = false; }
    };

    auto majListe = [&]{
        liste->blockSignals(true);
        liste->clear();
        for (int i = 0; i < v->nbAretesChaine(); ++i) {
            auto *it = new QListWidgetItem(QString::fromUtf8("Arête %1   %2 mm").arg(i + 1).arg(v->longueurArete(i), 0, 'f', 2));
            it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
            it->setCheckState(Qt::Checked);
            liste->addItem(it);
        }
        liste->blockSignals(false);
        const QVector<QVector3D> c = v->chaine();
        if (c.size() < 2) { info->setText(QString::fromUtf8("Rien de choisi.")); bOk->setEnabled(false); return; }
        double zb = 1e30, L = 0;
        for (int i = 0; i < c.size(); ++i) {
            zb = qMin(zb, double(versPiece(r, c[i]).z()));
            if (i) L += (c[i] - c[i - 1]).length();
        }
        info->setText(QString::fromUtf8("%1 — %2 points, longueur %3 mm\nZ le plus bas (repère pièce) : %4")
                      .arg(v->chaineFermee() ? QString::fromUtf8("FERMÉ") : QString::fromUtf8("OUVERT"))
                      .arg(c.size()).arg(L, 0, 'f', 1).arg(zb, 0, 'f', 3));
        bOk->setEnabled(true);
    };
    QObject::connect(v, &CadView3D::chaineChanged, &dlg, [&](const QString &){ orienterFerme(); majListe(); });
    // boucles fermées à Z constant reconstruites depuis les arêtes
    QVector<QVector<QVector3D>> boucles;
    {
        const QVector<float> &E = r.doc.edges3d;
        QVector<QVector3D> cur;
        auto finir = [&]{
            if (cur.size() >= 4 && (cur.first() - cur.last()).length() < 1e-4f) {
                bool plat = true;
                for (const QVector3D &q : cur) if (std::fabs(q.z() - cur.first().z()) > 1e-3f) { plat = false; break; }
                if (plat) boucles << cur;
            }
            cur.clear();
        };
        for (int i = 0; i + 5 < E.size(); i += 6) {
            const QVector3D a(E[i], E[i+1], E[i+2]), b(E[i+3], E[i+4], E[i+5]);
            if (!cur.isEmpty() && (cur.last() - a).length() > 1e-5f) finir();
            if (cur.isEmpty()) cur << a;
            cur << b;
            if ((cur.first() - b).length() < 1e-5f && cur.size() > 3) finir();
        }
        finir();
        auto longueur = [](const QVector<QVector3D> &c) { double L = 0; for (int k = 1; k < c.size(); ++k) L += (c[k] - c[k-1]).length(); return L; };
        std::sort(boucles.begin(), boucles.end(), [&](const QVector<QVector3D> &a, const QVector<QVector3D> &b) {
            const double za = versPiece(r, a.first()).z(), zb = versPiece(r, b.first()).z();
            if (std::fabs(za - zb) > 1e-3) return za > zb;
            return longueur(a) > longueur(b);
        });
        for (const QVector<QVector3D> &c : boucles)
            listeNiv->addItem(QString::fromUtf8("Z %1   —   %2 mm").arg(versPiece(r, c.first()).z(), 0, 'f', 3).arg(longueur(c), 0, 'f', 1));
        if (boucles.isEmpty()) listeNiv->addItem(QString::fromUtf8("(aucun)"));
    }
    QObject::connect(listeNiv, &QListWidget::currentRowChanged, &dlg, [&](int row){
        if (row < 0 || row >= boucles.size()) return;
        rbF->blockSignals(true); rbF->setChecked(true); rbF->blockSignals(false);
        v->setModeChaine(true, true);
        v->setChaine(boucles[row], true);
        orienterFerme();
        majListe();
    });
    QObject::connect(liste, &QListWidget::itemChanged, &dlg, [&](QListWidgetItem *it){
        if (it->checkState() == Qt::Checked) return;
        v->chaineGarder(liste->row(it));
    });
    QObject::connect(rbF, &QRadioButton::toggled, &dlg, [&](bool on){ v->chaineVider(); v->setModeChaine(true, on); });
    QObject::connect(bExt, &QPushButton::clicked, &dlg, [&]{
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const QVector<QVector3D> c = contourExterieur(r);
        QApplication::restoreOverrideCursor();
        reglage = true;
        rbF->blockSignals(true); rbF->setChecked(true); rbF->blockSignals(false);
        v->setModeChaine(true, true);
        v->setChaine(c, true);
        reglage = false;
        majListe();
    });
    QObject::connect(bInv, &QPushButton::clicked, &dlg, [&]{ reglage = true; v->chaineInverser(); reglage = false; majListe(); });
    QObject::connect(bDer, &QPushButton::clicked, &dlg, [&]{ v->chaineRetirerDerniere(); });
    QObject::connect(bVid, &QPushButton::clicked, &dlg, [&]{ v->chaineVider(); });
    QObject::connect(bOk, &QPushButton::clicked, &dlg, &QDialog::accept);
    QObject::connect(bAnn, &QPushButton::clicked, &dlg, &QDialog::reject);

    // chaîne déjà choisie
    const bool ferme0 = step["ferme"].toBool(true);
    (ferme0 ? rbF : rbO)->setChecked(true);
    v->setModeChaine(true, ferme0);
    reglage = true;
    v->setChaine(depuisJson(step["pts"].toArray()), ferme0);
    reglage = false;
    majListe();
    v->vueDessus();

    dlg.resize(1300, 800);
    dlg.setWindowState(Qt::WindowMaximized);
    if (dlg.exec() != QDialog::Accepted) return false;
    const QVector<QVector3D> c = v->chaine();
    if (c.size() < 2) return false;
    step["pts"] = versJson(c);
    step["ferme"] = v->chaineFermee();
    step["fichier"] = r.doc.filePath;
    return true;
}

} // namespace Contour3D
