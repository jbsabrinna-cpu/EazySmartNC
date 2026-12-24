#ifndef TARAUDSNORMES_H
#define TARAUDSNORMES_H
// ═══════════════════════════════════════════════════════════════
//  Tarauds normalisés : métriques et pouces
//
//  Le pas est toujours gardé en mm (pas pouce = 25,4 / filets par pouce).
//  F = pas × S est calculé en mm/min puis, en mode pouces, sorti en
//  pouces/min par la conversion du G-code (F = S / filets par pouce).
// ═══════════════════════════════════════════════════════════════
#include <QString>
#include <QStringList>
#include <QVector>
#include <QRegularExpression>
#include "translator.h"
#include <QComboBox>
#include <QHash>

namespace Tarauds {

struct Taraud {
    QString nom;      // désignation enregistrée dans le bloc : "M8", "M10×1", "1/4-20 UNC", "G 1/2"…
    double  pasMm;    // pas en mm
    double  tpi;      // filets par pouce (0 = filetage métrique)
};

struct Norme {
    QString code;     // "M", "MF", "UNC"…
    QString titre;    // texte du choix (traduit par le dictionnaire)
    QVector<Taraud> tarauds;
};

inline Taraud mm(const QString &nom, double pas)   { return { nom, pas, 0.0 }; }
inline Taraud tpi(const QString &nom, double n)    { return { nom, 25.4 / n, n }; }

inline const QVector<Norme> &normes()
{
    static const QVector<Norme> n = [] {
        QVector<Norme> v;
        // ISO métrique, pas gros (ISO 261 / 262)
        v.append({ "M", QString::fromUtf8("ISO métrique pas gros (M)"), {
            mm("M1", 0.25), mm("M1.2", 0.25), mm("M1.4", 0.3), mm("M1.6", 0.35), mm("M2", 0.4),
            mm("M2.5", 0.45), mm("M3", 0.5), mm("M3.5", 0.6), mm("M4", 0.7), mm("M5", 0.8),
            mm("M6", 1.0), mm("M7", 1.0), mm("M8", 1.25), mm("M10", 1.5), mm("M12", 1.75),
            mm("M14", 2.0), mm("M16", 2.0), mm("M18", 2.5), mm("M20", 2.5), mm("M22", 2.5),
            mm("M24", 3.0), mm("M27", 3.0), mm("M30", 3.5), mm("M33", 3.5), mm("M36", 4.0),
            mm("M39", 4.0), mm("M42", 4.5), mm("M45", 4.5), mm("M48", 5.0), mm("M52", 5.0),
            mm("M56", 5.5), mm("M60", 5.5), mm("M64", 6.0) } });
        // ISO métrique, pas fin
        auto f = [](int d, double p) {
            return mm(QString::fromUtf8("M%1×%2").arg(d).arg(p), p);
        };
        v.append({ "MF", QString::fromUtf8("ISO métrique pas fin (MF)"), {
            mm(QString::fromUtf8("M3×0.35"), 0.35), mm(QString::fromUtf8("M4×0.5"), 0.5),
            mm(QString::fromUtf8("M5×0.5"), 0.5), mm(QString::fromUtf8("M6×0.75"), 0.75),
            f(8, 0.75), f(8, 1.0), f(10, 0.75), f(10, 1.0), f(10, 1.25), f(12, 1.0), f(12, 1.25), f(12, 1.5),
            f(14, 1.0), f(14, 1.25), f(14, 1.5), f(16, 1.0), f(16, 1.5), f(18, 1.0), f(18, 1.5), f(18, 2.0),
            f(20, 1.0), f(20, 1.5), f(20, 2.0), f(22, 1.0), f(22, 1.5), f(22, 2.0), f(24, 1.0), f(24, 1.5),
            f(24, 2.0), f(27, 1.5), f(27, 2.0), f(30, 1.5), f(30, 2.0), f(30, 3.0), f(33, 2.0), f(36, 1.5),
            f(36, 2.0), f(36, 3.0), f(42, 2.0), f(42, 3.0), f(48, 2.0), f(48, 3.0) } });
        // Unifié américain, pas gros (UNC)
        v.append({ "UNC", QString::fromUtf8("Unifié pas gros (UNC)"), {
            tpi("#1-64 UNC", 64), tpi("#2-56 UNC", 56), tpi("#3-48 UNC", 48), tpi("#4-40 UNC", 40),
            tpi("#5-40 UNC", 40), tpi("#6-32 UNC", 32), tpi("#8-32 UNC", 32), tpi("#10-24 UNC", 24),
            tpi("#12-24 UNC", 24), tpi("1/4-20 UNC", 20), tpi("5/16-18 UNC", 18), tpi("3/8-16 UNC", 16),
            tpi("7/16-14 UNC", 14), tpi("1/2-13 UNC", 13), tpi("9/16-12 UNC", 12), tpi("5/8-11 UNC", 11),
            tpi("3/4-10 UNC", 10), tpi("7/8-9 UNC", 9), tpi("1-8 UNC", 8), tpi("1 1/8-7 UNC", 7),
            tpi("1 1/4-7 UNC", 7), tpi("1 3/8-6 UNC", 6), tpi("1 1/2-6 UNC", 6), tpi("1 3/4-5 UNC", 5),
            tpi("2-4.5 UNC", 4.5) } });
        // Unifié américain, pas fin (UNF)
        v.append({ "UNF", QString::fromUtf8("Unifié pas fin (UNF)"), {
            tpi("#0-80 UNF", 80), tpi("#1-72 UNF", 72), tpi("#2-64 UNF", 64), tpi("#3-56 UNF", 56),
            tpi("#4-48 UNF", 48), tpi("#5-44 UNF", 44), tpi("#6-40 UNF", 40), tpi("#8-36 UNF", 36),
            tpi("#10-32 UNF", 32), tpi("#12-28 UNF", 28), tpi("1/4-28 UNF", 28), tpi("5/16-24 UNF", 24),
            tpi("3/8-24 UNF", 24), tpi("7/16-20 UNF", 20), tpi("1/2-20 UNF", 20), tpi("9/16-18 UNF", 18),
            tpi("5/8-18 UNF", 18), tpi("3/4-16 UNF", 16), tpi("7/8-14 UNF", 14), tpi("1-12 UNF", 12),
            tpi("1 1/8-12 UNF", 12), tpi("1 1/4-12 UNF", 12), tpi("1 3/8-12 UNF", 12), tpi("1 1/2-12 UNF", 12) } });
        // Unifié américain, extra fin (UNEF)
        v.append({ "UNEF", QString::fromUtf8("Unifié extra fin (UNEF)"), {
            tpi("#12-32 UNEF", 32), tpi("1/4-32 UNEF", 32), tpi("5/16-32 UNEF", 32), tpi("3/8-32 UNEF", 32),
            tpi("7/16-28 UNEF", 28), tpi("1/2-28 UNEF", 28), tpi("9/16-24 UNEF", 24), tpi("5/8-24 UNEF", 24),
            tpi("11/16-24 UNEF", 24), tpi("3/4-20 UNEF", 20), tpi("13/16-20 UNEF", 20), tpi("7/8-20 UNEF", 20),
            tpi("15/16-20 UNEF", 20), tpi("1-20 UNEF", 20) } });
        // Whitworth (BSW / BSF)
        v.append({ "BSW", QString::fromUtf8("Whitworth pas gros (BSW)"), {
            tpi("1/8 BSW", 40), tpi("3/16 BSW", 24), tpi("1/4 BSW", 20), tpi("5/16 BSW", 18),
            tpi("3/8 BSW", 16), tpi("7/16 BSW", 14), tpi("1/2 BSW", 12), tpi("9/16 BSW", 12),
            tpi("5/8 BSW", 11), tpi("3/4 BSW", 10), tpi("7/8 BSW", 9), tpi("1 BSW", 8),
            tpi("1 1/8 BSW", 7), tpi("1 1/4 BSW", 7), tpi("1 1/2 BSW", 6) } });
        v.append({ "BSF", QString::fromUtf8("Whitworth pas fin (BSF)"), {
            tpi("3/16 BSF", 32), tpi("7/32 BSF", 28), tpi("1/4 BSF", 26), tpi("9/32 BSF", 26),
            tpi("5/16 BSF", 22), tpi("3/8 BSF", 20), tpi("7/16 BSF", 18), tpi("1/2 BSF", 16),
            tpi("9/16 BSF", 16), tpi("5/8 BSF", 14), tpi("3/4 BSF", 12), tpi("7/8 BSF", 11),
            tpi("1 BSF", 10) } });
        // Gaz cylindrique (BSPP, ISO 228 « G ») et conique (BSPT, ISO 7 « R / Rc »)
        v.append({ "G", QString::fromUtf8("Gaz cylindrique (G / BSPP)"), {
            tpi("G 1/16", 28), tpi("G 1/8", 28), tpi("G 1/4", 19), tpi("G 3/8", 19), tpi("G 1/2", 14),
            tpi("G 5/8", 14), tpi("G 3/4", 14), tpi("G 7/8", 14), tpi("G 1", 11), tpi("G 1 1/4", 11),
            tpi("G 1 1/2", 11), tpi("G 2", 11) } });
        v.append({ "R", QString::fromUtf8("Gaz conique (Rc / BSPT)"), {
            tpi("Rc 1/16", 28), tpi("Rc 1/8", 28), tpi("Rc 1/4", 19), tpi("Rc 3/8", 19), tpi("Rc 1/2", 14),
            tpi("Rc 3/4", 14), tpi("Rc 1", 11), tpi("Rc 1 1/4", 11), tpi("Rc 1 1/2", 11), tpi("Rc 2", 11) } });
        // Américain conique (NPT / NPTF)
        v.append({ "NPT", QString::fromUtf8("Américain conique (NPT / NPTF)"), {
            tpi("1/16 NPT", 27), tpi("1/8 NPT", 27), tpi("1/4 NPT", 18), tpi("3/8 NPT", 18),
            tpi("1/2 NPT", 14), tpi("3/4 NPT", 14), tpi("1 NPT", 11.5), tpi("1 1/4 NPT", 11.5),
            tpi("1 1/2 NPT", 11.5), tpi("2 NPT", 11.5) } });
        // Américain cylindrique gaz (NPS / NPSM)
        v.append({ "NPS", QString::fromUtf8("Américain cylindrique (NPS / NPSM)"), {
            tpi("1/8 NPS", 27), tpi("1/4 NPS", 18), tpi("3/8 NPS", 18), tpi("1/2 NPS", 14),
            tpi("3/4 NPS", 14), tpi("1 NPS", 11.5), tpi("1 1/4 NPS", 11.5), tpi("1 1/2 NPS", 11.5),
            tpi("2 NPS", 11.5) } });
        // Presse-étoupe (Pg, DIN 40430)
        v.append({ "PG", QString::fromUtf8("Presse-étoupe (Pg)"), {
            tpi("Pg7", 20), tpi("Pg9", 18), tpi("Pg11", 18), tpi("Pg13.5", 18), tpi("Pg16", 18),
            tpi("Pg21", 16), tpi("Pg29", 16), tpi("Pg36", 16), tpi("Pg42", 16), tpi("Pg48", 16) } });
        return v;
    }();
    return n;
}

// Norme et index d'un taraud enregistré (anciens blocs : « M8 »…)
inline bool trouver(const QString &nom, int &iNorme, int &iTaraud)
{
    const auto &n = normes();
    for (int a = 0; a < n.size(); ++a)
        for (int b = 0; b < n[a].tarauds.size(); ++b)
            if (n[a].tarauds[b].nom == nom) { iNorme = a; iTaraud = b; return true; }
    return false;
}

// Texte d'un choix : « M8 — pas 1.25 mm », « 1/4-20 UNC — 20 filets/pouce (1.27 mm) »
inline QString texte(const Taraud &t)
{
    if (t.tpi > 0)
        return trf(QString::fromUtf8("%1  —  %2 filets/pouce (%3 mm)"))
            .arg(t.nom).arg(t.tpi).arg(QString::number(t.pasMm, 'f', 4).remove(QRegularExpression("0+$")));
    return trf(QString::fromUtf8("%1  —  pas %2 mm")).arg(t.nom).arg(t.pasMm);
}

// Ø nominal (mm) d'un filetage normalisé — pour le fraisage de filet.
//  M / MF : le nombre après M · #n : (0,060 + 0,013 n) pouce
//  UNC / UNF / UNEF / BSW / BSF : la fraction en pouces
//  G / Rc, NPT / NPS, Pg : Ø extérieur des tables
inline double fractionPouces(QString t)
{
    t = t.trimmed();
    double v = 0.0;
    for (const QString &p : t.split(' ', Qt::SkipEmptyParts)) {
        if (p.contains('/')) {
            const QStringList f = p.split('/');
            if (f.size() == 2 && f[1].toDouble() > 0) v += f[0].toDouble() / f[1].toDouble();
        } else v += p.toDouble();
    }
    return v;
}
inline double diametreMm(const Taraud &t)
{
    const QString n = t.nom.trimmed();
    if (n.startsWith('M')) {
        QString c; for (int i = 1; i < n.size() && (n[i].isDigit() || n[i] == '.'); ++i) c += n[i];
        return c.toDouble();
    }
    if (n.startsWith('#')) {
        QString c; for (int i = 1; i < n.size() && n[i].isDigit(); ++i) c += n[i];
        return (0.060 + 0.013 * c.toInt()) * 25.4;
    }
    static const QHash<QString, double> gaz = {        // G / Rc (ISO 228 / ISO 7), mm
        {"1/16", 7.723}, {"1/8", 9.728}, {"1/4", 13.157}, {"3/8", 16.662}, {"1/2", 20.955}, {"5/8", 22.911},
        {"3/4", 26.441}, {"7/8", 30.201}, {"1", 33.249}, {"1 1/4", 41.910}, {"1 1/2", 47.803}, {"2", 59.614} };
    static const QHash<QString, double> npt = {        // NPT / NPS : Ø extérieur du tube, pouces
        {"1/16", 0.3125}, {"1/8", 0.405}, {"1/4", 0.540}, {"3/8", 0.675}, {"1/2", 0.840}, {"3/4", 1.050},
        {"1", 1.315}, {"1 1/4", 1.660}, {"1 1/2", 1.900}, {"2", 2.375} };
    static const QHash<QString, double> pg = {
        {"Pg7", 12.5}, {"Pg9", 15.2}, {"Pg11", 18.6}, {"Pg13.5", 20.4}, {"Pg16", 22.5},
        {"Pg21", 28.3}, {"Pg29", 37.0}, {"Pg36", 47.0}, {"Pg42", 54.0}, {"Pg48", 59.3} };
    if (n.startsWith("G ")) return gaz.value(n.mid(2).trimmed());
    if (n.startsWith("Rc ")) return gaz.value(n.mid(3).trimmed());
    if (n.endsWith("NPT") || n.endsWith("NPS")) return npt.value(n.left(n.size() - 3).trimmed()) * 25.4;
    if (n.startsWith("Pg")) return pg.value(n);
    QString taille = n.contains('-') ? n.section('-', 0, 0) : n.section(' ', 0, -2);
    return fractionPouces(taille) * 25.4;
}

// Remplit une liste avec les filetages d'une norme (+ « Pas libre » à la fin).
//  donnée = pas en mm, UserRole+1 = nom, UserRole+2 = Ø nominal en mm
inline void remplirCombo(QComboBox *cb, int iNorme)
{
    if (!cb) return;
    const QSignalBlocker b(cb);
    cb->clear();
    const auto &n = normes();
    if (iNorme >= 0 && iNorme < n.size())
        for (const auto &t : n[iNorme].tarauds) {
            cb->addItem(texte(t), t.pasMm);
            cb->setItemData(cb->count() - 1, t.nom, Qt::UserRole + 1);
            cb->setItemData(cb->count() - 1, diametreMm(t), Qt::UserRole + 2);
        }
    cb->addItem(trf(QString::fromUtf8("Pas libre (pas fin…)")), 0.0);
}

} // namespace Tarauds

#endif // TARAUDSNORMES_H
