// ═══════════════════════════════════════════════════════════════
//  reprise.cpp — voir reprise.h
// ═══════════════════════════════════════════════════════════════
#include "reprise.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <regex>
#include <sstream>

namespace Reprise {
namespace {

struct Mot { char l; double v; };

// Mots d'une ligne (commentaires ( ) et ; retirés). Une ligne « :::: … » est un
// commentaire pour nous (texte du BLK FORM écrit par EazyNC).
std::vector<Mot> mots(const std::string &brut, std::string *comment = nullptr)
{
    std::vector<Mot> r;
    std::string s;
    int prof = 0;
    for (char c : brut) {
        if (c == '(') { ++prof; continue; }
        if (c == ')') { if (prof) --prof; continue; }
        if (prof) { if (comment) *comment += c; continue; }
        if (c == ';') break;
        s += char(std::toupper(static_cast<unsigned char>(c)));
    }
    size_t d = s.find_first_not_of(" \t\r\n");
    if (d == std::string::npos || s[d] == ':' || s[d] == '%') return r;
    for (size_t i = d; i < s.size();) {
        const char c = s[i];
        if (c >= 'A' && c <= 'Z') {
            size_t j = i + 1;
            while (j < s.size() && (s[j] == ' ' || s[j] == '\t')) ++j;
            const size_t k0 = j;
            if (j < s.size() && (s[j] == '-' || s[j] == '+')) ++j;
            bool chiffre = false;
            while (j < s.size() && (std::isdigit(static_cast<unsigned char>(s[j])) || s[j] == '.')) { chiffre = true; ++j; }
            if (chiffre) { r.push_back({c, std::atof(s.substr(k0, j - k0).c_str())}); i = j; continue; }
            i = j; continue;
        }
        ++i;
    }
    return r;
}

std::string nb(double v)
{
    if (std::fabs(v) < 0.00005) v = 0;
    char b[32];
    std::snprintf(b, sizeof b, "%.4f", v);
    std::string s(b);
    while (s.size() > 1 && s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    if (s == "-0") s = "0";
    return s;
}

bool estG(double v, int g) { return std::fabs(v - g) < 0.001; }

struct Etat {
    int unites = 21, plan = 17, comp = 40, mvt = 0, retour = 98, broche = 5;
    bool absolu = true, g43 = false, m7 = false, m8 = false;
    std::string wcs = "G54";
    int outil = -1, h = -1;
    double S = 0, F = 0;
    double pos[3] = {0, 0, 0};
    bool connu[3] = {false, false, false};
    std::map<char, double> cycle;     // mots du dernier cycle de perçage (Z R Q P F)
    std::string interdit;             // rotation / échelle / décalage programmés actifs
};

struct Mouvement {
    enum Type { Aucun, Droite, Arc, Cycle } type = Aucun;
    int g = 0;                        // 0 1 2 3, ou code du cycle
    double debut[3] = {0, 0, 0}, fin[3] = {0, 0, 0}, centre[2] = {0, 0};
    bool debutConnu[3] = {false, false, false}, finConnue[3] = {false, false, false};
};

// Applique une ligne : état avant -> état après, et le mouvement de la ligne
void appliquer(const std::string &brut, Etat &e, Mouvement &m)
{
    std::string comment;
    const std::vector<Mot> w = mots(brut, &comment);
    m = Mouvement();
    // « T25 deja en broche » : l'outil ne change pas, EazyNC a retiré le T M6
    static const std::regex reDeja(R"(^\s*T(\d+)\s+deja en broche)", std::regex::icase);
    std::smatch sm;
    if (w.empty()) {
        if (std::regex_search(comment, sm, reDeja)) { e.outil = std::atoi(sm[1].str().c_str()); e.h = e.outil; }
        return;
    }
    bool g53 = false, nonMvt = false, m6 = false, inconnu = false, cycleLigne = false;
    int t = -1;
    double ax[3]; bool aAx[3] = {false, false, false};
    double I = 0, J = 0, R = 0; bool aI = false, aJ = false, aR = false;
    for (const Mot &x : w) {
        switch (x.l) {
        case 'G': {
            const double g = x.v;
            if (estG(g, 0) || estG(g, 1) || estG(g, 2) || estG(g, 3)) e.mvt = int(g + 0.5);
            else if (estG(g, 17) || estG(g, 18) || estG(g, 19)) e.plan = int(g + 0.5);
            else if (estG(g, 20) || estG(g, 21)) e.unites = int(g + 0.5);
            else if (estG(g, 90)) e.absolu = true;
            else if (estG(g, 91)) e.absolu = false;
            else if (estG(g, 40) || estG(g, 41) || estG(g, 42)) e.comp = int(g + 0.5);
            else if (estG(g, 43)) e.g43 = true;
            else if (estG(g, 49)) e.g43 = false;
            else if (estG(g, 53)) g53 = true;
            else if (g >= 53.5 && g < 59.95) { char b[24]; std::snprintf(b, sizeof b, "G%g", g); e.wcs = b; }
            else if (estG(g, 80)) e.mvt = 80;
            else if ((g >= 72.5 && g < 74.5) || estG(g, 76) || (g >= 80.5 && g < 89.5)) { e.mvt = int(g + 0.5); cycleLigne = true; }
            else if (estG(g, 98) || estG(g, 99)) e.retour = int(g + 0.5);
            else if (estG(g, 68)) e.interdit = "rotation programmée (G68)";
            else if (estG(g, 69)) { if (e.interdit.find("G68") != std::string::npos) e.interdit.clear(); }
            else if (estG(g, 51)) e.interdit = "facteur d'échelle (G51)";
            else if (estG(g, 50)) { if (e.interdit.find("G51") != std::string::npos) e.interdit.clear(); }
            else if (estG(g, 52) || estG(g, 92)) e.interdit = "décalage programmé (G52 / G92)";
            else if (estG(g, 28) || estG(g, 30)) inconnu = true;
            else if (estG(g, 4) || estG(g, 10) || estG(g, 65)) nonMvt = true;
            break;
        }
        case 'M': {
            const int mm = int(x.v + 0.5);
            if (mm == 3 || mm == 4 || mm == 5) e.broche = mm;
            else if (mm == 7) e.m7 = true;
            else if (mm == 8) e.m8 = true;
            else if (mm == 9) e.m7 = e.m8 = false;
            else if (mm == 6) m6 = true;
            else if (mm == 25) { e.connu[2] = false; }       // Centroid : Z en haut machine
            else if (mm >= 100) nonMvt = true;               // macros M1xx / M2xx
            break;
        }
        case 'T': t = int(x.v + 0.5); break;
        case 'H': e.h = int(x.v + 0.5); break;
        case 'S': e.S = x.v; break;
        case 'F': e.F = x.v; break;
        case 'X': ax[0] = x.v; aAx[0] = true; break;
        case 'Y': ax[1] = x.v; aAx[1] = true; break;
        case 'Z': ax[2] = x.v; aAx[2] = true; break;
        case 'I': I = x.v; aI = true; break;
        case 'J': J = x.v; aJ = true; break;
        case 'R': R = x.v; aR = true; break;
        default: break;
        }
    }
    if (m6) {
        if (t >= 0) e.outil = t;
        for (bool &c : e.connu) c = false;                    // le changement d'outil bouge la machine
        return;
    }
    const bool axes = aAx[0] || aAx[1] || aAx[2];
    if (!axes || nonMvt) return;
    if (g53 || inconnu) {                                     // coordonnées machine : position pièce inconnue
        for (int a = 0; a < 3; ++a) if (aAx[a] || inconnu) e.connu[a] = false;
        return;
    }
    // Cycle de perçage (G81…) : Z = fond, R = plan R ; X/Y = le trou
    if (e.mvt == 73 || e.mvt == 74 || e.mvt == 76 || (e.mvt >= 81 && e.mvt <= 89)) {
        if (cycleLigne) e.cycle.clear();
        for (const Mot &x : w)
            if (x.l == 'Z' || x.l == 'R' || x.l == 'Q' || x.l == 'P' || x.l == 'F') e.cycle[x.l] = x.v;
        m.type = Mouvement::Cycle; m.g = e.mvt;
        for (int a = 0; a < 3; ++a) { m.debut[a] = e.pos[a]; m.debutConnu[a] = e.connu[a]; }
        for (int a = 0; a < 2; ++a) {
            if (aAx[a]) { e.pos[a] = e.absolu ? ax[a] : e.pos[a] + ax[a]; if (e.absolu) e.connu[a] = true; }
            m.fin[a] = e.pos[a]; m.finConnue[a] = e.connu[a];
        }
        if (e.retour == 99 && e.cycle.count('R')) { e.pos[2] = e.cycle['R']; e.connu[2] = true; }
        m.fin[2] = e.pos[2]; m.finConnue[2] = e.connu[2];
        return;
    }
    if (e.mvt == 80) e.mvt = 0;
    m.g = e.mvt;
    for (int a = 0; a < 3; ++a) { m.debut[a] = e.pos[a]; m.debutConnu[a] = e.connu[a]; }
    for (int a = 0; a < 3; ++a) {
        if (!aAx[a]) continue;
        if (e.absolu) { e.pos[a] = ax[a]; e.connu[a] = true; }
        else e.pos[a] += ax[a];
    }
    for (int a = 0; a < 3; ++a) { m.fin[a] = e.pos[a]; m.finConnue[a] = e.connu[a]; }
    if (e.mvt == 2 || e.mvt == 3) {
        m.type = Mouvement::Arc;
        if (e.plan == 17) {
            if (aI || aJ) { m.centre[0] = m.debut[0] + I; m.centre[1] = m.debut[1] + J; }
            else if (aR) {
                // centre depuis le rayon (R < 0 : arc de plus de 180°)
                const double dx = m.fin[0] - m.debut[0], dy = m.fin[1] - m.debut[1];
                const double d = std::hypot(dx, dy);
                const double r = std::fabs(R);
                const double h = (d < 2 * r) ? std::sqrt(r * r - d * d / 4) : 0;
                double s = (e.mvt == 2) ? -1 : 1;
                if (R < 0) s = -s;
                m.centre[0] = m.debut[0] + dx / 2 - s * h * dy / (d > 0 ? d : 1);
                m.centre[1] = m.debut[1] + dy / 2 + s * h * dx / (d > 0 ? d : 1);
            }
        }
    } else {
        m.type = Mouvement::Droite;
    }
}

double distSegment(const double p[3], const double a[3], const double b[3], bool zConnu)
{
    const int n = zConnu ? 3 : 2;
    double ab2 = 0, t = 0;
    for (int k = 0; k < n; ++k) { ab2 += (b[k] - a[k]) * (b[k] - a[k]); t += (p[k] - a[k]) * (b[k] - a[k]); }
    t = ab2 > 1e-12 ? std::max(0.0, std::min(1.0, t / ab2)) : 0;
    double d2 = 0;
    for (int k = 0; k < n; ++k) { const double q = a[k] + t * (b[k] - a[k]) - p[k]; d2 += q * q; }
    return std::sqrt(d2);
}

std::string nettoyer(const std::string &brut)
{
    std::string s = brut;
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    return s;
}

} // namespace

namespace {
// Ligne (0-based) dans [de, a] où la compensation est active, la plus haute ; -1 sinon
int ligneCompensee(const std::vector<Etat> &avant, int de, int a)
{
    for (int i = a; i >= de; --i)
        if (avant[i + 1].comp != 40 || avant[i].comp != 40) return i;
    return -1;
}
} // namespace

// ─────────────────────────────────────────────────────────────
//  Reprise d'une passe compensée (27/12/2026). Avec G41 / G42, la fraise
//  roule à côté du trajet écrit : son point d'arrêt ne tombe sur aucune
//  ligne, et CNC12 a besoin de l'amorce (la ligne qui allume G41 / G42)
//  pour recalculer le décalage. On repart donc au DÉBUT de la passe
//  compensée : abordage du point d'où partait l'amorce, puis le programme
//  à partir de l'amorce. Ce qui était déjà usiné sur cette passe est
//  repassé (dans le vide : la matière est déjà enlevée).
// ─────────────────────────────────────────────────────────────
static Resultat repriseCompensee(const std::vector<std::string> &lignes, const std::vector<Etat> &avant,
                                 const std::vector<Mouvement> &mv, const Arret &a,
                                 const std::string &nomProgramme, const Options &o, int dans)
{
    Resultat res;
    const int n = int(lignes.size());
    int S = dans;                                  // ligne qui allume la compensation
    while (S > 0 && !(avant[S].comp == 40 && avant[S + 1].comp != 40)) --S;
    if (!(avant[S].comp == 40 && avant[S + 1].comp != 40)) {
        res.erreur = "Reprise impossible : début de la compensation de rayon (G41 / G42) introuvable.";
        return res;
    }
    const Etat &ea = avant[S];
    const Etat &ep = avant[S + 1];
    if (!ea.interdit.empty()) { res.erreur = "Reprise impossible : " + ea.interdit + " active à cet endroit."; return res; }
    if (!ea.absolu || !ep.absolu) { res.erreur = "Reprise impossible : programme en coordonnées relatives (G91) à cet endroit."; return res; }
    for (int k = 0; k < 3; ++k)
        if (!ea.connu[k]) {
            res.erreur = "Reprise impossible : position avant l'amorce de la compensation inconnue (axe "
                         + std::string(1, "XYZ"[k]) + "). Utilise « Exécuter à partir du bloc ».";
            return res;
        }
    (void)mv;
    double cible[3], cibleM[3];
    for (int k = 0; k < 3; ++k) {
        cible[k] = ea.pos[k];
        cibleM[k] = ea.pos[k] + (a.machine[k] - a.piece[k]);  // même origine et même outil
    }
    res.ligne = S + 1;
    res.texteLigne = nettoyer(lignes[S]);

    std::ostringstream p;
    const char *nl = "\n";
    p << "( ===== REPRISE de " << nomProgramme << " a la ligne " << (S + 1) << " ===== )" << nl;
    p << "( Programme fabrique par EazySmartNC - le programme d'origine n'est pas modifie )" << nl;
    p << "( Arret pendant une passe compensee G41 / G42 vers la ligne " << a.ligneCnc
      << " : reprise au debut de la passe )" << nl;
    for (int i = 0; i < S; ++i)
        // 28/12/2026 : reprise d'une reprise : les marques de l'ancien abordage ne sont
        // pas recopiées (EazySmartNC aurait remplacé le mauvais bloc : abordage sans broche)
        if (mots(lignes[i]).empty() && lignes[i].find("EAZYNC ABORD") == std::string::npos)
            p << nettoyer(lignes[i]) << nl;
    p << "G" << ep.unites << " G90 G17 G40 G80 " << ea.wcs << "  ( reprise : etat du programme )" << nl;
    if (ep.outil >= 0) {
        if (ep.outil != o.outilEnBroche) p << "T" << ep.outil << " M6" << nl;
        else p << "( T" << ep.outil << " deja en broche )" << nl;
        if (ep.g43) p << "G43 H" << (ep.h >= 0 ? ep.h : ep.outil) << nl;
    }
    p << "( EAZYNC ABORD DEBUT )" << nl;
    p << "G0 G53 Z0  ( remontee en haut machine )" << nl;
    const bool broche = (ep.broche == 3 || ep.broche == 4) && ep.S > 0;
    if (broche) p << "S" << nb(ep.S) << " M" << ep.broche << "  ( broche lancee pendant l'abordage )" << nl;
    p << "G0 G53 X" << nb(cibleM[0]) << "  ( aborder X )" << nl;
    p << "G0 G53 Y" << nb(cibleM[1]) << "  ( aborder Y )" << nl;
    if (ep.m7) p << "M7" << nl;
    if (ep.m8) p << "M8" << nl;
    if (broche && o.tempoBroche > 0) p << "G4 P" << nb(o.tempoBroche) << "  ( fin de la montee en vitesse )" << nl;
    const double F = ea.F > 0 ? ea.F : (ep.F > 0 ? ep.F : 300);
    const double zHaut = a.piece[2] - a.machine[2];
    const double zApp = std::min(cible[2] + o.degagement, zHaut);
    if (zApp > cible[2] + 0.001 && zApp < zHaut - 0.001) p << "G0 Z" << nb(zApp) << nl;
    if (cible[2] < zHaut - 0.001)
        p << "G1 Z" << nb(cible[2]) << " F" << nb(F) << "  ( depart de l'amorce )" << nl;
    p << "( EAZYNC ABORD FIN )" << nl;
    if (ea.F > 0) p << "F" << nb(ea.F) << nl;
    for (int i = S; i < n; ++i) p << nettoyer(lignes[i]) << nl;
    res.programme = p.str();
    res.resume = "compensation de rayon : passe reprise depuis son amorce (ligne " + std::to_string(S + 1)
                 + "), le début déjà usiné est repassé";
    for (int k = 0; k < 3; ++k) { res.cible[k] = cible[k]; res.cibleMachine[k] = cibleM[k]; }
    res.sansZ = false;
    res.ok = true;
    return res;
}

Resultat fabriquer(const std::vector<std::string> &lignes, const Arret &a,
                   const std::string &nomProgramme, const Options &o)
{
    Resultat res;
    const int n = int(lignes.size());
    if (n == 0) { res.erreur = "Programme vide."; return res; }
    if (a.ligneCnc < 1) { res.erreur = "Ligne en cours inconnue : CNC12 n'a pas indiqué où il en était."; return res; }

    // Relecture : état avant chaque ligne et mouvement de chaque ligne
    std::vector<Etat> avant(n + 1);
    std::vector<Mouvement> mv(n);
    Etat e;
    for (int i = 0; i < n; ++i) { avant[i] = e; appliquer(lignes[i], e, mv[i]); }
    avant[n] = e;

    // Ligne interrompue : CNC12 lit en avance, la vraie ligne est à la ligne
    // annoncée ou avant. Fin du mouvement = position + reste à parcourir.
    double cible[3];
    for (int k = 0; k < 3; ++k) cible[k] = a.piece[k] + a.reste[k];
    const double tol = o.tolerance;
    const int haut = std::min(n - 1, a.ligneCnc - 1 + 3), bas = std::max(0, a.ligneCnc - 1 - 400);
    // 27/12/2026 : compensation de rayon active à la ligne lue par CNC12 :
    // l'outil est décalé du rayon, on reprend au début de la passe compensée
    {
        const int L = std::min(n - 1, a.ligneCnc - 1);
        if (avant[L].comp != 40 || avant[L + 1].comp != 40)
            return repriseCompensee(lignes, avant, mv, a, nomProgramme, o, L);
    }
    int N = -1;
    for (int i = haut; i >= bas && N < 0; --i) {
        const Mouvement &m = mv[i];
        if (m.type == Mouvement::Aucun) continue;
        if (m.type == Mouvement::Cycle) {
            if (m.finConnue[0] && m.finConnue[1] && std::fabs(m.fin[0] - a.piece[0]) < tol && std::fabs(m.fin[1] - a.piece[1]) < tol)
                N = i;
            continue;
        }
        // axe inconnu (après G53 Z0 ou un changement d'outil) : la ligne ne le
        // commande pas, il reste où il est -> on ne le compare pas
        bool fin = true; int compares = 0;
        for (int k = 0; k < 3; ++k) {
            if (!m.finConnue[k]) continue;
            ++compares;
            if (std::fabs(m.fin[k] - cible[k]) > tol) fin = false;
        }
        if (!fin || compares == 0) continue;
        if (m.type == Mouvement::Droite) {
            if (m.debutConnu[0] && m.debutConnu[1] && distSegment(a.piece, m.debut, m.fin, m.debutConnu[2]) > 5 * tol) continue;
        } else {
            const double r0 = std::hypot(m.debut[0] - m.centre[0], m.debut[1] - m.centre[1]);
            const double r1 = std::hypot(a.piece[0] - m.centre[0], a.piece[1] - m.centre[1]);
            if (std::fabs(r0 - r1) > 5 * tol) continue;
        }
        N = i;
    }
    if (N < 0) {
        // 27/12/2026 : arrêt pendant / juste après une passe compensée (G41 / G42)
        const int c = ligneCompensee(avant, std::max(0, a.ligneCnc - 1 - 3), haut);
        if (c >= 0) return repriseCompensee(lignes, avant, mv, a, nomProgramme, o, c);
        res.erreur = "Impossible de retrouver la ligne interrompue (position d'arrêt et reste à parcourir "
                     "ne correspondent à aucun déplacement autour de la ligne " + std::to_string(a.ligneCnc) + ").";
        return res;
    }
    const Etat &ea = avant[N];          // état avant la ligne interrompue
    const Etat &ep = avant[N + 1];      // après : outil, broche, arrosage, avance de la ligne
    Mouvement m = mv[N];
    for (int k = 0; k < 3; ++k)                 // axe inconnu : il ne bouge pas sur cette ligne
        if (!m.finConnue[k]) { m.fin[k] = a.piece[k]; m.finConnue[k] = true; }
    res.ligne = N + 1;
    res.texteLigne = nettoyer(lignes[N]);
    if (!ea.interdit.empty()) { res.erreur = "Reprise impossible : " + ea.interdit + " active à cet endroit."; return res; }
    if (ea.comp != 40) {
        res.erreur = "Reprise impossible : compensation de rayon (G41 / G42) active à cet endroit. "
                     "Utilise « Exécuter à partir du bloc ».";
        return res;
    }
    if (!ea.absolu) { res.erreur = "Reprise impossible : programme en coordonnées relatives (G91) à cet endroit."; return res; }
    if (m.type == Mouvement::Arc && ea.plan != 17) { res.erreur = "Reprise impossible : arc hors du plan XY (G18 / G19)."; return res; }

    std::ostringstream p;
    const char *nl = "\n";
    p << "( ===== REPRISE de " << nomProgramme << " a la ligne " << (N + 1) << " ===== )" << nl;
    p << "( Programme fabrique par EazySmartNC - le programme d'origine n'est pas modifie )" << nl;
    p << "( Ligne interrompue : " << std::regex_replace(res.texteLigne, std::regex("[()]"), " ") << " )" << nl;
    // Les commentaires d'avant (chapitres, blocs, brut) sont gardés : la page
    // Exécution retrouve ses blocs et son sommaire. Ils ne font rien bouger.
    for (int i = 0; i < N; ++i)
        // 28/12/2026 : reprise d'une reprise : les marques de l'ancien abordage ne sont
        // pas recopiées (EazySmartNC aurait remplacé le mauvais bloc : abordage sans broche)
        if (mots(lignes[i]).empty() && lignes[i].find("EAZYNC ABORD") == std::string::npos)
            p << nettoyer(lignes[i]) << nl;
    p << "G" << ep.unites << " G90 G17 G40 G80 " << ep.wcs << "  ( reprise : etat du programme )" << nl;
    if (ep.outil >= 0) {
        if (ep.outil != o.outilEnBroche) p << "T" << ep.outil << " M6" << nl;
        else p << "( T" << ep.outil << " deja en broche )" << nl;
        if (ep.g43) p << "G43 H" << (ep.h >= 0 ? ep.h : ep.outil) << nl;
    }
    p << "( EAZYNC ABORD DEBUT )" << nl;
    p << "G0 G53 Z0  ( remontee en haut machine )" << nl;
    // 26/12/2026 : la broche démarre dès que l'outil est en haut, elle prend sa
    // vitesse pendant l'abordage X / Y. La temporisation qui suit n'est que le
    // reste de la montée (EazySmartNC la recalcule au moment d'aborder).
    const bool broche = (ep.broche == 3 || ep.broche == 4) && ep.S > 0;
    if (broche) p << "S" << nb(ep.S) << " M" << ep.broche << "  ( broche lancee pendant l'abordage )" << nl;
    p << "G0 G53 X" << nb(a.machine[0]) << "  ( aborder X )" << nl;
    p << "G0 G53 Y" << nb(a.machine[1]) << "  ( aborder Y )" << nl;
    if (ep.m7) p << "M7" << nl;
    if (ep.m8) p << "M8" << nl;
    if (broche && o.tempoBroche > 0) p << "G4 P" << nb(o.tempoBroche) << "  ( fin de la montee en vitesse )" << nl;
    const double F = ep.F > 0 ? ep.F : 300;
    if (m.type != Mouvement::Cycle) {
        // Jamais plus haut que le haut machine (G53 Z0) : arrêté près du haut,
        // « point d'arrêt + 2 » dépassait la course Z (erreur 907)
        const double zHaut = a.piece[2] - a.machine[2];       // Z pièce du haut machine
        const double zApp = std::min(a.piece[2] + o.degagement, zHaut);
        if (zApp > a.piece[2] + 0.001 && zApp < zHaut - 0.001) p << "G0 Z" << nb(zApp) << nl;
        if (a.piece[2] < zHaut - 0.001)
            p << "G1 Z" << nb(a.piece[2]) << " F" << nb(F) << "  ( point d'arret )" << nl;
    }
    p << "( EAZYNC ABORD FIN )" << nl;
    // 26/12/2026 : plus de M0 ici. Sur l'Acorn, M0 coupe la broche et le Départ
    // suivant repartait broche arrêtée. L'usinage reprend tout de suite, broche à vitesse.

    // Fin de la ligne interrompue, depuis le point d'arrêt
    std::string fin;
    double reste2 = 0;
    for (int k = 0; k < 3; ++k) reste2 += (m.fin[k] - a.piece[k]) * (m.fin[k] - a.piece[k]);
    const bool restePeu = std::sqrt(reste2) < tol;
    if (m.type == Mouvement::Droite) {
        if (!restePeu)
            fin = "G" + std::to_string(m.g) + " X" + nb(m.fin[0]) + " Y" + nb(m.fin[1]) + " Z" + nb(m.fin[2])
                  + (m.g == 1 ? " F" + nb(F) : std::string());
        res.resume = std::string(m.g == 0 ? "rapide" : "ligne droite") + " reprise au point d'arrêt";
    } else if (m.type == Mouvement::Arc) {
        const bool cercle = std::hypot(m.fin[0] - m.debut[0], m.fin[1] - m.debut[1]) < tol;
        const bool auDebut = std::hypot(a.piece[0] - m.debut[0], a.piece[1] - m.debut[1]) < tol;
        if (!restePeu || (cercle && auDebut))
            fin = "G" + std::to_string(m.g) + " X" + nb(m.fin[0]) + " Y" + nb(m.fin[1]) + " Z" + nb(m.fin[2])
                  + " I" + nb(m.centre[0] - a.piece[0]) + " J" + nb(m.centre[1] - a.piece[1]) + " F" + nb(F);
        res.resume = "arc repris au point d'arrêt (centre recalculé)";
    } else {
        // perçage : le trou est refait en entier
        const int g = m.g;
        fin = "G" + std::to_string(ea.retour) + " G90 G" + std::to_string(g) + " X" + nb(m.fin[0]) + " Y" + nb(m.fin[1]);
        for (char c : std::string("ZRQPF"))
            if (ep.cycle.count(c)) fin += std::string(" ") + c + nb(ep.cycle.at(c));
        res.resume = "trou refait en entier (cycle de perçage)";
    }
    if (!fin.empty()) p << fin << "  ( fin de la ligne " << (N + 1) << " )" << nl;
    else p << "( la ligne " << (N + 1) << " etait finie )" << nl;
    for (int i = N + 1; i < n; ++i) p << nettoyer(lignes[i]) << nl;
    res.programme = p.str();
    for (int k = 0; k < 3; ++k) { res.cible[k] = a.piece[k]; res.cibleMachine[k] = a.machine[k]; }
    res.sansZ = (m.type == Mouvement::Cycle);
    res.ok = true;
    return res;
}

} // namespace Reprise
