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

class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTextEdit;
class QButtonGroup;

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

class ZoneImd : public QFrame
{
    Q_OBJECT
public:
    explicit ZoneImd(QWidget *parent = nullptr);

    // Fournis par MainWindow
    std::function<double(int)> posPiece;       // position pièce actuelle de l'axe (0 = X)
    std::function<double()>    diametreOutil;  // diamètre de l'outil en broche (0 si inconnu)
    std::function<QString()>   nomOutil;       // « T1 · fraise D16 »

    void saisir(QChar lettre);                 // M, S ou F
    void origine(int axe);                     // clic sur X / Y / Z du DRO : valeur directe
    void palpage();                            // softkey « Palpage manuel » : tangence / centrage
    void accueil();
    void setValeursActives(const QString &m, const QString &s, const QString &f);
    void ajouterHistorique(const QString &ligne);

signals:
    void commande(const QString &cmd);                                // ex. « S1000 »
    void definirOrigine(int axe, double positionActuelle, const QString &resume);
    void origineActive(int axe);          // axe dont l'origine est en cours de saisie (-1 = aucun)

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
    enum Tache { TFace, TMilieuX, TMilieuY, TCentreXY };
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
    void construirePalpage();
    void majPalpage();
    void clicFleche(const QString &dir);
    QStringList flechesAttendues() const;
    void validerPalpage();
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
