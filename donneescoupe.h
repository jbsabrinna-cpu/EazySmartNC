#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Données de coupe (30/12/2026)
//
//  Matière de la pièce (groupes ISO 513 : P M K N S H, plus bois,
//  plastiques et composites) × matière de l'outil -> Vc et avance par
//  dent de départ, puis S et F avec le Ø et le nombre de dents.
//
//  Il n'existe pas de norme qui donne un tableau de vitesses : ISO 513
//  range les matières, NF E 66-520 (couple outil-matière) donne la
//  méthode. Les valeurs ci-dessous sont des valeurs de DÉPART prudentes,
//  corrigées selon l'opération (ébauche, finition, rainurage…). Les
//  valeurs du fabricant et celles de l'expérience vont dans « Mes valeurs »
//  (Documents/EazyNC/donnees_coupe.json) : matière pièce + matière outil +
//  opération + Ø. Rien dans l'outil : Vc et fz dépendent du couple.
// ═══════════════════════════════════════════════════════════════
#include <QString>
#include <QStringList>
#include <QVector>
#include <QDialog>
#include <QJsonObject>

struct ToolData;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QTableWidget;
class QCheckBox;
class QLineEdit;

namespace DonneesCoupe {

struct MatierePiece { QString code; QString nom; QString groupe; };   // groupe : P M K N S H, B (bois), O (plastiques / composites)
struct MatiereOutil { QString code; QString nom; };
// Opération de fraisage : la Vc et la fz changent avec elle (30/12/2026)
struct Operation { QString code; QString nom; double kVc, kFz; };
const QVector<Operation> &operations();
QString nomOperation(const QString &code);

const QVector<MatierePiece> &matieresPiece();
const QVector<MatiereOutil> &matieresOutil();
QString nomMatierePiece(const QString &code);
QString nomMatiereOutil(const QString &code);
QString groupePiece(const QString &code);
QString nomGroupe(const QString &groupe);      // « P — aciers » …

// Matière de la pièce du programme en cours (BLK FORM)
void    setMatierePieceCourante(const QString &code);
QString matierePieceCourante();
// Vitesse broche maxi / mini de la machine (lue dans CNC12), 0 = inconnue
void    setBrocheMaxi(double tmin, double tmax);
double  brocheMaxi();
double  brocheMini();

struct Proposition {
    bool   ok = false;           // couple connu
    double vc = 0, fz = 0;       // m/min, mm/dent (avance par dent programmée)
    QString source;              // « tableau de départ… », « mes valeurs »…
    QString remarque;            // ex. matière d'outil déconseillée
};
// Valeurs de départ pour ce couple outil-matière et cette opération
Proposition proposer(const QString &matPiece, const ToolData &outil, const QString &operation);
// fz corrigée de l'amincissement du copeau (angle d'attaque < 90°)
double fzCorrigee(double fz, const ToolData &outil);

struct Resultat { double s = 0, f = 0, fMax = 0; bool sLimitee = false; bool hors = false; QString note; };
Resultat calculer(double vc, double fz, const ToolData &outil);

// ── Mes valeurs (sauvegardées par l'utilisateur) ──────────────
struct ValeurUtilisateur {
    QString matPiece, matOutil, operation, nomOutil, note, date;
    int     typeOutil = 0;
    bool    plaquettes = false;
    double  diametre = 0, vc = 0, fz = 0;
    QJsonObject versJson() const;
    static ValeurUtilisateur depuisJson(const QJsonObject &o);
};
QString fichierValeurs();
QVector<ValeurUtilisateur> lireValeurs();
bool ecrireValeurs(const QVector<ValeurUtilisateur> &v);

} // namespace DonneesCoupe

// ═══════════════════════════════════════════════════════════════
//  Fenêtre « Données de coupe » ouverte depuis un bloc (softkey de S
//  ou de F) : propose Vc / fz, calcule S et F, retrouve et enregistre
//  les valeurs de l'utilisateur. « Appliquer » renvoie S (tr/min) et
//  F (mm/min).
// ═══════════════════════════════════════════════════════════════
class DonneesCoupeDialog : public QDialog
{
    Q_OBJECT
public:
    DonneesCoupeDialog(int numeroOutil, const QString &operation, QWidget *parent = nullptr);
    double s() const { return m_s; }
    double f() const { return m_f; }
    // 30/12/2026 (Jb) : le bloc reçoit Vc et fz (ou fu), pas S et F
    double vc() const;
    double avance() const;                 // fz (mm/dent) ou fu (mm/tour), selon modeAvance()
    int    modeAvance() const;             // 2 = Fz, 1 = Fu (modes de l'avance du bloc)

private:
    void proposer();
    void recalculer();
    void remplirMesValeurs();
    void utiliserValeur(int ligne);

    int             m_T = 0;
    QComboBox      *m_cbPiece = nullptr;
    QComboBox      *m_cbOutil = nullptr;   // matière de l'outil si absente du tableau
    QComboBox      *m_cbOperation = nullptr;
    QLabel         *m_lblOutil = nullptr;
    QDoubleSpinBox *m_vc = nullptr, *m_fz = nullptr;   // m_fz : fz ou fu selon m_cbModeAv
    QComboBox      *m_cbModeAv = nullptr;                // 0 = fz (mm/dent), 1 = fu (mm/tour)
    double fzEff() const;                                // avance par dent, quel que soit le mode
    void   setFzAff(double fz);                          // affiche fz dans le mode choisi
    int    nbDents() const;
    QLabel         *m_lblSource = nullptr, *m_lblResultat = nullptr;
    QTableWidget   *m_table = nullptr;
    QCheckBox      *m_filtrePiece = nullptr, *m_filtreOutil = nullptr, *m_filtreOp = nullptr, *m_filtreDiam = nullptr;
    QLineEdit      *m_note = nullptr;
    QVector<DonneesCoupe::ValeurUtilisateur> m_valeurs;
    QVector<int>    m_lignes;               // ligne du tableau -> index dans m_valeurs
    double          m_s = 0, m_f = 0;
};
