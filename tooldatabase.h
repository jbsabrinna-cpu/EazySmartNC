#pragma once
#include <QPointF>
#include <QVector>
#pragma execution_character_set("utf-8")

#include <QString>
#include <QStringList>
#include <QVector>
#include <QHash>
#include <QJsonObject>
#include <functional>
#include <QtMath>

// ═══════════════════════════════════════════════════════════════
//  ToolData — données complètes d'un outil EazyNC
//
//  Convention : tout en RAYON dans EazyNC
//  Centroid stocke le diamètre → conversion à l'entrée/sortie
//
//  Colonnes tableau :
//    T | Nom | Type | Ø (mm) | R (mm) | Long. | Lu |
//    R bec | R épaulement | Angle pointe | Nb dents | DL | DR
//
//  DL / DR = correcteurs delta permanents de l'outil
//    → peuvent être overridés dans chaque bloc programme
//    → DL = correcteur longueur, DR = correcteur rayon
//  Données de coupe : matière de l'outil ici, Vc / fz dans donneescoupe.h (couple + opération)
// ═══════════════════════════════════════════════════════════════
struct ToolData
{
    // ── Identification ────────────────────────────────────────
    int     T           = 0;
    QString description;

    // ── Type outil ────────────────────────────────────────────
    enum ToolType {
        Fraise2T    = 0,
        Fraise4T    = 1,
        Foret       = 2,
        Torique     = 3,
        Boule       = 4,
        Conique     = 5,
        Taraud      = 6,
        Alesoir     = 7,
        FraiseFileter = 8,      // fraise à fileter (pas = pitch, filets = LCUTS / pas)
        Autre       = 99
    };
    ToolType toolType = Fraise4T;

    // ── Géométrie outil (RAYON partout) ──────────────────────
    double  Routil      = 0.0;   // rayon réel (mm) — Ø = Routil×2
    double  Long        = 0.0;   // hauteur H mesurée par CNC12 (correcteur longueur)
    double  Ltotale     = 0.0;   // longueur physique de l'outil (mm) — EazyNC seul, jamais envoyée à CNC12
    double  Lu          = 0.0;   // longueur utile / sortie max (mm)
    double  Lcoupe      = 0.0;   // longueur de coupe LCUTS (mm)
                                 //   = longueur effective des arêtes de coupe
    double  LsousPince  = 0.0;   // longueur sortie sous pince/mandrin (mm)
                                 //   = jusqu'où l'outil dépasse de la pince
    double  Routil2     = 0.0;   // rayon de bec / coin (mm) — torique, bull-nose
    double  REpaulement = 0.0;   // rayon d'épaulement (mm)
    double  rayonQueue  = 0.0;   // rayon de la queue cylindrique (mm)
    QVector<QPointF> profil;     // forme réelle (importée d'un STL) : (h au-dessus de la pointe, rayon)
                                 //   vide = forme calculée depuis les champs
                                 //   = rayon de l'attache porte-outil
    double  rayonGorge  = 0.0;   // rayon de gorge / dégagement (mm)
                                 //   = rayon réduit entre coupe et corps
    double  AnglePointe = 0.0;   // angle de pointe (°) — foret, conique
    double  rayonPointe = 0.0;   // foret : rayon de la pointe tronquée (mm)
                                 //   0   = pointe parfaite (cône plein)
                                 //   >0  = tronc de cône (foret réel)
                                 // L_pointe = (Routil - rayonPointe)/tan(AnglePointe/2)
    int     nbDents     = 0;     // nombre de dents / arêtes
    double  angleRampe  = 15.0;  // angle descente hélicoïdale/rampe (°)
    int     nbFilets    = 1;     // fraise à fileter : 1 = un seul filet, sinon nombre de filets
                                 //   (l'angle de la dent est dans AnglePointe : 60, 55…)
    double  pitch       = 0.0;   // pas de filetage (mm) — taraud, fraise à fileter
                                 //   ex. M8x1.25 -> pitch = 1.25

    // ── Coupe (30/12/2026) : matière, plaquettes (Vc / fz : couple outil-matière + opération,
    //    dans les données de coupe, pas dans l'outil) ──
    QString matiere;              // code DonneesCoupe::matieresOutil() (vide = non renseignée)
    bool    plaquettes   = false; // fraise à plaquettes (nbDents = nombre de plaquettes)
    QString plaqDesignation;      // ex. APKT 1604 PDER
    QString plaqNuance;           // nuance du fabricant, ex. GC1130
    double  angleAttaque = 90.0;  // κr (°) : 90 épaulement, 45 surfaceuse… 0 = plaquettes rondes

    // ── Correcteurs delta permanents ──────────────────────────
    double  DL = 0.0;   // correcteur longueur delta (mm)
    double  DR = 0.0;   // correcteur rayon delta (mm)

    // ── Point de jauge (palpage de la longueur par la macro M6) ──
    //  Fraise sans coupe au centre (plaquettes, grande avance) : le
    //  palpeur d'outil ne doit pas toucher le centre, la macro décale
    //  l'outil en X+ de decalageJauge() avant de palper.
    //  0 = centre, 1 = bord (rayon R), 2 = grande avance (R − R2), 3 = valeur libre
    int     jaugeMode   = 0;
    double  jaugeValeur = 0.0;   // décalage saisi (mode 3)
    double  decalageJauge() const {
        switch (jaugeMode) {
        case 1:  return qMax(0.0, Routil);
        case 2:  return qMax(0.0, Routil - Routil2);
        case 3:  return qMax(0.0, jaugeValeur);
        default: return 0.0;
        }
    }

    // ── Offsets Centroid (arrière-plan) ───────────────────────
    int     HNumber     = 0;
    int     DNumber     = 0;
    int     spindleSpeed  = 0;
    int     spindleDir    = 0;
    int     coolant       = 0;
    int     bin           = 0;

    // ── Validité ─────────────────────────────────────────────
    bool isEmpty() const { return T == 0 && description.isEmpty() && Routil <= 0; }

    // ── Calculs ───────────────────────────────────────────────
    double diametre()    const { return Routil * 2.0; }
    double rEffectif()   const { return Routil + DR; }

    // ── Sérialisation JSON ────────────────────────────────────
    QJsonObject toJson() const;
    static ToolData  fromJson(const QJsonObject &obj);
    static QString   toolTypeName(ToolType t);
    static QString   toolTypeIcon(ToolType t);   // chemin PNG icône type (:/tools/...)
    static QStringList toolTypeNames();
    static ToolType  toolTypeFromIndex(int i);
    static int       toolTypeToIndex(ToolType t);
};

// Forme réelle d'un outil depuis un STL (dessiné dans Fusion, etc.) :
// profil (h au-dessus de la pointe, rayon), axe = plus grande longueur du
// maillage, pointe = bout le plus fin. Vide + message si échec.
QVector<QPointF> profilOutilDepuisStl(const QString &chemin, QString *erreur = nullptr);

// ═══════════════════════════════════════════════════════════════
//  ToolDatabase
// ═══════════════════════════════════════════════════════════════
class CentroidBridgeWrapper;

class ToolDatabase
{
public:
    static ToolDatabase& instance();
    // 01/01/2027 : la table d'outils est rangée dans Documents\EazyNC\tools.json,
    // plus à côté du programme : une nouvelle version (nouveau dossier dézippé)
    // garde les outils. Au premier appel, reprend la table la plus complète
    // trouvée à côté du programme ou dans les dossiers des versions voisines.
    static QString fichierCommun();

    void init(CentroidBridgeWrapper *bridge, const QString &jsonPath);
    void load();
    void save();

    const QVector<ToolData>& tools() const { return m_tools; }
    ToolData*       toolByT(int T);
    const ToolData* toolByT(int T) const;
    // Renvoie l'outil T ; le crée (vide) s'il n'existe pas encore.
    ToolData*       ensureTool(int T);

    static constexpr int MAX_TOOLS = 200;      // limite de la table d'outils CNC12 (T1…T200)
    bool writeToolToCentroid(const ToolData &tool);
    bool cnc12Connecte() const;
    int  envoyerToutACnc12();                   // nom + diamètre de chaque outil -> CNC12, un seul Save
    void setBridge(CentroidBridgeWrapper *b) { m_bridge = b; }

    // Point de jauge -> CNC12 : variable #29100+T = décalage X+ du palpage
    // de longueur, lue par la macro M6 (mfunc6) — marche aussi pour un
    // « T.. M6 » tapé en MDI. L'API ne peut écrire que #1-#299 et
    // #402-#31999 ; #29xxx n'est pas gardé au redémarrage de CNC12, d'où le
    // renvoi à chaque connexion (load). N'écrit que si la valeur a changé.
    static constexpr int VAR_JAUGE = 29100;
    bool envoyerJauge(const ToolData &tool);
    int  envoyerJauges();                       // tous les outils de la table

    std::function<void()> onChanged;

private:
    ToolDatabase() = default;
    ToolDatabase(const ToolDatabase&) = delete;

    void loadFromCentroid();
    void loadFromJson();
    void mergeJson(const QJsonObject &root);
    void sortByT();

    CentroidBridgeWrapper *m_bridge   = nullptr;
    QString                m_jsonPath;
    QVector<ToolData>      m_tools;
    QHash<int, double>     m_jaugeEnvoyee;     // T -> valeur déjà dans CNC12
};
