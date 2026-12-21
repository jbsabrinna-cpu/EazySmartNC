#pragma once
// ═════════════════════════════════════════════════════════════
//  ZoneImd — « IMD caché » de la page Mode manuel (façon TNC)
//   • Accueil : valeurs actives M / S / F, dernières commandes et mesures
//   • Saisie  : softkey M, S ou F -> on tape la valeur, Entrée
//   • Origine : clic sur X / Y / Z du DRO
//       - Valeur   : la position actuelle devient la valeur tapée
//       - Tangence : face + / − rayon de l'outil en broche (Z : + cale)
//       - Centrage : 2 points (X ou Y) ou 4 points (X et Y), cavité / îlot,
//                    milieu = valeur tapée, largeur mesurée affichée
// ═════════════════════════════════════════════════════════════
#include <QFrame>
#include <functional>
#include <QHash>
#include <QMap>
#include <QTransform>
#include <QPointF>

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTextEdit;
class QButtonGroup;
class QSpinBox;
class QToolButton;

// Dessin du prisme (extérieur) ou de la poche (intérieur) avec un bouton
// au bout de chaque flèche de palpage : X+, X−, Y+, Y−, Z−
class PrismeWidget : public QWidget
{
    Q_OBJECT
public:
    enum Etat { Normal, Attendu, Fait, Choisi, Inactif };
    explicit PrismeWidget(QWidget *parent = nullptr);
    void setInterieur(bool on) { m_interieur = on; update(); }
    void setEtat(const QString &dir, Etat e) { m_etat[dir] = e; update(); }
    void toutEtat(Etat e);
    QSize sizeHint() const override { return QSize(380, 270); }
signals:
    void clic(const QString &dir);
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
private:
    bool m_interieur = false;
    QHash<QString, Etat> m_etat;
    QHash<QString, QRectF> m_boutons;          // en coordonnées du dessin (420 × 300)
    QTransform transfo() const;
};

// Palpage rotation : pièce vue de dessus, de travers, avec les 2 points
// sur le côté palpé (façon TNC « Palpage ROT »)
class RotationWidget : public QWidget
{
    Q_OBJECT
public:
    explicit RotationWidget(QWidget *parent = nullptr) : QWidget(parent) { setMinimumSize(300, 220); }
    void setEtat(const QString &dir, int nbPris, double angleDeg, bool angleMesure)
    { m_dir = dir; m_nb = nbPris; m_angle = angleDeg; m_mesure = angleMesure; update(); }
    // Coin : points 3 et 4 sur le 2e côté (dirCoin vide = pas encore choisi)
    // pentes = « Coin sans ROT » : deux côtés quelconques (dessin en V)
    void setCoin(bool actif, const QString &dirCoin, int nbCoin, bool pentes)
    { m_coin = actif; m_dirCoin = dirCoin; m_nbCoin = nbCoin; m_pentes = pentes; update(); }
    QSize sizeHint() const override { return QSize(380, 270); }
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QString m_dir = "Y+";
    int     m_nb = 0;
    double  m_angle = 0.0;
    bool    m_mesure = false;
    bool    m_coin = false;
    QString m_dirCoin;
    int     m_nbCoin = 0;
    bool    m_pentes = false;
    void    dessinPentes(QPainter &p);
};

class ZoneImd : public QFrame
{
    Q_OBJECT
public:
    QWidget *zoneHistorique() const;   // zone sombre sous « Commande manuelle » (avertissements)
    explicit ZoneImd(QWidget *parent = nullptr);

    // Fournis par MainWindow
    std::function<double(int)> posPiece;       // position pièce actuelle de l'axe (0 = X)
    std::function<double()>    diametreOutil;  // diamètre de l'outil en broche (0 si inconnu)
    std::function<QString()>   nomOutil;       // « T1 · fraise D16 »
    // Palpage rotation (ROT) : position machine, origines CNC12
    std::function<double(int)>      posMachine;          // position machine de l'axe
    std::function<int()>            wcsActif;            // origine CNC12 active 1..18, 0 si inconnue
    std::function<int(int, double)> ecrireRotation;      // n° d'origine, angle -> 0 = OK
    // n° d'origine, angle, X, Y (coordonnées machine du coin) -> 0 = OK
    std::function<int(int, double, double, double)> ecrireRotationCoin;
    // n° d'origine, X, Y (coordonnées machine du coin) sans toucher la rotation -> 0 = OK
    std::function<int(int, double, double)> ecrireCoin;
    std::function<QString(int)>     libelleOrigine;      // « G55 · Bride plaque »
    std::function<bool(int)>        origineVerrouillee;

    void saisir(QChar lettre);                 // (ancien M/S/F) -> softkey Broche
    void saisirBroche();                       // softkey « Broche » : S ? puis M3 / M4 / M5
    bool eventFilter(QObject *obj, QEvent *ev) override;
    void origine(int axe);                     // clic sur X / Y / Z du DRO : valeur directe
    void palpage();                            // softkey « Palpage manuel » : tangence / centrage
    void accueil();
    void setValeursActives(const QString &m, const QString &s, const QString &f);
    void ajouterHistorique(const QString &ligne);
    // Softkeys du palpage (façon TNC) : à mettre dans la pile des softkeys
    QWidget *barreSoftkeys() const;

signals:
    void commande(const QString &cmd);                                // ex. « S1000 »
    // wcs : 0 = origine active (G92), 1..18 = écrire dans cette origine du tableau
    void definirOrigine(int axe, double positionActuelle, const QString &resume, int wcs);
    void origineActive(int axe);          // axe dont l'origine est en cours de saisie (-1 = aucun)
    void barrePalpage(bool visible);      // softkeys du palpage à afficher / à cacher

private:
    enum ModeOrigine { Valeur = 0, Tangence = 1, Centrage = 2 };
    QStackedWidget *m_pile = nullptr;

    // Accueil
    QLabel *m_lblM = nullptr, *m_lblS = nullptr, *m_lblF = nullptr;
    QTextEdit *m_hist = nullptr;

    // Saisie M/S/F
    QChar m_lettre;
    QLabel *m_lblLettre = nullptr, *m_lblUnite = nullptr;
    QLineEdit *m_editSaisie = nullptr;
    // Commande broche guidée (comme le MDI) : étape 0 = S ?, 1 = sens
    int     m_etapeBroche = 0;
    QString m_sBroche;
    QLabel *m_lblAideSaisie = nullptr, *m_lblApercuBroche = nullptr;
    void etapeBroche(int etape);
    void validerBroche(int m);                 // 3 / 4 / 5, 0 = S seul
    void majApercuBroche();

    // Origine
    int m_axe = 0;
    int m_mode = Valeur;
    QLabel *m_lblTitre = nullptr, *m_lblFace = nullptr, *m_lblResultat = nullptr, *m_lblOutil = nullptr;
    QLineEdit *m_editValeur = nullptr, *m_editRayon = nullptr, *m_editCale = nullptr;
    QWidget *m_ligneCote = nullptr, *m_ligneRayon = nullptr, *m_ligneCale = nullptr, *m_blocCentrage = nullptr;
    QButtonGroup *m_grpMode = nullptr, *m_grpCote = nullptr, *m_grpForme = nullptr, *m_grpAxes = nullptr;
    QButtonGroup *m_grpAxeTg = nullptr;        // axe palpé en tangence (X, Y, Z)
    QWidget *m_ligneMode = nullptr, *m_ligneAxeTg = nullptr;
    bool m_palpage = false;

    // ── Palpage manuel guidé ────────────────────────────────
    enum Tache { TFace, TMilieuX, TMilieuY, TCentreXY, TRot, TCoinSansRot };
    int  m_tache = TFace;
    bool m_interieur = false;
    QString m_dirFace;                         // flèche choisie en mode Face
    QMap<QString, double> m_pris;              // flèche -> position pièce au clic
    QStackedWidget *m_pilePalp = nullptr;
    PrismeWidget *m_prisme = nullptr;
    QPushButton *m_btnExt = nullptr, *m_btnInt = nullptr, *m_btnValiderP = nullptr;
    QLabel *m_lblConsigne = nullptr, *m_lblPris = nullptr, *m_lblValP = nullptr, *m_lblOutilP = nullptr,
           *m_lblResultatP = nullptr, *m_lblCaleP = nullptr;
    QLineEdit *m_editValP = nullptr, *m_editRayonP = nullptr, *m_editCaleP = nullptr;
    // Origine cible (« Écrire dans origine n° ») : palpage et page Origine
    QSpinBox *m_spinNoP = nullptr, *m_spinNoO = nullptr;
    QLabel   *m_lblNoP = nullptr, *m_lblNoO = nullptr;
    int  m_cible = 0;                          // 0 = active, sinon n° d'origine (pendant l'écriture)
    void emettreOrigine(int axe, double pos, const QString &resume);
    QWidget *ligneNumero(QWidget *parent, QSpinBox *&spin, QLabel *&lbl);
    void majNumero(QSpinBox *spin, QLabel *lbl);
    int  noActif() const;
    void ecrirePalpage(int cible);
    void ecrireOrigineDro(int cible);
    void sensPalpage(const QString &dir);     // softkey X+ … Z+ (Face / Milieu / Centre)
    void memoriserPalpage();                  // softkey « Mémoriser » (Milieu / Centre)
    void construirePalpage();
    void majPalpage();
    void clicFleche(const QString &dir);
    QStringList flechesAttendues() const;
    void validerPalpage();
    // ── Palpage rotation (ROT) + coin ──
    QString m_dirRot = "Y+";
    QList<QPointF> m_ptsRot;                   // positions machine X/Y des 2 points
    bool    m_coinRot = false;                 // softkey « Coin » : point 3 + origine X/Y
    QString m_dirCoin;                         // sens du point 3 (perpendiculaire)
    QList<QPointF> m_ptsCoin;                  // positions machine des points 3 et 4 (2e côté)
    bool    m_sansRot = false;                 // « Coin sans ROT » : 2 côtés quelconques, X/Y seulement
    QLabel *m_lblRotTitre = nullptr;
    double  angleCotes(bool *ok) const;        // angle entre les 2 côtés au coin (degrés)
    RotationWidget *m_rotDessin = nullptr;
    QLabel *m_lblRotConsigne = nullptr, *m_lblRotPts = nullptr, *m_lblRotAngle = nullptr, *m_lblRotOrig = nullptr,
           *m_lblRotMsg = nullptr, *m_lblRotCoin = nullptr, *m_lblRotOutil = nullptr;
    QLineEdit *m_editRayonRot = nullptr;
    QWidget *m_ligneRayonRot = nullptr;
    QSpinBox *m_spinRotNo = nullptr;
    QWidget *construireRotation(QWidget *parent);
    void majRotation();
    double angleRot(bool *ok) const;
    QPointF coinRot(bool *ok) const;           // coin en coordonnées machine
    void ecrireRot(double angle, bool avecCoin, int no);
    void ecrireRotCible(int no);
    void choisirTache(int tache, bool coin);
    void sensRot(const QString &dir);
    void memoriserRot();
    // ── Softkeys du palpage ──
    QStackedWidget *m_skPalp = nullptr;        // 0 : fonctions  1 : ROT  2 : Face/Milieu/Centre  3 : Origine  4 : Broche
    QHash<QString, QToolButton*> m_skDir;      // X+ X- Y+ Y- (barre ROT)
    QHash<QString, QToolButton*> m_skDirP;     // X+ X- Y+ Y- Z- Z+ (barre Face / Milieu / Centre)
    QToolButton *m_skMemo = nullptr, *m_skMemoP = nullptr;
    QToolButton *m_skEcrAct[3] = { nullptr, nullptr, nullptr };   // ROT, palpage, origine
    QToolButton *m_skEcrNo[3]  = { nullptr, nullptr, nullptr };
    QToolButton *m_skBroche[6] = {};                               // M3 M4 M5 ◄ ► Ignorer
    void construireSoftkeys();
    void majSoftkeys();
    QPushButton *m_btnPoint = nullptr, *m_btnValider = nullptr;
    QPushButton *m_btnCoteMoins = nullptr, *m_btnCotePlus = nullptr;
    QPushButton *m_btnInc = nullptr;   // Origine : décaler en incrémental (I)
    QLabel *m_lblPoints = nullptr;
    QList<double> m_points;                    // positions pièce prises (X1, X2, Y1, Y2)

    void construireAccueil();
    void construireSaisie();
    void construireOrigine();
    void majOrigine();
    int  pointsAttendus() const;
    QString libellePointSuivant() const;
    void valider();
    static double lire(QLineEdit *e, bool *ok = nullptr);
};
