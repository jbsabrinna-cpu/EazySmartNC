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
//                  C:/cncm/cncmcfg.xml : 20 = pouces, 21 = mm)
//    Millimètres / Pouces : forcé
// ═══════════════════════════════════════════════════════════════
#include <QSettings>
#include <QFile>
#include <QRegularExpression>
#include <QString>

namespace Unites {

enum Mode { Automatique = 0, Millimetres = 1, Pouces = 2 };

inline Mode mode()
{
    const int m = QSettings("EazyNC", "EazyNC").value("unites/mode", int(Automatique)).toInt();
    return (m >= 0 && m <= 2) ? Mode(m) : Automatique;
}
inline void setMode(Mode m) { QSettings("EazyNC", "EazyNC").setValue("unites/mode", int(m)); }

// Unité de CNC12 : 20 = pouces, 21 = mm, 0 = inconnue (fichier absent)
inline int uniteCnc12()
{
    QFile f(QStringLiteral("C:/cncm/cncmcfg.xml"));
    if (!f.open(QIODevice::ReadOnly)) return 0;
    const QString s = QString::fromUtf8(f.readAll());
    static const QRegularExpression re(R"x(v300_DefaultUnitsOfMeasure\s*=\s*"(\d+)")x");
    const auto m = re.match(s);
    if (!m.hasMatch()) return 0;
    const int v = m.captured(1).toInt();
    return (v == 20 || v == 21) ? v : 0;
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
    if (k != 1.0) { s.xMin *= k; s.xMax *= k; s.yMin *= k; s.yMax *= k; s.zMin *= k; s.zMax *= k; }
    return s;
}

} // namespace Unites

#endif // UNITES_H
