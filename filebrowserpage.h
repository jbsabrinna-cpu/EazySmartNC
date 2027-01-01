#pragma once
#include "filepreviewwidget.h"
#pragma execution_character_set("utf-8")
// ================================================================
//  filebrowserpage.h  -  Gestionnaire fichiers style PGM MGT TNC 620
// ================================================================
#include <QWidget>
#include <QSet>
class QPushButton;
class QTreeWidgetItem;
#include <QTreeWidgetItem>
#include <QDir>
#include <QTimer>
#include <QLabel>
#include <QFileInfo>
#include <QStorageInfo>
#include <QKeyEvent>

QT_BEGIN_NAMESPACE
namespace Ui { class FileBrowserPage; }
QT_END_NAMESPACE

enum class EazyFileType {
    Directory,
    ENC,    // Programme EazyNC (.enc)
    NC,     // G-code brut (.nc)
    DXF,    // Dessin CAO (.dxf)
    CNT,    // Contour (.cnt)
    PNT,    // Positions (.pnt)
    Unknown
};

class FileBrowserPage : public QWidget
{
    Q_OBJECT

public:
    explicit FileBrowserPage(QWidget *parent = nullptr);
    ~FileBrowserPage();

    void    setRootPath(const QString &path);
    QString rootPath() const { return m_rootPath; }
    void    refreshCurrentDir();
    // Filtre directement sur un type (ex: PNT) — sans passer par le
    // cycle du softkey "SELECT. TYPE". Utilisé par les dialogues de
    // sélection de fichier .pnt (éditeur de points).
    void    setFilterType(EazyFileType t);
    // Mode « choix de fichier » (fenêtre EazyFileDialog) : OUVRIR /
    // double-clic sur un fichier émet fichierChoisi au lieu de l'ouvrir
    void    setModeChoix(bool on);
    // 01/01/2027 : ouvert depuis Simulation ou Exécution (bouton Charger) :
    // on choisit un programme, on ne crée / renomme / efface / copie rien
    void    setLectureSeule(bool on);
    void    allerAuDossier(const QString &chemin);   // arbre + liste sur ce dossier
    // Tri sur une liste d'extensions (ex. {"step","stp"}) ; SELECT. TYPE
    // bascule entre ce tri et tous les fichiers
    void    setFiltre(const QStringList &extensions, const QString &libelle);
    void    allerA(const QString &dossier);
    QString dossierCourant() const { return m_currentDirPath; }

    // Acces depuis MainWindow
    QString selectedFilePath() const;
    EazyFileType selectedFileType() const;

signals:
    void openEncFile(const QString &filePath);
    void openNcFile(const QString &filePath);
    void navigateTo(const QString &page);
    void fileSelected(const QString &path, EazyFileType type);
    void fichierChoisi(const QString &path);

public slots:
    void onOpen();
    void onNewDir();
    void onNewFile();
    void onRename();
    void onDelete();
    void onCopy();
    void onMarquer();
    void onCopierVers();
    void onG1versG0();
    void onSelectType();
    void onLastFiles();
    void navigateUp();

protected:
    void keyPressEvent(QKeyEvent *e) override;
    bool eventFilter(QObject *o, QEvent *e) override;   // flèches droite / gauche : dossiers <-> fichiers

private slots:
    void onDirSelectionChanged();
    void onDirItemExpanded(QTreeWidgetItem *item);
    void onFileSelectionChanged();
    void onFileDoubleClicked(QTreeWidgetItem *item, int col);
    void updateClock();

private:
    FilePreviewWidget *m_preview = nullptr;
    Ui::FileBrowserPage *ui;

    QString      m_rootPath;
    QString      m_currentDirPath;
    QTimer      *m_clockTimer   = nullptr;
    EazyFileType m_filterType   = EazyFileType::Unknown; // Unknown = tous
    bool         m_modeChoix    = false;
    bool         m_lectureSeule = false;
    QStringList  m_filtreExt;                             // tri du besoin (mode choix)
    QString      m_filtreLib;
    bool         m_filtreActif  = false;
    void         majLibelleType();

    // Construction UI
    void buildDirTree();
    void populateDir(QTreeWidgetItem *parent, const QString &dirPath);
    void loadFilesForDir(const QString &dirPath);
    void updatePreview(const QString &filePath, EazyFileType type);
    void updateStatusBar();
    void updatePathBar(const QString &path);
    void syncDirTree(const QString &path);

    // Utilitaires
    EazyFileType detectFileType(const QString &fileName) const;
    QIcon        iconForType(EazyFileType type) const;
    QIcon        iconForDir() const;
    QString      labelForType(EazyFileType type) const;
    QString      colorForType(EazyFileType type) const;
    QString      formatSize(qint64 bytes) const;
    QSet<QString> m_marques;                // fichiers marqués (copie vers)
    QPushButton  *m_skMarquer = nullptr;
    QPushButton  *m_skCopierVers = nullptr;
    QPushButton  *m_skG1G0 = nullptr;
    QPushButton  *m_skDerniers = nullptr;   // liste des derniers programmes
    void         appliquerMarque(QTreeWidgetItem *item, bool on);
    QString      askName(const QString &title, const QString &def = {});
    QIcon        makeBadge(const QString &color, const QString &letter, int size = 20) const;
};
