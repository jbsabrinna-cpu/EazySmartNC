// Diagnostic LECTURE SEULE des origines CNC12 (WCS 1-18) et des angles CSR.
// Ne modifie rien dans CNC12.
#include <cstdio>
#include "../../CentroidWrapper/CentroidWrapper.h"

int main()
{
    int rc = CNC_Connect(0, 5000);
    printf("CNC_Connect rc=%d  connecte=%d\n", rc, CNC_IsConnected());
    if (rc != 0) return 1;
    printf("CNC12 rev=%d  API rev=%d\n", CNC_GetCNC12BuildRevision(), CNC_GetAPIBuildRevision());
    int act = -1;
    rc = CNC_Wcs_GetActiveWcs(&act);
    printf("WCS actif (enum) = %d  rc=%d\n", act, rc);
    double a = 0; rc = CNC_CSR_GetAngle(&a);
    printf("CSR actif = %.4f  rc=%d\n", a, rc);
    for (int t = 0; t < 3; ++t) {
        double p[8] = {}; int n = 8;
        rc = CNC_Dro_GetDroPositions(t, p, &n);
        printf("DRO type %d rc=%d n=%d : X %.4f Y %.4f Z %.4f\n", t, rc, n, p[0], p[1], p[2]);
    }
    for (int w = 1; w <= 18; ++w) {
        double o[3] = {}; int r[3];
        for (int ax = 0; ax < 3; ++ax) r[ax] = CNC_Wcs_GetWorkpieceOriginByWcs(w, ax + 1, &o[ax]);
        double ang = 0; int ra = CNC_CSR_GetAngleWcs(w, &ang);
        printf("WCS %2d : X %12.4f (rc%d)  Y %12.4f (rc%d)  Z %12.4f (rc%d)  CSR %9.4f (rc%d)\n",
               w, o[0], r[0], o[1], r[1], o[2], r[2], ang, ra);
    }
    // indice 0 et 19 : pour voir si la numérotation commence à 0
    double o0 = 0; int r0 = CNC_Wcs_GetWorkpieceOriginByWcs(0, 1, &o0);
    double o19 = 0; int r19 = CNC_Wcs_GetWorkpieceOriginByWcs(19, 1, &o19);
    printf("WCS 0 X=%.4f rc=%d   WCS 19 X=%.4f rc=%d\n", o0, r0, o19, r19);
    CNC_Disconnect();
    return 0;
}
