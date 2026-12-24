#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  fraisagefiletgenerator.h
//
//  FRAISAGE DE FILET à la fraise à fileter, dans l'esprit des cycles
//  Heidenhain 262 (filetage intérieur) et 267 (filetage extérieur).
//  Pas de codeur broche nécessaire : c'est une hélice G2/G3 avec Z.
//
//  Données : FraisageTrouData (positions, hauteurs, avances) +
//  les champs fil* :
//    diametreFini  = Ø nominal du filetage (Q335)
//    filPas        = pas du filetage en mm (Q239), filGauche = pas à gauche
//    profondeur    = longueur filetée (Q201)
//    filMode       = 0 un tour / 1 hélice continue / 2 plusieurs tours
//                    décalés de filNbFilets × pas (Q355)
//    descente      = avance de descente (Q253)
//    avance        = avance de fraisage (Q207)
//    filAvApproche = avance d'entrée en arc (Q512, 0 = avance de fraisage)
//    modeFraisage  = 0 en avalant / 1 en opposition (Q351)
//    filCh*        = chanfrein en tête (extérieur, Q358 / Q359 / Q254)
//
//  Trajectoire au centre de l'outil : rayon = Ø/2 − R (intérieur) ou
//  Ø/2 + R (extérieur), R = rayon du tableau d'outils + DR.
//  Sens : pas à droite = G3 en montant / G2 en descendant.
//    intérieur avalant  : G3, du fond vers le haut
//    extérieur avalant  : G2, du haut vers le fond
//  (inversés en opposition, et le sens Z s'inverse pour un pas à gauche)
// ═══════════════════════════════════════════════════════════════
#include "blockgenerator.h"
#include "../uniteditor.h"

class FraisageFiletGenerator : public BlockGenerator
{
public:
    explicit FraisageFiletGenerator(const FraisageTrouData &d, bool exterieur)
        : m_d(d), m_ext(exterieur) {}
    QVector<GCodeLine> generate(int blkId) override;

private:
    const FraisageTrouData m_d;
    const bool m_ext;
};
