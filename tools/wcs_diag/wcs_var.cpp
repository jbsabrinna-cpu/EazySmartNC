// Test d'écriture de l'origine G59 par variables système CNC12 (#2506 #2606 #2706 #2406).
// Usage : wcs_var.exe lire | ecrire | zero
#include <cstdio>
#include <cstring>
#include <windows.h>
#include "../../CentroidWrapper/CentroidWrapper.h"

static double var(int n) { double v = -12345; int rc = CNC_Job_GetSystemVariable(n, &v); if (rc != 30) printf("  (lecture #%d rc=%d)\n", n, rc); return v; }
static void etat(const char *t)
{
    double o[3] = {}; for (int a = 0; a < 3; ++a) CNC_Wcs_GetWorkpieceOriginByWcs(6, a + 1, &o[a]);
    double c = 0; CNC_CSR_GetAngleWcs(6, &c);
    printf("%s\n  variables : #2506=%.4f #2606=%.4f #2706=%.4f #2406=%.4f\n  API       : X %.4f Y %.4f Z %.4f CSR %.4f\n",
           t, var(2506), var(2606), var(2706), var(2406), o[0], o[1], o[2], c);
    printf("  G54 vars  : #2501=%.4f #2601=%.4f #2701=%.4f #2401=%.4f   actif #2500=%.4f\n",
           var(2501), var(2601), var(2701), var(2401), var(2500));
}
static void cmd(const char *c) { int rc = CNC_Job_RunCommand(c, 0); printf("  IMD \"%s\" rc=%d\n", c, rc); Sleep(700); }

int main(int argc, char **argv)
{
    const char *m = argc > 1 ? argv[1] : "lire";
    if (CNC_Connect(0, 5000) != 0) { printf("pas de connexion\n"); return 1; }
    etat("AVANT");
    if (!strcmp(m, "ecrire")) { cmd("#2506 = 100"); cmd("#2606 = -50"); cmd("#2706 = -20"); cmd("#2406 = 1.5"); etat("APRES"); }
    if (!strcmp(m, "zero"))   { cmd("#2506 = 0"); cmd("#2606 = 0"); cmd("#2706 = 0"); cmd("#2406 = 0"); etat("APRES"); }
    CNC_Disconnect();
    return 0;
}
