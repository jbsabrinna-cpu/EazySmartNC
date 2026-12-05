// Prototype : manivelle (lue en USB, lecture seule) -> boucle CNC12 (programme
// EAZYNC_TEST_BOUCLE_X.cnc). AXE X SEUL, 0,1 mm par cran, F2000, ±20 mm autour
// du départ. Seulement quand le sélecteur d'axe est sur X. Fin : Cycle Cancel,
// fin du programme, ou 2 minutes.
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <vector>
#include <string>
#include "../../CentroidWrapper/CentroidWrapper.h"
#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "hid.lib")

static FILE *g;
static void out(const char *f, ...)
{ va_list a; va_start(a, f); vprintf(f, a); va_end(a); if (g) { va_start(a, f); vfprintf(g, f, a); va_end(a); fflush(g); } }
static double var(int n) { double v = -12345; CNC_Job_GetSystemVariable(n, &v); return v; }
static int seq = 0;
static void cible(double x, double f)
{ CNC_Job_SetSystemVariable(29001, x); CNC_Job_SetSystemVariable(29006, f); CNC_Job_SetSystemVariable(29004, ++seq); }

static HANDLE ouvrirManivelle()
{
    GUID gd; HidD_GetHidGuid(&gd);
    HDEVINFO info = SetupDiGetClassDevsW(&gd, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    SP_DEVICE_INTERFACE_DATA ifd{ sizeof(ifd) };
    HANDLE res = INVALID_HANDLE_VALUE;
    for (DWORD i = 0; res == INVALID_HANDLE_VALUE && SetupDiEnumDeviceInterfaces(info, nullptr, &gd, i, &ifd); ++i) {
        DWORD t = 0; SetupDiGetDeviceInterfaceDetailW(info, &ifd, nullptr, 0, &t, nullptr);
        std::vector<BYTE> b(t); auto *d = (SP_DEVICE_INTERFACE_DETAIL_DATA_W *)b.data();
        d->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(info, &ifd, d, t, nullptr, nullptr)) continue;
        HANDLE h = CreateFileW(d->DevicePath, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        HIDD_ATTRIBUTES at{ sizeof(at) }; bool ok = HidD_GetAttributes(h, &at) && at.VendorID == 0x10CE && at.ProductID == 0xEB91;
        USHORT inLen = 0; PHIDP_PREPARSED_DATA pp;
        if (ok && HidD_GetPreparsedData(h, &pp)) { HIDP_CAPS c{}; if (HidP_GetCaps(pp, &c) == HIDP_STATUS_SUCCESS) inLen = c.InputReportByteLength; HidD_FreePreparsedData(pp); }
        CloseHandle(h);
        if (ok && inLen == 8)
            res = CreateFileW(d->DevicePath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
    }
    SetupDiDestroyDeviceInfoList(info);
    return res;
}

int main()
{
    g = fopen("mpg_proto_resultat.txt", "w");
    HANDLE hm = ouvrirManivelle();
    if (hm == INVALID_HANDLE_VALUE) { out("manivelle introuvable (10CE:EB91)\n"); return 1; }
    out("manivelle ouverte en lecture\n");
    if (CNC_Connect(0, 5000) != 0) { out("pas de connexion a CNC12\n"); return 1; }
    const double x0 = var(5021);
    out("X machine de depart = %.4f  (zone autorisee %.3f .. %.3f)\n", x0, x0 - 20, x0 + 20);
    if (!(x0 > 40 && x0 < 750)) { out("X hors zone sure : ARRET\n"); return 1; }
    CNC_Job_SetSystemVariable(29003, 0);
    CNC_Job_SetSystemVariable(29004, 0);
    CNC_Job_SetSystemVariable(29001, x0);
    CNC_Job_SetSystemVariable(29006, 2000);
    CNC_Job_SetSystemVariable(29002, 0);
    out("Pret. MPG de CNC12 COUPEE, charge EAZYNC_TEST_BOUCLE_X.cnc puis Cycle Start (3 min maxi)\n");
    { DWORD t = GetTickCount(); while (GetTickCount() - t < 180000 && var(29002) != -1) Sleep(100); }
    if (var(29002) != -1) { out("la boucle n'a pas demarre : ARRET\n"); CNC_Job_SetSystemVariable(29003, 1); return 1; }
    out("Boucle en marche : sélecteur sur X, tourne la roue (2 min, ±20 mm)\n");

    BYTE buf[8]; OVERLAPPED ov{}; ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    DWORD lu = 0; ReadFile(hm, buf, 8, &lu, &ov);
    double cibleX = x0; bool aEnvoyer = false; int crans = 0, bornes = 0;
    BYTE axePrec = 0;
    const DWORD t0 = GetTickCount(); DWORD tEnvoi = 0, tEtat = 0;
    while (GetTickCount() - t0 < 120000) {
        if (WaitForSingleObject(ov.hEvent, 10) == WAIT_OBJECT_0) {
            if (GetOverlappedResult(hm, &ov, &lu, FALSE) && lu == 8 && buf[0] == 0x04) {
                const BYTE axe = buf[5]; const int delta = (signed char)buf[6];
                if (delta != 0) out("%6lu ms  axe %02X  pas %02X  crans %+d\n", GetTickCount() - t0, axe, buf[4], delta);
                if (axe != axePrec) { out("%6lu ms  selecteur axe = %02X  pas = %02X\n", GetTickCount() - t0, axe, buf[4]); axePrec = axe; }
                if (axe == 0x11 && delta != 0) {
                    double n = cibleX + 0.1 * delta;
                    if (n > x0 + 20) { n = x0 + 20; ++bornes; }
                    if (n < x0 - 20) { n = x0 - 20; ++bornes; }
                    cibleX = n; aEnvoyer = true; crans += delta > 0 ? delta : -delta;
                }
            }
            ResetEvent(ov.hEvent); ReadFile(hm, buf, 8, &lu, &ov);
        }
        const DWORD now = GetTickCount();
        if (aEnvoyer && now - tEnvoi >= 30) { cible(cibleX, 2000); aEnvoyer = false; tEnvoi = now; }
        if (now - tEtat >= 250) {
            tEtat = now;
            if (var(29002) != -1) { out("boucle arretee (Cycle Cancel ou fin)\n"); break; }
        }
    }
    CancelIo(hm); CloseHandle(hm);
    CNC_Job_SetSystemVariable(29003, 1);
    Sleep(500);
    out("fin : %d crans lus, %d fois en butee ±20 mm, X machine %.4f (depart %.4f)\n", crans, bornes, var(5021), x0);
    CNC_Disconnect();
    out("FINI\n");
    return 0;
}
