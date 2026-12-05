// mpg_diag : LECTURE SEULE de la manivelle (clé USB HID).
// 1) liste tous les périphériques HID (VID/PID, nom, tailles de rapport)
// 2) écoute ceux qui ressemblent à une manivelle et affiche chaque rapport
//    qui change (en hexadécimal), avec l'heure en ms.
// Rien n'est envoyé au périphérique : uniquement ReadFile.
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cctype>
#include <string>
#include <vector>
#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "hid.lib")

static FILE *g_log = nullptr;
static void out(const char *fmt, ...)
{
    va_list a; va_start(a, fmt); vprintf(fmt, a); va_end(a);
    if (g_log) { va_start(a, fmt); vfprintf(g_log, fmt, a); va_end(a); fflush(g_log); }
}

struct Dev { std::wstring path; USHORT vid = 0, pid = 0; std::wstring nom, fab; USHORT page = 0, usage = 0; USHORT inLen = 0; };

static std::string w2a(const std::wstring &w)
{
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], n, nullptr, nullptr);
    s.resize(n - 1);
    return s;
}

int main(int argc, char **argv)
{
    int secondes = argc > 1 ? atoi(argv[1]) : 90;
    g_log = fopen("mpg_resultat.txt", "w");
    GUID g; HidD_GetHidGuid(&g);
    HDEVINFO info = SetupDiGetClassDevsW(&g, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    std::vector<Dev> devs;
    SP_DEVICE_INTERFACE_DATA ifd{ sizeof(ifd) };
    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(info, nullptr, &g, i, &ifd); ++i) {
        DWORD taille = 0;
        SetupDiGetDeviceInterfaceDetailW(info, &ifd, nullptr, 0, &taille, nullptr);
        std::vector<BYTE> buf(taille);
        auto *det = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W *>(buf.data());
        det->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(info, &ifd, det, taille, nullptr, nullptr)) continue;
        Dev d; d.path = det->DevicePath;
        HANDLE h = CreateFileW(d.path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) continue;
        HIDD_ATTRIBUTES at{ sizeof(at) };
        if (HidD_GetAttributes(h, &at)) { d.vid = at.VendorID; d.pid = at.ProductID; }
        wchar_t s[256] = {};
        if (HidD_GetProductString(h, s, sizeof(s))) d.nom = s;
        wchar_t f[256] = {};
        if (HidD_GetManufacturerString(h, f, sizeof(f))) d.fab = f;
        PHIDP_PREPARSED_DATA pp = nullptr;
        if (HidD_GetPreparsedData(h, &pp)) {
            HIDP_CAPS caps{};
            if (HidP_GetCaps(pp, &caps) == HIDP_STATUS_SUCCESS) {
                d.page = caps.UsagePage; d.usage = caps.Usage; d.inLen = caps.InputReportByteLength;
            }
            HidD_FreePreparsedData(pp);
        }
        CloseHandle(h);
        devs.push_back(d);
    }
    SetupDiDestroyDeviceInfoList(info);

    out("=== %zu peripheriques HID ===\n", devs.size());
    for (size_t i = 0; i < devs.size(); ++i) {
        const Dev &d = devs[i];
        out("[%2zu] VID %04X PID %04X  page %04X usage %04X  entree %3u o  \"%s\" / \"%s\"\n",
            i, d.vid, d.pid, d.page, d.usage, d.inLen, w2a(d.fab).c_str(), w2a(d.nom).c_str());
    }

    // Candidats : pas clavier (0001/0006) ni souris (0001/0002), page « vendeur »
    // (>= FF00) ou VID XHC 10CE, ou nom évocateur.
    std::vector<HANDLE> hs; std::vector<size_t> idx; std::vector<OVERLAPPED> ovs; std::vector<std::vector<BYTE>> bufs, prec;
    for (size_t i = 0; i < devs.size(); ++i) {
        const Dev &d = devs[i];
        std::string n = w2a(d.nom + L" " + d.fab);
        for (auto &c : n) c = (char)tolower((unsigned char)c);
        const bool nomOk = n.find("mpg") != std::string::npos || n.find("whb") != std::string::npos ||
                           n.find("xhc") != std::string::npos || n.find("centroid") != std::string::npos ||
                           n.find("pendant") != std::string::npos || n.find("wireless") != std::string::npos;
        const bool clavierSouris = d.page == 0x0001 && (d.usage == 0x0006 || d.usage == 0x0002);
        if (clavierSouris || d.inLen == 0) continue;
        if (!(nomOk || d.vid == 0x10CE || d.page >= 0xFF00)) continue;
        HANDLE h = CreateFileW(d.path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                               OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            out("   [%2zu] ouverture en lecture REFUSEE (erreur %lu)\n", i, GetLastError());
            continue;
        }
        out("   [%2zu] ecoute OK\n", i);
        hs.push_back(h); idx.push_back(i);
        OVERLAPPED ov{}; ov.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        ovs.push_back(ov);
        bufs.emplace_back(d.inLen); prec.emplace_back();
    }
    if (hs.empty()) { out("Aucun candidat a ecouter.\nFINI\n"); return 0; }

    out("\n=== Ecoute %d s : tourne la roue, change d'axe et de x1/x10/x100 ===\n", secondes);
    for (size_t k = 0; k < hs.size(); ++k) {
        DWORD lu = 0; ResetEvent(ovs[k].hEvent);
        ReadFile(hs[k], bufs[k].data(), (DWORD)bufs[k].size(), &lu, &ovs[k]);
    }
    const DWORD t0 = GetTickCount();
    std::vector<HANDLE> evs; for (auto &o : ovs) evs.push_back(o.hEvent);
    int nb = 0;
    while (GetTickCount() - t0 < (DWORD)secondes * 1000) {
        DWORD r = WaitForMultipleObjects((DWORD)evs.size(), evs.data(), FALSE, 200);
        if (r == WAIT_TIMEOUT || r >= WAIT_OBJECT_0 + evs.size()) continue;
        size_t k = r - WAIT_OBJECT_0;
        DWORD lu = 0;
        if (GetOverlappedResult(hs[k], &ovs[k], &lu, FALSE) && lu > 0) {
            std::vector<BYTE> cur(bufs[k].begin(), bufs[k].begin() + lu);
            if (cur != prec[k]) {
                out("%7lu ms [%2zu] ", GetTickCount() - t0, idx[k]);
                for (DWORD j = 0; j < lu; ++j) out("%02X ", cur[j]);
                out("\n");
                prec[k] = cur;
                if (++nb > 3000) break;
            }
        }
        ResetEvent(ovs[k].hEvent);
        ReadFile(hs[k], bufs[k].data(), (DWORD)bufs[k].size(), &lu, &ovs[k]);
    }
    for (auto h : hs) { CancelIo(h); CloseHandle(h); }
    out("FINI\n");
    return 0;
}
