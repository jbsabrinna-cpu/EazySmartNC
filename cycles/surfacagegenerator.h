#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  surfacagegenerator.h — cycle SURFAÇAGE (comme le cycle 233 TNC)
//
//  Rectangle donné par un coin (point de position) et deux côtés
//  SIGNÉS : 1er côté en X (+ vers X+, − vers X−), 2e côté en Y.
//  Limites (parois) côté par côté : X−, X+, Y−, Y+ (3 au plus : on
//  entre toujours par un côté libre, hors matière).
//  Stratégies :
//    0 aller-retour, changement de ligne À L'EXTÉRIEUR
//    1 aller-retour, changement de ligne EN BORD de surface
//    2 un seul sens, retour en rapide À L'EXTÉRIEUR
//    3 un seul sens, retour en rapide EN BORD de surface
//    4 escargot de l'extérieur vers le centre
//  Côté libre : l'outil sort entièrement (rayon + approche latérale).
//  Côté paroi : il reste à rayon + surépaisseur latérale ; en
//  finition, une passe longe les parois (rayon d'angle entre parois).
//  Données : PocheData (outil, avances, passes, positions, surép.)
//  + surfStrategie / surfLimites / surfApprocheLat.
// ═══════════════════════════════════════════════════════════════
#include "blockgenerator.h"

class SurfacageGenerator : public BlockGenerator
{
public:
    explicit SurfacageGenerator(const PocheData &data) : m_d(data) {}
    QVector<GCodeLine> generate(int blkId) override;

private:
    const PocheData m_d;
};
