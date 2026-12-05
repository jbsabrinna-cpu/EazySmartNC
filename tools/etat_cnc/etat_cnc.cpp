// Relevé d'état CNC12 autour d'une commande IMD (boucle G4 SANS MOUVEMENT).
#include <cstdio>
#include <cstdarg>
#include <windows.h>
#include "../../CentroidWrapper/CentroidWrapper.h"
static FILE *g;
static void out(const char *f, ...)
{ va_list a; va_start(a, f); vprintf(f, a); va_end(a); if (g) { va_start(a, f); vfprintf(g, f, a); va_end(a); fflush(g); } }
static double var(int n) { double v = -12345; CNC_Job_GetSystemVariable(n, &v); return v; }
static DWORD t0;
static void etat(const char *quoi)
{
    int run = -1, mdi = -1, fh = -1, ln = -1, pn = -1, sl = -1;
    char job[300] = "", cur[300] = "";
    int r1 = CNC_State_IsJobRunning(&run);
    int r2 = CNC_State_GetMdiState(&mdi);
    int r3 = CNC_State_GetFeedHoldState(&fh);
    int r4 = CNC_State_GetJobNameCurrent(job, sizeof(job));
    int r5 = CNC_Job_GetCurrentlyRunningJob(cur, sizeof(cur));
    int r6 = CNC_State_GetCurrentLineInfo(&ln, &pn, &sl);
    out("%6lu ms %-14s run=%d(%d) mdi=%d(%d) hold=%d(%d) ligne=%d prog=%d pile=%d(%d) #29002=%g\n"
        "          job=\"%s\"(%d)  en_cours=\"%s\"(%d)\n",
        GetTickCount() - t0, quoi, run, r1, mdi, r2, fh, r3, ln, pn, sl, r6, var(29002), job, r4, cur, r5);
}
int main(int argc, char **argv)
{
    g = fopen("etat_resultat.txt", "w");
    if (CNC_Connect(0, 5000) != 0) { out("pas de connexion\n"); return 1; }
    t0 = GetTickCount();
    etat("AVANT");
    if (argc > 1) { CNC_Disconnect(); out("FINI (lecture seule)\n"); return 0; }
    CNC_Job_SetSystemVariable(29003, 0);
    CNC_Job_SetSystemVariable(29002, 0);
    if (argc > 1) { CNC_Disconnect(); out("FINI (lecture seule)\n"); return 0; }
    int rc = CNC_Job_RunCommand("G65 \"D:\\EazyNC\\tools\\boucle_test\\boucle_test.cnc\"", 0);
    out("RunCommand(G65 boucle, sans cycle start) rc=%d\n", rc);
    for (int i = 0; i < 15; ++i) { Sleep(200); etat("pendant"); }
    CNC_Job_SetSystemVariable(29003, 1);
    out("demande de fin (#29003=1)\n");
    for (int i = 0; i < 8; ++i) { Sleep(250); etat("apres fin"); }
    CNC_Disconnect();
    out("FINI\n");
    return 0;
}
