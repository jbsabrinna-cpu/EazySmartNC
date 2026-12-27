#pragma once
#include <QRectF>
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
#include <QRect>

struct PlacementElt
{
    QString id;                     // « position », « vcp:cycle_start »…
    int x = 0, y = 0, w = 1, h = 1; // en cases
    QString options;                // « cle=valeur;… » : mode d'un DRO, texte d'une étiquette, police…
    // Couleurs choisies (vides = celles d'origine) ; [0] mode clair, [1] mode sombre
    QString cadre[2], fond[2], texte[2];
};

struct DefElement
{
    QString id;
    QString nom;                    // nom affiché dans la palette
    int minW = 2, minH = 2;         // taille mini en cases
    bool obligatoire = false;       // ne peut pas être retiré de la page
    bool multiple = false;          // plusieurs exemplaires (id « base:n ») : étiquette, cadre
    bool fond = false;              // se pose derrière les autres (cadre)
    bool superpose = false;         // peut chevaucher d'autres éléments sans alerte
    QString optionsDefaut;
    QString pages;                  // pages où on peut le poser (« execution,manuel ») ; vide = toutes
};

namespace Disposition
{
constexpr int COLS = 96;            // grille fine : ~20 × 14 px par case sur un écran 1920 × 1080
constexpr int ROWS = 64;
constexpr int VERSION = 2;          // disposition.json d'une autre version : ignoré (disposition d'origine)

// Pages réglables : « execution », « manuel », « mdi »
const QVector<DefElement> &elements(const QString &page);   // palette de la page
const DefElement *definition(const QString &id);   // tous les éléments et boutons VCP
QVector<PlacementElt> defaut(const QString &page);  // disposition d'origine
QString nomPage(const QString &page);               // « Exécution », « Mode manuel »…
// Équivalent Centroid d'un élément obligatoire (Feed Hold pour l'arrêt avance…) :
// s'il est posé, l'élément obligatoire n'est plus exigé
QString equivalentVcp(const QString &id);
bool obligatoireRempli(const QVector<PlacementElt> &p, const DefElement &d, const QString &page = QString());
// Pupitre : celui du VCP de CNC12 (peau active lue dans C:\cncm) ou le nôtre,
// posé à la place de l'autre sur la page. Rend false + raison si impossible.
// question à poser avant l'import (ce qui sera retiré)
QString questionVcpCnc12(const QString &page, const QVector<PlacementElt> &p);
bool pupitreVcpCnc12(const QString &page, QVector<PlacementElt> &p, QString *raison = nullptr);
bool pupitreEazy(const QString &page, QVector<PlacementElt> &p, QString *raison = nullptr);
// Mon VCP (26/12/2026) : page « monvcp » réglée dans l'atelier de Configuration,
// puis injectée (copie indépendante) à la place du pupitre d'une page
QVector<PlacementElt> vcpCnc12Complet(const QRect &zone, QString *raison = nullptr, int *nbBoutons = nullptr);
int ajouterBloc(QVector<PlacementElt> &p, const QVector<PlacementElt> &bloc, const QString &page = QString());
QString questionMonVcp(const QString &page, const QVector<PlacementElt> &p);
bool injecterMonVcp(const QString &page, QVector<PlacementElt> &p, QString *raison = nullptr,
                    const QString &cle = QStringLiteral("monvcp"));
inline const QVector<DefElement> &elementsExecution() { return elements("execution"); }
inline QVector<PlacementElt> defautExecution() { return defaut("execution"); }

QString fichier();                                  // disposition.json de la machine active
QVector<PlacementElt> charger(const QString &page, bool *verrou = nullptr);
bool enregistrer(const QString &page, const QVector<PlacementElt> &p, bool verrou);
void effacer(const QString &page);                  // retour à la disposition d'origine

bool estVcp(const QString &id);
// 27/12/2026 : VCP propre à une page (« monvcp@manuel »…), copie du VCP commun
inline bool estPageVcp(const QString &page) { return page == QLatin1String("monvcp") || page.startsWith(QLatin1String("monvcp@")); }
bool existe(const QString &page);                    // enregistrée dans disposition.json
QString cleVcp(const QString &page);                 // « monvcp@page » si la page a son VCP, sinon « monvcp »
void supprimer(const QString &page);                 // retire une disposition du fichier
QRectF boiteVcp(const QString &cle);                 // boîte occupée par les éléments du VCP (cases)
// 27/12/2026 : bibliothèque de VCP (atelier, vignettes à gauche). Clés « monvcp »
// (Mon VCP) et « monvcp@… » ; sur une page, le bloc « monvcp » montre Mon VCP et
// « monvcp:<clé> » un VCP de la bibliothèque (plusieurs par page possibles)
QStringList bibliothequeVcp();                       // « monvcp » d'abord, puis les autres (par nom)
QString nomVcpBiblio(const QString &cle);            // nom affiché sous la vignette
void renommerVcp(const QString &cle, const QString &nom);
QString nouvelleCleVcp();                            // « monvcp@v1 », « monvcp@v2 »… libre
// VCP d'origine de CNC12 (peau active), en lecture seule : toujours à jour de CNC12
inline bool estVcpOrigine(const QString &cle) { return cle == QLatin1String("monvcp@cnc12"); }
inline bool estBlocVcp(const QString &id) { return id == QLatin1String("monvcp") || id.startsWith(QLatin1String("monvcp:")); }
inline QString cleBloc(const QString &id) { return id.startsWith(QLatin1String("monvcp:")) ? id.mid(7) : QStringLiteral("monvcp"); }
inline QString idBloc(const QString &cle) { return cle == QLatin1String("monvcp") ? cle : QStringLiteral("monvcp:") + cle; }
QStringList pagesAvecVcp(const QString &cle);        // pages (execution, manuel, mdi) où ce VCP est posé
QString base(const QString &id);                    // « etiquette:3 » -> « etiquette »
QString nouvelId(const QString &base, const QVector<PlacementElt> &p);   // prochain « base:n » libre
QString nomVcp(const QString &id);                  // « vcp:park » -> « park »
}

// ── Page qui accueille une disposition (Exécution, Manuel, MDI) ──
class GrilleElements;
class HoteDisposition
{
public:
    virtual ~HoteDisposition() = default;
    virtual QWidget *hoteWidget() = 0;
    virtual GrilleElements *grille() const = 0;
    virtual void appliquerDisposition(const QVector<PlacementElt> &p) = 0;
    virtual QString nomPageDisposition() const = 0;
    // taille (cases) d'un élément ajouté depuis la liste ; rien = taille habituelle
    virtual bool tailleAjout(const QString &id, int &w, int &h) { Q_UNUSED(id); Q_UNUSED(w); Q_UNUSED(h); return false; }
};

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
    QRect rectCase(const PlacementElt &e) const;    // rectangle à l'écran d'un élément
    QPoint caseSous(const QPoint &p) const;         // case de la grille sous un point
    QSizeF tailleCase() const;
signals:
    void placementsAppliques();
protected:
    void resizeEvent(QResizeEvent *e) override;
private:
    void placer();
    QHash<QString, QWidget *> m_w;
    QHash<QString, QString> m_styleOrigine;
    QVector<PlacementElt> m_p;
    QString m_seul;
    int m_marge = 6, m_esp = 3;
};
