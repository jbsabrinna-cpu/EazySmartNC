#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  diagnostic.cpp — voir diagnostic.h
// ═══════════════════════════════════════════════════════════════
#include "cnc12dossier.h"
#include "diagnostic.h"
#include "crashhandler.h"
#include "centroidbridgewrapper.h"
#include <QTimer>
#include <QWidget>
#include <QSettings>
#include <QFileInfo>
#include <QHash>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QTextStream>
#include <QCryptographicHash>
#include <cmath>

#ifdef WITH_CENTROID_API
#include "CentroidWrapper.h"
static const int OK = 30;                 // CNC_SUCCESS de l'API Centroid
#endif
#ifdef Q_OS_WIN
#include <windows.h>
#include <setupapi.h>
#include <devguid.h>
#pragma comment(lib, "setupapi.lib")
#endif


Diagnostic &Diagnostic::instance()
{
    static Diagnostic *d = new Diagnostic;
    return *d;
}

bool Diagnostic::actif()
{
    return QSettings("EazyNC", "EazyNC").value("diag/actif", true).toBool();
}

void Diagnostic::setActif(bool on)
{
    QSettings("EazyNC", "EazyNC").setValue("diag/actif", on);
}

void Diagnostic::note(const QString &txt)
{
    if (!actif()) return;
    CrashHandler::log("[DIAG] " + txt);
}

static QString nomEvenementVcp(int c)
{
    static const QHash<int, QString> noms = {
        {37, "JOG X-"}, {39, "JOG X+"}, {43, "JOG Y-"}, {33, "JOG Y+"}, {45, "JOG Z-"}, {35, "JOG Z+"},
        {26, "INC/CONT"}, {27, "x1"}, {28, "x10"}, {29, "x100"}, {30, "MPG"}, {38, "LIEVRE/TORTUE"},
        {50, "CYCLE START"}, {46, "CYCLE STOP"}, {49, "FEED HOLD"}, {56, "RESET"},
        {17, "BROCHE START"}, {16, "BROCHE STOP"}, {7, "BROCHE CW"}, {12, "BROCHE CCW"}, {2, "BROCHE AUTO"},
        {1, "BROCHE +"}, {11, "BROCHE -"}, {6, "BROCHE 100%"},
        {54, "AVANCE +"}, {52, "AVANCE -"}, {53, "AVANCE 100%"}, {111, "AVANCE 75%"}, {112, "AVANCE 50%"}, {113, "AVANCE 25%"} };
    return noms.value(c, QString("code %1").arg(c));
}

void Diagnostic::evenementVcp(int code, bool appui)
{
    if (!actif()) return;
    // nouvel appui de jog : la mesure du mouvement précédent s'arrête là
    static const QVector<int> jogs = {33, 35, 37, 39, 43, 45};
    if (appui && m_bouge && jogs.contains(code)) finirMouvement("nouvel appui");
    if (appui && jogs.contains(code)) m_tAppuiJog = m_horloge.elapsed();
    // 25/12/2026 : plus aucune lecture CNC12 ici. Les voyants et le PLC lus à
    // chaque appui (une quinzaine d'appels) retenaient le programme pendant
    // qu'on tenait un jog : le relâché et le suivant partaient en retard.
    // L'état est écrit à la fin du mouvement, une fois le bouton lâché.
    if (jogs.contains(code)) m_jogTenu = appui;
    note(QString("bouton EazySmartNC -> VCP : %1 %2").arg(nomEvenementVcp(code), appui ? "appui" : "relache"));
    // 26/12/2026 : touches de mode (INC/CONT, x1, x10, x100, MPG, lent/rapide) :
    // état des voyants 0,4 s plus tard, pour voir si le PLC les a pris
    static const QVector<int> modes = {26, 27, 28, 29, 30, 38};
    if (appui && modes.contains(code))
        QTimer::singleShot(400, this, [this, code] {
            if (actif()) note(QString("   -> apres %1 : voyants %2").arg(nomEvenementVcp(code), etatVoyants()));
        });
}

// ── Voyants VCP lus dans les sorties PLC (mêmes numéros que MainWindow) ──
QString Diagnostic::etatVoyants()
{
    if (!m_bridge || !m_bridge->isLoaded()) return "CNC12 non connecte";
    auto v = [this](int o) { return m_bridge->voyant(o); };
    QString s;
    s += v(1082) ? "INC" : "CONT";
    s += v(1083) ? " x1" : "";
    s += v(1084) ? " x10" : "";
    s += v(1085) ? " x100" : "";
    s += v(1086) ? " MPG" : "";
    s += v(1094) ? " lievre/tortue(1094)=1" : " lievre/tortue(1094)=0";
    s += v(1058) ? " AUTO" : " MAN";
#ifdef WITH_CENTROID_API
    int fo = -1; if (CNC_State_GetFeedrateOverride(&fo) == OK) s += QString(" avance%=%1").arg(fo);
    int js = -1; if (CNC_State_GetJogState(&js) == OK) s += QString(" jogState=%1").arg(js);
    s += QString(" leds=0x%1").arg(QString::number(CNC_Plc_GetVcpLedStates(), 16));
#endif
    return s;
}

// ── Instantané CNC12 : config de jog + entrées PLC ──
void Diagnostic::instantaneCnc(const QString &pourquoi, bool toutesEntrees)
{
#ifdef WITH_CENTROID_API
    if (!m_bridge || !m_bridge->isLoaded()) return;
    if (toutesEntrees) {
        note("=== instantane CNC12 (" + pourquoi + ") ===");
        note(QString("CNC12 build %1, API build %2").arg(CNC_GetCNC12BuildRevision()).arg(CNC_GetAPIBuildRevision()));
        int ct = -1; if (CNC_State_GetConsoleType(&ct) == OK) note(QString("type de pupitre (console) = %1").arg(ct));
        for (int ax = 0; ax <= 4; ++ax) {
            char lab[8] = {0};
            if (CNC_Axis_GetLabel(ax, lab) != OK || !lab[0]) continue;
            QString l = QString("axe %1 (%2) :").arg(ax).arg(QString::fromLatin1(lab));
            for (int r = 0; r < 6; ++r) { double v = 0; if (CNC_Axis_GetRate(ax, r, &v) == OK) l += QString(" vitesse[%1]=%2").arg(r).arg(v); }
            double a = 0; if (CNC_Axis_GetAccelTime(ax, &a) == OK) l += QString(" accel=%1s").arg(a);
            double cpt = 0; if (CNC_Axis_GetCountsPerTurn(ax, &cpt) == OK) l += QString(" pas/tour=%1").arg(cpt);
            double vis = 0; if (CNC_Axis_GetScrewPitch(ax, &vis) == OK) l += QString(" pas-vis=%1").arg(vis);
            note(l);
        }
        note("voyants : " + etatVoyants());
        QStringList prm;
        for (int n : {170, 219, 348, 413, 441, 856}) {
            double v = 0;
            if (CNC_Parameter_GetMachineParameterValue(n, &v) == OK) prm << QString("P%1=%2").arg(n).arg(v);
        }
        note("parametres : " + prm.join(' ') + "   (348=15 : manivelle sans fil ; 441 : axe manivelle ; 856 : jog au demarrage)");
        chargerSymbolesPlc();
        note("PLC jog : " + etatJogPlc());
        infosFichiers();
        listerUsb(true);
    }
    // entrées PLC 1..64 : tout au départ, puis seulement celles qui changent
    if (m_entrees.size() != 64) m_entrees = QVector<int>(64, -1);
    QStringList chg, actives;
    for (int i = 1; i <= 64; ++i) {
        const int e = CNC_Plc_GetInputStateBool(i) ? 1 : 0;
        if (e) actives << QString("INP%1").arg(i);
        if (m_entrees[i - 1] != -1 && m_entrees[i - 1] != e) chg << QString("INP%1=%2").arg(i).arg(e);
        m_entrees[i - 1] = e;
    }
    if (toutesEntrees) note("entrees PLC allumees : " + (actives.isEmpty() ? QString("aucune") : actives.join(' ')));
    else if (!chg.isEmpty()) note("entrees PLC changees (" + pourquoi + ") : " + chg.join(' '));
#else
    Q_UNUSED(pourquoi); Q_UNUSED(toutesEntrees);
#endif
}

#ifdef Q_OS_WIN
// ── Fenêtres Windows ──
static QString processusDe(HWND h)
{
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    QString nom;
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (p) {
        wchar_t buf[MAX_PATH]; DWORD n = MAX_PATH;
        if (QueryFullProcessImageNameW(p, 0, buf, &n)) nom = QFileInfo(QString::fromWCharArray(buf, int(n))).fileName();
        CloseHandle(p);
    }
    return nom;
}
static QString titreDe(HWND h)
{
    wchar_t buf[256]; const int n = GetWindowTextW(h, buf, 255);
    return n > 0 ? QString::fromWCharArray(buf, n) : QString();
}
static void CALLBACK crochetPremierPlan(HWINEVENTHOOK, DWORD, HWND hwnd, LONG idObject, LONG, DWORD, DWORD)
{
    if (idObject != OBJID_WINDOW || !hwnd) return;
    Diagnostic::instance().premierPlan(hwnd);
}
#endif

void Diagnostic::premierPlan(void *h)
{
#ifdef Q_OS_WIN
    if (!actif()) return;
    HWND hwnd = HWND(h);
    const QString titre = titreDe(hwnd);
    if (titre.isEmpty()) return;                       // fenêtres techniques sans titre : bruit
    const QString l = processusDe(hwnd) + " « " + titre + " »";
    if (l == m_dernierPlan) return;
    m_dernierPlan = l;
    note("premier plan : " + l);
#else
    Q_UNUSED(h);
#endif
}

void Diagnostic::verifierFenetres()
{
#ifdef Q_OS_WIN
    if (!actif() || !m_fenetre) return;
    HWND moi = GetAncestor(HWND(m_fenetre->winId()), GA_ROOT);
    RECT rMoi{}; GetWindowRect(moi, &rMoi);
    // parcours de l'ordre d'empilement, du dessus vers le dessous
    int rangMoi = -1, rang = 0;
    struct Fen { HWND h; int rang; QString proc; };
    QVector<Fen> cnc;
    for (HWND h = GetTopWindow(nullptr); h; h = GetWindow(h, GW_HWNDNEXT), ++rang) {
        if (h == moi) { rangMoi = rang; continue; }
        if (!IsWindowVisible(h)) continue;
        const QString p = processusDe(h);
        if (p.compare("VirtualControlPanel.exe", Qt::CaseInsensitive) == 0
            || Cnc12::estExeCnc12(p))
            cnc.append({h, rang, p});
    }
    QStringList etat;
    etat << QString("EazySmartNC %1%2 [%3,%4 %5x%6]")
            .arg(IsIconic(moi) ? "reduit" : "visible", GetForegroundWindow() == moi ? " AU PREMIER PLAN" : "")
            .arg(rMoi.left).arg(rMoi.top).arg(rMoi.right - rMoi.left).arg(rMoi.bottom - rMoi.top);
    for (const Fen &f : cnc) {
        RECT r{}; GetWindowRect(f.h, &r);
        RECT inter{};
        const bool chevauche = IntersectRect(&inter, &r, &rMoi) != 0;
        const bool topmost = (GetWindowLongW(f.h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
        const bool dessus = rangMoi < 0 || f.rang < rangMoi;
        etat << QString("%1 « %2 »%3%4%5 [%6,%7 %8x%9]")
                .arg(f.proc, titreDe(f.h),
                     topmost ? " TOUJOURS-DEVANT" : "",
                     (dessus && chevauche) ? " PAR-DESSUS-EAZYNC" : (dessus ? " au-dessus (sans chevaucher)" : " derriere"),
                     IsIconic(f.h) ? " reduite" : "")
                .arg(r.left).arg(r.top).arg(r.right - r.left).arg(r.bottom - r.top);
    }
    const QString s = etat.join("  |  ");
    if (s != m_dernierEtatVcp) { m_dernierEtatVcp = s; note("fenetres : " + s); }
#endif
}

// ═══════════════════════════════════════════════════════════════
//  PLC : bits et mots du jog, lus par leur NOM dans plc.map
//  (table écrite par CNC12 à la compilation du PLC qui tourne).
//  Format d'une ligne : ligne colonne NOM type index(base 0)
//  type 12 = MEM, type 6 = W.
// ═══════════════════════════════════════════════════════════════
static const char *MEMS_JOG[] = {
    "FastJog_M", "ContinuousJog_M", "DoorOpenSlowJog_M", "ProbeProtectionEnable_M",
    "ProbeToolTripped_M", "AuxToolTripped_M", "ProbeToolDetect_M", "AuxToolDetect_M",
    "MPG_M", "HandWheel_M", "UsbMpgOn_M", "UsbMpgPresent_M", "MpgZAxisLocked_M",
    "UsbMpgWheelMoving_M", "IsUsbMpgAxisSelected_M", "AllJogDisabled_M", "JogProbeFault_M",
    "KbJpActive_M", "OnAtPowerUp_M", "JogOverOnly_M", "True_M" };
static const char *MOTS_JOG[] = {
    "UsbAxisMonitor_W", "UsbScaleMonitor_W", "ExtUsb_MPGAxisSelect_W", "ShuttleAxisSelect_W",
    "DefaultJogging_W", "P170Value_W", "InfoMsg_W", "ErrorMsg_W" };

void Diagnostic::chargerSymbolesPlc()
{
    m_symMem.clear(); m_symMot.clear(); m_plcEazync = false;
    QFile f(Cnc12::chemin("plc.map"));
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!f.atEnd()) {
            const QList<QByteArray> c = f.readLine().simplified().split(' ');
            if (c.size() < 5) continue;
            const QString nom = QString::fromLatin1(c[2]);
            bool ok1 = false, ok2 = false;
            const int type = c[3].toInt(&ok1), idx = c[4].toInt(&ok2);
            if (!ok1 || !ok2) continue;
            if (type == 12 && !m_symMem.contains(nom)) m_symMem.insert(nom, idx + 1);
            if (type == 6 && !m_symMot.contains(nom)) m_symMot.insert(nom, idx + 1);
            if (nom.startsWith("Ez") && (nom.endsWith("_W") || nom.endsWith("_FW"))) m_plcEazync = true;
        }
    }
    // secours : numéros du PLC Acorn d'origine (v5.42)
    static const QHash<QString, int> defMem = {
        {"FastJog_M",136},{"ContinuousJog_M",135},{"DoorOpenSlowJog_M",24},{"ProbeProtectionEnable_M",165},
        {"ProbeToolTripped_M",168},{"AuxToolTripped_M",170},{"ProbeToolDetect_M",167},{"AuxToolDetect_M",169},
        {"MPG_M",544},{"HandWheel_M",545},{"UsbMpgOn_M",690},{"UsbMpgPresent_M",691},{"MpgZAxisLocked_M",693},
        {"UsbMpgWheelMoving_M",696},{"IsUsbMpgAxisSelected_M",541},{"AllJogDisabled_M",149},{"JogProbeFault_M",535},
        {"KbJpActive_M",519},{"OnAtPowerUp_M",521},{"JogOverOnly_M",503},{"True_M",81}};
    static const QHash<QString, int> defMot = {
        {"UsbAxisMonitor_W",26},{"UsbScaleMonitor_W",27},{"ExtUsb_MPGAxisSelect_W",9},{"ShuttleAxisSelect_W",10},
        {"DefaultJogging_W",43},{"P170Value_W",68},{"InfoMsg_W",16}};
    const bool depuisMap = !m_symMem.isEmpty();
    for (auto it = defMem.begin(); it != defMem.end(); ++it) if (!m_symMem.contains(it.key())) m_symMem.insert(it.key(), it.value());
    for (auto it = defMot.begin(); it != defMot.end(); ++it) if (!m_symMot.contains(it.key())) m_symMot.insert(it.key(), it.value());
    m_symOk = true;
#ifdef WITH_CENTROID_API
    // calage de l'API : True_M est toujours à 1
    const int tm = m_symMem.value("True_M", 81);
    const bool b1 = CNC_Plc_GetMemoryStateBool(tm), b0 = CNC_Plc_GetMemoryStateBool(tm - 1);
    m_decMem = b1 ? 0 : (b0 ? -1 : 0);
    // mots : DefaultJogging_W = paramètre 856
    double p856 = -1; CNC_Parameter_GetMachineParameterValue(856, &p856);
    const int dj = m_symMot.value("DefaultJogging_W", 43);
    int v1 = -999, v0 = -999;
    const int r1 = CNC_Plc_GetWordValue(dj, &v1), r0 = CNC_Plc_GetWordValue(dj - 1, &v0);
    m_decMot = (v1 == int(p856)) ? 0 : ((v0 == int(p856)) ? -1 : 0);
    note(QString("PLC actif : %1  |  symboles %2  |  calage API : MEM True_M %3/%4 -> base %5 ; W DefaultJogging %6/%7 (rc %8/%9) vs P856=%10 -> base %11")
         .arg(m_plcEazync ? "PLC EazyNC" : "PLC d'origine (sans EazyNC)",
              depuisMap ? "lus dans plc.map" : "plc.map illisible : numeros d'origine")
         .arg(b1).arg(b0).arg(m_decMem ? 0 : 1)
         .arg(v1).arg(v0).arg(r1).arg(r0).arg(p856).arg(m_decMot ? 0 : 1));
#endif
}

int Diagnostic::memPlc(const QString &nom)
{
#ifdef WITH_CENTROID_API
    if (!m_symOk || !m_symMem.contains(nom)) return -1;
    return CNC_Plc_GetMemoryStateBool(m_symMem.value(nom) + m_decMem) ? 1 : 0;
#else
    Q_UNUSED(nom); return -1;
#endif
}

int Diagnostic::motPlc(const QString &nom, bool *ok)
{
    if (ok) *ok = false;
#ifdef WITH_CENTROID_API
    if (!m_symOk || !m_symMot.contains(nom)) return 0;
    int v = 0;
    if (CNC_Plc_GetWordValue(m_symMot.value(nom) + m_decMot, &v) != OK) return 0;
    if (ok) *ok = true;
    return v;
#else
    Q_UNUSED(nom); return 0;
#endif
}

// État du jog vu par le PLC + la RAISON du jog lent (logique du PLC Acorn d'origine)
QString Diagnostic::etatJogPlc(QString *cle)
{
    if (!m_bridge || !m_bridge->isLoaded()) return "CNC12 non connecte";
    if (!m_symOk) chargerSymbolesPlc();
    QStringList on;
    for (const char *n : MEMS_JOG) {
        const QString s = QString::fromLatin1(n);
        if (s == "True_M") continue;
        if (memPlc(s) == 1) on << s;
    }
    QStringList mots;
    QHash<QString, int> w;
    for (const char *n : MOTS_JOG) {
        bool ok = false; const int v = motPlc(QString::fromLatin1(n), &ok);
        if (ok) { w.insert(QString::fromLatin1(n), v); mots << QString("%1=%2").arg(QString::fromLatin1(n)).arg(v); }
    }
    const bool lievre = m_bridge->voyant(1094), mpgLed = m_bridge->voyant(1086);
    const int echelle = w.value("UsbScaleMonitor_W", -1);
    const int axeUsb = w.value("UsbAxisMonitor_W", 0);
    const int axeExt = w.value("ExtUsb_MPGAxisSelect_W", 0);
    const bool mpgOn = on.contains("UsbMpgOn_M");
    QStringList raisons;
    // PLC Acorn d'origine (JogPanelStage, x1/x10/x100) : quand la manivelle sans fil a
    // un axe choisi (UsbMpgOn_M) ET que le voyant MPG est allumé, c'est l'ÉCHELLE DE LA
    // MANIVELLE qui fixe x1/x10/x100 : les boutons x1/x10/x100 du VCP sont ignorés.
    // Le voyant MPG se rallume tout seul quand on tourne le sélecteur d'axe de la manivelle.
    if (mpgOn && mpgLed)
        raisons << QString("MANIVELLE ACTIVE (axe %1, voyant MPG allume) : l'echelle de la manivelle x%2 IMPOSE x1/x10/x100, "
                           "les boutons x1/x10/x100 sont ignores%3")
                   .arg(axeUsb).arg(echelle)
                   .arg(echelle == 1 ? " -> jog BLOQUE EN x1 (lent)" : QString());
    else if (mpgOn)
        raisons << QString("manivelle : axe %1 choisi, echelle x%2, mais voyant MPG eteint -> boutons x1/x10/x100 libres").arg(axeUsb).arg(echelle);
    else if (axeExt > 0)
        raisons << QString("manivelle externe : axe %1 choisi").arg(axeExt);
    if (on.contains("MpgZAxisLocked_M")) raisons << "Z verrouille en x100 par la manivelle (passe en x10)";
    if (on.contains("DoorOpenSlowJog_M")) raisons << "PORTE OUVERTE (jog lent / x10 maxi)";
    if ((on.contains("ProbeToolTripped_M") || on.contains("AuxToolTripped_M")) && on.contains("ProbeProtectionEnable_M"))
        raisons << "PALPEUR / TT DECLENCHE (le PLC change le lievre/tortue et bloque le sens du contact)";
    if (on.contains("AllJogDisabled_M")) raisons << "JOG BLOQUE (AllJogDisabled)";
    if (on.contains("JogProbeFault_M")) raisons << "defaut palpeur pendant jog";
    const QString diag = QString("lievre/tortue(voyant1094)=%1 MPG(voyant1086)=%2 -> ")
                             .arg(lievre ? "allume" : "eteint", mpgLed ? "allume" : "eteint")
                         + (raisons.isEmpty() ? QString("rien ne bride le jog") : raisons.join(" ; "));
    if (cle) {
        QStringList k = on; k.removeAll("UsbMpgWheelMoving_M");
        QStringList km; for (auto it = w.begin(); it != w.end(); ++it) if (it.key() != "InfoMsg_W" && it.key() != "ErrorMsg_W") km << QString("%1=%2").arg(it.key()).arg(it.value());
        km.sort();
        *cle = k.join(',') + "|" + km.join(',') + "|" + (lievre ? "L" : "R") + (mpgLed ? "M" : "-");
    }
    return diag + "   [bits : " + (on.isEmpty() ? QString("aucun") : on.join(' ')) + "]  [mots : " + mots.join(' ') + "]";
}

void Diagnostic::surveillerPlc()
{
    if (!m_bridge || !m_bridge->isLoaded()) return;
    QString cle;
    const QString s = etatJogPlc(&cle);
    if (cle == m_dernierePlc) return;
    const bool premier = m_dernierePlc.isEmpty();
    m_dernierePlc = cle;
    if (!premier) note("PLC jog a change : " + s);
}

// Fichiers : quel PLC tourne, dates, et copie des réglages dans journaux/
void Diagnostic::infosFichiers()
{
    const QDir d(Cnc12::dossier());
    QStringList l;
    for (const QFileInfo &fi : d.entryInfoList({"*.plc", "*plc*.src", "plc.map", QFileInfo(Cnc12::fichierCfg()).fileName(), QFileInfo(Cnc12::fichierPrm()).fileName()}, QDir::Files, QDir::Name)) {
        QString h;
        if (fi.size() < 2 * 1024 * 1024) {
            QFile f(fi.absoluteFilePath());
            if (f.open(QIODevice::ReadOnly)) h = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Md5).toHex().left(8);
        }
        l << QString("%1 %2o %3 md5:%4").arg(fi.fileName()).arg(fi.size())
                 .arg(fi.lastModified().toString("dd/MM/yyyy HH:mm")).arg(h);
    }
    note("fichiers CNC12 : " + l.join("  |  "));
    // copie des réglages (vitesses, paramètres) : à joindre au journal
    const QString dest = CrashHandler::dossierJournaux() + "/reglages_" + QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    if (QDir().mkpath(dest)) {
        QStringList copies;
        for (const QString &n : {QFileInfo(Cnc12::fichierCfg()).fileName(), QFileInfo(Cnc12::fichierPrm()).fileName()})
            if (QFile::copy(d.filePath(n), dest + "/" + n)) copies << n;
        note("reglages copies dans " + QDir::toNativeSeparators(dest) + " : " + copies.join(", "));
    }
}

// Appareils USB présents (manivelle sans fil, clé…) : liste, puis changements
void Diagnostic::listerUsb(bool tout)
{
#ifdef Q_OS_WIN
    QStringList liste;
    HDEVINFO h = SetupDiGetClassDevsW(nullptr, L"USB", nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (h == INVALID_HANDLE_VALUE) return;
    SP_DEVINFO_DATA dd; dd.cbSize = sizeof(dd);
    for (DWORD i = 0; SetupDiEnumDeviceInfo(h, i, &dd); ++i) {
        auto prop = [&](DWORD p) {
            wchar_t buf[512] = {0}; DWORD type = 0;
            if (!SetupDiGetDeviceRegistryPropertyW(h, &dd, p, &type, reinterpret_cast<PBYTE>(buf), sizeof(buf) - 2, nullptr)) return QString();
            return QString::fromWCharArray(buf);              // REG_MULTI_SZ : 1re chaîne
        };
        QString nom = prop(SPDRP_FRIENDLYNAME);
        if (nom.isEmpty()) nom = prop(SPDRP_DEVICEDESC);
        const QString id = prop(SPDRP_HARDWAREID);
        if (nom.contains("Hub", Qt::CaseInsensitive) || nom.contains("Concentrateur", Qt::CaseInsensitive)
            || id.contains("ROOT_HUB", Qt::CaseInsensitive)) continue;
        liste << QString("%1 [%2]").arg(nom, id.section('&', 0, 1));
    }
    SetupDiDestroyDeviceInfoList(h);
    liste.sort();
    if (tout) note(QString("USB branches (%1) : ").arg(liste.size()) + liste.join("  |  "));
    else if (liste != m_usb) {
        QStringList plus, moins;
        for (const QString &s : liste) if (!m_usb.contains(s)) plus << s;
        for (const QString &s : m_usb) if (!liste.contains(s)) moins << s;
        if (!plus.isEmpty()) note("USB BRANCHE : " + plus.join("  |  "));
        if (!moins.isEmpty()) note("USB DEBRANCHE : " + moins.join("  |  "));
    }
    m_usb = liste;
#else
    Q_UNUSED(tout);
#endif
}

void Diagnostic::commandeEnvoyee(const QString &cmd, int rc)
{
    if (!actif()) return;
    if (m_bouge) finirMouvement("nouvelle commande");
    note(QString("commande EazySmartNC -> CNC12 : %1  (%2)   | voyants : %3")
         .arg(cmd, rc == 0 ? QStringLiteral("acceptee") : QString("REFUSEE code %1").arg(rc), etatVoyants()));
}

// ── Fin d'un mouvement : distance par axe, vitesse moyenne et maxi (sur 0,3 s) ──
void Diagnostic::finirMouvement(const QString &pourquoi)
{
    m_bouge = false;
    if (m_ech.size() < 2) { m_ech.clear(); return; }
    const Echantillon &a = m_ech.first(), &b = m_ech.last();
    double dl[3]; for (int i = 0; i < 3; ++i) dl[i] = b.p[i] - a.p[i];
    const double dist = std::sqrt(dl[0] * dl[0] + dl[1] * dl[1] + dl[2] * dl[2]);
    const double duree = (b.t - a.t) / 1000.0;
    int axe = 0; for (int i = 1; i < 3; ++i) if (std::fabs(dl[i]) > std::fabs(dl[axe])) axe = i;
    // vitesse maxi : sur des fenêtres d'au moins 0,3 s (évite les à-coups de réception)
    double vMax = 0, vAxeMax = 0;
    int j = 0;
    for (int i = 1; i < m_ech.size(); ++i) {
        while (j + 1 < i && m_ech[i].t - m_ech[j + 1].t >= 300) ++j;
        const double dt = (m_ech[i].t - m_ech[j].t) / 60000.0;
        if (m_ech[i].t - m_ech[j].t < 300 || dt <= 0) continue;
        double d2 = 0; for (int k = 0; k < 3; ++k) d2 += std::pow(m_ech[i].p[k] - m_ech[j].p[k], 2);
        vMax = qMax(vMax, std::sqrt(d2) / dt);
        vAxeMax = qMax(vAxeMax, std::fabs(m_ech[i].p[axe] - m_ech[j].p[axe]) / dt);
    }
    static const char *nomAxe[3] = {"X", "Y", "Z"};
    note(QString("mouvement : fin (%1)  dX=%2 dY=%3 dZ=%4  distance %5 mm en %6 s  -> moyenne %7 mm/min, maxi %8 mm/min  |  axe %9 : maxi %10 mm/min")
         .arg(pourquoi)
         .arg(dl[0], 0, 'f', 3).arg(dl[1], 0, 'f', 3).arg(dl[2], 0, 'f', 3).arg(dist, 0, 'f', 3)
         .arg(duree, 0, 'f', 2).arg(duree > 0 ? dist / duree * 60.0 : 0.0, 0, 'f', 0)
         .arg(vMax, 0, 'f', 0).arg(nomAxe[axe]).arg(vAxeMax, 0, 'f', 0));
    m_ech.clear();
}

// ── 100 ms : mesure des mouvements d'axe à partir des positions poussées ──
void Diagnostic::tic()
{
    if (!actif() || !m_bridge || !m_bridge->isLoaded()) return;
    if (!m_snapshotFait) { m_snapshotFait = true; instantaneCnc("connexion", true); }
    ++m_compteur;
    // PLC surveillé seulement à l'arrêt, bouton lâché (lectures CNC12 lentes)
    if (m_compteur % 5 == 0 && !m_bouge && !m_jogTenu) surveillerPlc();          // 0,5 s
    if (m_compteur % 50 == 0) listerUsb(false);        // 5 s
    double p[8] = {0};
    if (!m_bridge->droPousse(p)) return;
    const qint64 t = m_horloge.elapsed();
    if (!m_posOk) { for (int i = 0; i < 3; ++i) m_pos[i] = p[i]; m_tPos = t; m_posOk = true; return; }
    double d = 0; for (int i = 0; i < 3; ++i) d += (p[i] - m_pos[i]) * (p[i] - m_pos[i]);
    d = std::sqrt(d);
    if (d > 0.0005) {
        if (!m_bouge) {
            m_bouge = true; m_immobile = 0;
            m_ech.clear();
            Echantillon e0{m_tPos, {m_pos[0], m_pos[1], m_pos[2]}};
            m_ech.append(e0);
            QString delai;
            if (m_tAppuiJog >= 0 && t - m_tAppuiJog < 3000)
                delai = QString("  (depart %1 ms apres l'appui)").arg(t - m_tAppuiJog);
            m_tAppuiJog = -1;
            // pendant le mouvement : rien de lourd (le bouton doit rester libre)
            note("mouvement : debut" + delai);
        }
        m_immobile = 0;
        for (int i = 0; i < 3; ++i) m_pos[i] = p[i];
        m_tPos = t;
        Echantillon e{t, {p[0], p[1], p[2]}};
        m_ech.append(e);
    } else if (m_bouge && ++m_immobile >= 4) {
        finirMouvement("arret");
    } else if (!m_bouge) {
        m_tPos = t;
        // entrées PLC : un coup d'œil toutes les 10 s à l'arrêt (changements seulement)
        if (t - m_dernierPollEntrees > 10000 && !m_jogTenu) { m_dernierPollEntrees = t; instantaneCnc("a l'arret", false); }
    }
}

void Diagnostic::demarrer(CentroidBridgeWrapper *bridge, QWidget *fenetre)
{
    m_bridge = bridge;
    m_fenetre = fenetre;
    m_horloge.start();
    note(QString("journal de diagnostic %1 (Configuration > Liaison CNC12)").arg(actif() ? "ACTIF" : "coupe"));
    if (!m_tic) {
        m_tic = new QTimer(this);
        connect(m_tic, &QTimer::timeout, this, [this]{ tic(); });
        m_tic->start(100);
        m_fen = new QTimer(this);
        connect(m_fen, &QTimer::timeout, this, [this]{ verifierFenetres(); });
        m_fen->start(1000);
#ifdef Q_OS_WIN
        SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
                        crochetPremierPlan, 0, 0, WINEVENT_OUTOFCONTEXT);
#endif
    }
}
