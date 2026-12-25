#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Disposition des pages (éditeur dans Configuration)
//
//  Une page = une grille de COLS × ROWS cases. Chaque élément posé
//  occupe un rectangle de cases (x, y, w, h). Deux sortes d'éléments :
//    - les cadres d'EazySmartNC (position, outil, pupitre…), déclarés
//      dans elementsExecution() : AJOUTER UN ÉLÉMENT = une ligne ici
//      + son widget dans la page ;
//    - les boutons VCP de Centroid (id « vcp:<nom> »), lus dans
//      C:\cncm\resources\vcp\Buttons du PC (voir cataloguevcp.h).
//
//  Enregistré par machine : machines/<machine>/disposition.json.
//  Pas de fichier = disposition d'origine (celle de Jb).
// ═══════════════════════════════════════════════════════════════
#include <QWidget>
#include <QString>
#include <QVector>
#include <QHash>
#include <QColor>

struct PlacementElt
{
    QString id;                     // « position », « vcp:cycle_start »…
    int x = 0, y = 0, w = 1, h = 1; // en cases
    // Couleurs choisies (vides = celles d'origine) ; [0] mode clair, [1] mode sombre
    QString cadre[2], fond[2], texte[2];
};

struct DefElement
{
    QString id;
    QString nom;                    // nom affiché dans la palette
    int minW = 2, minH = 2;         // taille mini en cases
    bool obligatoire = false;       // ne peut pas être retiré de la page
};

namespace Disposition
{
constexpr int COLS = 48;
constexpr int ROWS = 32;

const QVector<DefElement> &elementsExecution();
const DefElement *definition(const QString &id);   // cadres et boutons VCP
QVector<PlacementElt> defautExecution();

QString fichier();                                  // disposition.json de la machine active
QVector<PlacementElt> charger(const QString &page, bool *verrou = nullptr);
bool enregistrer(const QString &page, const QVector<PlacementElt> &p, bool verrou);
void effacer(const QString &page);                  // retour à la disposition d'origine

bool estVcp(const QString &id);
QString nomVcp(const QString &id);                  // « vcp:park » -> « park »
}

// ── Conteneur qui place les éléments sur la grille ─────────────
class GrilleElements : public QWidget
{
    Q_OBJECT
public:
    explicit GrilleElements(QWidget *parent = nullptr);
    void ajouter(const QString &id, QWidget *w);    // la grille en devient le parent
    QWidget *element(const QString &id) const { return m_w.value(id); }
    void retirer(const QString &id) { m_w.remove(id); m_styleOrigine.remove(id); }
    void appliquer(const QVector<PlacementElt> &p); // éléments absents de p : cachés
    const QVector<PlacementElt> &placements() const { return m_p; }
    void setSeul(const QString &id);                // vide = normal ; sinon ce seul élément en plein
    QString seul() const { return m_seul; }
    QStringList ids() const { return m_w.keys(); }
protected:
    void resizeEvent(QResizeEvent *e) override;
private:
    void placer();
    QHash<QString, QWidget *> m_w;
    QHash<QString, QString> m_styleOrigine;
    QVector<PlacementElt> m_p;
    QString m_seul;
    int m_marge = 8, m_esp = 8;
};
