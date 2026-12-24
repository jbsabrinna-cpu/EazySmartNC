#pragma once
#pragma execution_character_set("utf-8")
// Icône d'un bloc / d'une opération d'après le texte du repère dans le G-code
// (page Exécution et page Simulation : mêmes icônes que la page Programme)
#include <QIcon>
#include <QString>
#include "programmepage.h"

inline QIcon iconeSection(const QString &t)
{
    const QString u = t.toUpper();
    // (mots français et anglais : les commentaires du G-code suivent la langue)
    auto a = [&u](const char *fr, const char *en) { return u.contains(QString::fromUtf8(fr)) || u.contains(QLatin1String(en)); };
    if (u.contains("BLK"))                       return blockIcon(BlockType::BlkForm);
    if (a("INSERTION NC", "NC INSERT"))          return blockIcon(BlockType::InsertNc);
    if (a("USINAGE 3D", "3D MACHINING"))         return blockIcon(BlockType::Usinage3D);
    if (a("EBAUCHE", "ROUGHING") || u.contains(QString::fromUtf8("ÉBAUCHE"))) return QIcon(":/aide3d/ebauche.png");
    if (a("Z CONSTANT", "Z-LEVEL") && a("BALAYAGE", "RASTER")) return QIcon(":/aide3d/zbal.png");
    if (a("Z CONSTANT", "Z-LEVEL"))              return QIcon(":/aide3d/zconst.png");
    if (a("BALAYAGE", "RASTER"))                 return QIcon(":/aide3d/balayage.png");
    if (a("MIXTE", "MIXED"))                     return QIcon(":/aide3d/mixte.png");
    if (a("POCHE CONTOUR", "CONTOUR POCKET"))    return blockIcon(BlockType::PocheContour);
    if (a("POCHE CIRC", "CIRCULAR POCKET"))      return blockIcon(BlockType::PocheCirc);
    if (a("POCHE", "POCKET"))                    return blockIcon(BlockType::PocheRect);
    if (a("FRAISAGE FILET EXT", "OUTSIDE THREAD MILLING")) return blockIcon(BlockType::FraisageFiletExt);
    if (a("FRAISAGE FILET", "THREAD MILLING"))   return blockIcon(BlockType::FraisageFilet);
    if (a("FRAISAGE TROU", "HOLE MILLING"))      return blockIcon(BlockType::FraisageTrou);
    if (a("PERCAGE", "DRILLING") && !u.contains("SPOT")) return blockIcon(BlockType::Percage);
    if (a("POINTAGE", "SPOT DRILLING"))          return blockIcon(BlockType::Pointage);
    if (a("TARAUDAGE", "TAPPING"))               return blockIcon(BlockType::Taraudage);
    if (a("ALESAGE", "BORING"))                  return blockIcon(BlockType::Alesage);
    if (a("SURFACAGE", "FACE MILLING"))          return blockIcon(BlockType::Surfacage);
    if (a("RAINURE CIRC", "CIRCULAR SLOT"))      return blockIcon(BlockType::RainureCirc);
    if (a("RAINURE", "SLOT"))                    return blockIcon(BlockType::Rainure);
    if (a("TENON CIRC", "CIRCULAR STUD"))        return blockIcon(BlockType::TenonCirc);
    if (a("TENON", "STUD"))                      return blockIcon(BlockType::TenonRect);
    if (u.contains("CONTOUR") || u.contains("DETOURAGE")) return blockIcon(BlockType::Contour);
    return QIcon();
}
