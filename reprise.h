// ═══════════════════════════════════════════════════════════════
//  reprise.h — Reprise d'un programme au point exact de l'arrêt
//  (« Aborder à nouveau le contour » de la TNC)
//
//  Après Dégagement manuel (Feed Hold puis Cycle Cancel), on fabrique un
//  programme de reprise à côté du programme d'origine (jamais modifié) :
//    1. état retrouvé en relisant le programme jusqu'à la ligne interrompue
//       (outil, H, broche, arrosage, origine, avance) ;
//    2. abordage : Z en haut machine, X/Y au-dessus du point d'arrêt (G53),
//       descente au point d'arrêt (rapide jusqu'à 2 mm au-dessus, puis avance) ;
//    3. M0 : l'opérateur vérifie, Départ cycle pour reprendre ;
//    4. fin de la ligne interrompue depuis le point d'arrêt (arc : centre
//       recalculé), puis le reste du programme recopié tel quel.
//
//  Code C++ standard (pas de Qt) : testable seul.
// ═══════════════════════════════════════════════════════════════
#pragma once
#include <string>
#include <vector>

namespace Reprise {

struct Arret {
    double piece[3] = {0, 0, 0};     // position pièce (DRO travail) X Y Z au moment de l'arrêt
    double machine[3] = {0, 0, 0};   // position machine (MCS)
    double reste[3] = {0, 0, 0};     // reste à parcourir (DTG)
    int ligneCnc = -1;               // ligne lue par CNC12 (1 = première), lue en avance
};

struct Options {
    double degagement = 2.0;         // descente en avance sur les derniers mm
    double tempoBroche = 3.0;        // s, après remise en route de la broche
    double tolerance = 0.02;         // mm, pour retrouver la ligne
    int outilEnBroche = -1;          // outil déjà en broche : pas de T M6 (pas de question de CNC12)
};

struct Resultat {
    bool ok = false;
    std::string erreur;              // si !ok : pourquoi (en français)
    std::string programme;           // texte du programme de reprise
    int ligne = 0;                   // ligne interrompue (1 = première)
    std::string texteLigne;          // son texte, pour l'affichage
    std::string resume;              // ce que fait la reprise, en une phrase
    double cible[3] = {0, 0, 0};     // point d'arrêt (pièce) : X Y Z à aborder
    double cibleMachine[3] = {0, 0, 0};
    bool sansZ = false;              // perçage : pas de descente en Z (le cycle la fait)
};

Resultat fabriquer(const std::vector<std::string> &lignes, const Arret &a,
                   const std::string &nomProgramme, const Options &o = Options());

} // namespace Reprise
