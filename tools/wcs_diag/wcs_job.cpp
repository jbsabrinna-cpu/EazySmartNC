// Lance un fichier .cnc par G65 (une seule commande IMD), puis relit G59.
#include <cstdio>
#include <windows.h>
#include "../../CentroidWrapper/CentroidWrapper.h"
static double var(int n) { double v = -12345; CNC_Job_GetSystemVariable(n, &v); return v; }
int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    if (CNC_Connect(0, 5000) != 0) { printf("pas de connexion\n"); return 1; }
    char c[600]; sprintf(c, "G65 \"%s\"", argv[1]);
    int rc = CNC_Job_RunCommand(c, 0);
    printf("IMD %s rc=%d\n", c, rc);
    Sleep(2500);
    printf("G59 : #2506=%.4f #2606=%.4f #2706=%.4f #2406=%.4f\n", var(2506), var(2606), var(2706), var(2406));
    printf("G54 : #2501=%.4f #2601=%.4f #2701=%.4f #2401=%.4f\n", var(2501), var(2601), var(2701), var(2401));
    CNC_Disconnect();
    return 0;
}
