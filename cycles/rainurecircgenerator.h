#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  rainurecircgenerator.h — cycle RAINURE CIRCULAIRE (esprit TNC 254)
//
//  Rainure en arc de cercle, bouts arrondis (rayon = largeur / 2).
//  Données (PocheData) :
//    longueur      Ø du cercle primitif (passe au milieu de la rainure)
//    largeur       largeur de la rainure
//    posAngulaire  angle de départ (centre de l'arrondi de départ)
//    rcOuverture   angle d'ouverture (entre les centres des arrondis,
//                  + = sens trigo, - = sens horaire)
//    rcRef         point programmé : 0 centre du cercle, 1 centre de
//                  l'arrondi de départ, 2 milieu de la rainure,
//                  3 centre de l'arrondi de fin
//    rcIncrement / rcNombre : rainures répétées, tournées autour du
//                  centre du cercle
//  Ébauche : rampe pendulaire le long de l'arc (hélice si l'arc est
//  trop court), puis boucles concentriques jusqu'aux flancs ;
//  finition fond puis flancs (entrée / sortie tangentielles).
//  Avalant en M3 : intérieur de la rainure parcouru en sens trigo.
// ═══════════════════════════════════════════════════════════════
#include "blockgenerator.h"

class RainureCircGenerator : public BlockGenerator
{
public:
    explicit RainureCircGenerator(const PocheData &data) : m_d(data) {}
    QVector<GCodeLine> generate(int blkId) override;

private:
    const PocheData m_d;
};
