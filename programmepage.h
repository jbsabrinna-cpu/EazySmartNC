#pragma once
#pragma execution_character_set("utf-8")

#include <QWidget>
#include <QPushButton>
#include <QSet>
#include <QListWidget>
#include <QSplitter>
#include <QStackedWidget>
#include <QVector>
#include <QJsonArray>
#include <QJsonObject>
#include <QDoubleSpinBox>
#include <QKeyEvent>
#include <QLabel>
#include <QFrame>
#include <QPixmap>
#include <QTimer>
#include <QIcon>
#include <QHash>

#include "uniteditor.h"
#include "cadviewwidget.h"
#include "contoureditor.h"
#include "gcodeengine.h"

// ═══════════════════════════════════════════════════════════════
//  BlkFormWidget — 2 onglets : Dimensions + Paramètres généraux
// ═══════════════════════════════════════════════════════════════
class QTabWidget;
class QComboBox;
class QCheckBox;
class QRadioButton;
class QButtonGroup;
class QFrame;

class BlkModele3DWidget;

class BlkFormWidget : public QWidget
{
    Q_OBJECT
public:
    explicit BlkFormWidget(QWidget *parent = nullptr);

    // ── Onglet 1 : Dimensions ─────────────────────────────────
    double xMinus() const; double xPlus()  const;
    double yMinus() const; double yPlus()  const;
    double zMinus() const; double zPlus()  const;
    void   setValues(double xm, double xp,
                     double ym, double yp,
                     double zm, double zp);

    // ── Onglet 2 : Paramètres généraux (hérités par les blocs) ─
    bool   origineDefinie() const;  // true = écrire G54-G59 dans le G-code
    int    origine()       const;   // 0=G54 … 5=G59
    double zSautBride()    const;
    bool   zSautBrideInc() const;              // I : au-dessus du Z départ
    void   setZSautBrideInc(bool inc);
    bool   zSautBrideMachine() const;          // M : Z max machine (G53 Z0)
    void   setZSautBrideMachine(bool m);
    bool   incPlus(int axe) const;             // I : valeur max = dimension (depuis le min)
    void   setIncPlus(int axe, bool inc);
    double zLiaison()      const;
    double zApproche()     const;
    double martyr()        const;   // mm sous le dessous du brut (usinages traversants)
    void   setMartyr(double v);
    // 01/01/2027 : "programme" = profondeurs telles que tapées ; "limite" =
    // ramenées au dessous du brut + martyr() ; martyr visible en simulation
    QString martyrMode()   const;
    void    setMartyrMode(const QString &m);
    bool    martyrVoir()   const;
    void    setMartyrVoir(bool v);
    double  martyrEp()     const;   // épaisseur du martyr (simulation)
    void    setMartyrEp(double v);
    // Place du martyr sur la table (repère machine) : coin avant gauche +
    // longueur (X) + largeur (Y), ou toute la course de la machine
    bool    martyrCourses() const;
    void    setMartyrCourses(bool v);
    double  martyrPos(int k) const;          // 0 = X, 1 = Y, 2 = longueur, 3 = largeur
    void    setMartyrPos(int k, double v);
    double avanceLiaison() const;   // 0 = G0 (rapide)
    bool   m25RetourOrigine() const; // true=M25 (origine machine) false=parking (saut de bride seul)
    void   setParamsGlobaux(bool origineDefinie, int origine,
                            double zSautBride, double zLiaison,
                            double zApproche,  double avanceLiaison,
                            bool   m25RetourOrigine = true);

    // ── Onglet 3 : Modèle 3D (STEP) + origine figée ───────────
    QJsonObject modele3D() const;
    void        setModele3D(const QJsonObject &d);

    // Matière de la pièce (30/12/2026) : code DonneesCoupe, sert aux données de coupe
    QString matierePiece() const;
    void    setMatierePiece(const QString &code);

    // Flèches gauche / droite au bord d'un champ : onglet précédent / suivant
    Q_INVOKABLE bool navGauche();
    Q_INVOKABLE bool navDroite();

signals:
    void dataChanged();
    void axisFieldFocused(int axisFace);  // 0=none 1=Xmin 2=Xmax 3=Ymin 4=Ymax 5=Zmin 6=Zmax

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void setupUi();
    void updatePlusPrefix(QDoubleSpinBox *sb);
    QWidget* buildDimensionsTab();
    QWidget* buildParamsTab();

    QTabWidget     *m_tabs      = nullptr;
    BlkModele3DWidget *m_modele = nullptr;
    // Dimensions
    QDoubleSpinBox *m_xMinus=nullptr, *m_xPlus=nullptr;
    QDoubleSpinBox *m_yMinus=nullptr, *m_yPlus=nullptr;
    QDoubleSpinBox *m_zMinus=nullptr, *m_zPlus=nullptr;
    // (m_chkDefineOrigin est déclaré plus bas avec les params généraux)
    // Paramètres généraux
    QCheckBox      *m_chkDefineOrigin = nullptr; // active G54-G59 dans G-code
    QComboBox      *m_cbOrigine      = nullptr;  // G54-G59
    QDoubleSpinBox *m_spZSautBride   = nullptr;
    QPushButton    *m_iSautBride     = nullptr;
    QPushButton    *m_mSautBride     = nullptr;   // M : Z max machine
    QPushButton    *m_incPlus[3]     = {nullptr, nullptr, nullptr};
    QDoubleSpinBox* spPlus(int axe) const;
    QDoubleSpinBox* spMinus(int axe) const;
    QDoubleSpinBox *m_spZLiaison     = nullptr;
    QDoubleSpinBox *m_spZApproche    = nullptr;
    QDoubleSpinBox *m_spMartyr       = nullptr;   // plateau martyr : descente sous le brut
    QCheckBox      *m_cbProfLimite   = nullptr;   // limiter les profondeurs : dessous du brut + m_spMartyr
    QCheckBox      *m_cbMartyrVoir   = nullptr;   // martyr dessiné dans la simulation
    QDoubleSpinBox *m_spMartyrEp     = nullptr;   // épaisseur du martyr
    QCheckBox      *m_cbMartyrCourses = nullptr;  // martyr = courses de la machine
    QDoubleSpinBox *m_spMartyrPos[4] = {nullptr, nullptr, nullptr, nullptr};   // X, Y, L, l
    QLabel         *m_lblVerrouBrut  = nullptr;   // « brut figé par le modèle 3D »
    QComboBox      *m_cbMatiere      = nullptr;   // matière de la pièce (30/12/2026)
    QDoubleSpinBox *m_spAvanceLiaison= nullptr;
    QRadioButton   *m_rbM25Origine   = nullptr;  // M25 - retour origine machine
    QRadioButton   *m_rbM25Parking   = nullptr;  // pas de M25 - saut de bride seul
};

// ─── Type de bloc ────────────────────────────────────────────
enum class BlockType {
    // En-tête
    BlkForm,
    // Poches
    PocheRect,      // Poche rectangulaire
    PocheCirc,      // Poche circulaire
    FraisageTrou,   // Fraisage de trou (alésage hélicoïdal G41)
    // Perçage
    Percage,        // Perçage simple G81
    PercageDebourr, // Perçage débourrant G83
    Pointage,       // Pointage G82
    Taraudage,      // Taraudage G84
    Alesage,        // Alésage G85
    // Fraisage
    Contour,        // Contour / profil
    PocheContour,   // Poche de contour avec ilots
    Surfacage,      // Surfaçage
    Rainure,        // Rainure rectangulaire
    RainureCirc,    // Rainure circulaire
    // Tenons
    TenonRect,      // Tenon rectangulaire
    TenonCirc,      // Tenon circulaire
    // 3D
    Usinage3D,      // Usinage d'un modèle STEP (ébauche par couches + finition)
    // Utilitaires (rétrocompat)
    Poche,          // ancien alias → PocheRect
    Trou,           // ancien alias → Percage
    InsertNc,       // programme .nc externe inséré tel quel (Fusion, autre FAO…)
    Titre,          // titre de chapitre entre les blocs (aucun usinage)
    FraisageFilet,  // fraisage de filet intérieur (fraise à fileter, TNC 262)
    FraisageFiletExt// fraisage de filet extérieur (TNC 267)
};

// Blocs qui utilisent FraisageTrouData et l'éditeur du fraisage de trou
inline bool estFraisageTrou(BlockType t)
{ return t == BlockType::FraisageTrou || t == BlockType::FraisageFilet || t == BlockType::FraisageFiletExt; }
inline bool estFraisageFilet(BlockType t)
{ return t == BlockType::FraisageFilet || t == BlockType::FraisageFiletExt; }

// ─── Icône Qt pour chaque type ───────────────────────────────
inline QIcon blockIcon(BlockType t) {
    switch(t) {
    case BlockType::BlkForm:       return QIcon(":/unit/blk_form.png");
    case BlockType::PocheRect:     return QIcon(":/unit/fraisage de poche rectangulaire.png");
    case BlockType::PocheCirc:     return QIcon(":/unit/fraisage de poche circulaire.png");
    case BlockType::FraisageTrou:  return QIcon(":/unit/fraisage de trou.png");
    case BlockType::Percage:       return QIcon(":/unit/percage.png");          // icône du cycle (pas de la famille)
    case BlockType::PercageDebourr:return QIcon(":/unit/percage.png");
    case BlockType::Pointage:      return QIcon(":/unit/pointage.png");
    case BlockType::Taraudage:     return QIcon(":/unit/filetage avec foret fileter.png");   // même icône que la softkey
    case BlockType::Alesage:       return QIcon(":/unit/alesage a l'alesoir.png");
    case BlockType::Contour:       return QIcon(":/unit/cycle de contournage.png");
    case BlockType::PocheContour:  return QIcon(":/unit/fraisage de poche contour.png");
    case BlockType::Surfacage:     return QIcon(":/unit/surfacage.png");
    case BlockType::Rainure:       return QIcon(":/unit/rainure rectangulaire.png");
    case BlockType::RainureCirc:   return QIcon(":/unit/rainure circulaire.png");
    case BlockType::TenonRect:     return QIcon(":/unit/tenon rectangulaire.png");
    case BlockType::TenonCirc:     return QIcon(":/unit/tenon circulaire.png");
    case BlockType::Usinage3D:     return QIcon(":/u3d/mixte.png");
    case BlockType::InsertNc:      return QIcon(":/unit/insertion_nc.png");
    case BlockType::Titre:         return QIcon(":/unit/titre_chapitre.png");
    case BlockType::Poche:         return QIcon(":/unit/fraisage de poche rectangulaire.png");
    case BlockType::Trou:          return QIcon(":/unit/percage.png");
    case BlockType::FraisageFilet:    return QIcon(":/unit/filetage avec fraise a fileter.png");
    case BlockType::FraisageFiletExt: return QIcon(":/unit/filetage exterieur.png");
    }
    return QIcon();
}

// ─── Label court pour chaque type ────────────────────────────
inline QString blockLabel(BlockType t) {
    switch(t) {
    case BlockType::BlkForm:        return "Matiere";
    case BlockType::PocheRect:      return "Poche rect.";
    case BlockType::PocheCirc:      return "Poche circ.";
    case BlockType::FraisageTrou:   return "Fraisage trou";
    case BlockType::Percage:        return "Percage";
    case BlockType::PercageDebourr: return "Percage debourr.";
    case BlockType::Pointage:       return "Pointage";
    case BlockType::Taraudage:      return "Taraudage";
    case BlockType::Alesage:        return "Alesage";
    case BlockType::Contour:        return "Contour";
    case BlockType::PocheContour:   return "Poche contour";
    case BlockType::Surfacage:      return "Surfacage";
    case BlockType::Rainure:        return "Rainure";
    case BlockType::RainureCirc:    return "Rainure circ.";
    case BlockType::TenonRect:      return "Tenon rect.";
    case BlockType::TenonCirc:      return "Tenon circ.";
    case BlockType::Usinage3D:      return "Usinage 3D";
    case BlockType::InsertNc:       return "Insertion .nc";
    case BlockType::Titre:          return "Titre";
    case BlockType::Poche:          return "Poche";
    case BlockType::Trou:           return "Trou";
    case BlockType::FraisageFilet:    return "Filet int.";
    case BlockType::FraisageFiletExt: return "Filet ext.";
    }
    return "?";
}

// ─── Données d'un bloc ───────────────────────────────────────
struct BlockData {
    int         id   = 0;
    BlockType   type = BlockType::BlkForm;
    QString     name;
    QJsonObject data;
};

// ═══════════════════════════════════════════════════════════════
//  ProgrammePage
// ═══════════════════════════════════════════════════════════════
class QPushButton;
class ProgrammePage : public QWidget
{
    Q_OBJECT
public:
    explicit ProgrammePage(QWidget *parent = nullptr);

    void    loadEncFile(const QString &filePath);
    bool    saveEncFile(const QString &filePath = {});
    void    saveFiles();
    QString currentEncPath() const { return m_currentPath; }
    bool    genererGCode();                       // softkey « Générer G-code »
    // Bloc 3D : « Valider » = calcul de son chemin outil (blocs d'avant compris),
    // gardé en mémoire : « Générer G-code » le reprend sans recalcul
    void    validerBloc3D();
    bool    gcodeAJour() const { return m_gcodeAJour; }

    UnitEditor* unitEditor() const { return m_editor; }
    void    adapterUnites();                      // pouces : mm -> in dans les textes
    void    actualiserUnites();                   // après un changement d'unité (Configuration)

    // Insertions de blocs
    void insertBlkForm();
    void insertPocheRect();
    void insertPocheCirc();
    void insertFraisageTrou();
    void insertFraisageFilet(bool exterieur);
    void insertPercage();
    void insertPercageDebourr();
    void insertPointage();
    void insertTaraudage();
    void insertAlesage();
    void insertContour();
    void insertDetourage();
    void insertContour3D();          // Contournage 3D (contour pris sur le STEP)
    void insertPocheContour();
    // Famille 3D : un bloc = une opération (type : ebauche, contour, zconst,
    // balayage, mixte ; motif 1 = escargot pour le balayage)
    void insertUsinage3D(const QString &type = QStringLiteral("ebauche"), int motif = -1);
    void insertSurfacage();
    void insertInsertNc();
    void insertTitre();                 // titre de chapitre (articulation)
    void insertRainure();
    void insertRainureCirc();
    QString dossierDuProgramme() const;
    QTimer *m_autoSave  = nullptr;   // enregistrement automatique du .enc
    bool    m_autoSaving = false;
    QString demanderNouveauFichier(const QString &titre, const QString &prefixe, const QString &ext);
    void insertTenonRect();
    void insertTenonCirc();
    // rétrocompat
    void insertPoche()   { insertPocheRect(); }
    void insertTrou()    { insertPercage(); }

    // Édition
    void copyBlock();
    void pasteBlock();
    void cutBlock();
    void deleteBlock();
    void insertBlock();

    // Mode sélection
    void beginSelection();
    void cancelSelection();
    void selectNextBlock();
    void selectPrevBlock();
    bool hasClipboard() const { return !m_clip.isEmpty(); }

signals:
    void clipboardChanged(bool hasClip);
    void gcodeAJourChanged(bool aJour);          // softkey « Générer G-code » orange si false
    void encOuvert(const QString &ncPath, bool ncAJour);   // .enc ouvert : son .nc et s'il est à jour
    // Programme chargé depuis un .enc : pour la simulation seulement
    // (l'exécution reste mise à jour par « Enr enc »)
    void simGCodeReady(const QVector<BlockData> &blocks,
                       const QVector<GCodeLine> &gcode,
                       const QString &name);
    void gCodeReady(const QVector<BlockData>  &blocks,
                    const QVector<GCodeLine>  &gcode,
                    const QString             &name);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *o, QEvent *e) override;   // flèche droite dans la liste = entrer dans le bloc

public:
    // Flèche gauche au bord du premier onglet : sortir du bloc (retour à la liste)
    Q_INVOKABLE bool navGauche();
    Q_INVOKABLE bool navDroite() { return false; }
    void entrerDansBloc();

public slots:
    void saveCurrentBlock();
    void showHelp(const QString &svgKey);
    void newProgram();

private slots:
    void onBlockSelected(int index);

private:
    void    setupUi();
    void    importCadFile(const QString &cadPath);
    void    reprendrePositionsTrous(BlockData &b);   // nouveau bloc de trous : positions du précédent
    void    addBlock(BlockData b);
    void    refreshList();
    void    showBlockInEditor(int index);
    void    modeVue3D(bool on);                   // colonne de droite : vue 3D (blocs 3D) ou aide
    void    pleinEcran3D(bool on);
    void    updateSelectionHighlight();
    void    emitGCodeReady();
    QString labelForBlock(const BlockData &b, int pos = -1) const;
    QString labelForBlockFr(const BlockData &b, int pos = -1) const;
    // Empreinte des blocs 0..index (types + données) : chemin 3D encore valable ?
    QByteArray signatureJusqua(int index) const;
    QHash<int, QByteArray>          m_sigValide;   // id bloc 3D -> empreinte au moment du calcul
    QHash<int, QVector<GCodeLine>>  m_chemins;     // id bloc 3D -> son G-code (chemin outil)
    // Helpers serialisation pour les nouveaux types
    // (réutilisent TrouData / PocheData avec modeUsinage adapté)

    QListWidget    *m_list       = nullptr;
    QStackedWidget *m_rightStack = nullptr;
    QWidget        *m_leftPanel  = nullptr;
    class QSplitter *m_split3d   = nullptr;     // éditeur | colonne de droite
    QStackedWidget *m_col3       = nullptr;     // 0 aide, 1 vue 3D
    class CadView3D *m_vue3d     = nullptr;
    QPushButton    *m_btnPlein   = nullptr;
    bool            m_en3D       = false;
    bool            m_plein3D    = false;
    BlkFormWidget  *m_blkForm    = nullptr;
    bool            m_pouceAff    = false;   // l'éditeur affiche le bloc ouvert en pouces
    bool            m_pouceAffBlk = false;   // le BLK FORM affiché est en pouces
    double          blkMm(double v) const;
    UnitEditor     *m_editor     = nullptr;
    class Usinage3DEditor *m_u3d = nullptr;     // page du bloc Usinage 3D (pile index 2)
    class InsertNcEditor *m_insNc = nullptr;    // page du bloc Insertion .nc (pile index 3)
    class QLineEdit *m_editTitre = nullptr;     // page du bloc Titre (pile index 4)
    class QLineEdit *m_editNote  = nullptr;     // annotation du bloc (au-dessus de l'éditeur)
    QWidget *m_ligneNote = nullptr;
    QWidget *m_colEdit   = nullptr;             // annotation + éditeur du bloc
    void basculerChapitre(int index);           // replier / déplier un titre
    CadViewWidget  *m_cadView    = nullptr;
    QFrame         *m_helpFrame  = nullptr;
    QLabel         *m_helpLabel  = nullptr;
    QLabel         *m_helpTextLabel = nullptr;
    class BrutPreviewWidget *m_brutPreview = nullptr;
    class HelpAnimWidget    *m_helpAnim    = nullptr;   // dessins d'aide animés

    QVector<BlockData> m_blocks;
    QLabel             *m_saveOverlay = nullptr;
    int                m_currentIndex = -1;
    int                m_nextId       = 1;
    QString            m_currentPath;
    QLabel            *m_lblTitre = nullptr;   // « PROGRAMME » + nom du programme ouvert
    void majTitre();

    bool      m_clipValid = false;
    BlockData m_clipboard;
    QVector<BlockData> m_clip;          // blocs copies/coupes (plusieurs possibles)
    int       m_selAnchor = -1;         // debut de la selection (facon TNC)
    QVector<int> selectedRowsSorted() const;
    void      setSelRangeTo(int row);

    bool      m_savingBlock = false;  // guard anti-boucle saveCurrentBlock
    bool      m_gcodeAJour  = false;  // le .nc correspond au programme
    bool      m_affichageBloc = false; // remplissage de l'éditeur en cours
    void      setGcodeAJour(bool ok);
    void      marquerModifie();
    void      afficherMessage(const QString &txt, int ms);
    QTimer   *m_saveTimer   = nullptr; // debounce save

    bool      m_selectionMode = false;
    QSet<int> m_selectedRows;
};
