#include <thread>
#include <atomic>
#include <cmath>
#include "../../crashhandler.h"
#include "../../cnc12dossier.h"
#include "../../plcinstall.h"
#include "CentroidBridgeWrapper.h"
#include <QDebug>
#include <QThread>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QFile>
#include <QCoreApplication>
#include <QDir>
#include <QDateTime>
#include <QRegularExpression>

CentroidBridgeWrapper::CentroidBridgeWrapper(QObject *parent) : QObject(parent) {}

bool CentroidBridgeWrapper::isLoaded() const { return loaded; }

// 30/12/2026 : vrai seulement quand la connexion est complètement prête. Le lien
// d'état (CentroidStateWrapper) se croyait connecté dès que le tuyau répondait,
// pendant que CNC12 finissait encore de démarrer.
#include <atomic>
static std::atomic<bool> s_connexionPrete{false};
bool CentroidBridgeWrapper::connexionPrete() { return s_connexionPrete.load(); }

// ═══════════════════════════════════════════════════════════════════
//  VERSION AVEC API CENTROID (WITH_CENTROID_API défini dans cmake)
// ═══════════════════════════════════════════════════════════════════
#ifdef WITH_CENTROID_API

#include "../../CentroidWrapper.h"
#include <QProcess>
#include <windows.h>
#include <tlhelp32.h>

// ReturnCode::SUCCESS de l'API Centroid : 30 depuis CNC12 v5.4x (Centroid a
// ajouté ERROR_REPORT_PATH_* avant SUCCESS, qui valait 27 dans les anciennes
// versions). EazyNC doit utiliser la CentroidAPI.dll livrée avec CNC12.
#define CNC_SUCCESS 30

bool CentroidBridgeWrapper::essayerPipe()
{
    int rc = CNC_Connect(1, 5);
    if (rc != 0) { qDebug() << "[BRIDGE] CNC_Connect rc=" << rc; return false; }
    if (!CNC_IsConstructed()) { qDebug() << "[BRIDGE] ECHEC IsConstructed"; return false; }
    return true;
}

void CentroidBridgeWrapper::init()
{
    qDebug() << "[BRIDGE] Appel CNC_Connect(1, 5)...";
    if (!essayerPipe()) { qDebug() << "[BRIDGE] ECHEC connexion"; return; }
    finaliserConnexion();
}

void CentroidBridgeWrapper::finaliserConnexion()
{
    int rev = -1, revApi = -1;
    preparerConnexion(&rev, &revApi);
    marquerConnecte(rev, revApi);
}

// 30/12/2026 : les premiers échanges avec CNC12 (révision, type de numéros de
// ligne, vidage et écoute des événements) se faisaient sur le fil de la fenêtre.
// Sur CNC12 Router lancé par EazySmartNC (testeur, cncr 5.42.09), le tuyau
// répond avant que CNC12 ait fini de démarrer et ces appels restaient bloqués :
// fenêtre figée, relancer EazySmartNC suffisait. Maintenant ils se font dans le
// fil de connexion (appelable hors du fil principal), après une attente pour
// laisser CNC12 finir de démarrer quand il vient d'être lancé.
// 01/01/2027 : fenêtre principale de CNC12 (titre non vide) qui répond
// aux messages Windows -> CNC12 a fini de démarrer.
static BOOL CALLBACK cnc12PretCb(HWND h, LPARAM res)
{
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    if (GetWindowTextLengthW(h) <= 0) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (!pid || pid == GetCurrentProcessId()) return TRUE;
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return TRUE;
    wchar_t chemin[MAX_PATH] = {0}; DWORD n = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(p, 0, chemin, &n) != 0;
    CloseHandle(p);
    if (!ok || !Cnc12::estExeCnc12(QFileInfo(QString::fromWCharArray(chemin)).fileName())) return TRUE;
    DWORD_PTR r = 0;
    if (SendMessageTimeoutW(h, WM_NULL, 0, 0, SMTO_ABORTIFHUNG | SMTO_BLOCK, 1000, &r))
        *reinterpret_cast<int *>(res) = 1;
    return TRUE;
}

void CentroidBridgeWrapper::preparerConnexion(int *rev, int *revApi, int attenteMs)
{
    if (attenteMs > 0) {
        qDebug() << "[BRIDGE] tuyau CNC12 ouvert, attente" << attenteMs << "ms (fin du demarrage de CNC12)";
        QThread::msleep(attenteMs);
        // 01/01/2027 : zip sur le PC de Jb, CNC12 lancé par EazySmartNC : le
        // tuyau répondait 6 s après le lancement, la fenêtre de CNC12 venait
        // juste d'apparaître et le premier échange (type de numéros de ligne)
        // restait bloqué pour toujours. On attend que la fenêtre principale
        // de CNC12 réponde 5 s de suite (maxi 90 s), puis encore 3 s.
        QElapsedTimer t; t.start();
        int stable = 0;
        while (stable < 5 && t.elapsed() < 90000) {
            int pret = 0;
            EnumWindows(cnc12PretCb, reinterpret_cast<LPARAM>(&pret));
            stable = pret ? stable + 1 : 0;
            QThread::msleep(1000);
        }
        QThread::msleep(3000);
        qDebug() << "[BRIDGE] CNC12 pret apres" << t.elapsed() << "ms de plus (fenetre qui repond :" << (stable >= 5) << ")";
    }
    qDebug() << "[BRIDGE] lecture revisions...";
    *rev    = CNC_GetCNC12BuildRevision();
    *revApi = CNC_GetAPIBuildRevision();
    qDebug() << "[BRIDGE] revisions lues, preparation des evenements...";
    // Numéros de ligne du programme principal (pas ceux des macros appelées)
    CNC_InboundComm_ChangeJobInfoType(1);   // JobInfoType::TOP_LEVEL
    CNC_ClearEvents();
    CNC_StartListening();
    qDebug() << "[BRIDGE] evenements prets";
}

void CentroidBridgeWrapper::marquerConnecte(int rev, int revApi)
{
    m_revCnc12 = rev;
    m_revApi   = revApi;
    m_perteSignalee = false;
    loaded = true;
    s_connexionPrete = true;
    qDebug() << "[BRIDGE] Connecte a CNC12 - rev CNC12" << m_revCnc12 << "rev API" << m_revApi;
}

// ── CNC12 lancé par EazyNC : garder EazyNC au premier plan ─────────
// CNC12 prend le premier plan à son démarrage (écran d'accueil, fenêtre
// principale, panneau virtuel). Pendant ce démarrage seulement, si la
// fenêtre active appartient à CNC12, on remet EazyNC devant.
static bool fenetreDeCnc12(HWND h)
{
    if (!h) return false;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (!pid || pid == GetCurrentProcessId()) return false;
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return false;
    wchar_t chemin[MAX_PATH] = {0}; DWORD n = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(p, 0, chemin, &n) != 0;
    CloseHandle(p);
    if (!ok) return false;
    const QString exe = QFileInfo(QString::fromWCharArray(chemin)).fileName().toLower();
    return Cnc12::estExeCnc12(exe) || exe == "virtualcontrolpanel.exe" || exe == "keyboardjogpanel.exe";
}

void CentroidBridgeWrapper::ramenerDevant(WId fenetre)
{
    HWND moi = reinterpret_cast<HWND>(fenetre);
    HWND actif = GetForegroundWindow();
    if (actif == moi || !fenetreDeCnc12(actif)) return;
    // 28/12/2026 : pendant son démarrage, CNC12 ne traite pas toujours ses
    // messages. S'accrocher à son clavier (AttachThreadInput) depuis la fenêtre
    // d'EazySmartNC faisait alors geler EazySmartNC (« ne répond pas ») et
    // Windows remettait CNC12 devant. Maintenant : rien si CNC12 ne répond pas,
    // et la manœuvre se fait dans un fil à part, une seule à la fois.
    if (IsHungAppWindow(actif)) return;
    static std::atomic<bool> enCours{false};
    bool libre = false;
    if (!enCours.compare_exchange_strong(libre, true)) return;
    std::thread([moi, actif]() {
        const DWORD tActif = GetWindowThreadProcessId(actif, nullptr);
        const DWORD tMoi = GetCurrentThreadId();
        const bool attache = AttachThreadInput(tActif, tMoi, TRUE) != 0;
        if (IsIconic(moi)) ShowWindowAsync(moi, SW_RESTORE);
        SetForegroundWindow(moi);
        BringWindowToTop(moi);
        if (attache) AttachThreadInput(tActif, tMoi, FALSE);
        // 27/12/2026 : CNC12 fait alors clignoter son icône (« regardez-moi ») et
        // Windows garde la barre des tâches affichée, même en masquage auto.
        // On arrête ce clignotement : ses messages restent visibles dans EazyNC.
        for (HWND h : { actif, GetAncestor(actif, GA_ROOTOWNER) }) {
            if (!h) continue;
            FLASHWINFO fi{};
            fi.cbSize = sizeof(fi);
            fi.hwnd = h;
            fi.dwFlags = FLASHW_STOP;
            FlashWindowEx(&fi);
        }
        enCours = false;
    }).detach();
}

// Fermeture propre de CNC12 : WM_CLOSE à ses fenêtres principales, comme la croix.
// CNC12 enregistre alors son état normalement (pas de kill du processus).
static BOOL CALLBACK fermerFenetreCnc12(HWND h, LPARAM compteur)
{
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (!pid || pid == GetCurrentProcessId()) return TRUE;
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return TRUE;
    wchar_t chemin[MAX_PATH] = {0}; DWORD n = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(p, 0, chemin, &n) != 0;
    CloseHandle(p);
    if (ok && Cnc12::estExeCnc12(QFileInfo(QString::fromWCharArray(chemin)).fileName())) {
        PostMessageW(h, WM_CLOSE, 0, 0);
        ++*reinterpret_cast<int *>(compteur);
    }
    return TRUE;
}

// Processus parent = Qt Creator : le bouton Stop de Qt Creator envoie la même
// fermeture que la croix ; en développement, on ne ferme pas CNC12 pour autant.
bool CentroidBridgeWrapper::lanceParQtCreator()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    const DWORD moi = GetCurrentProcessId();
    DWORD parent = 0;
    for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe))
        if (pe.th32ProcessID == moi) { parent = pe.th32ParentProcessID; break; }
    bool qt = false;
    if (parent)
        for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe))
            if (pe.th32ProcessID == parent) {
                qt = QString::fromWCharArray(pe.szExeFile).contains("qtcreator", Qt::CaseInsensitive);
                break;
            }
    CloseHandle(snap);
    return qt;
}

int CentroidBridgeWrapper::fermerCnc12()
{
    int n = 0;
    EnumWindows(fermerFenetreCnc12, reinterpret_cast<LPARAM>(&n));
    qDebug() << "[BRIDGE] fermeture CNC12 demandee, fenetres :" << n;
    return n;
}

bool CentroidBridgeWrapper::cnc12Lance()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    bool trouve = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !trouve; ok = Process32NextW(snap, &pe))
        trouve = Cnc12::estExeCnc12(QString::fromWCharArray(pe.szExeFile));
    CloseHandle(snap);
    return trouve;
}

bool CentroidBridgeWrapper::lancerCnc12()
{
    const QString exe = Cnc12::exe();
    if (!QFileInfo::exists(exe)) { qDebug() << "[BRIDGE]" << exe << "introuvable"; return false; }
    const bool ok = QProcess::startDetached(exe, {"--adjustfortaskbar"}, Cnc12::dossier());
    qDebug() << "[BRIDGE] lancement CNC12 :" << ok;
    return ok;
}

CentroidBridgeWrapper::~CentroidBridgeWrapper()
{
    if (loaded) CNC_Disconnect();      // arrête l'écoute et libère le pipe
}

bool CentroidBridgeWrapper::connecte()
{
    return loaded && CNC_IsConnected() == 1;
}

void CentroidBridgeWrapper::traiterEvenements()
{
    if (!loaded) return;
    if (!m_perteSignalee && CNC_IsConnected() != 1) {
        m_perteSignalee = true;
        qDebug() << "[BRIDGE] connexion CNC12 perdue";
        emit connexionPerdue();
    }
    CNC_Event ev;
    for (int n = 0; n < 200 && CNC_PopEvent(&ev) == 1; ++n) {   // max 200 par passage
        ev.message[sizeof ev.message - 1] = 0;
        QString texte = QString::fromLocal8Bit(ev.message).trimmed();
        switch (ev.type) {
        case CNC_EVT_MESSAGE:       emit messageCnc(texte); break;
        case CNC_EVT_JOB_INFO:      m_ligneJob = ev.lineNumber;
                                    // journal : seulement quand le programme ou le niveau change (pas chaque ligne)
                                    if (texte != m_jobTexte || int(ev.stackLevel) != m_jobNiveau) {
                                        m_jobTexte = texte; m_jobNiveau = int(ev.stackLevel);
                                        CrashHandler::journal(QString("CNC12 execute : niveau %1, ligne %2, %3")
                                                                  .arg(ev.stackLevel).arg(ev.lineNumber).arg(texte));
                                    }
                                    emit ligneJob(ev.lineNumber, ev.stackLevel, texte); break;
        case CNC_EVT_JOB_CONCLUDED: m_ligneJob = -1; m_jobTexte.clear(); m_jobNiveau = -1;
                                    CrashHandler::journal(QString("CNC12 termine : %1").arg(texte));
                                    emit programmeTermine(texte); break;
        case CNC_EVT_M2XX_ACTIVE:   emit questionM2xx(ev.stackLevel, ev.lineNumber, texte, ev.flag != 0); break;
        case CNC_EVT_M2XX_CLEARED:  emit questionM2xxEffacee(); break;
        case CNC_EVT_CNC12_SHUT_DOWN:
        case CNC_EVT_PC_SHUT_DOWN:  if (ev.flag) emit cnc12Arret(); break;
        default: break;
        }
    }
}

bool CentroidBridgeWrapper::repondreM2xx(bool continuer, double valeur)
{
    if (!loaded) return false;
    const int rc = CNC_InboundComm_RespondToM2XX(continuer ? 1 : 0, valeur);
    if (rc != CNC_SUCCESS) qDebug() << "[BRIDGE] RespondToM2XX rc=" << rc;
    return rc == CNC_SUCCESS;
}

bool CentroidBridgeWrapper::lireDro(int type, double *pos, int &n)
{
    const int k = qBound(0, type, 2);          // 0 pièce, 1 machine, 2 reste
    const qint64 t = QDateTime::currentMSecsSinceEpoch();
    if (t - m_tDro[k] > 12) {                  // un appel API par rafraîchissement (DRO rapide : 40/s)
        int count = 0;
        if (CNC_Dro_GetDroPositions(type, m_dro[k], &count) != CNC_SUCCESS) { m_nDro[k] = 0; m_tDro[k] = t; return false; }
        m_nDro[k] = qBound(0, count, 8);
        m_tDro[k] = t;
    }
    n = m_nDro[k];
    for (int i = 0; i < n; ++i) pos[i] = m_dro[k][i];
    return n > 0;
}

bool CentroidBridgeWrapper::droPousse(double *pos)
{
    return loaded && CNC_GetLastDroEvent(pos) == 1;
}

double CentroidBridgeWrapper::getWorkDro(int axis)
{
    if (!loaded || axis < 0 || axis >= 8) return 0.0;
    double positions[8] = {0}; int count = 0;
    if (!lireDro(DRO_TRAVAIL, positions, count) || axis >= count) return 0.0;
    return positions[axis];
}

double CentroidBridgeWrapper::getMachineDro(int axis)
{
    // Avant : un appel CNC12 par axe et par lecture (6 à 9 par rafraîchissement).
    // Maintenant : un seul appel, partagé par les 3 axes (cache 12 ms).
    if (!loaded || axis < 0 || axis >= 8) return 0.0;
    double positions[8] = {0}; int count = 0;
    if (!lireDro(1, positions, count) || axis >= count) return 0.0;
    return positions[axis];
}

double CentroidBridgeWrapper::getDroDTG(int axis)
{
    if (!loaded || axis < 0 || axis >= 8) return 0.0;
    double positions[8] = {0}; int count = 0;
    if (!lireDro(DRO_RESTE_A_PARCOURIR, positions, count) || axis >= count) return 0.0;
    return positions[axis];
}

int CentroidBridgeWrapper::setWorkOffset(int axis, double value)
{
    if (!loaded) return -1;
    // L'API numérote les axes de 1 à 8 (X = 1) ; EazyNC de 0 à 7 (X = 0).
    // SetWorkpieceLocation(L) : le DRO pièce suit « c - L », où c dépend de l'axe
    // (en Z il contient la correction de longueur d'outil). On ne devine pas c :
    // 1er envoi avec -valeur, lecture du DRO, puis correction de l'écart.
    auto lire = [&]() {
        QThread::msleep(350);                       // laisse CNC12 recalculer le DRO
        double d = getWorkDro(axis);
        for (int i = 0; i < 8; ++i) {               // le DRO met un instant à suivre
            QThread::msleep(60);
            const double n = getWorkDro(axis);
            if (qAbs(n - d) < 1e-5 && i >= 2) break;
            d = n;
        }
        return d;
    };
    // ── 1) Méthode enregistrée : G92 (CNC12 : « fixe la position courante dans
    //  l'origine active » -> la table des origines est modifiée et enregistrée).
    //  SetWorkpieceLocation ne changeait l'origine qu'en mémoire : elle était
    //  perdue au redémarrage de CNC12. Contrôle au DRO après coup.
    if (axis >= 0 && axis < 8) {
        static const char AX[] = "XYZABCUV";
        const QString cmd = QString("G92 %1%2").arg(QChar(AX[axis])).arg(value, 0, 'f', 4);
        const QByteArray ba = cmd.toLatin1();
        const int r = CNC_Job_RunCommand(ba.constData(), 0);
        qDebug() << "[BRIDGE]" << cmd << "rc=" << r;
        if (r == 7) return r;                               // CNC12 occupé (MDI…) : message
        if (r == CNC_SUCCESS) {
            const double d = lire();
            if (qAbs(d - value) <= 0.002) {
                qDebug() << "[BRIDGE] setWorkOffset (G92) axis=" << axis << "voulu=" << value << "DRO=" << d;
                return 0;
            }
            qDebug() << "[BRIDGE] G92 sans effet au DRO (" << d << ") -> méthode de secours";
        }
    }

    // ── 2) Repli : SetWorkpieceLocation (en mémoire seulement) ──
    double L = -value;
    int rc = CNC_Wcs_SetWorkpieceLocation(axis + 1, L);
    if (rc != CNC_SUCCESS) {
        qDebug() << "[BRIDGE] setWorkOffset axis=" << axis << "val=" << value << "rc=" << rc;
        return rc;
    }
    double d = lire();
    for (int essai = 0; essai < 3 && qAbs(d - value) > 0.0005; ++essai) {
        const double ecart = d - value;
        double L2 = L + ecart;                       // pente -1 (cas normal)
        rc = CNC_Wcs_SetWorkpieceLocation(axis + 1, L2);
        if (rc != CNC_SUCCESS) return rc;
        const double d2 = lire();
        if (qAbs(d2 - value) > qAbs(ecart)) {        // pente +1 : on part dans l'autre sens
            L2 = L - ecart;
            rc = CNC_Wcs_SetWorkpieceLocation(axis + 1, L2);
            if (rc != CNC_SUCCESS) return rc;
            d = lire();
        } else d = d2;
        L = L2;
    }
    qDebug() << "[BRIDGE] setWorkOffset axis=" << axis << "voulu=" << value << "DRO=" << d << "L=" << L;
    return qAbs(d - value) <= 0.0005 ? 0 : -99;
}

// ═══════════════════════════════════════════════════════════════════
//  Tableau des origines (WCS 1-18) et angles CSR
// ═══════════════════════════════════════════════════════════════════
static int varOrigine(int wcs, int axe)
{
    return (axe == 3 ? 2400 : 2500 + 100 * axe) + wcs;     // #25nn X, #26nn Y, #27nn Z, #24nn CSR
}

int CentroidBridgeWrapper::wcsActif()
{
    if (!loaded) return 0;
    int w = -1;
    if (CNC_Wcs_GetActiveWcs(&w) != CNC_SUCCESS) return 0;
    // Énumération C# WCS_1 = 0 … WCS_18 = 17, WCS_UNKNOWN = 18
    return (w >= 0 && w <= 17) ? w + 1 : 0;
}

bool CentroidBridgeWrapper::lireOrigine(int wcs, double xyz[3])
{
    if (!loaded || wcs < 1 || wcs > 18) return false;
    for (int a = 0; a < 3; ++a) {
        double v = 0.0;
        if (CNC_Job_GetSystemVariable(varOrigine(wcs, a), &v) != CNC_SUCCESS) return false;
        xyz[a] = v;
    }
    return true;
}

bool CentroidBridgeWrapper::lireAngleCsr(int wcs, double &angle)
{
    if (!loaded || wcs < 1 || wcs > 18) return false;
    double v = 0.0;
    if (CNC_Job_GetSystemVariable(varOrigine(wcs, 3), &v) != CNC_SUCCESS) return false;
    angle = v;
    return true;
}

int CentroidBridgeWrapper::ecrireOrigines(const QVector<EcritureOrigine> &liste)
{
    if (!loaded) return -1;
    if (liste.isEmpty()) return 0;
    for (const EcritureOrigine &e : liste)
        if (e.wcs < 1 || e.wcs > 18 || e.axe < 0 || e.axe > 3) return -3;
    if (programmeEnCours()) return 7;
    // Petite macro comme celles de Centroid (set_laser_csr.cnc écrit #2400) :
    // « IF #50001 » empêche CNC12 de lire en avance.
    // À côté de l'exe (comme l'essai réussi) : chemin sans espace ni dossier système
    const QString chemin = QDir::toNativeSeparators(QCoreApplication::applicationDirPath() + "/eazync_origines.cnc");
    {
        QFile f(chemin);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return -5;
        QByteArray txt = "IF #50001\n";
        for (const EcritureOrigine &e : liste)
            txt += QString("#%1 = %2\n").arg(varOrigine(e.wcs, e.axe)).arg(e.valeur, 0, 'f', 6).toLatin1();
        f.write(txt);
    }
    const int rc = sendMdiCommand(QString("G65 \"%1\"").arg(chemin));
    if (rc != 0) return rc;
    // Relecture : la macro met un instant à passer
    QString detail;
    for (int essai = 0; essai < 60; ++essai) {
        QThread::msleep(100);
        bool tout = true;
        detail.clear();
        for (const EcritureOrigine &e : liste) {
            double v = 0.0;
            if (CNC_Job_GetSystemVariable(varOrigine(e.wcs, e.axe), &v) != CNC_SUCCESS || qAbs(v - e.valeur) > 1e-5)
                tout = false;
            detail += QString(" #%1=%2").arg(varOrigine(e.wcs, e.axe)).arg(v, 0, 'f', 4);
        }
        if (tout) {
            CrashHandler::journal("Origines ecrites :" + detail);
            return 0;
        }
    }
    CrashHandler::journal("Origines : relu different apres ecriture :" + detail);
    return -99;
}

bool CentroidBridgeWrapper::positionPourOrigine(int axe, double &valeur)
{
    if (!loaded || axe < 0 || axe > 2) return false;
    const double m = getMachineDro(axe);
    if (axe < 2) { valeur = m; return true; }
    // Z : zéro pièce = position actuelle, longueur de l'outil actif comprise.
    // Pièce Z = machine Z - origine active Z - longueur outil  =>  longueur
    // déduite des valeurs actives, et le zéro à écrire = machine Z - longueur.
    const int act = wcsActif();
    double oz = 0.0;
    if (act < 1 || CNC_Job_GetSystemVariable(2700 + act, &oz) != CNC_SUCCESS) return false;
    const double longueur = m - oz - getWorkDro(2);
    valeur = m - longueur;
    return true;
}

int CentroidBridgeWrapper::activerWcs(int wcs)
{
    if (wcs < 1 || wcs > 18) return -3;
    return sendMdiCommand(wcs <= 6 ? QString("G%1").arg(53 + wcs) : QString("E%1").arg(wcs));
}

double CentroidBridgeWrapper::variableSysteme(int numero, double defaut)
{
    if (!loaded) return defaut;
    double v = 0.0;
    return CNC_Job_GetSystemVariable(numero, &v) == CNC_SUCCESS ? v : defaut;
}

bool CentroidBridgeWrapper::manivelleTourneePlc(bool on, double angleDeg)
{
    if (!loaded) return false;
    const double a = angleDeg * 3.14159265358979323846 / 180.0;
    bool ok = true;
    if (on) {                                   // cos / sin d'abord, l'interrupteur ensuite
        ok &= CNC_Plc_SetSkinningDataFloatWord(2, float(std::cos(a)), 1) == CNC_SUCCESS;
        ok &= CNC_Plc_SetSkinningDataFloatWord(3, float(std::sin(a)), 1) == CNC_SUCCESS;
        // Avances de jog lues dans la config CNC12 de la machine (cncmcfg.xml) :
        // jog lent, jog rapide et vitesse maxi de chaque axe. Le PLC EazyNC
        // (version X) s'en sert pour x1 / x10 / x100 : rien n'est écrit en dur,
        // chaque machine garde ses propres réglages.
        //   x1   = jog lent
        //   x10  = 25 % du jog rapide (au moins x1)
        //   x100 = jog rapide, plafonné à 98 % de la vitesse maxi
        // X/Y : la plus petite valeur des deux axes (la diagonale reste juste
        // en mode tourné). Envoi : W7 = x1 X/Y, W8 = x10 X/Y, W9 = x1 Z,
        // W10 = x10 Z (mm/min entiers), FW11 = x100 X/Y, FW1 = x100 Z.
        double lent[3] = {0, 0, 0}, rapide[3] = {0, 0, 0}, maxi[3] = {0, 0, 0}, tAcc[3] = {0, 0, 0};
        QFile cfg(Cnc12::fichierCfg());
        if (cfg.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString t = QString::fromUtf8(cfg.readAll());
            QRegularExpression reAxe("<v300_AxisInfo\\b[^>]*>");
            auto attr = [](const QString &bal, const QString &nom) -> double {
                QRegularExpression r(nom + "=\"([0-9.]+)\"");
                const auto m = r.match(bal);
                return m.hasMatch() ? m.captured(1).toDouble() : 0.0;
            };
            for (auto it = reAxe.globalMatch(t); it.hasNext(); ) {
                const QString bal = it.next().captured(0);
                QRegularExpression rl("v300_Label=\"([A-Z])\"");
                const auto ml = rl.match(bal);
                if (!ml.hasMatch()) continue;
                const QString ax = ml.captured(1);
                const int i = ax == "X" ? 0 : ax == "Y" ? 1 : ax == "Z" ? 2 : -1;
                if (i < 0 || maxi[i] > 0) continue;          // premier axe de ce nom seulement
                lent[i]   = attr(bal, "v300_SlowJog");
                rapide[i] = attr(bal, "v300_FastJog");
                maxi[i]   = attr(bal, "v300_MaxRate");
                tAcc[i]   = attr(bal, "v300_AccelTime");
            }
        }
        auto plusPetit = [](double a, double b) {
            return (a > 0 && b > 0) ? qMin(a, b) : (a > 0 ? a : b);
        };
        struct Avances { double x1 = 0, x10 = 0, x100 = 0; };
        auto calcule = [](double l, double r, double m) {
            Avances a;
            if (m <= 0) return a;
            const double plafond = 0.98 * m;
            a.x100 = (r > 0) ? qMin(r, plafond) : plafond;
            a.x1   = (l > 0) ? qMin(l, a.x100) : qMin(250.0, a.x100);
            a.x10  = qBound(a.x1, (r > 0 ? 0.25 * r : 1000.0), a.x100);
            return a;
        };
        Avances xy = calcule(plusPetit(lent[0], lent[1]),
                                   plusPetit(rapide[0], rapide[1]),
                                   (maxi[0] > 0 && maxi[1] > 0) ? qMin(maxi[0], maxi[1]) : 0.0);
        Avances z  = calcule(lent[2], rapide[2], maxi[2]);
        // 30/12/2026 (Jb) : vitesses du jog continu choisies dans Configuration
        // (0 = valeur de la config CNC12) ; toujours plafonnées à 98 % de la vitesse
        // maxi de l'axe. Mêmes vitesses pour Z, plafonnées par Z.
        {
            const double maxXY = (maxi[0] > 0 && maxi[1] > 0) ? qMin(maxi[0], maxi[1]) : 0.0;
            double *cibleXY[3] = { &xy.x1, &xy.x10, &xy.x100 };
            double *cibleZ[3]  = { &z.x1,  &z.x10,  &z.x100 };
            for (int i = 0; i < 3; ++i) {
                const double v = PlcInstall::jogContinu(i);
                if (v <= 0) continue;
                *cibleXY[i] = maxXY > 0 ? qMin(v, 0.98 * maxXY) : v;
                *cibleZ[i]  = maxi[2] > 0 ? qMin(v, 0.98 * maxi[2]) : v;
            }
        }
        ok &= CNC_Plc_SetSkinningDataWord(7,  int(std::lround(xy.x1)),  1) == CNC_SUCCESS;
        ok &= CNC_Plc_SetSkinningDataWord(8,  int(std::lround(xy.x10)), 1) == CNC_SUCCESS;
        ok &= CNC_Plc_SetSkinningDataWord(9,  int(std::lround(z.x1)),   1) == CNC_SUCCESS;
        ok &= CNC_Plc_SetSkinningDataWord(10, int(std::lround(z.x10)),  1) == CNC_SUCCESS;
        // FW11 = vitesse maxi par axe pièce (x100) : aucun axe machine ne dépasse
        // sa vitesse maxi, même si les deux axes pièce bougent (le PLC les réduit
        // alors à 0,707 chacun). FW1 = même chose pour Z.
        ok &= CNC_Plc_SetSkinningDataFloatWord(11, float(xy.x100), 1) == CNC_SUCCESS;
        ok &= CNC_Plc_SetSkinningDataFloatWord(1,  float(z.x100),  1) == CNC_SUCCESS;
        // 30/12/2026 : rampe du jog tourné faite par le PLC, le long de l'axe pièce
        // (sinon chaque axe machine accélère à part et la trajectoire se courbe au
        // départ et à l'arrêt). Accélération d'un axe = vitesse maxi / temps
        // d'accélération (config CNC12) ; on prend la plus petite de X et Y, x 0,7
        // (deux axes pièce à la fois : aucun axe machine ne dépasse la sienne).
        // DFW1 = accélération par axe pièce (mm/s²), DFW2 = 1 / (7200 x a) pour la
        // distance de freinage près des courses (le PLC ne divise pas).
        double accXY = 0.0;
        for (int k = 0; k < 2; ++k) {
            if (maxi[k] <= 0 || tAcc[k] <= 0.01) continue;
            const double a = maxi[k] / 60.0 / tAcc[k];
            accXY = (accXY <= 0) ? a : qMin(accXY, a);
        }
        const double accPiece = (accXY > 0) ? qBound(10.0, 0.7 * accXY, 3000.0) : 60.0;
        ok &= CNC_Plc_SetSkinningDataDoubleFloatWord(1, accPiece, 1) == CNC_SUCCESS;
        ok &= CNC_Plc_SetSkinningDataDoubleFloatWord(2, 1.0 / (7200.0 * accPiece), 1) == CNC_SUCCESS;
        // DFW3 = 1 / (200 x a) : avance donnée à la consigne MPG de chaque axe
        // (CNC12 la suit avec un retard = distance de freinage V² / 2a ; sans cette
        // avance, en mode tourné X et Y ne sont pas en retard dans le même rapport).
        ok &= CNC_Plc_SetSkinningDataDoubleFloatWord(3, accXY > 0 ? 1.0 / (200.0 * accXY) : 0.0, 1) == CNC_SUCCESS;
        CrashHandler::journal(QString("Jog PLC tourne : rampe %1 mm/s2 par axe piece (accel X/Y config %2 mm/s2)")
                                  .arg(accPiece, 0, 'f', 1).arg(accXY, 0, 'f', 1));
        CrashHandler::journal(QString("Jog PLC (config CNC12) : X/Y x1 %1 / x10 %2 / x100 %3 mm/min ; "
                                      "Z x1 %4 / x10 %5 / x100 %6 mm/min (maxi X %7 Y %8 Z %9)")
                                  .arg(xy.x1, 0, 'f', 0).arg(xy.x10, 0, 'f', 0).arg(xy.x100, 0, 'f', 0)
                                  .arg(z.x1, 0, 'f', 0).arg(z.x10, 0, 'f', 0).arg(z.x100, 0, 'f', 0)
                                  .arg(maxi[0]).arg(maxi[1]).arg(maxi[2]));
    }
    ok &= CNC_Plc_SetSkinningDataWord(2, on ? 1 : 0, 1) == CNC_SUCCESS;
    CrashHandler::journal(QString("Manivelle PLC %1 angle %2 -> %3").arg(on ? "ON" : "OFF").arg(angleDeg).arg(ok ? "ok" : "ECHEC"));
    return ok;
}

bool CentroidBridgeWrapper::jogPlc(int, double)
{
    // Abandonné le 20/12/2026 : FW4..6 portent maintenant les courses (limite dynamique)
    return false;
}

double CentroidBridgeWrapper::motFlottantPlc(int index, double defaut)
{
    if (!loaded) return defaut;
    float v = 0.0f;
    return CNC_Plc_GetFloatWordValue(index, &v) == CNC_SUCCESS ? double(v) : defaut;
}

bool CentroidBridgeWrapper::ecrireSkinMot(int index, int v)
{
    if (!loaded) return false;
    return CNC_Plc_SetSkinningDataWord(index, v, 1) == CNC_SUCCESS;
}

bool CentroidBridgeWrapper::ecrireSkinFlottant(int index, double v)
{
    if (!loaded) return false;
    return CNC_Plc_SetSkinningDataFloatWord(index, float(v), 1) == CNC_SUCCESS;
}

int CentroidBridgeWrapper::motPlc(int index, int defaut)
{
    if (!loaded) return defaut;
    int v = 0;
    return CNC_Plc_GetWordValue(index, &v) == CNC_SUCCESS ? v : defaut;
}

bool CentroidBridgeWrapper::memoire(int bit)
{
    return loaded && CNC_Plc_GetMemoryStateBool(bit) != 0;
}

bool CentroidBridgeWrapper::voyant(int sortie)
{
    return loaded && CNC_Plc_GetOutputStateBool(sortie) != 0;
}

int CentroidBridgeWrapper::sendMdiCommand(const QString &cmd, bool attendreDepart)
{
    if (!loaded) return -1;
    if (avantCommande) avantCommande();
    QByteArray ba = cmd.toLatin1();
    // attendreDepart : CNC12 attend Cycle Start avant d'exécuter (comme le TNC)
    int rc = CNC_Job_RunCommand(ba.constData(), attendreDepart ? 1 : 0);
    CrashHandler::journal(QString("IMD %1%2 -> %3  (programme charge : %4, en cours : %5)")
                              .arg(cmd, attendreDepart ? " [attend Depart]" : "")
                              .arg(rc == CNC_SUCCESS ? QString("accepte") : QString("REFUSE code %1").arg(rc))
                              .arg(programmeCharge()).arg(programmeEnCours() ? "oui" : "non"));
    if (rc == CNC_SUCCESS) {
        // M3 / M4 / M5 (M2, M30) de la ligne : broche à garder en route (PLC EazyNC)
        QString s = cmd.toUpper();
        s.remove(QRegularExpression("\\([^)]*\\)"));
        s = s.section(';', 0, 0);
        s.remove(QRegularExpression("\"[^\"]*\""));       // chemins de macros entre guillemets
        const QRegularExpression reM("M0*(\\d+)(?!\\d|\\.)");
        QRegularExpressionMatchIterator it = reM.globalMatch(s);
        while (it.hasNext()) {
            const int m = it.next().captured(1).toInt();
            if (m == 3 || m == 4) { m_brocheMdi = m; ++m_brocheSeq; }
            else if (m == 5 || m == 2 || m == 30) m_brocheMdi = 0;
        }
    }
    return rc == CNC_SUCCESS ? 0 : (rc == 0 ? -2 : rc);
}

bool CentroidBridgeWrapper::loadFile(const QString &path)
{
    if (!loaded) return false;
    QByteArray ba = path.toLocal8Bit();
    int rc = CNC_Job_Load(ba.constData());
    if (rc != CNC_SUCCESS)
        qDebug() << "[BRIDGE] loadFile:" << path << "rc=" << rc;
    return rc == CNC_SUCCESS;
}

QString CentroidBridgeWrapper::cheminCnc(const QString &path)
{
    return QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath());
}

bool CentroidBridgeWrapper::programmeEnCours()
{
    if (!loaded) return false;
    int r = 0;
    if (CNC_State_IsJobRunning(&r) != CNC_SUCCESS) return false;
    return r != 0;
}

QString CentroidBridgeWrapper::programmeCharge()
{
    if (!loaded) return QString();
    char buf[1024] = {0};
    if (CNC_State_GetFullPathJobNameCurrent(buf, int(sizeof buf)) != CNC_SUCCESS) return QString();
    const QByteArray ba(buf);
    QString s = QString::fromUtf8(ba);
    if (s.contains(QChar::ReplacementCharacter)) s = QString::fromLocal8Bit(ba);
    return s.trimmed();
}

bool CentroidBridgeWrapper::envoyerProgramme(const QString &path, QString *erreur)
{
    auto refus = [&](const QString &m) { if (erreur) *erreur = m; qDebug() << "[BRIDGE] envoi refusé :" << m; return false; };
    if (!loaded) return refus(QString::fromUtf8("CNC12 n'est pas connecté"));
    const QFileInfo fi(path);
    if (!fi.exists()) return refus(QString::fromUtf8("Fichier introuvable : %1").arg(cheminCnc(path)));
    if (programmeEnCours()) return refus(QString::fromUtf8("Un programme tourne dans CNC12 : envoi impossible"));
    const QString cible = cheminCnc(path);
    const QByteArray ba = cible.toLocal8Bit();
    qDebug() << "[BRIDGE] CNC_Job_Load" << cible << fi.size() << "octets";
    CrashHandler::journal(QString("Chargement dans CNC12 : %1 (avant : %2)").arg(cible, programmeCharge()));
    // Code retour : 30 observé alors que CNC12 charge bien le programme ->
    // on ne s'y fie pas ; la vraie preuve est programmeCharge() == chemin.
    m_codeLoad = CNC_Job_Load(ba.constData());
    qDebug() << "[BRIDGE] CNC_Job_Load rc=" << m_codeLoad;
    return true;
}

void CentroidBridgeWrapper::viderMessages()
{
    if (!loaded) return;
    CNC_ClearUnhandledMessages();
}

void CentroidBridgeWrapper::handleVcpButtonRaw(int code)
{
    if (!loaded) return;
    if (code > 0) CNC_Plc_SetSkinEventState(code, 1);
    else          CNC_Plc_SetSkinEventState(-code, 0);
}

// ═══════════════════════════════════════════════════════════════════
//  VERSION STUB — sans DLL Centroid
//  Toutes les fonctions retournent des valeurs neutres.
//  Activer WITH_CENTROID_API dans cmake pour la version intégrée.
// ═══════════════════════════════════════════════════════════════════

QString CentroidBridgeWrapper::jobEnCours()
{
    if (!loaded) return QString();
    char buf[1024] = {0};
    if (CNC_Job_GetCurrentlyRunningJob(buf, int(sizeof buf)) != CNC_SUCCESS) return QString();
    const QString s = QString::fromLocal8Bit(buf).trimmed();
    return s == "NO_JOB_RUNNING" ? QString() : s;
}

bool CentroidBridgeWrapper::ecrireVariable(int numero, double valeur)
{
    return loaded && CNC_Job_SetSystemVariable(numero, valeur) == CNC_SUCCESS;
}

bool CentroidBridgeWrapper::lireVariable(int numero, double &valeur)
{
    return loaded && CNC_Job_GetSystemVariable(numero, &valeur) == CNC_SUCCESS;
}

void CentroidBridgeWrapper::annulerJob()
{
    if (loaded) CNC_Job_CancelExecution();
}

int CentroidBridgeWrapper::lancerVerifie(const QString &cmd, const QString &attendu, int delaiMs)
{
    if (!loaded) return -1;
    if (programmeEnCours()) {
        CrashHandler::journal(QString("Garde-fou : %1 NON envoye, CNC12 occupe (%2)").arg(cmd, jobEnCours()));
        return 7;
    }
    const QByteArray ba = cmd.toLatin1();
    const int rc = CNC_Job_RunCommand(ba.constData(), 0);
    if (rc != CNC_SUCCESS) {
        CrashHandler::journal(QString("Garde-fou : %1 refuse par CNC12 (code %2)").arg(cmd).arg(rc));
        return rc == 0 ? -2 : rc;
    }
    QElapsedTimer t; t.start();
    while (t.elapsed() < delaiMs) {
        if (programmeEnCours() && jobEnCours().contains(attendu, Qt::CaseInsensitive)) {
            CrashHandler::journal(QString("Garde-fou : %1 en cours apres %2 ms").arg(cmd).arg(t.elapsed()));
            return 0;
        }
        QThread::msleep(20);
    }
    // Acceptée mais pas exécutée : on ne laisse RIEN en attente d'un Cycle Start
    CNC_Job_CancelExecution();
    CrashHandler::journal(QString("Garde-fou : %1 accepte mais PAS execute en %2 ms -> Cycle Cancel (programme charge : %3)")
                              .arg(cmd).arg(delaiMs).arg(programmeCharge()));
    return -98;
}

#else

void CentroidBridgeWrapper::init()
{
    loaded = false;
    qDebug() << "[BRIDGE STUB] Mode standalone — CentroidAPI désactivée";
}

double CentroidBridgeWrapper::getWorkDro(int)    { return 0.0; }
double CentroidBridgeWrapper::getMachineDro(int) { return 0.0; }
double CentroidBridgeWrapper::getDroDTG(int)     { return 0.0; }

int CentroidBridgeWrapper::setWorkOffset(int axis, double value)
{ qDebug() << "[BRIDGE STUB] setWorkOffset ignoré axis=" << axis << "val=" << value; return -1; }

int CentroidBridgeWrapper::sendMdiCommand(const QString &cmd, bool)
{ qDebug() << "[BRIDGE STUB] sendMdiCommand ignoré:" << cmd; return -1; }
bool CentroidBridgeWrapper::voyant(int) { return false; }
bool CentroidBridgeWrapper::memoire(int) { return false; }
double CentroidBridgeWrapper::variableSysteme(int, double defaut) { return defaut; }
bool CentroidBridgeWrapper::manivelleTourneePlc(bool, double) { return false; }
bool CentroidBridgeWrapper::jogPlc(int, double) { return false; }
int CentroidBridgeWrapper::motPlc(int, int defaut) { return defaut; }
double CentroidBridgeWrapper::motFlottantPlc(int, double defaut) { return defaut; }
bool CentroidBridgeWrapper::ecrireSkinFlottant(int, double) { return false; }
bool CentroidBridgeWrapper::ecrireSkinMot(int, int) { return false; }

bool CentroidBridgeWrapper::loadFile(const QString &path)
{ qDebug() << "[BRIDGE STUB] loadFile ignoré:" << path; return false; }

void CentroidBridgeWrapper::handleVcpButtonRaw(int) {}
QString CentroidBridgeWrapper::cheminCnc(const QString &path) { return QDir::toNativeSeparators(QFileInfo(path).absoluteFilePath()); }
bool CentroidBridgeWrapper::programmeEnCours() { return false; }
QString CentroidBridgeWrapper::programmeCharge() { return QString(); }
bool CentroidBridgeWrapper::envoyerProgramme(const QString &, QString *erreur)
{ if (erreur) *erreur = QString::fromUtf8("API Centroid absente (mode autonome)"); return false; }
void CentroidBridgeWrapper::viderMessages() {}
CentroidBridgeWrapper::~CentroidBridgeWrapper() {}
bool CentroidBridgeWrapper::essayerPipe() { return false; }
void CentroidBridgeWrapper::finaliserConnexion() {}
void CentroidBridgeWrapper::preparerConnexion(int*, int*, int) {}
void CentroidBridgeWrapper::marquerConnecte(int, int) {}
bool CentroidBridgeWrapper::cnc12Lance() { return false; }
bool CentroidBridgeWrapper::lancerCnc12() { return false; }
void CentroidBridgeWrapper::ramenerDevant(WId) {}
int  CentroidBridgeWrapper::fermerCnc12() { return 0; }
bool CentroidBridgeWrapper::lanceParQtCreator() { return false; }
void CentroidBridgeWrapper::traiterEvenements() {}
bool CentroidBridgeWrapper::connecte() { return false; }
bool CentroidBridgeWrapper::repondreM2xx(bool, double) { return false; }
bool CentroidBridgeWrapper::lireDro(int, double *, int &n) { n = 0; return false; }
bool CentroidBridgeWrapper::droPousse(double *) { return false; }

int  CentroidBridgeWrapper::wcsActif() { return 0; }
bool CentroidBridgeWrapper::lireOrigine(int, double *) { return false; }
bool CentroidBridgeWrapper::lireAngleCsr(int, double &) { return false; }
int  CentroidBridgeWrapper::ecrireOrigines(const QVector<EcritureOrigine> &) { return -1; }
bool CentroidBridgeWrapper::positionPourOrigine(int, double &) { return false; }
int  CentroidBridgeWrapper::activerWcs(int) { return -1; }


QString CentroidBridgeWrapper::jobEnCours() { return QString(); }
bool CentroidBridgeWrapper::ecrireVariable(int, double) { return false; }
bool CentroidBridgeWrapper::lireVariable(int, double &) { return false; }
void CentroidBridgeWrapper::annulerJob() {}
int CentroidBridgeWrapper::lancerVerifie(const QString &, const QString &, int) { return -1; }

#endif // WITH_CENTROID_API

// 30/12/2026 : vitesses du jog continu tirées de la config CNC12 (pour les montrer
// dans Configuration) : x1 = jog lent, x10 = 25 % du jog rapide, x100 = jog rapide
// (98 % de la vitesse maxi au plus). X/Y : la plus petite des deux. maxXY : vitesse maxi.
void CentroidBridgeWrapper::avancesJogCnc12(double v[3], double *maxXY)
{
    double lent[2] = {0, 0}, rapide[2] = {0, 0}, maxi[2] = {0, 0};
    QFile cfg(Cnc12::fichierCfg());
    if (cfg.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString t = QString::fromUtf8(cfg.readAll());
        QRegularExpression reAxe("<v300_AxisInfo\\b[^>]*>");
        auto attr = [](const QString &bal, const QString &nom) -> double {
            QRegularExpression r(nom + "=\"([0-9.]+)\"");
            const auto m = r.match(bal);
            return m.hasMatch() ? m.captured(1).toDouble() : 0.0;
        };
        for (auto it = reAxe.globalMatch(t); it.hasNext(); ) {
            const QString bal = it.next().captured(0);
            const auto ml = QRegularExpression("v300_Label=\"([A-Z])\"").match(bal);
            if (!ml.hasMatch()) continue;
            const int i = ml.captured(1) == "X" ? 0 : ml.captured(1) == "Y" ? 1 : -1;
            if (i < 0 || maxi[i] > 0) continue;
            lent[i] = attr(bal, "v300_SlowJog"); rapide[i] = attr(bal, "v300_FastJog"); maxi[i] = attr(bal, "v300_MaxRate");
        }
    }
    auto pp = [](double a, double b) { return (a > 0 && b > 0) ? qMin(a, b) : (a > 0 ? a : b); };
    const double l = pp(lent[0], lent[1]), r = pp(rapide[0], rapide[1]);
    const double m = (maxi[0] > 0 && maxi[1] > 0) ? qMin(maxi[0], maxi[1]) : 0.0;
    if (maxXY) *maxXY = m;
    v[0] = v[1] = v[2] = 0;
    if (m <= 0) return;
    v[2] = (r > 0) ? qMin(r, 0.98 * m) : 0.98 * m;
    v[0] = (l > 0) ? qMin(l, v[2]) : qMin(250.0, v[2]);
    v[1] = qBound(v[0], (r > 0 ? 0.25 * r : 1000.0), v[2]);
}
