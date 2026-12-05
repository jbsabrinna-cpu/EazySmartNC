// Test 2a : une macro CNC12 qui tourne en boucle relit-elle une variable
// écrite par l'API pendant qu'elle tourne ?  AUCUN MOUVEMENT (G4 seulement).
#include <cstdio>
#include <windows.h>
#include "../../CentroidWrapper/CentroidWrapper.h"
static FILE *g;
static void out(const char *f, double a = 0, double b = 0, double c = 0)
{ printf(f, a, b, c); if (g) { fprintf(g, f, a, b, c); fflush(g); } }
static double var(int n) { double v = -12345; CNC_Job_GetSystemVariable(n, &v); return v; }
int main()
{
    g = fopen("boucle_resultat.txt", "w");
    if (CNC_Connect(0, 5000) != 0) { out("pas de connexion a CNC12\n"); return 1; }
    int rc1 = CNC_Job_SetSystemVariable(29003, 0);
    int rc2 = CNC_Job_SetSystemVariable(29001, 0);
    out("ecriture API avant : rc %g / %g  (30 = OK)\n", rc1, rc2);
    out("relu #29001 = %g  #29003 = %g\n", var(29001), var(29003));
    int rc = CNC_Job_RunCommand("G65 \"D:\\EazyNC\\tools\\boucle_test\\boucle_test.cnc\"", 0);
    out("lancement macro rc = %g\n", rc);
    Sleep(1500);
    out("#29002 apres demarrage = %g (attendu 0)\n", var(29002));
    for (int k = 1; k <= 8; ++k) {
        int r = CNC_Job_SetSystemVariable(29001, k);
        DWORD t0 = GetTickCount();
        double v = -9;
        while (GetTickCount() - t0 < 3000) { v = var(29002); if (v == k) break; Sleep(5); }
        out("cible %g (rc %g) : #29002 = %g", k, r, v);
        out("  apres %g ms\n", GetTickCount() - t0);
        Sleep(300);
    }
    CNC_Job_SetSystemVariable(29003, 1);
    Sleep(1500);
    out("fin : #29002 = %g (attendu -2 si la macro s'est arretee)\n", var(29002));
    CNC_Disconnect();
    out("FINI\n");
    return 0;
}
