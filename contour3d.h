#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Contournage 3D : le bloc Contour, mais le contour est pris sur le
//  STEP (arêtes cliquées, ouvert ou fermé). Le STEP, son sens des axes
//  et l'origine viennent du BLK FORM (modèle 3D figé), comme les blocs 3D.
//  À la génération, la chaîne est mise à plat en .cnt (repère pièce) et
//  le cycle Contour fait le reste, sans changement.
//
//  Données du bloc (clé "step" du bloc Contour) :
//    pts   : [[x,y,z], …]  points ordonnés, repère du STEP (sens d'usinage)
//    ferme : bool
//    fichier : STEP utilisé au moment du choix (information)
// ═══════════════════════════════════════════════════════════════
#include <QJsonObject>
#include <QJsonArray>
#include <QVector>
#include <QVector3D>
#include <QString>
#include "cadimporter.h"
#include "cycles/usinage3dgenerator.h"

class QWidget;

namespace Contour3D {

struct Repere {
    bool ok = false;
    QString erreur;
    CadDocument doc;               // STEP tel quel (repère du STEP)
    Orientation3D orient;          // STEP -> machine
    double o[3] = {0, 0, 0};       // origine pièce (repère machine)
    double bMin[3] = {0, 0, 0}, bMax[3] = {0, 0, 0};   // brut (repère machine)
    double pMin[3] = {0, 0, 0}, pMax[3] = {0, 0, 0};   // pièce (repère machine)
};

// Charge le STEP du BLK FORM (clé "modele3d") et calcule origine + brut
Repere repere(const QJsonObject &modele3d);

QJsonArray versJson(const QVector<QVector3D> &pts);
QVector<QVector3D> depuisJson(const QJsonArray &a);

// Point du STEP -> repère pièce (machine − origine)
QVector3D versPiece(const Repere &r, const QVector3D &pStep);

// Z de départ (dessus du brut) et profondeur jusqu'au point le plus bas de la chaîne
void zParDefaut(const Repere &r, const QVector<QVector3D> &ptsStep, double &zDepart, double &profondeur);

// Contour extérieur de la pièce vue de dessus (ombre au plus bas), repère du STEP,
// au Z du bas de la pièce. Sens horaire vu de dessus (RL = fraise dehors).
QVector<QVector3D> contourExterieur(const Repere &r);

// Écrit le .cnt (repère pièce) ; renvoie le chemin, vide si erreur
QString ecrireCnt(const Repere &r, const QJsonObject &step, const QString &nom, QString *erreur = nullptr);

// Fenêtre de choix sur le STEP : renvoie true si validé (step rempli)
bool choisir(QWidget *parent, const Repere &r, QJsonObject &step);

} // namespace Contour3D
