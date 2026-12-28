#pragma execution_character_set("utf-8")
#include "cnc12dossier.h"
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QMutex>
#ifdef Q_OS_WIN
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace Cnc12 {

static const char *PREFIXES[] = { "cncm", "cncr", "cnct" };

static QSettings reglages() { return QSettings("EazyNC", "EazyNC"); }

QString prefixeDe(const QString &d)
{
    if (d.isEmpty()) return {};
    for (const char *p : PREFIXES)
        if (QFileInfo::exists(QDir(d).filePath(QString::fromLatin1(p) + ".exe")))
            return QString::fromLatin1(p);
    return {};
}

bool estExeCnc12(const QString &nomFichier)
{
    for (const char *p : PREFIXES)
        if (nomFichier.compare(QString::fromLatin1(p) + ".exe", Qt::CaseInsensitive) == 0) return true;
    return false;
}

// Dossier du CNC12 qui tourne (chemin de son programme), "" sinon
static QString dossierEnCours()
{
#ifdef Q_OS_WIN
    QString r;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return r;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && r.isEmpty(); ok = Process32NextW(snap, &pe)) {
        if (!estExeCnc12(QString::fromWCharArray(pe.szExeFile))) continue;
        HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
        if (!p) continue;
        wchar_t chemin[MAX_PATH] = {0}; DWORD n = MAX_PATH;
        if (QueryFullProcessImageNameW(p, 0, chemin, &n))
            r = QFileInfo(QString::fromWCharArray(chemin)).absolutePath();
        CloseHandle(p);
    }
    CloseHandle(snap);
    return r;
#else
    return {};
#endif
}

struct Etat { QString dossier, prefixe; bool calcule = false; };
static Etat g_etat;
static QMutex g_mutex;

static void calculer()
{
    QString d, p;
    const QString choisi = dossierChoisi();
    if (!choisi.isEmpty() && !prefixeDe(choisi).isEmpty()) d = choisi;
    if (d.isEmpty()) d = dossierEnCours();
    if (d.isEmpty())
        for (const char *x : PREFIXES) {
            const QString c = QStringLiteral("C:/") + QString::fromLatin1(x);
            if (!prefixeDe(c).isEmpty()) { d = c; break; }
        }
    if (d.isEmpty()) d = choisi.isEmpty() ? QStringLiteral("C:/cncm") : choisi;
    d = QDir::fromNativeSeparators(QDir::cleanPath(d));
    p = prefixeDe(d);
    if (p.isEmpty()) {
        // pas de programme CNC12 : deviner d'après le nom du dossier (cncr…)
        const QString nom = QFileInfo(d).fileName().toLower();
        p = (nom == "cncr" || nom == "cnct") ? nom : QStringLiteral("cncm");
    }
    g_etat.dossier = d;
    g_etat.prefixe = p;
    g_etat.calcule = true;
}

static const Etat &etat()
{
    QMutexLocker l(&g_mutex);
    if (!g_etat.calcule) calculer();
    return g_etat;
}

QString dossier()      { return etat().dossier; }
QString dossierNatif() { return QDir::toNativeSeparators(dossier()); }
QString chemin(const QString &relatif) { return dossier() + "/" + relatif; }
QString prefixe()      { return etat().prefixe; }
QString nomExe()       { return prefixe() + ".exe"; }
QString exe()          { return chemin(nomExe()); }
// 28/12/2026 (vérifié sur CNC12 Router 5.42.10) : seul le programme change de
// nom (cncr.exe) ; la configuration garde les noms cncmcfg.xml et cncm.prm.xml.
QString fichierCfg()   { return chemin(QStringLiteral("cncmcfg.xml")); }
QString fichierPrm()   { return chemin(QStringLiteral("cncm.prm.xml")); }
bool present()         { return QFileInfo::exists(exe()); }

Version version()
{
    const QString p = prefixe();
    if (p == "cncm") return Version::Fraisage;
    if (p == "cncr") return Version::Router;
    if (p == "cnct") return Version::Tour;
    return Version::Inconnue;
}
bool estRouter()   { return version() == Version::Router; }
bool estFraisage() { return version() == Version::Fraisage; }

QString nomVersion()
{
    switch (version()) {
    case Version::Fraisage: return QString::fromUtf8("CNC12 fraisage");
    case Version::Router:   return QStringLiteral("CNC12 Router");
    case Version::Tour:     return QStringLiteral("CNC12 tour");
    default:                return QStringLiteral("CNC12");
    }
}

QString dossierChoisi() { return reglages().value("cnc12/dossier").toString(); }

void definirDossier(const QString &d)
{
    QSettings s = reglages();
    if (d.isEmpty()) s.remove("cnc12/dossier");
    else s.setValue("cnc12/dossier", QDir::fromNativeSeparators(d));
    // Pas de recalcul ici : la liaison, la DLL et les fichiers ont été pris au
    // démarrage ; le nouveau dossier sert au prochain démarrage d'EazyNC.
}

// 28/12/2026 : au démarrage seulement (avant la liaison) : le choix de
// l'utilisateur (fraisage ou Router) est pris tout de suite
void recalculer()
{
    QMutexLocker l(&g_mutex);
    g_etat.calcule = false;
}

QStringList dossiersInstalles()
{
    QStringList r;
    for (const char *x : PREFIXES) {
        const QString c = QStringLiteral("C:/") + QString::fromLatin1(x);
        if (prefixeDe(c) == QString::fromLatin1(x)) r << c;
    }
    return r;
}

} // namespace Cnc12
