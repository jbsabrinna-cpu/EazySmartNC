#pragma once
// ═══════════════════════════════════════════════════════════════
//  Gestion des points d'origine (façon tableau Preset du TNC 640)
//
//  Les 18 origines pièce de CNC12 (G54…G59, puis E7…E18).
//  X, Y, Z et la rotation SPC sont lus et écrits DANS CNC12 (une seule
//  vérité) ; le nom (Doc), le commentaire et le verrouillage sont propres
//  à EazyNC (fichier origines.json à côté de l'exe), avec la dernière
//  valeur lue pour afficher le tableau quand CNC12 n'est pas connecté.
// ═══════════════════════════════════════════════════════════════
#include <QDialog>
#include <QString>
#include <QDateTime>

class CentroidBridgeWrapper;
class QTableWidget;
class QLabel;
class QPushButton;

struct OrigineEazy {
    int     no = 0;                 // 1..18
    double  v[3] = {0, 0, 0};       // position machine du zéro pièce
    double  spc = 0.0;              // rotation de base (degrés)
    bool    lu = false;             // valeurs lues dans CNC12 (sinon : dernier relevé)
    QString doc;                    // nom affiché (16 caractères max, comme le TNC)
    bool    locked = false;
    // 3D ROT « Exécution : Inactif » : angle mis de côté (CNC12 a 0)
    bool    rotInactive = false;
    double  spcSuspendu = 0.0;
};

class OriginesStore
{
public:
    static OriginesStore &instance();
    static QString code(int no);                  // "G54" … "G59", "E7" … "E18"
    void   load();
    void   save() const;
    // Relit les 18 origines dans CNC12. Renvoie false si CNC12 absent.
    bool   relire(CentroidBridgeWrapper *bridge);
    bool   relireUne(CentroidBridgeWrapper *bridge, int no);   // une seule origine (rapide)
    OrigineEazy       &at(int no)       { return m_o[qBound(1, no, 18) - 1]; }
    const OrigineEazy &at(int no) const { return m_o[qBound(1, no, 18) - 1]; }
    QDateTime dernierReleve() const { return m_releve; }
    // Texte court pour l'écran Manuel : "G55 · Bride plaque"
    QString libelle(int no) const;
private:
    OriginesStore();
    QString chemin() const;
    OrigineEazy m_o[18];
    QDateTime   m_releve;
};

class OriginesDialog : public QDialog
{
    Q_OBJECT
public:
    // choixSeul : depuis la Programmation, on choisit une origine sans rien modifier
    OriginesDialog(CentroidBridgeWrapper *bridge, bool choixSeul = false, QWidget *parent = nullptr);
    int origineChoisie() const { return m_choisie; }

private:
    void construire();
    void remplir();
    int  ligne() const;                    // n° d'origine sélectionnée (1..18), 0 sinon
    void info(const QString &t, bool erreur = false);
    bool verifierModifiable(int no);
    bool cnc12Pret();
    void activer();
    void memoriser(int axes);              // bits 1 = X, 2 = Y, 4 = Z
    void corriger();
    void editerChamp(int no, int col);
    void copierVers();
    void basculerLock();
    QString texteErreur(int rc) const;
    void poserLargeurs();
protected:
    bool eventFilter(QObject *o, QEvent *e) override;
private:

    CentroidBridgeWrapper *m_bridge = nullptr;
    bool          m_choixSeul = false;
    int           m_choisie = 0;
    QTableWidget *m_table = nullptr;
    QLabel       *m_lblEtat = nullptr;
    QLabel       *m_lblInfo = nullptr;
    QPushButton  *m_btnMemo = nullptr;
};

// ═══════════════════════════════════════════════════════════════
//  3D ROT (façon TNC « Inclin. plan d'usinage », version 3 axes) :
//  rotation de base de l'origine active, Actif / Inactif.
// ═══════════════════════════════════════════════════════════════
class Rot3DDialog : public QDialog
{
    Q_OBJECT
public:
    Rot3DDialog(CentroidBridgeWrapper *bridge, QWidget *parent = nullptr);
    // Réglage « Mode Manuel : Actif » (jog qui suit l'angle), gardé par EazyNC
    static bool manuelActif();
    static void setManuelActif(bool on);
private:
    CentroidBridgeWrapper *m_bridge;
};
