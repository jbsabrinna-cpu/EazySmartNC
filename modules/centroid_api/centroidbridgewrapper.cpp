#include "../../crashhandler.h"
#include "CentroidBridgeWrapper.h"
#include <QDebug>
#include <QThread>
#include <QFileInfo>
#include <QDir>
#include <QDateTime>

CentroidBridgeWrapper::CentroidBridgeWrapper(QObject *parent) : QObject(parent) {}

bool CentroidBridgeWrapper::isLoaded() const { return loaded; }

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
    loaded = true;
    m_perteSignalee = false;
    m_revCnc12 = CNC_GetCNC12BuildRevision();
    m_revApi   = CNC_GetAPIBuildRevision();
    // Numéros de ligne du programme principal (pas ceux des macros appelées)
    CNC_InboundComm_ChangeJobInfoType(1);   // JobInfoType::TOP_LEVEL
    CNC_ClearEvents();
    CNC_StartListening();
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
    return exe == "cncm.exe" || exe == "virtualcontrolpanel.exe" || exe == "keyboardjogpanel.exe";
}

void CentroidBridgeWrapper::ramenerDevant(WId fenetre)
{
    HWND moi = reinterpret_cast<HWND>(fenetre);
    HWND actif = GetForegroundWindow();
    if (actif == moi || !fenetreDeCnc12(actif)) return;
    const DWORD tActif = GetWindowThreadProcessId(actif, nullptr);
    const DWORD tMoi = GetCurrentThreadId();
    AttachThreadInput(tActif, tMoi, TRUE);
    if (IsIconic(moi)) ShowWindow(moi, SW_RESTORE);
    SetForegroundWindow(moi);
    BringWindowToTop(moi);
    AttachThreadInput(tActif, tMoi, FALSE);
}

bool CentroidBridgeWrapper::cnc12Lance()
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    bool trouve = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !trouve; ok = Process32NextW(snap, &pe))
        trouve = QString::fromWCharArray(pe.szExeFile).compare("cncm.exe", Qt::CaseInsensitive) == 0;
    CloseHandle(snap);
    return trouve;
}

bool CentroidBridgeWrapper::lancerCnc12()
{
    const QString exe = "C:/cncm/cncm.exe";
    if (!QFileInfo::exists(exe)) { qDebug() << "[BRIDGE] cncm.exe introuvable"; return false; }
    const bool ok = QProcess::startDetached(exe, {"--adjustfortaskbar"}, "C:/cncm");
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
        if (CNC_Wcs_GetWorkpieceOriginByWcs(wcs, a + 1, &v) != CNC_SUCCESS) return false;
        xyz[a] = v;
    }
    return true;
}

bool CentroidBridgeWrapper::lireAngleCsr(int wcs, double &angle)
{
    if (!loaded || wcs < 1 || wcs > 18) return false;
    double v = 0.0;
    if (CNC_CSR_GetAngleWcs(wcs, &v) != CNC_SUCCESS) return false;
    angle = v;
    return true;
}

int CentroidBridgeWrapper::ecrireOrigine(int wcs, int axe, double valeur)
{
    if (!loaded) return -1;
    if (wcs < 1 || wcs > 18 || axe < 0 || axe > 2) return -3;
    // SetWorkpieceLocation(wcs, axe, L) : on ne suppose pas le sens de L
    // (valeur directe, opposée, ou décalée) : on écrit, on relit l'origine
    // dans le tableau de CNC12 et on corrige — comme setWorkOffset.
    auto relire = [&](double &o) {
        QThread::msleep(60);
        return CNC_Wcs_GetWorkpieceOriginByWcs(wcs, axe + 1, &o) == CNC_SUCCESS;
    };
    double L1 = valeur, o1 = 0.0;
    int rc = CNC_Wcs_SetWorkpieceLocationByWcs(wcs, axe + 1, L1);
    if (rc != CNC_SUCCESS) { qDebug() << "[ORIGINES] SetLocation rc=" << rc; return rc; }
    if (!relire(o1)) return -4;
    if (qAbs(o1 - valeur) <= 1e-4) {
        CrashHandler::journal(QString("Origine %1 axe %2 = %3 (directe)").arg(wcs).arg("XYZ"[axe]).arg(valeur, 0, 'f', 4));
        return 0;
    }
    // Deuxième point pour connaître la relation o = s·L + b
    const double L2 = L1 + 10.0; double o2 = 0.0;
    rc = CNC_Wcs_SetWorkpieceLocationByWcs(wcs, axe + 1, L2);
    if (rc != CNC_SUCCESS || !relire(o2)) return rc != CNC_SUCCESS ? rc : -4;
    const double s = (o2 - o1) / 10.0;
    if (qAbs(qAbs(s) - 1.0) > 1e-3) {                  // ni +1 ni -1 : on n'insiste pas
        qDebug() << "[ORIGINES] relation inattendue s=" << s << "o1=" << o1 << "o2=" << o2;
        return -98;
    }
    const double L = L1 + (valeur - o1) / s;
    rc = CNC_Wcs_SetWorkpieceLocationByWcs(wcs, axe + 1, L);
    double o = 0.0;
    if (rc != CNC_SUCCESS || !relire(o)) return rc != CNC_SUCCESS ? rc : -4;
    CrashHandler::journal(QString("Origine %1 axe %2 = %3 (L=%4, s=%5, relu %6)")
                              .arg(wcs).arg("XYZ"[axe]).arg(valeur, 0, 'f', 4)
                              .arg(L, 0, 'f', 4).arg(s, 0, 'f', 0).arg(o, 0, 'f', 4));
    return qAbs(o - valeur) <= 1e-4 ? 0 : -99;
}

int CentroidBridgeWrapper::memoriserOrigine(int wcs, int axe)
{
    if (!loaded) return -1;
    if (wcs < 1 || wcs > 18 || axe < 0 || axe > 2) return -3;
    const int rc = CNC_Wcs_SetWorkpieceOriginByWcsAxis(wcs, axe + 1);
    CrashHandler::journal(QString("Origine %1 axe %2 = position actuelle -> %3")
                              .arg(wcs).arg("XYZ"[axe]).arg(rc == CNC_SUCCESS ? QString("OK") : QString("code %1").arg(rc)));
    return rc == CNC_SUCCESS ? 0 : rc;
}

int CentroidBridgeWrapper::ecrireAngleCsr(int wcs, double angle)
{
    if (!loaded) return -1;
    if (wcs < 1 || wcs > 18) return -3;
    const int rc = CNC_CSR_SetAngleWcs(wcs, angle);
    if (rc != CNC_SUCCESS) { qDebug() << "[ORIGINES] CSR SetAngle rc=" << rc; return rc; }
    double relu = 0.0;
    QThread::msleep(60);
    if (CNC_CSR_GetAngleWcs(wcs, &relu) != CNC_SUCCESS) return -4;
    CrashHandler::journal(QString("Rotation SPC origine %1 = %2 (relu %3)").arg(wcs).arg(angle, 0, 'f', 4).arg(relu, 0, 'f', 4));
    return qAbs(relu - angle) <= 1e-4 ? 0 : -99;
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
    QByteArray ba = cmd.toLatin1();
    // attendreDepart : CNC12 attend Cycle Start avant d'exécuter (comme le TNC)
    int rc = CNC_Job_RunCommand(ba.constData(), attendreDepart ? 1 : 0);
    CrashHandler::journal(QString("IMD %1%2 -> %3  (programme charge : %4, en cours : %5)")
                              .arg(cmd, attendreDepart ? " [attend Depart]" : "")
                              .arg(rc == CNC_SUCCESS ? QString("accepte") : QString("REFUSE code %1").arg(rc))
                              .arg(programmeCharge()).arg(programmeEnCours() ? "oui" : "non"));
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
bool CentroidBridgeWrapper::cnc12Lance() { return false; }
bool CentroidBridgeWrapper::lancerCnc12() { return false; }
void CentroidBridgeWrapper::ramenerDevant(WId) {}
void CentroidBridgeWrapper::traiterEvenements() {}
bool CentroidBridgeWrapper::connecte() { return false; }
bool CentroidBridgeWrapper::repondreM2xx(bool, double) { return false; }
bool CentroidBridgeWrapper::lireDro(int, double *, int &n) { n = 0; return false; }
bool CentroidBridgeWrapper::droPousse(double *) { return false; }

int  CentroidBridgeWrapper::wcsActif() { return 0; }
bool CentroidBridgeWrapper::lireOrigine(int, double *) { return false; }
bool CentroidBridgeWrapper::lireAngleCsr(int, double &) { return false; }
int  CentroidBridgeWrapper::ecrireOrigine(int, int, double) { return -1; }
int  CentroidBridgeWrapper::memoriserOrigine(int, int) { return -1; }
int  CentroidBridgeWrapper::ecrireAngleCsr(int, double) { return -1; }
int  CentroidBridgeWrapper::activerWcs(int) { return -1; }

#endif // WITH_CENTROID_API
