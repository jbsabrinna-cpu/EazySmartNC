// Test 2b : AXE X SEUL, petits déplacements (+5 mm maxi), en coordonnées machine.
// A : 6 pas de +0,5 mm à 300 mm/min (latence de départ et d'arrivée)
// B : 20 cibles de +0,1 mm toutes les 50 ms à 600 mm/min (comme une manivelle)
// Retour au point de départ, puis fin de la macro.
#include <cstdio>
#include <cmath>
#include <windows.h>
#include "../../CentroidWrapper/CentroidWrapper.h"
static FILE *g;
static void out(const char *f, double a = 0, double b = 0, double c = 0, double d = 0)
{ printf(f, a, b, c, d); if (g) { fprintf(g, f, a, b, c, d); fflush(g); } }
static double var(int n) { double v = -12345; CNC_Job_GetSystemVariable(n, &v); return v; }
static int seq = 0;
static void cible(double x, double f)
{ CNC_Job_SetSystemVariable(29001, x); CNC_Job_SetSystemVariable(29006, f); CNC_Job_SetSystemVariable(29004, ++seq); }
static void finir() { CNC_Job_SetSystemVariable(29003, 1); }
int main()
{
    g = fopen("boucle_x2_resultat.txt", "w");
    if (CNC_Connect(0, 5000) != 0) { out("pas de connexion a CNC12\n"); return 1; }
    const double x0 = var(5021);
    out("X machine de depart = %.4f\n", x0);
    if (!(x0 > 30 && x0 < 760)) { out("X hors zone sure (30..760) : ARRET, rien n'est lance\n"); return 1; }
    CNC_Job_SetSystemVariable(29003, 0);
    CNC_Job_SetSystemVariable(29004, 0);
    CNC_Job_SetSystemVariable(29001, x0);
    CNC_Job_SetSystemVariable(29006, 300);
    int rc = CNC_Job_RunCommand("G65 \"D:\\EazyNC\\tools\\boucle_test\\boucle_x2.cnc\"", 0);
    out("lancement macro rc = %.0f\n", rc);
    out("Si CNC12 affiche « Appuyez sur CYCLE START » : appuie sur Cycle Start (30 s maxi)\n");
    { const DWORD tw = GetTickCount(); while (GetTickCount() - tw < 30000 && var(29002) != -1) Sleep(50); }
    if (var(29002) != -1) { out("la macro ne tourne pas (#29002=%.0f) : ARRET\n", var(29002)); finir(); return 1; }

    out("\n--- A : pas de +0,5 mm a F300 ---\n");
    for (int k = 1; k <= 2; ++k) {
        const double c = x0 + 0.5 * k;
        const double avant = var(5021);
        const DWORD t0 = GetTickCount();
        cible(c, 300);
        DWORD tDep = 0, tArr = 0;
        while (GetTickCount() - t0 < 4000) {
            const double x = var(5021);
            if (!tDep && std::fabs(x - avant) > 0.002) tDep = GetTickCount() - t0;
            if (std::fabs(x - c) < 0.002) { tArr = GetTickCount() - t0; break; }
            Sleep(5);
        }
        out("pas %.0f : depart apres %.0f ms, arrivee apres %.0f ms (X %.4f)\n", k, tDep, tArr, var(5021));
        Sleep(200);
    }

    out("\n--- B : 20 cibles +0,1 mm toutes les 50 ms a F1500 ---\n");
    const double xb = var(5021);
    const DWORD t0 = GetTickCount();
    for (int k = 1; k <= 20; ++k) {
        cible(xb + 0.1 * k, 1500);
        Sleep(50);
        out("%5.0f ms  cible %.3f  X %.4f\n", GetTickCount() - t0, xb + 0.1 * k, var(5021));
    }
    while (GetTickCount() - t0 < 6000) {
        const double x = var(5021);
        if (std::fabs(x - (xb + 2.0)) < 0.002) break;
        Sleep(10);
    }
    out("fin B apres %.0f ms, X %.4f (cible %.4f)\n", GetTickCount() - t0, var(5021), xb + 2.0);

    out("\n--- retour au depart ---\n");
    cible(x0, 1500);
    const DWORD t1 = GetTickCount();
    while (GetTickCount() - t1 < 6000 && std::fabs(var(5021) - x0) > 0.002) Sleep(10);
    out("retour : X %.4f (depart %.4f)\n", var(5021), x0);
    finir();
    Sleep(1000);
    out("fin macro : #29002 = %.0f (attendu -2)\n", var(29002));
    CNC_Disconnect();
    out("FINI\n");
    return 0;
}
