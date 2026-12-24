#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  tenonrectgenerator.h — cycle TENON RECTANGULAIRE (comme le 256 TNC)
//
//  Un brut rectangulaire (tenBrutL × tenBrutW) est usiné autour d'un
//  tenon fini (longueur × largeur, rayon d'angle), centré sur le même
//  point. Le point de référence (9 points, comme la poche) et la
//  position angulaire se rapportent au tenon fini.
//  Ébauche : boucles autour du tenon, de l'extérieur du brut vers le
//  tenon, par passes en Z. La descente se fait hors matière, à
//  « approche latérale » du brut, en F-rapide si demandé.
//  Finition fond (boucles au Z final), puis finition flancs : un tour
//  au profil fini avec entrée / sortie en arc tangent.
//  Avalant en M3 : tour du tenon en sens horaire (G2).
//  Données : PocheData (longueur, largeur, rayonAngle, posAngulaire,
//  profondeur, passes, surép., recouvrement, modeFraisage, modeUsin,
//  positionPoche, positions) + tenBrutL / tenBrutW / tenApprocheLat.
// ═══════════════════════════════════════════════════════════════
#include "blockgenerator.h"

class TenonRectGenerator : public BlockGenerator
{
public:
    explicit TenonRectGenerator(const PocheData &data) : m_d(data) {}
    QVector<GCodeLine> generate(int blkId) override;

private:
    const PocheData m_d;
};
