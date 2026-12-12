// Conversion des "faux rapides" G1 en G0 (programmes Fusion 360 licence personnelle,
// qui sortent les déplacements rapides en G1 à une avance élevée).
//
// Principe :
//  - dégagements reconnus par l'altitude : G1 dont le départ et l'arrivée sont au-dessus
//    de zAir (dessus du brut + marge) ; optionnellement aussi par une avance "rapide"
//    donnée par l'appelant (fRapide > 0) si le post la distingue ;
//  - chaque G1 linéaire à cette avance devient un G0. Si le mouvement est en diagonale,
//    il est découpé de façon sûre pour une pièce 3 axes :
//      montée   -> Z d'abord, puis X/Y
//      descente -> X/Y d'abord (à l'altitude de départ, donc plus haut), puis Z
//  - la ligne de coupe suivante reçoit G1 et son avance F explicitement (sinon elle
//    hériterait du G0 modal ou de l'avance rapide).
//  - rien n'est touché en G91 (incrémental), ni les arcs G2/G3.
#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <cmath>
#include <cctype>
#include <algorithm>
#include <map>
#include <cstdio>

namespace g1g0 {

struct Resultat {
    std::vector<std::string> lignes;
    double fRapide = 0;     // avance reconnue comme "rapide"
    int convertis = 0;      // mouvements G1 convertis en G0
    int decoupes = 0;       // dont découpés en deux (Z puis XY ou XY puis Z)
    std::string message;    // explication si rien n'a été converti
};

struct Mot { char l; double v; std::string brut; };

inline std::string majuscule(std::string s) { for (auto &c : s) c = (char)std::toupper((unsigned char)c); return s; }

// Sépare la partie code et le commentaire ( ... ) ou ; ...
inline void separer(const std::string &ligne, std::string &code, std::string &com)
{
    code.clear(); com.clear();
    int prof = 0;
    for (size_t i = 0; i < ligne.size(); ++i) {
        char c = ligne[i];
        if (prof == 0 && c == ';') { com += ligne.substr(i); break; }
        if (c == '(') { ++prof; com += c; continue; }
        if (c == ')' && prof > 0) { --prof; com += c; continue; }
        if (prof > 0) com += c; else code += c;
    }
}

inline std::vector<Mot> mots(const std::string &code)
{
    std::vector<Mot> r;
    const std::string s = majuscule(code);
    size_t i = 0;
    while (i < s.size()) {
        if (!std::isalpha((unsigned char)s[i])) { ++i; continue; }
        char l = s[i++];
        size_t d = i;
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
        size_t a = i;
        while (i < s.size() && (std::isdigit((unsigned char)s[i]) || s[i] == '.' || s[i] == '-' || s[i] == '+')) ++i;
        if (i == a) { (void)d; continue; }
        Mot m; m.l = l; m.brut = s.substr(a, i - a);
        try { m.v = std::stod(m.brut); } catch (...) { continue; }
        r.push_back(m);
    }
    return r;
}

inline std::string num(double v)
{
    if (std::fabs(v) < 5e-5) v = 0;
    char b[32]; std::snprintf(b, sizeof b, "%.4f", v);
    std::string s = b;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    if (s == "-0") s = "0";
    return s;
}

// zAir : altitude au-dessus de laquelle l'outil est dans le vide (dessus du brut + marge).
// Fusion licence perso sort les rapides à l'avance de COUPE : on reconnaît alors les
// dégagements par l'altitude (départ et arrivée au-dessus de zAir), et les descentes
// verticales sont faites en G0 jusqu'à zAir puis en G1 pour la fin.
inline Resultat convertir(const std::vector<std::string> &entree, double fRapideImpose = 0,
                          double zAir = 0.5, bool parAltitude = true)
{
    Resultat R;
    // ---- 1) avances utilisées en G1 ----
    std::map<double, int> avances;
    {
        int modal = 0; double f = 0;
        for (const auto &l : entree) {
            std::string code, com; separer(l, code, com);
            bool mvt = false;
            for (const auto &m : mots(code)) {
                if (m.l == 'G') { int g = (int)std::lround(m.v); if (g >= 0 && g <= 3 && std::fabs(m.v - g) < 1e-6) modal = g; }
                else if (m.l == 'F') f = m.v;
                else if (m.l == 'X' || m.l == 'Y' || m.l == 'Z') mvt = true;
            }
            if (mvt && modal == 1 && f > 0) avances[f]++;
        }
    }
    if (fRapideImpose > 0) R.fRapide = fRapideImpose;
    // (pas de détection automatique par l'avance : en licence perso, Fusion sort les
    //  rapides à l'avance de coupe, une détection par F convertirait des coupes)
    if (R.fRapide <= 0 && !parAltitude) {
        R.lignes = entree;
        R.message = "Aucune avance rapide donnee : rien a convertir.";
        return R;
    }

    // ---- 2) conversion ----
    int modal = 0, modalSortie = 0; double f = 0, fCoupe = 0;
    bool absolu = true, connu = false, kx = false, ky = false, kz = false;
    double x = 0, y = 0, z = 0;
    bool aReprendre = false;   // la prochaine coupe doit recevoir G1 + F
    for (const auto &l : entree) {
        std::string code, com; separer(l, code, com);
        auto M = mots(code);
        int g = -1; bool aX = false, aY = false, aZ = false, aF = false, aI = false;
        double nx = x, ny = y, nz = z, nf = f; std::string nMot;
        bool autreG = false;
        for (const auto &m : M) {
            if (m.l == 'G') {
                int gi = (int)std::lround(m.v);
                if (std::fabs(m.v - gi) < 1e-6 && gi >= 0 && gi <= 3) g = gi;
                else { autreG = true; if (gi == 90) absolu = true; if (gi == 91) absolu = false; }
            }
            else if (m.l == 'X') { aX = true; nx = absolu ? m.v : x + m.v; }
            else if (m.l == 'Y') { aY = true; ny = absolu ? m.v : y + m.v; }
            else if (m.l == 'Z') { aZ = true; nz = absolu ? m.v : z + m.v; }
            else if (m.l == 'F') { aF = true; nf = m.v; }
            else if (m.l == 'I' || m.l == 'J' || m.l == 'K' || m.l == 'R') aI = true;
            else if (m.l == 'N') nMot = "N" + m.brut + " ";
            else if (m.l == 'T' || m.l == 'M') {
                // changement d'outil : on ne sait plus où on est en Z après M6
                if (m.l == 'M' && std::lround(m.v) == 6) connu = kx = ky = kz = false;
            }
        }
        if (g >= 0) modal = g;
        const bool mvt = aX || aY || aZ;
        const bool lin = mvt && modal == 1 && absolu && !aI;
        const bool parF = R.fRapide > 0 && std::fabs(nf - R.fRapide) < 1e-6;
        const bool enLAir = parAltitude && connu && z >= zAir - 1e-6 && nz >= zAir - 1e-6;
        const bool rapideFaux = lin && (parF || enLAir);
        // descente verticale depuis le vide : G0 jusqu'à zAir, G1 pour la fin
        if (lin && !rapideFaux && !autreG && parAltitude && connu && aZ && z > zAir + 0.05 && nz < zAir
            && (!aX || std::fabs(nx - x) < 1e-6) && (!aY || std::fabs(ny - y) < 1e-6)) {
            std::string fin = com.empty() ? "" : " " + com;
            R.lignes.push_back(nMot + "G0 Z" + num(zAir) + fin);
            R.lignes.push_back("G1 Z" + num(nz) + " F" + num(nf));
            R.convertis++;
            modalSortie = 1; aReprendre = false;
            if (nf > 0 && (R.fRapide <= 0 || std::fabs(nf - R.fRapide) > 1e-6)) fCoupe = nf;
            f = nf; z = nz;
            continue;
        }

        if (rapideFaux && !autreG) {
            std::string fin = com.empty() ? "" : " " + com;
            auto ligne = [&](bool px, bool py, bool pz, double X, double Y, double Z) {
                std::string s = "G0";
                if (px) s += " X" + num(X);
                if (py) s += " Y" + num(Y);
                if (pz) s += " Z" + num(Z);
                return s;
            };
            const bool xy = (aX && std::fabs(nx - x) > 1e-6) || (aY && std::fabs(ny - y) > 1e-6);
            const bool dz = aZ && std::fabs(nz - z) > 1e-6;
            if (connu && xy && dz) {
                if (nz > z) {   // montée : Z puis XY
                    R.lignes.push_back(nMot + ligne(false, false, true, 0, 0, nz) + fin);
                    R.lignes.push_back(ligne(aX, aY, false, nx, ny, 0));
                } else {        // descente : XY à l'altitude haute puis Z
                    R.lignes.push_back(nMot + ligne(aX, aY, false, nx, ny, 0) + fin);
                    R.lignes.push_back(ligne(false, false, true, 0, 0, nz));
                }
                R.decoupes++;
            } else {
                R.lignes.push_back(nMot + ligne(aX, aY, aZ, nx, ny, nz) + fin);
            }
            R.convertis++;
            aReprendre = true;
            if (nf > 0 && (R.fRapide <= 0 || std::fabs(nf - R.fRapide) > 1e-6)) fCoupe = nf;
            modalSortie = 0;    // le G0 est maintenant modal dans le programme produit
            f = nf;
            x = nx; y = ny; z = nz;
            kx |= aX; ky |= aY; kz |= aZ; connu = kx && ky && kz;
            continue;
        }

        std::string sortie = l;
        if (mvt && modalSortie != modal && g < 0) {
            // ligne de coupe modale juste après un G0 : on remet le code G
            size_t p = 0;
            while (p < sortie.size() && std::isspace((unsigned char)sortie[p])) ++p;
            if (p < sortie.size() && std::toupper((unsigned char)sortie[p]) == 'N') {
                ++p;
                while (p < sortie.size() && (std::isdigit((unsigned char)sortie[p]) || sortie[p] == ' ')) ++p;
            }
            sortie.insert(p, "G" + std::to_string(modal) + " ");
        }
        if (mvt) modalSortie = modal;
        if (aReprendre && mvt && modal >= 1 && modal <= 3) {
            if (!aF || std::fabs(nf - R.fRapide) < 1e-6) {
                double fc = fCoupe > 0 ? fCoupe : nf;
                sortie += " F" + num(fc);
                nf = fc;
            }
            aReprendre = false;
        }
        R.lignes.push_back(sortie);
        f = nf;
        if (mvt && modal >= 1 && std::fabs(f - R.fRapide) > 1e-6 && f > 0) fCoupe = f;
        if (!mvt && aF && std::fabs(nf - R.fRapide) > 1e-6) fCoupe = nf;
        x = nx; y = ny; z = nz;
        kx |= aX; ky |= aY; kz |= aZ; connu = kx && ky && kz;
    }
    return R;
}

} // namespace g1g0
