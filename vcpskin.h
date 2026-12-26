#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Peau du VCP de CNC12 (26/12/2026) — lue sur le PC de l'utilisateur
//  (C:\cncm\resources\vcp\skins\<peau>.vcp, peau active dans options.xml).
//  Rien n'est copié dans EazySmartNC : fond, zones de couleur, images,
//  affichages de mots PLC (avance %) et boutons, avec leur place dans la
//  grille du VCP (colonne, ligne, étendue).
// ═══════════════════════════════════════════════════════════════
#include <QString>
#include <QVector>
#include <QSet>

struct PeauVcp
{
    struct Place { int c = 1, r = 1, cs = 1, rs = 1; QString groupe; };
    struct Zone : Place {
        QString fond, contour;            // vides = transparent
        int mot = -1;                     // affichage d'un mot PLC (plc_word)
        QString motCouleur; int motTaille = 0; QString motAlignH, motAlignV; bool pct = false;
    };
    struct Image : Place { QString chemin; };          // chemin absolu (C:/cncm/...)
    struct Bouton : Place { QString nom; };
    QString nom;
    QString fond;                         // couleur de fond du VCP
    int cols = 0, rows = 0;               // taille de la grille
    QVector<Zone> zones;
    QVector<Image> images;
    QVector<Bouton> boutons;
    QSet<QString> caches;                 // groupes cachés au départ (<hide_group>)
    bool visible(const Place &p) const { return p.groupe.isEmpty() || !caches.contains(p.groupe); }
};

// Lit la peau active. Rend false + raison si CNC12 n'est pas sur ce PC.
bool lirePeauVcp(PeauVcp &peau, QString *raison = nullptr);
