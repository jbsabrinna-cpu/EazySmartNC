#ifndef UNITES_H
#define UNITES_H
// ═══════════════════════════════════════════════════════════════
//  Unités du G-code : millimètres (G21) ou pouces (G20)
//
//  EazySmartNC calcule toujours en millimètres. En mode pouces, le
//  G-code généré est converti à la sortie (cotes /25,4, avances en
//  pouces/min, G20) pour une machine réglée en pouces dans CNC12.
//
//  Réglage (Configuration → Unités) :
//    Automatique : suit CNC12 (v300_DefaultUnitsOfMeasure de
//                  cncmcfg.xml du dossier de CNC12 (C:/cncm ou C:/cncr) : 20 = pouces, 21 = mm)
//    Millimètres / Pouces : forcé
// ═══════════════════════════════════════════════════════════════
#include "cnc12dossier.h"
#include <QSettings>
#include <QFile>
#include <QRegularExpression>
#include <QString>
#include <cmath>
#include <algorithm>
#include <QJsonObject>
#include <QJsonArray>
#include <QSet>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QAbstractButton>
#include <QDoubleSpinBox>
#include <QComboBox>

namespace Unites {

enum Mode { Automatique = 0, Millimetres = 1, Pouces = 2 };

inline int &cacheCnc12() { static int c = -1; return c; }   // unité de CNC12 lue une fois

inline Mode mode()
{
    const int m = QSettings("EazyNC", "EazyNC").value("unites/mode", int(Automatique)).toInt();
    return (m >= 0 && m <= 2) ? Mode(m) : Automatique;
}
inline void setMode(Mode m) { QSettings("EazyNC", "EazyNC").setValue("unites/mode", int(m)); cacheCnc12() = -1; }

// Unité de CNC12 : 20 = pouces, 21 = mm, 0 = inconnue (fichier absent)
inline int lireUniteCnc12();
inline int uniteCnc12()
{
    int &c = cacheCnc12();
    if (c < 0) c = lireUniteCnc12();
    return c;
}
inline int lireUniteCnc12()
{
    QFile f(Cnc12::fichierCfg());
    if (!f.open(QIODevice::ReadOnly)) return 0;
    const QString s = QString::fromUtf8(f.readAll());
    static const QRegularExpression re(R"x(v300_DefaultUnitsOfMeasure\s*=\s*"(\d+)")x");
    const auto m = re.match(s);
    if (!m.hasMatch()) return 0;
    const int v = m.captured(1).toInt();
    return (v == 20 || v == 21) ? v : 0;
}

// Les valeurs lues dans CNC12 (positions, avance) sont-elles en pouces ?
inline bool cncPouces() { return uniteCnc12() == 20; }
// Texte d'unité de la machine (CNC12) : mm/min -> in/min… si la machine est en pouces
inline QString texteCnc(QString t)
{
    if (!cncPouces()) return t;
    t.replace(QLatin1String("mm/min"), QLatin1String("in/min")).replace(QLatin1String("(mm)"), QLatin1String("(in)"))
     .replace(QLatin1String("mm/m"), QLatin1String("in/m"));
    return t;
}

// Le G-code sort-il en pouces ?
inline bool pouces()
{
    switch (mode()) {
    case Pouces:      return true;
    case Millimetres: return false;
    default:          return uniteCnc12() == 20;
    }
}

constexpr double MM_PAR_POUCE = 25.4;

// Facteur vers le mm d'un G-code lu : 25,4 si le programme est en pouces
// (G20 avant G21), sinon 1. Lignes = tout conteneur d'éléments ayant .code.
template <class Lignes>
inline double facteurMm(const Lignes &lignes)
{
    static const QRegularExpression reG20(R"(\bG0*20\b)"), reG21(R"(\bG0*21\b)");
    for (const auto &l : lignes) {
        QString c = l.code; const int p = c.indexOf('('); if (p >= 0) c.truncate(p);
        const int sc = c.indexOf(';'); if (sc >= 0) c.truncate(sc);
        if (reG20.match(c).hasMatch()) return MM_PAR_POUCE;
        if (reG21.match(c).hasMatch()) return 1.0;
    }
    return 1.0;
}
template <class Stock>
inline Stock stockEnMm(Stock s, double k)
{
    if (k != 1.0) { s.xMin *= k; s.xMax *= k; s.yMin *= k; s.yMax *= k; s.zMin *= k; s.zMax *= k; }   // martyr : commentaire du G-code, toujours en mm
    return s;
}

// ── Saisie dans les blocs ─────────────────────────────────────
//  Les blocs gardent tout en mm (fichier .enc, calculs, G-code).
//  En pouces, les valeurs sont converties à l'ouverture d'un bloc
//  (mm → pouces) et à l'enregistrement (pouces → mm).
constexpr double PIEDS_PAR_METRE = 3.280839895;

// Texte d'une cote (en mm) dans l'unité affichée : 3 décimales en mm, 4 en pouces
inline QString nb(double mm, int decMm = 3)
{
    return pouces() ? QString::number(mm / MM_PAR_POUCE, 'f', decMm + 1) : QString::number(mm, 'f', decMm);
}
inline QString lg() { return pouces() ? QStringLiteral("in") : QStringLiteral("mm"); }

// Valeur lue dans une case (unité affichée) -> mm. Si elle correspond encore à
// l'ancienne valeur mm (affichée arrondie), l'ancienne est gardée exacte.
inline double lireMm(double affiche, double ancienMm)
{
    if (!pouces()) return affiche;
    if (std::fabs(ancienMm / MM_PAR_POUCE - affiche) <= std::max(6e-5, std::fabs(affiche) * 1e-5)) return ancienMm;
    return affiche * MM_PAR_POUCE;
}

// mm (ou mm/min, mm/tr, mm/dent) → unité affichée
inline double aff(double mm) { return pouces() ? mm / MM_PAR_POUCE : mm; }
// unité affichée → mm
inline double mm(double v)  { return pouces() ? v * MM_PAR_POUCE : v; }

// Clés des données de blocs qui sont des longueurs ou des avances
inline const QSet<QString> &clesLongueur()
{
    static const QSet<QString> k = {
        // cotes, profondeurs, passes, surépaisseurs, sécurité
        "DL", "DR", "Routil2", "approche", "sautBride", "zLiaison", "profondeur", "profPasse",
        "passeFinition", "passeMin", "reductionPasse", "profBriseCopeaux", "retraitBriseCopeaux",
        "degagement", "tarPasse", "surepLat", "surepProf", "surepFinLat", "surepFinProf", "surepFin",
        "correction", "diametre", "diametreAvant", "diametreFini", "pasHelicoidal", "zSurface",
        "largeur", "longueur", "rayonAngle", "rayonEntreeSortie", "rainApprocheLat", "surfApprocheLat", "tenBrutL", "tenBrutW", "tenApprocheLat",
        "posX", "posY", "posZ", "x", "y", "z", "origineX", "origineY", "origineZ", "entreeX", "entreeY",
        "paramEntree", "paramSortie", "distAux", "filChProf", "filChDecal",
        "cercleCX", "cercleCY", "cercleRayon", "cercleZ", "grilleOX", "grilleOY", "grilleOZ",
        "grillePasX", "grillePasY", "ligneP1X", "ligneP1Y", "ligneP2X", "ligneP2Y",
        // avances (mm/min, mm/tr, mm/dent : toutes ÷ 25,4)
        "avanceVal", "avanceFin", "avanceFinition", "descenteVal", "pendulVal", "avanceLiaison",
        "positionnementF", "avancePlongee", "avancePrepos", "avanceRetrait", "filAvApproche", "filChAvance",
        // BLK FORM
        "xMinus", "xPlus", "yMinus", "yPlus", "zMinus", "zPlus", "zSautBride", "zApproche", "martyr", "martyrEp", "martyrX", "martyrY", "martyrL", "martyrW" };
    return k;
}

// Convertit les données d'un bloc : versAffichage = mm → pouces, sinon pouces → mm.
// Ne fait rien en mm. enPouces : l'unité dans laquelle l'éditeur affiche (ou affichait) le bloc.
inline QJsonObject convertirBloc(const QJsonObject &o, bool versAffichage, bool enPouces,
                                 const QJsonObject *origineMm = nullptr)
{
    if (!enPouces) return o;
    const double f   = versAffichage ? 1.0 / MM_PAR_POUCE : MM_PAR_POUCE;
    const double fVc = versAffichage ? PIEDS_PAR_METRE : 1.0 / PIEDS_PAR_METRE;   // m/min ↔ SFM
    // Retour en mm : une valeur que l'utilisateur n'a pas changée garde sa valeur
    // mm exacte (sinon 5 mm -> 0,1969 in -> 5,001 mm à chaque ouverture)
    auto versMm = [&](double affiche, const QJsonValue &ancien, double facteurAff, double tol) {
        if (ancien.isDouble() && std::fabs(ancien.toDouble() * facteurAff - affiche) <= std::max(tol, std::fabs(affiche) * 1e-5))  // affichage à 6 chiffres
            return ancien.toDouble();
        return affiche / facteurAff;
    };
    // Affichage : 4 décimales en pouces (la valeur mm exacte est gardée au retour)
    auto arr = [](double v, double pas) { return std::round(v / pas) * pas; };
    QJsonObject r = o;
    for (auto it = r.begin(); it != r.end(); ++it) {
        if (!clesLongueur().contains(it.key()) || !it.value().isDouble()) continue;
        if (!versAffichage && origineMm)
            it.value() = versMm(it.value().toDouble(), origineMm->value(it.key()), 1.0 / MM_PAR_POUCE, 6e-5);
        else
            it.value() = versAffichage ? arr(it.value().toDouble() * f, 1e-4) : it.value().toDouble() * f;
    }
    if (r.value("spindleByVc").toBool() && r.value("spindleVal").isDouble()) {
        if (!versAffichage && origineMm && origineMm->value("spindleByVc").toBool())
            r["spindleVal"] = versMm(r.value("spindleVal").toDouble(), origineMm->value("spindleVal"), PIEDS_PAR_METRE, 6e-3);
        else
            r["spindleVal"] = versAffichage ? arr(r.value("spindleVal").toDouble() * fVc, 1e-2)
                                            : r.value("spindleVal").toDouble() * fVc;
    }
    auto tableau = [&](const char *cle, std::initializer_list<const char *> champs) {
        if (!r.value(cle).isArray()) return;
        QJsonArray a = r.value(cle).toArray();
        const QJsonArray av = origineMm ? origineMm->value(cle).toArray() : QJsonArray();
        for (int i = 0; i < a.size(); ++i) {
            if (!a[i].isObject()) continue;
            QJsonObject e = a[i].toObject();
            const QJsonObject eo = i < av.size() ? av[i].toObject() : QJsonObject();
            for (const char *c : champs) {
                if (!e.value(c).isDouble()) continue;
                if (!versAffichage && origineMm) e[c] = versMm(e.value(c).toDouble(), eo.value(c), 1.0 / MM_PAR_POUCE, 6e-5);
                else                             e[c] = versAffichage ? arr(e.value(c).toDouble() * f, 1e-4)
                                                                      : e.value(c).toDouble() * f;
            }
            a[i] = e;
        }
        r[cle] = a;
    };
    tableau("tableauPts", { "x", "y", "z" });
    tableau("pocList",    { "profondeur", "zDepart" });
    return r;
}

inline QJsonObject convertirBloc(const QJsonObject &o, bool versAffichage)
{
    return convertirBloc(o, versAffichage, pouces());
}

// Unités écrites dans un texte (étiquettes, aides des cases) : mm → in…
inline QString texte(QString t)
{
    if (!pouces() || t.isEmpty()) return t;
    static const QRegularExpression reMmMin(R"((?<![\w/])mm/min\b)"), reMmTr(R"((?<![\w/])mm/(?:tr|rev)\b)"),
        reMmDent(R"((?<![\w/])mm/(?:dent|tooth)\b)"), reMMin(R"((?<![\w/])m/min\b)"), reMm(R"((?<![\w/])mm\b(?!/))");
    t.replace(reMmMin, "in/min");
    t.replace(reMmTr, "in/rev");
    t.replace(reMmDent, "in/tooth");
    t.replace(reMMin, "SFM");
    t.replace(reMm, "in");
    return t;
}
// Adapte les textes d'une zone (étiquettes, cases, boutons) à l'unité
inline void adapterTextes(QWidget *racine)
{
    if (!racine || !pouces()) return;
    QList<QWidget *> ws = racine->findChildren<QWidget *>();
    ws.prepend(racine);
    for (QWidget *w : ws) {
        if (w->property("uniteFixe").toBool()) continue;   // reste en mm (ex. pas du taraud)
        if (auto *l = qobject_cast<QLabel *>(w)) {
            const QString t = texte(l->text()); if (t != l->text()) l->setText(t);
        } else if (auto *e = qobject_cast<QLineEdit *>(w)) {
            const QString t = texte(e->placeholderText()); if (t != e->placeholderText()) e->setPlaceholderText(t);
        } else if (auto *b = qobject_cast<QAbstractButton *>(w)) {
            const QString t = texte(b->text()); if (t != b->text()) b->setText(t);
        } else if (auto *c = qobject_cast<QComboBox *>(w)) {
            for (int i = 0; i < c->count(); ++i) {
                const QString t = texte(c->itemText(i)); if (t != c->itemText(i)) c->setItemText(i, t);
            }
        }
        const QString tt = texte(w->toolTip()); if (tt != w->toolTip()) w->setToolTip(tt);
    }
}

// Cases numériques (BLK FORM) : décimales et suffixe selon l'unité.
// À appeler AVANT d'y mettre les valeurs (sinon elles sont arrondies).
inline void preparerSpins(QWidget *racine, bool enPouces)
{
    if (!racine) return;
    for (QDoubleSpinBox *sb : racine->findChildren<QDoubleSpinBox *>()) {
        if (!sb->property("decOrig").isValid()) {
            sb->setProperty("decOrig", sb->decimals());
            sb->setProperty("sufOrig", sb->suffix());
        }
        const int dec = sb->property("decOrig").toInt();
        const QString suf = sb->property("sufOrig").toString();
        const bool longueur = suf.contains(QLatin1String("mm")) || sb->property("longueur").toBool();
        if (enPouces && longueur) {
            sb->setDecimals(suf.contains('/') ? 1 : qMax(dec, 4));     // avances : 0,1 in/min ; cotes : 0,0001 in
            QString s2 = suf;
            s2.replace(QLatin1String("mm/min"), QLatin1String("in/min")).replace(QLatin1String("mm"), QLatin1String("in"));
            sb->setSuffix(s2);
        } else {
            sb->setDecimals(dec);
            sb->setSuffix(suf);
        }
    }
}

} // namespace Unites

#endif // UNITES_H
