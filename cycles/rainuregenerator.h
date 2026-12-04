#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  rainuregenerator.h — cycle RAINURE droite
//
//  Rainure de longueur L (bout à bout) et de largeur W, bouts
//  arrondis (rayon W/2), tournée de « position angulaire » autour du
//  point de référence, qui est sur l'axe :
//    1 extrémité gauche, 2 centre arrondi gauche, 3 centre,
//    4 centre arrondi droit, 5 extrémité droite
//  Modes :
//    0 fermée (prisonnière) : descente en rampe le long de l'axe
//      (hélice si la rainure est trop courte), puis boucles
//    1 ouverte d'un côté : descente hors matière devant le bout
//      ouvert, lignes vers le fond arrondi + passe en U
//    2 ouverte des deux côtés : descente hors matière, lignes
//      traversantes (pas d'arrondi, bouts coupés par la pièce)
//  Ébauche à surép. latérale / fond, finition fond puis flancs
//  (en avalant, broche M3 : intérieur parcouru en sens trigo).
//  Données : PocheData (longueur, largeur, posAngulaire, profondeur,
//  passes, surép., recouvrement, modePlongee, modeFraisage, modeUsin,
//  positions) + rainMode / rainCoteOuvert / rainRef / rainApprocheLat.
// ═══════════════════════════════════════════════════════════════
#include "blockgenerator.h"

class RainureGenerator : public BlockGenerator
{
public:
    explicit RainureGenerator(const PocheData &data) : m_d(data) {}
    QVector<GCodeLine> generate(int blkId) override;

private:
    const PocheData m_d;
};
