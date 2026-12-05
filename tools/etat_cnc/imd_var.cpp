// IMD le plus simple possible : "#29002 = 7" (aucun mouvement), puis relecture.
#include <cstdio>
#include <windows.h>
#include "../../CentroidWrapper/CentroidWrapper.h"
static double var(int n) { double v = -12345; CNC_Job_GetSystemVariable(n, &v); return v; }
int main()
{
    if (CNC_Connect(0, 5000) != 0) { printf("pas de connexion\n"); return 1; }
    CNC_Job_SetSystemVariable(29002, 0);
    printf("avant : #29002 = %g\n", var(29002));
    int rc = CNC_Job_RunCommand("#29002 = 7", 0);
    printf("IMD \"#29002 = 7\" rc=%d\n", rc);
    for (int i = 0; i < 10; ++i) { Sleep(300); printf("  %d ms : #29002 = %g\n", (i + 1) * 300, var(29002)); }
    CNC_Disconnect();
    return 0;
}
