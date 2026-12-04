// Test d'ÉCRITURE sur l'origine G59 (WCS 6) SEULEMENT.
// Usage : wcs_ecrit.exe            -> écrit X100 Y-50 Z-20 SPC 1.5 dans G59
//         wcs_ecrit.exe zero       -> remet G59 à zéro (X Y Z SPC)
#include <cstdio>
#include <cstring>
#include <cmath>
#include <windows.h>
#include "../../CentroidWrapper/CentroidWrapper.h"

static const int WCS = 6;            // G59 — ne jamais changer
static const int OK = 30;

static double lire(int ax) { double o = 0; CNC_Wcs_GetWorkpieceOriginByWcs(WCS, ax, &o); return o; }

static bool ecrire(int ax, double cible)
{
    double L1 = cible;
    int rc = CNC_Wcs_SetWorkpieceLocationByWcs(WCS, ax, L1); Sleep(80);
    double o1 = lire(ax);
    printf("  axe %d : Set(L=%.4f) rc=%d -> origine relue %.4f\n", ax, L1, rc, o1);
    if (rc != OK) return false;
    if (fabs(o1 - cible) < 1e-4) { printf("  => relation directe (origine = L)\n"); return true; }
    double L2 = L1 + 10;
    rc = CNC_Wcs_SetWorkpieceLocationByWcs(WCS, ax, L2); Sleep(80);
    double o2 = lire(ax);
    double s = (o2 - o1) / 10.0;
    printf("  axe %d : Set(L=%.4f) rc=%d -> origine relue %.4f   pente %.4f  decalage %.4f\n", ax, L2, rc, o2, s, o1 - s * L1);
    if (fabs(fabs(s) - 1) > 1e-3) return false;
    double L = L1 + (cible - o1) / s;
    rc = CNC_Wcs_SetWorkpieceLocationByWcs(WCS, ax, L); Sleep(80);
    double o = lire(ax);
    printf("  axe %d : Set(L=%.4f) rc=%d -> origine relue %.4f (cible %.4f)\n", ax, L, rc, o, cible);
    return fabs(o - cible) < 1e-4;
}

int main(int argc, char **argv)
{
    const bool zero = argc > 1 && strcmp(argv[1], "zero") == 0;
    if (CNC_Connect(0, 5000) != 0) { printf("pas de connexion\n"); return 1; }
    double g54[3] = { lire(1), lire(2), lire(3) };
    (void)g54;
    double a54 = 0; CNC_CSR_GetAngleWcs(1, &a54);
    double avant[3]; for (int i = 0; i < 3; ++i) { double o = 0; CNC_Wcs_GetWorkpieceOriginByWcs(1, i + 1, &o); avant[i] = o; }
    printf("G54 avant : %.4f %.4f %.4f  rot %.4f\n", avant[0], avant[1], avant[2], a54);

    const double cible[3] = { zero ? 0 : 100.0, zero ? 0 : -50.0, zero ? 0 : -20.0 };
    for (int ax = 1; ax <= 3; ++ax) {
        bool ok = ecrire(ax, cible[ax - 1]);
        printf("axe %d : %s\n", ax, ok ? "OK" : "ECHEC");
    }
    const double ang = zero ? 0.0 : 1.5;
    int rc = CNC_CSR_SetAngleWcs(WCS, ang); Sleep(80);
    double a = 0; CNC_CSR_GetAngleWcs(WCS, &a);
    printf("SPC G59 : Set(%.4f) rc=%d -> relu %.4f\n", ang, rc, a);

    double apres[3]; for (int i = 0; i < 3; ++i) { double o = 0; CNC_Wcs_GetWorkpieceOriginByWcs(1, i + 1, &o); apres[i] = o; }
    printf("G54 apres : %.4f %.4f %.4f  (doit etre identique)\n", apres[0], apres[1], apres[2]);
    printf("G59 final : X %.4f  Y %.4f  Z %.4f\n", lire(1), lire(2), lire(3));
    CNC_Disconnect();
    return 0;
}
