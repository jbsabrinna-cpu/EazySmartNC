#pragma once
// ═══════════════════════════════════════════════════════════════
//  recents.h — derniers fichiers ouverts + dernier fichier de chaque page
//  Programme, Simulation et Exécution ont chacune leur fichier, gardé
//  d'une session à l'autre (QSettings EazyNC, sur le PC de l'utilisateur).
// ═══════════════════════════════════════════════════════════════
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStringList>

namespace Recents {

constexpr int kMax = 15;

inline QString normaliser(const QString &p) { return QDir::cleanPath(QFileInfo(p).absoluteFilePath()); }

// Derniers programmes ouverts (.enc / .nc), du plus récent au plus ancien ;
// un fichier supprimé ou déplacé disparaît de la liste.
inline QStringList liste()
{
    const QStringList brut = QSettings("EazyNC", "EazyNC").value("recents/fichiers").toStringList();
    QStringList ok;
    for (const QString &p : brut)
        if (QFileInfo::exists(p) && !ok.contains(p, Qt::CaseInsensitive)) ok << p;
    return ok.mid(0, kMax);
}

inline void ajouter(const QString &chemin)
{
    if (chemin.isEmpty() || !QFileInfo::exists(chemin)) return;
    const QString p = normaliser(chemin);
    QStringList l = QSettings("EazyNC", "EazyNC").value("recents/fichiers").toStringList();
    l.removeIf([&](const QString &x){ return x.compare(p, Qt::CaseInsensitive) == 0; });
    l.prepend(p);
    QSettings("EazyNC", "EazyNC").setValue("recents/fichiers", l.mid(0, kMax));
}

// page : "programme", "simulation" ou "execution"
inline QString dernier(const QString &page)
{
    const QString p = QSettings("EazyNC", "EazyNC").value("dernier/" + page).toString();
    return QFileInfo::exists(p) ? p : QString();
}

inline void setDernier(const QString &page, const QString &chemin)
{
    if (chemin.isEmpty()) return;
    QSettings("EazyNC", "EazyNC").setValue("dernier/" + page, normaliser(chemin));
    ajouter(chemin);
}

} // namespace Recents
