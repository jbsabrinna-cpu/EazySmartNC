#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  diagnostic.cpp — voir diagnostic.h
// ═══════════════════════════════════════════════════════════════
#include "diagnostic.h"
#include "crashhandler.h"
#include "centroidbridgewrapper.h"
#include <QTimer>
#include <QWidget>
#include <QSettings>
#include <QFileInfo>
#include <QHash>
#include <cmath>

#ifdef WITH_CENTROID_API
#include "CentroidWrapper.h"
static const int OK = 30;                 // CNC_SUCCESS de l'API Centroid
#endif
#ifdef Q_OS_WIN
#include <windows.h>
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
    note(QString("bouton EazySmartNC -> VCP : %1 %2   | voyants : %3")
         .arg(nomEvenementVcp(code), appui ? "appui" : "relache", etatVoyants()));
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
    s += v(1094) ? " jog-LENT(voyant1094)" : " jog-RAPIDE";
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
            || p.compare("cncm.exe", Qt::CaseInsensitive) == 0)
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
            note("mouvement : debut  | voyants : " + etatVoyants());
            instantaneCnc("debut mouvement", false);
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
        if (t - m_dernierPollEntrees > 10000) { m_dernierPollEntrees = t; instantaneCnc("a l'arret", false); }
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
