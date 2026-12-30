#include "cnc12dossier.h"
#include <QDir>
#include <string>
#include "mpgtourne.h"
#include "modules/centroid_api/centroidbridgewrapper.h"
#include "machinegeo.h"
#include "crashhandler.h"
#include "translator.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QThread>
#include <QtMath>
#include <cmath>
#include <vector>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "hid.lib")
#endif

namespace {
const wchar_t *MPGCLIENT = L"MpgClient.exe";
const double MARGE = 0.5;                 // fins de course : arrêt à 0,5 mm de la limite
const double AVANCE = 2000.0;             // vitesse de rattrapage de la cible (mm/min)

// Sélecteur de pas de la manivelle (octet 4) -> mm par cran
double pasManivelle(unsigned char p)
{
    switch (p) {
    case 0x0D: return 0.001;              // ×1
    case 0x0E: return 0.01;               // ×10
    case 0x0F: return 0.1;                // ×100
    case 0x10: return 1.0;
    default:   return 0.0;
    }
}

// Journal détaillé de la manivelle (appuis, crans, cibles envoyées, DRO machine)
QFile *g_journal = nullptr;
QElapsedTimer g_t0;
void jm(const QString &ligne)
{
    if (!g_journal) {
        g_journal = new QFile(QCoreApplication::applicationDirPath() + "/manivelle_journal.txt");
        g_journal->open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text);
        g_t0.start();
    }
    g_journal->write(QString("%1  %2\n").arg(g_t0.elapsed(), 8).arg(ligne).toUtf8());
    g_journal->flush();
}

QString cheminBoucle()
{
    return QDir::toNativeSeparators(QCoreApplication::applicationDirPath() + "/eazync_mpg.cnc");
}

bool ecrireBoucle()
{
    QFile f(cheminBoucle());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return false;
    f.write("; EazyNC - manivelle tournee : suit la cible machine #29001 #29007 #29008\n"
            "; a la vitesse #29006, fin quand #29003 <> 0 ou Cycle Stop\n"
            "IF #50001\n"
            "#29002 = -1\n"
            "#29011 = #29001\n"
            "#29012 = #29007\n"
            "#29013 = #29008\n"
            "N10\n"
            "IF #50001\n"
            "IF #29003 != 0 THEN GOTO 90\n"
            "IF #29001 != #29011 THEN GOTO 30\n"
            "IF #29007 != #29012 THEN GOTO 30\n"
            "IF #29008 != #29013 THEN GOTO 30\n"
            "G4 P0.01\n"
            "GOTO 10\n"
            "N30\n"
            "#29011 = #29001\n"
            "#29012 = #29007\n"
            "#29013 = #29008\n"
            "G53 X[#29011] Y[#29012] Z[#29013] L[#29006]\n"
            "GOTO 10\n"
            "N90\n"
            "#29002 = -2\n");
    return true;
}
}

MpgTourne::MpgTourne(CentroidBridgeWrapper *bridge, QObject *parent)
    : QObject(parent), m_bridge(bridge)
{
    m_tic.setInterval(20);
    connect(&m_tic, &QTimer::timeout, this, &MpgTourne::tic);
}

MpgTourne::~MpgTourne()
{
    if (m_actif) rendre(QString());
    m_stop = true;
    if (m_th.joinable()) m_th.join();
}

bool MpgTourne::reglageAuto()
{
    return QSettings("EazyNC", "EazyNC").value("mpg/rot3dAuto", false).toBool();
}

void MpgTourne::setReglageAuto(bool on)
{
    QSettings("EazyNC", "EazyNC").setValue("mpg/rot3dAuto", on);
}

// ─── MpgClient.exe (relais de la manivelle sans fil vers CNC12) ───
bool MpgTourne::mpgClientTourne()
{
#ifdef Q_OS_WIN
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{ sizeof(pe) };
    bool trouve = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !trouve; ok = Process32NextW(snap, &pe))
        trouve = _wcsicmp(pe.szExeFile, MPGCLIENT) == 0;
    CloseHandle(snap);
    return trouve;
#else
    return false;
#endif
}

bool MpgTourne::fermerMpgClient()
{
#ifdef Q_OS_WIN
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe{ sizeof(pe) };
        for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe)) {
            if (_wcsicmp(pe.szExeFile, MPGCLIENT) != 0) continue;
            if (HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pe.th32ProcessID)) {
                TerminateProcess(h, 0);
                WaitForSingleObject(h, 1500);
                CloseHandle(h);
            }
        }
        CloseHandle(snap);
    }
    for (int i = 0; i < 15 && mpgClientTourne(); ++i) QThread::msleep(100);
    const bool ok = !mpgClientTourne();
    CrashHandler::journal(QString("Manivelle tournee : MpgClient %1").arg(ok ? "ferme" : "TOUJOURS LA"));
    return ok;
#else
    return false;
#endif
}

bool MpgTourne::lancerMpgClient()
{
#ifdef Q_OS_WIN
    if (mpgClientTourne()) return true;
    CrashHandler::journal("Manivelle : lancement de MpgClient...");   // 30/12/2026 : trace avant (gel du PC chez Jb)
    std::wstring cmd = QDir::toNativeSeparators(Cnc12::chemin("MpgClient.exe")).toStdWString();
    const std::wstring dir = Cnc12::dossierNatif().toStdWString();
    STARTUPINFOW si{ sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                                   dir.c_str(), &si, &pi);
    if (ok) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
    for (int i = 0; i < 20 && !mpgClientTourne(); ++i) QThread::msleep(100);
    const bool tourne = mpgClientTourne();
    CrashHandler::journal(QString("Manivelle tournee : MpgClient relance %1").arg(tourne ? "OK" : "ECHEC"));
    return tourne;
#else
    return false;
#endif
}

// ─── Prise et reprise de la main ───────────────────────────
void MpgTourne::piloter(bool voulu, double angleDeg)
{
    if (!voulu) {
        m_suspendu = false;
        if (m_actif) rendre(TRF("Manivelle : la main revient à CNC12 (axes machine)"));
        return;
    }
    if (m_actif) { m_angle = angleDeg; return; }
    if (m_suspendu) return;
    if (m_attente.isValid() && m_attente.elapsed() < 10000) return;   // après un échec : on attend
    prendre(angleDeg);
}

// Lance la boucle dans CNC12, cible = position actuelle (rien ne bouge au départ)
int MpgTourne::demarrerBoucle()
{
    for (int a = 0; a < 3; ++a) m_cible[a] = m_bridge->getMachineDro(a);
    m_bridge->ecrireVariable(29003, 0);
    m_bridge->ecrireVariable(29002, 0);
    m_bridge->ecrireVariable(29001, m_cible[0]);
    m_bridge->ecrireVariable(29007, m_cible[1]);
    m_bridge->ecrireVariable(29008, m_cible[2]);
    m_bridge->ecrireVariable(29006, AVANCE);
    for (int a = 0; a < 3; ++a) m_ecrit[a] = m_cible[a];
    m_avanceEcrite = AVANCE;
    m_avance = AVANCE;
    return m_bridge->lancerVerifie(QString("G65 \"%1\"").arg(cheminBoucle()), "eazync_mpg.cnc", 1000);
}

bool MpgTourne::prendre(double angleDeg)
{
    if (!m_bridge || !m_bridge->connecte()) return false;
    if (m_bridge->programmeEnCours()) return false;                    // CNC12 occupé : plus tard
    const MachineGeo &g = MachineGeo::i();
    if (!g.prisOrigine || !g.coursesOk) {
        m_suspendu = true;
        emit message(TRF("Manivelle tournée impossible : courses machine inconnues (faire la POM)"));
        return false;
    }
    if (!ecrireBoucle()) { m_attente.start(); return false; }
    if (!fermerMpgClient()) {
        lancerMpgClient();
        m_attente.start();
        emit message(TRF("Manivelle tournée : impossible de fermer MpgClient, la manivelle reste à CNC12"));
        return false;
    }
    int rc = -1;
    for (int essai = 0; essai < 2 && rc != 0; ++essai) {        // 1re commande parfois gardée en attente
        if (essai) QThread::msleep(300);
        rc = demarrerBoucle();
    }
    if (rc != 0) {
        lancerMpgClient();
        m_attente.start();
        emit message(rc == -98
            ? TRF("Manivelle tournée : CNC12 n'a pas lancé la boucle (commande annulée, rien en attente). La manivelle reste à CNC12.")
            : TRF("Manivelle tournée : CNC12 refuse la boucle (code %1). La manivelle reste à CNC12.").arg(rc));
        return false;
    }
    {
        std::lock_guard<std::mutex> l(m_mx);
        m_file.clear();
    }
    m_stop = false;
    m_manivelleVue = false;
    if (m_th.joinable()) m_th.join();
    m_th = std::thread(&MpgTourne::lireManivelle, this);
    m_angle = angleDeg;
    m_aEnvoyer = false;
    m_butee = false;
    m_bouton = 0;
    m_jogSens = 0;
    m_jogLong = false;
    m_actif = true;
    m_envoi.invalidate();
    m_etat.start();
    m_tic.start();
    jm(QString("PRISE angle %1").arg(angleDeg, 0, 'f', 4));
    CrashHandler::journal(QString("Manivelle tournee : PRISE (angle %1, machine %2 %3 %4)")
                              .arg(angleDeg, 0, 'f', 4).arg(m_cible[0], 0, 'f', 4).arg(m_cible[1], 0, 'f', 4).arg(m_cible[2], 0, 'f', 4));
    emit etatChange(true);
    emit message(TRF("Manivelle tournée : EazyNC a la main, X et Y suivent la pièce (%1°). Stop ou Feed Hold de la manivelle rend la main à CNC12.")
                     .arg(QString::number(angleDeg, 'f', 4).replace('.', ',')));
    return true;
}

void MpgTourne::rendre(const QString &raison, bool suspendre)
{
    if (suspendre) m_suspendu = true;
    if (!m_actif) return;
    m_actif = false;
    m_tic.stop();
    m_stop = true;
    if (m_th.joinable()) m_th.join();
    if (m_bridge) {
        m_bridge->ecrireVariable(29003, 1);                     // fin de la boucle
        QElapsedTimer t; t.start();
        while (t.elapsed() < 1500 && m_bridge->programmeEnCours()) QThread::msleep(30);
        if (m_bridge->programmeEnCours() && m_bridge->jobEnCours().contains("eazync_mpg", Qt::CaseInsensitive))
            m_bridge->annulerJob();
        // Essai du 05/12 : des commandes gardées en attente sont parties juste
        // après la relance de MpgClient, et la roue est restée morte dans CNC12.
        // On attend que CNC12 soit vraiment au repos avant de lui rendre la roue.
        t.restart();
        while (t.elapsed() < 3000 && m_bridge->programmeEnCours()) QThread::msleep(30);
        QThread::msleep(300);
        jm(QString("repos CNC12 avant MpgClient : %1 (%2 ms)")
               .arg(m_bridge->programmeEnCours() ? "NON" : "oui").arg(t.elapsed()));
    }
    const bool ok = lancerMpgClient();
    jm(QString("RENDUE : %1").arg(raison));
    CrashHandler::journal(QString("Manivelle tournee : RENDUE (%1)").arg(raison));
    emit etatChange(false);
    if (!ok) emit message(TRF("⚠ Manivelle : MpgClient n'a pas redémarré, la manivelle ne marche plus dans CNC12 (relancer CNC12)"));
    else if (!raison.isEmpty()) emit message(raison);
}

// Relâché après un jog long : arrêt du mouvement (Cycle Cancel), puis la
// boucle repart de la position atteinte. false = la main a été rendue.
bool MpgTourne::arreterJogLong()
{
    m_jogLong = false;
    m_bridge->annulerJob();
    QElapsedTimer t; t.start();
    while (t.elapsed() < 1500 && m_bridge->programmeEnCours()) QThread::msleep(20);
    QThread::msleep(150);                                  // DRO à jour après l'arrêt
    // Après un Cycle Cancel, CNC12 garde souvent la commande suivante en attente
    // (essais du 05/12) : le garde-fou l'annule, et le 2e ou 3e essai passe.
    int rc = -1;
    for (int essai = 0; essai < 3 && rc != 0; ++essai) {
        if (essai) QThread::msleep(300);
        rc = demarrerBoucle();
        jm(QString("relance boucle essai %1 rc=%2").arg(essai + 1).arg(rc));
    }
    jm(QString("JOG LONG arrete apres %1 ms, boucle relancee rc=%2").arg(t.elapsed()).arg(rc));
    m_etat.restart();
    if (rc != 0) {
        rendre(TRF("Manivelle : la boucle n'a pas redémarré après le jog, la main revient à CNC12"), true);
        return false;
    }
    return true;
}

void MpgTourne::pas(int axe, double distance)
{
    if (!m_actif || axe < 0 || axe > 2) return;
    const double a = qDegreesToRadians(m_angle);
    if (axe == 0)      { m_cible[0] += distance * std::cos(a); m_cible[1] += distance * std::sin(a); }
    else if (axe == 1) { m_cible[0] -= distance * std::sin(a); m_cible[1] += distance * std::cos(a); }
    else                 m_cible[2] += distance;
    m_aEnvoyer = true;
    bornerEtEnvoyer(true);
}

// ─── 20 ms : crans de la roue -> cible -> CNC12 ───────────
void MpgTourne::tic()
{
    if (!m_actif) return;
    {
        static QElapsedTimer dernierTic;
        if (dernierTic.isValid() && dernierTic.elapsed() > 80) jm(QString("TIC en retard : %1 ms").arg(dernierTic.elapsed()));
        dernierTic.restart();
        static QElapsedTimer dro;
        if (!dro.isValid() || dro.elapsed() >= 250) {
            dro.restart();
            jm(QString("DRO machine X %1 Y %2 Z %3   cible X %4 Y %5 Z %6")
                   .arg(m_bridge->getMachineDro(0), 0, 'f', 4).arg(m_bridge->getMachineDro(1), 0, 'f', 4)
                   .arg(m_bridge->getMachineDro(2), 0, 'f', 4)
                   .arg(m_cible[0], 0, 'f', 4).arg(m_cible[1], 0, 'f', 4).arg(m_cible[2], 0, 'f', 4));
        }
    }
    std::deque<Evt> ev;
    {
        std::lock_guard<std::mutex> l(m_mx);
        ev.swap(m_file);
    }
    const double a = qDegreesToRadians(m_angle);
    for (const Evt &e : ev) {
        // Boutons WMPG-4 (relevé du 05/12/2026, octet 2) : 1 Stop  2 Feed Hold  3 Cycle Start
        // 4 Jog −  5 Jog +  6 Spin Auto/Man  7 Spin On/Off  8-11 Macro 1-4  12 Tool Check  13 =0
        if (e.b1 != m_bouton) {
            jm(QString("BOUTON %1 (axe %2 pas %3)").arg(e.b1).arg(e.axe, 2, 16, QChar('0')).arg(e.pas, 2, 16, QChar('0')));
            m_bouton = e.b1;
            m_jogSens = 0;                                      // relâché (ou autre bouton) : fin du continu
            switch (e.b1) {
            case 0: break;                                      // relâché
            case 1: case 2:                                     // Stop / Feed Hold : arrêt et main à CNC12
                if (m_bridge && m_bridge->programmeEnCours()) m_bridge->annulerJob();
                rendre(e.b1 == 1 ? TRF("Manivelle : Stop, mouvement arrêté et main rendue à CNC12")
                                 : TRF("Manivelle : Feed Hold, mouvement arrêté et main rendue à CNC12"), true);
                return;
            case 4: case 5: {                                   // Jog − / + : un pas, puis continu si maintenu
                const int axe = e.axe == 0x11 ? 0 : e.axe == 0x12 ? 1 : e.axe == 0x13 ? 2 : -1;
                const double p = pasManivelle(e.pas);
                if (axe >= 0 && p > 0.0) {
                    pas(axe, e.b1 == 5 ? p : -p);
                    m_jogAxe = axe;
                    m_jogSens = e.b1 == 5 ? 1 : -1;
                    // vitesse du continu selon le pas choisi : ×1 lent, ×10 moyen, ×100 rapide
                    m_jogVitesse = p <= 0.001 ? 60.0 : p <= 0.01 ? 600.0 : AVANCE;
                    m_jogDepuis.start();
                    m_jogDernier.start();
                }
                break;
            }
            default:                                            // Cycle Start, broche, macros, =0 : pas ici
                emit message(TRF("Manivelle tournée : bouton ignoré (Cycle Start, broche, macros et =0 seulement quand CNC12 a la main)"));
                break;
            }
        }
        if (!e.delta) continue;
        jm(QString("CRAN %1 (axe %2 pas %3)").arg(e.delta).arg(e.axe, 2, 16, QChar('0')).arg(e.pas, 2, 16, QChar('0')));
        const double d = pasManivelle(e.pas) * e.delta;
        if (d == 0.0) continue;
        if (e.axe == 0x11)      { m_cible[0] += d * std::cos(a); m_cible[1] += d * std::sin(a); }
        else if (e.axe == 0x12) { m_cible[0] -= d * std::sin(a); m_cible[1] += d * std::cos(a); }
        else if (e.axe == 0x13)   m_cible[2] += d;
        else continue;                                          // A / arrêt : rien
        m_aEnvoyer = true;
    }
    // Jog + / − maintenu (au-delà de 0,3 s) : la cible reste 0,3 s de mouvement devant
    // la machine, dans le sens choisi. Pas de Cycle Cancel (CNC12 garde ensuite la
    // commande suivante en attente, essais du 05/12) : au relâché, la machine
    // finit son petit morceau et s'arrête.
    if (m_jogSens != 0 && m_jogDepuis.elapsed() > 300) {
        double u[3] = { 0, 0, 0 };
        if (m_jogAxe == 0)      { u[0] = std::cos(a);  u[1] = std::sin(a); }
        else if (m_jogAxe == 1) { u[0] = -std::sin(a); u[1] = std::cos(a); }
        else                      u[2] = 1.0;
        const double avant = qMax(0.02, m_jogVitesse / 60.0 * 0.3);      // mm
        double cible[3];
        for (int k = 0; k < 3; ++k) cible[k] = m_bridge->getMachineDro(k) + u[k] * m_jogSens * avant;
        // la cible n'avance que dans le sens du jog (jamais de retour en arrière)
        double proj = 0.0;
        for (int k = 0; k < 3; ++k) proj += (cible[k] - m_cible[k]) * u[k] * m_jogSens;
        if (proj > 0.0005) {
            for (int k = 0; k < 3; ++k) m_cible[k] = cible[k];
            m_avance = m_jogVitesse;
            m_aEnvoyer = true;
        }
    } else if (m_jogSens == 0 && m_avance != AVANCE) {
        m_avance = AVANCE;                                      // vitesse normale pour la roue
    }
    bornerEtEnvoyer();
    // La boucle tourne-t-elle toujours ? (Cycle Stop de l'opérateur, arrêt d'urgence…)
    if (m_etat.elapsed() >= 1000) {
        m_etat.restart();
        static int manques = 0;
        const bool tourne = m_bridge && m_bridge->programmeEnCours()
                            && m_bridge->jobEnCours().contains("eazync_mpg", Qt::CaseInsensitive);
        manques = tourne ? 0 : manques + 1;
        if (manques >= 2) {
            manques = 0;
            rendre(TRF("Manivelle : boucle arrêtée dans CNC12 (Cycle Stop ?), la main revient à CNC12"), true);
        }
    }
}

void MpgTourne::bornerEtEnvoyer(bool forcer)
{
    if (!m_aEnvoyer || !m_bridge) return;
    if (!forcer && m_envoi.isValid() && m_envoi.elapsed() < 50) return;
    const MachineGeo &g = MachineGeo::i();
    bool butee = false;
    for (int k = 0; k < 3; ++k) {
        const double lo = g.cMin[k] + MARGE, hi = g.cMax[k] - MARGE;
        if (m_cible[k] < lo) { m_cible[k] = lo; butee = true; }
        if (m_cible[k] > hi) { m_cible[k] = hi; butee = true; }
    }
    if (butee && !m_butee)
        emit message(TRF("Manivelle : fin de course, arrêt à %1 mm de la limite").arg(QString::number(MARGE, 'f', 1).replace('.', ',')));
    m_butee = butee;
    // vitesse d'abord (la boucle la lit au départ du mouvement), puis les axes qui changent
    if (m_avance != m_avanceEcrite) { m_bridge->ecrireVariable(29006, m_avance); m_avanceEcrite = m_avance; }
    const int var[3] = { 29001, 29007, 29008 };
    for (int k = 0; k < 3; ++k)
        if (m_cible[k] != m_ecrit[k]) { m_bridge->ecrireVariable(var[k], m_cible[k]); m_ecrit[k] = m_cible[k]; }
    ++m_seq;
    jm(QString("CIBLE %1  X %2 Y %3 Z %4  F%5   DRO machine X %6 Y %7 Z %8")
           .arg(m_seq).arg(m_cible[0], 0, 'f', 4).arg(m_cible[1], 0, 'f', 4).arg(m_cible[2], 0, 'f', 4).arg(m_avance)
           .arg(m_bridge->getMachineDro(0), 0, 'f', 4).arg(m_bridge->getMachineDro(1), 0, 'f', 4).arg(m_bridge->getMachineDro(2), 0, 'f', 4));
    m_aEnvoyer = false;
    m_envoi.restart();
}

// ─── Lecture de la clé USB de la manivelle (thread, LECTURE SEULE) ───
void MpgTourne::lireManivelle()
{
#ifdef Q_OS_WIN
    auto ouvrir = []() -> HANDLE {
        GUID gd; HidD_GetHidGuid(&gd);
        HDEVINFO info = SetupDiGetClassDevsW(&gd, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (info == INVALID_HANDLE_VALUE) return INVALID_HANDLE_VALUE;
        SP_DEVICE_INTERFACE_DATA ifd{ sizeof(ifd) };
        HANDLE res = INVALID_HANDLE_VALUE;
        for (DWORD i = 0; res == INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(info, nullptr, &gd, i, &ifd); ++i) {
            DWORD t = 0;
            SetupDiGetDeviceInterfaceDetailW(info, &ifd, nullptr, 0, &t, nullptr);
            std::vector<BYTE> b(t);
            auto *d = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W *>(b.data());
            d->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
            if (!SetupDiGetDeviceInterfaceDetailW(info, &ifd, d, t, nullptr, nullptr)) continue;
            HANDLE h = CreateFileW(d->DevicePath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (h == INVALID_HANDLE_VALUE) continue;
            HIDD_ATTRIBUTES at{ sizeof(at) };
            const bool ok = HidD_GetAttributes(h, &at) && at.VendorID == 0x10CE && at.ProductID == 0xEB91;
            USHORT inLen = 0;
            PHIDP_PREPARSED_DATA pp = nullptr;
            if (ok && HidD_GetPreparsedData(h, &pp)) {
                HIDP_CAPS c{};
                if (HidP_GetCaps(pp, &c) == HIDP_STATUS_SUCCESS) inLen = c.InputReportByteLength;
                HidD_FreePreparsedData(pp);
            }
            CloseHandle(h);
            if (ok && inLen == 8)
                res = CreateFileW(d->DevicePath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                  OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
        }
        SetupDiDestroyDeviceInfoList(info);
        return res;
    };
    HANDLE ev = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    while (!m_stop) {
        HANDLE h = ouvrir();
        if (h == INVALID_HANDLE_VALUE) { for (int i = 0; i < 10 && !m_stop; ++i) Sleep(50); continue; }
        BYTE buf[8];
        OVERLAPPED ov{}; ov.hEvent = ev;
        bool lecture = false;
        while (!m_stop) {
            DWORD lu = 0;
            if (!lecture) {
                ResetEvent(ev);
                if (!ReadFile(h, buf, 8, &lu, &ov) && GetLastError() != ERROR_IO_PENDING) break;   // clé débranchée
                lecture = true;
            }
            if (WaitForSingleObject(ev, 50) != WAIT_OBJECT_0) continue;
            lecture = false;
            if (!GetOverlappedResult(h, &ov, &lu, FALSE)) break;
            if (lu == 8 && buf[0] == 0x04) {
                m_manivelleVue = true;
                Evt e{ buf[5], buf[4], buf[2], buf[3], static_cast<signed char>(buf[6]) };
                std::lock_guard<std::mutex> l(m_mx);
                m_file.push_back(e);
            }
        }
        if (lecture) {                                          // lecture en attente : l'annuler proprement
            DWORD lu = 0;
            CancelIo(h);
            GetOverlappedResult(h, &ov, &lu, TRUE);
        }
        CloseHandle(h);
    }
    CloseHandle(ev);
#endif
}
