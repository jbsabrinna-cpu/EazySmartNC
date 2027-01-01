#include "cnc12dossier.h"
#include "diagnostic.h"
#include "dossiers.h"
#include <QStackedWidget>
#include <QScreen>
#include <QTimer>
#include "mainwindow.h"
#include "donneescoupe.h"
#include "VcpEvents.h"
#include "pagemodulable.h"
#include <QShortcut>
#include "unites.h"

// Plein écran sans la barre de titre (F11 : fenêtre normale / plein écran)
static void pleinEcran(QWidget *w)
{
    // 23/12/2026 : fenêtre sans barre de titre qui couvre l'écran SAUF les
    // 2 pixels du bas. Une fenêtre qui couvre tout l'écran est prise par
    // Windows pour un plein écran : la barre des tâches masquée
    // automatiquement ne remonte plus. Avec ces 2 pixels libres, elle
    // remonte quand la souris descend tout en bas.
    if (!w->windowFlags().testFlag(Qt::FramelessWindowHint)) w->setWindowFlag(Qt::FramelessWindowHint, true);
    QScreen *ecran = w->screen() ? w->screen() : QGuiApplication::primaryScreen();
    w->showNormal();
    if (ecran) w->setGeometry(ecran->geometry().adjusted(0, 0, 0, -2));
}
static void fenetreNormale(QWidget *w)
{
    if (w->windowFlags().testFlag(Qt::FramelessWindowHint)) w->setWindowFlag(Qt::FramelessWindowHint, false);
    w->showMaximized();
}
#include "tnc620theme.h"
#include "ui_EazyNC_MainWindow_v4.h"
#include "filebrowserpage.h"
#include "ProgrammePage.h"
#include "executionpage.h"
#include "gcodeengine.h"
#include "tooltabledialog.h"
#include "tooldatabase.h"
#include <QTextDocument>
#include "ateliervcp.h"
#include "blocvcp.h"
#include "elementspage.h"
#include "stockalphasoftkey.h"
#include "zoneimd.h"
#include "mdieditor.h"
#include "theme.h"
#include "configpage.h"
#include <QToolButton>
#include "sim3dwidget.h"
#include "recents.h"
#include "simulationpage.h"
#include <memory>
#include <functional>
#include <QFileInfo>
#include <QDir>
#include <QtMath>
#include <cmath>
#include <QDebug>
#include <QFileDialog>
#include <QMenu>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include "reprise.h"
#include <QSvgRenderer>
#include <QStyle>
#include <QStyleOption>
#include <QVBoxLayout>
#include <QInputDialog>
#include <QLineEdit>
#include "crashhandler.h"
#include "originesdialog.h"
#include "mpgtourne.h"
#include "plcinstall.h"
#include "editionpage.h"
#include "translator.h"
#include <QMessageBox>
#include <QSettings>
#include <QTextStream>
#include <QCloseEvent>
#include <QCryptographicHash>
#include <QtConcurrent>
#include <QFutureWatcher>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QDateTime>
#include <QPushButton>
#include <QBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QApplication>
#include <QDialog>
#include <QMap>
#include <QRegularExpression>
#include <QFile>
#include <QThread>
#include <QDial>
#include <QProgressBar>
#include <QTextEdit>
#include <QColor>
#include "machinegeo.h"
#include "sim3dwidget.h"
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QFormLayout>
#include <QDialogButtonBox>



// ═══════════════════════════════════════════════════════════
//  THÈME TNC7 — Couleurs Heidenhain extraites de tncvbcntl.exe
//  Vert  : #A6CE39  Vert actif : #00B400  Jaune : #FFFF77
// Constantes couleur → voir tnc620theme.h
static const QString TNC_GREEN2   = "#00AA00";
static const QString TNC_PANEL    = "#C8C8C8";

// Style global supprimé - appliqué via tnc620theme.h

static const QString S_INC   = "QPushButton{background:#EBEBEB;border:2px solid #00AA00;border-radius:5px;color:#000000;font-weight:bold;font-size:8pt;padding:6px;}QPushButton:hover{background:#D0EED0;border-color:#007700;}";
static const QString S_CONT  = "QPushButton{background:#EBEBEB;border:2px solid #808080;border-radius:5px;color:#000000;font-weight:bold;font-size:8pt;padding:6px;}QPushButton:hover{background:#DBDBDB;border-color:#404040;}";
static const QString S_LENT  = "QPushButton{background:#EBEBEB;border:2px solid #00AA00;border-radius:5px;color:#000000;font-weight:bold;font-size:8pt;padding:6px;}QPushButton:hover{background:#D0EED0;border-color:#007700;}";
static const QString S_RAPID = "QPushButton{background:#FFE0D0;border:2px solid #CC0000;border-radius:5px;color:#CC0000;font-weight:bold;font-size:8pt;padding:6px;}QPushButton:hover{background:#FFCCBB;border-color:#AA0000;}";
static const QString S_MAN   = "QPushButton{background:#EBEBEB;border:2px solid #808080;border-radius:5px;color:#000000;font-weight:bold;font-size:8pt;padding:6px;}QPushButton:hover{background:#DBDBDB;border-color:#404040;}";
static const QString S_AUTO  = "QPushButton{background:#E0EEFF;border:2px solid #0000FF;border-radius:5px;color:#0000FF;font-weight:bold;font-size:8pt;padding:6px;}QPushButton:hover{background:#C8DDFF;border-color:#0000CC;}";
static const QString S_ACTIVE = "QPushButton{background:#D0EED0;border:2px solid #00AA00;border-radius:4px;color:#000000;font-weight:bold;font-size:7pt;}QPushButton:hover{background:#BBDDBB;border-color:#007700;}";
static const QString S_NORMAL = "QPushButton{background:#EBEBEB;color:#404040;border:1px solid #808080;border-radius:4px;font-weight:bold;font-size:7pt;padding:3px;}"
                                "QPushButton:hover{border:1px solid #000000;color:#000000;}";
static const QString DIAL_STYLE =
    "QDial{"
    "background:#EBEBEB;"
    "border:2px solid #808080;"
    "}";

static void setFullIcon(QToolButton* btn, const QString& path, QSize sz)
{
    QPixmap px(path);
    if (px.isNull()) return;
    btn->setStyleSheet("QToolButton{padding:0px;margin:0px;border:none;background:transparent;}"
                       "QToolButton:hover{background:rgba(0,0,0,0.06);}");
    btn->setIcon(QIcon(px));
    btn->setIconSize(sz);
    btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
    btn->setText("");
}

// Icône centrée avec ratio conservé sur fond #D6D6D6 (softkeys cycles)
static void setSoftkeyIcon(QToolButton* btn, const QString& resPath,
                           const QString& tooltip = QString())
{
    btn->setText("");
    btn->setToolTip(tooltip);
    btn->setToolButtonStyle(Qt::ToolButtonIconOnly);

    QPixmap src(resPath);
    if (!src.isNull()) {
        // Créer un pixmap carré 64x64 avec fond EazyNC et icône centrée au ratio
        QPixmap canvas(164, 164);
        canvas.fill(Qt::transparent);
        QPainter p(&canvas);
        QPixmap scaled = src.scaled(160, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        int x = (164 - scaled.width()) / 2;
        int y = (164 - scaled.height()) / 2;
        p.drawPixmap(x, y, scaled);
        p.end();
        btn->setIcon(QIcon(canvas));
        btn->setIconSize(QSize(82, 82));
    }

    btn->setStyleSheet(
        "QToolButton{border:none;border-right:1px solid rgba(128,128,128,90);"
        "border-radius:0px;padding:0px;margin:2px 0px;background:transparent;}"
        "QToolButton:hover{background:rgba(166,206,57,0.22);border-radius:4px;}"
        "QToolButton:pressed{background:rgba(166,206,57,0.45);border-radius:4px;}");
}

// ─────────────────────────────────────────────────────────────
//  Helper : envoyer une commande via RunCommand
//  CNC_Job_RunCommand(cmd, 0) = execution immediate
// ─────────────────────────────────────────────────────────────
void MainWindow::sendCommand(const QString &cmd)
{
    if (!bridge || !bridge->isLoaded()) {
        ui->txtMdiHistory->append(QString::fromUtf8("<span style='color:#C62828;font-weight:bold;'>%1 — CNC12 non connecté : rien envoyé</span>")
                                      .arg(cmd.toHtmlEscaped()));
        return;
    }
    const int rc = bridge->sendMdiCommand(cmd);
    Diagnostic::instance().commandeEnvoyee(cmd, rc);
    if (rc == 0) {
        ui->txtMdiHistory->append(QString("<span style='color:#0000AA;'>%1</span>").arg(cmd.toHtmlEscaped()));
        return;
    }
    // Refusé : AVANT, rien ne le disait -> l'opérateur faisait Départ cycle
    // et CNC12 lançait le PROGRAMME chargé (son changement d'outil…).
    const QString prog = QFileInfo(bridge->programmeCharge()).fileName();
    const QString msg = QString::fromUtf8("%1 — REFUSÉ par CNC12 (code %2) : rien n'a été exécuté. "
                                          "N'appuie PAS sur Départ cycle : ça lancerait le programme chargé%3.")
                            .arg(cmd, QString::number(rc), prog.isEmpty() ? QString() : QString::fromUtf8(" « %1 »").arg(prog));
    ui->txtMdiHistory->append(QString("<span style='color:#C62828;font-weight:bold;'>⚠ %1</span>").arg(msg.toHtmlEscaped()));
    ajouterMessageCnc(QString::fromUtf8("⚠ IMD ") + msg);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::EazyNC_MainWindow)
{
    ui->setupUi(this);
    // ── THÈME TNC 620 GLOBAL ─────────────────────────────────
    qApp->setStyleSheet(tnc620StyleSheet());
    // 23/12/2026 : plein écran (sans la barre de titre Windows) pour gagner
    // de la place ; F11 repasse en fenêtre et revient au plein écran.
    pleinEcran(this);
    {
        auto *f11 = new QShortcut(QKeySequence(Qt::Key_F11), this);
        f11->setContext(Qt::ApplicationShortcut);
        connect(f11, &QShortcut::activated, this, [this]{
            if (windowFlags().testFlag(Qt::FramelessWindowHint)) fenetreNormale(this); else pleinEcran(this);
        });
    }
    // Les pages sont créées APRÈS ce showMaximized() : leur taille
    // minimale peut agrandir la fenêtre au-delà de l'écran et Windows
    // la sort alors du plein écran. On re-maximise une fois tout construit,
    // et on note les tailles dans la sortie pour diagnostic.
    QTimer::singleShot(300, this, [this]{
        const QRect ecran = screen() ? screen()->availableGeometry() : QRect();
        qDebug() << "[Fenetre] ecran dispo" << ecran.size()
                 << "taille mini" << minimumSizeHint() << "maximisee" << isMaximized();
        for (QStackedWidget *sw : findChildren<QStackedWidget*>())
            for (int i = 0; i < sw->count(); ++i)
                if (sw->widget(i)->minimumSizeHint().height() > 700)
                    qDebug() << "[Fenetre]  page" << sw->objectName() << i
                             << sw->widget(i)->metaObject()->className()
                             << sw->widget(i)->objectName() << sw->widget(i)->minimumSizeHint();
        showNormal();
        pleinEcran(this);
    });

    // ── PAGES INJECTÉES ──────────────────────────────────────
    CrashHandler::log("new ProgrammePage...");
    CrashHandler::log("new ProgrammePage...");
    m_programmePage = new ProgrammePage(this);
    CrashHandler::log("ProgrammePage OK");
    CrashHandler::log("ProgrammePage OK");
    {
        QVBoxLayout *lay = new QVBoxLayout(ui->pageProgramm);
        lay->setContentsMargins(0,0,0,0);
        lay->setSpacing(0);
        lay->addWidget(m_programmePage);
    }

    // ── Page Exécution ────────────────────────────────────────
    CrashHandler::log("new ExecutionPage...");
    m_executionPage = new ExecutionPage(this);
    CrashHandler::log("ExecutionPage OK");
    {
        QVBoxLayout *lay = new QVBoxLayout(ui->pageExecution);
        lay->setContentsMargins(0,0,0,0);
        lay->setSpacing(0);
        lay->addWidget(m_executionPage);
    }

    // ── Page Simulation 3D ───────────────────────────────────────
    CrashHandler::log("new SimulationPage...");
    CrashHandler::log("new SimulationPage...");
    m_simPage = new SimulationPage(this);
    // 01/01/2027 (Jb) : temps d'usinage simulé qui défile en haut à droite
    {
        auto *tSim = new QTimer(this);
        connect(tSim, &QTimer::timeout, this, [this]{
            if (!ui->lblClock) return;
            if (!m_simPage || !m_simPage->isVisible() || !m_simPage->view()) return;
            auto hms = [](double s){ const qint64 n = qint64(s + 0.5);
                return QString("%1:%2:%3").arg(n / 3600).arg((n / 60) % 60, 2, 10, QChar('0')).arg(n % 60, 2, 10, QChar('0')); };
            ui->lblClock->setText(hms(m_simPage->view()->tempsEcouleSec()));
            ui->lblClock->setToolTip(QString::fromUtf8("Temps d'usinage simulé : %1 sur %2")
                                     .arg(hms(m_simPage->view()->tempsEcouleSec()), hms(m_simPage->view()->tempsTotalSec())));
        });
        tSim->start(250);
    }
    // Mode plein uniquement — pas de transparent
    m_simPage->skSetStockOpaque(true);
    CrashHandler::log("SimulationPage OK");
    CrashHandler::log("SimulationPage OK");
    {
        // Retirer le QLabel placeholder du simLayout
        QLayout *simLay = ui->pageSimulation->layout();
        if (simLay) {
            while (simLay->count() > 0) {
                QLayoutItem *item = simLay->takeAt(0);
                if (item->widget()) { item->widget()->deleteLater(); }
                delete item;
            }
            simLay->addWidget(m_simPage);
        } else {
            QVBoxLayout *lay = new QVBoxLayout(ui->pageSimulation);
            lay->setContentsMargins(0,0,0,0);
            lay->setSpacing(0);
            lay->addWidget(m_simPage);
        }
    }

    // ── Page Gestionnaire fichiers (PGM MGT) ────────────────
    m_fileBrowserPage = new FileBrowserPage(this);
    m_fileBrowserPage->setRootPath(dossierProgrammesDefaut());
    {
        QWidget *pageFichiers = new QWidget(this);
        QVBoxLayout *fLay = new QVBoxLayout(pageFichiers);
        fLay->setContentsMargins(0,0,0,0);
        fLay->setSpacing(0);
        fLay->addWidget(m_fileBrowserPage);
        ui->stackedPages->addWidget(pageFichiers);  // index 5
    }

    // ── Page Configuration (bouton en haut des pages) ───────
    m_configPage = new ConfigPage(this);
    ui->stackedPages->addWidget(m_configPage);
    m_idxConfig = ui->stackedPages->indexOf(m_configPage);
    m_configPage->positionMachine = [this](double &x, double &y, double &z) {
        if (!bridge || !bridge->isLoaded() || !MachineGeo::i().prisOrigine) return false;
        x = bridge->getMachineDro(0); y = bridge->getMachineDro(1); z = bridge->getMachineDro(2);
        return true;
    };
    m_configPage->infoCnc12 = [this]() {
        const bool ok = bridge && bridge->isLoaded() && bridge->connecte();
        auto rev = [](int r) { return r > 0 ? QString::number(r) : QString::fromUtf8("non communiquée"); };
        const MachineGeo &g = MachineGeo::i();
        return QString::fromUtf8(
            "<p><b>Connexion :</b> <span style='color:%1'>%2</span></p>"
            "<p><b>Version CNC12 :</b> %3<br><b>Version API :</b> %4</p>"
            "<p><b>Prises d'origine machine (POM) :</b> %5</p>"
            "<p><b>CNC12 :</b> %6 (%7), lancé automatiquement par EazyNC</p>")
            .arg(ok ? "#3B8A12" : "#C02020", ok ? QString::fromUtf8("connecté") : QString::fromUtf8("non connecté"),
                 rev(bridge ? bridge->revisionCnc12() : -1), rev(bridge ? bridge->revisionApi() : -1),
                 g.prisOrigine ? QString::fromUtf8("faites") : QString::fromUtf8("à faire"),
                 QDir::toNativeSeparators(Cnc12::exe()), Cnc12::nomVersion());
    };
    m_configPage->dossierProgrammes = []{ return dossierProgrammesDefaut(); };
    m_configPage->fichierOutils = []{ return ToolDatabase::fichierCommun(); };
    connect(m_configPage, &ConfigPage::themeDemande, this, [this](bool sombre) {
        Theme::setSombre(sombre); appliquerTheme();
        rechargerDispositions();                          // couleurs choisies pour ce mode
    });
    // Disposition des pages Exécution, Manuel, MDI (Configuration → Disposition)
    connect(m_configPage, &ConfigPage::dispositionChangee, this, [this]{ rechargerDispositions(); });
    // valeurs PLC affichées (réglage d'avance % du VCP de CNC12)
    MotPlcElt::lecteur = [this](int mot) { return (bridge && bridge->isLoaded()) ? bridge->motPlc(mot, -1) : -1; };
    BlocVcpElt::sourceFixe = [this](const QString &id) -> QWidget * {
        for (HoteDisposition *h : { static_cast<HoteDisposition *>(m_pageManuel), static_cast<HoteDisposition *>(m_pageMdi),
                                    static_cast<HoteDisposition *>(m_executionPage) })
            if (h && h->grille()) if (QWidget *w = h->grille()->element(id)) return w;
        // pas posé sur nos pages (remplacé par Mon VCP) : le bouton existe quand même
        return m_pupitre.value(id, nullptr);
    };
    // taille de nos boutons quand ils sont affichés : aperçus de Mon VCP justes
    QTimer::singleShot(0, this, [] {
        QStringList ids;
        for (const DefElement &d : Disposition::elements("monvcp"))
            if (!Disposition::estVcp(d.id) && d.id != "etiquette" && d.id != "cadre" && d.id != "image" && d.id != "mot")
                ids << d.id;
        BlocVcpElt::suivreTailles(ids);
    });
    AtelierVcp::voyant = [this](int s) {
        if (!bridge || !bridge->isLoaded()) return false;
        return s < 0 ? bridge->memoire(-s) : bridge->voyant(s);
    };
    // 27/12/2026 : une seule façon d'ouvrir l'atelier : VCP commun ou VCP d'une page
    // (le sélecteur de l'atelier passe de l'un à l'autre)
    AtelierVcp::ouvrir = [this](const QString &cle) {
        auto *at = new AtelierVcp(this, cle);
        at->setAttribute(Qt::WA_DeleteOnClose);
        connect(at, &AtelierVcp::dispositionChangee, this, [this]{ rechargerDispositions(); });
        connect(at, &AtelierVcp::placerDansPage, this, [this](const QString &page){
            QTimer::singleShot(100, this, [this, page]{ emit m_configPage->modifierPage(page); });
        });
        connect(at, &QObject::destroyed, this, [this]{ rechargerDispositions(); });
        at->showMaximized();
    };
    connect(m_configPage, &ConfigPage::ouvrirMonVcp, this, [this]{ AtelierVcp::ouvrir("monvcp"); });
    // VCP propre à une page (bouton « Déverrouiller » du bloc en édition)
    EditionPage::ouvrirVcpPage = [](const QString &cle) { AtelierVcp::ouvrir(cle); };
    connect(m_configPage, &ConfigPage::modifierPage, this, [this](const QString &page){
        if (page == "manuel" && m_pageManuel) { switchPage(0); m_pageManuel->entrerEdition(); }
        else if (page == "mdi" && m_pageMdi) { switchPage(3); m_pageMdi->entrerEdition(); }
        else { switchPage(2); m_executionPage->entrerEdition(); }
    });
    connect(m_configPage, &ConfigPage::machineChangee, this, [this] {
        for (Sim3DWidget *w : findChildren<Sim3DWidget*>()) w->update();
        if (Sim3DWidget *a = m_configPage->apercu()) a->fitAll();
        rechargerDispositions();                          // une disposition par machine
    });
    connect(m_fileBrowserPage, &FileBrowserPage::openEncFile,
            this, [this](const QString &path){
                // Chargement selon la page d'où on vient :
                //  Simulation / Exécution + .enc : on prend directement le
                //  .nc déjà généré à côté (pas de recalcul). S'il n'existe pas,
                //  le .enc passe par la page Programme qui génère le G-code.
                const QFileInfo fi(path);
                const bool estEnc = fi.suffix().compare("enc", Qt::CaseInsensitive) == 0;
                const QString nc = fi.absolutePath() + "/" + fi.completeBaseName() + ".nc";
                if (estEnc && (m_previousPage == 4 || m_previousPage == 2)) {
                    // Chaque page a SON programme : rien n'est imposé aux autres pages
                    if (!QFileInfo::exists(nc)) {
                        QMessageBox::information(this, fi.completeBaseName(), trf(QString::fromUtf8(
                            "Le G-code de « %1 » n'est pas encore généré.\n"
                            "Ouvrez-le dans la page Programme et faites « Générer G-code ».")).arg(fi.completeBaseName()));
                        return;
                    }
                    if (m_previousPage == 4 && m_simPage) { m_simPage->loadNcFile(nc); Recents::setDernier("simulation", nc); }
                    else { m_executionPage->loadRawFile(nc); Recents::setDernier("execution", nc); }
                    Recents::ajouter(path);
                    return;
                }
                m_programmePage->loadEncFile(path);
                Recents::setDernier("programme", path);
            });
    connect(m_fileBrowserPage, &FileBrowserPage::openNcFile,
            this, [this](const QString &path){
                // Si on vient de la page Simulation, charger DANS la sim
                if (m_previousPage == 4 && m_simPage) {
                    m_simPage->loadNcFile(path);
                    Recents::setDernier("simulation", path);
                } else {
                    m_executionPage->loadRawFile(path);
                    Recents::setDernier("execution", path);
                }
            });
    connect(m_fileBrowserPage, &FileBrowserPage::navigateTo,
            this, [this](const QString &page){
                // Retour à la page d'où on a ouvert le gestionnaire
                // (Simulation ou Exécution) ; sinon selon le type de fichier
                if (m_previousPage == 4 || m_previousPage == 2) {
                    switchPage(m_previousPage);
                    return;
                }
                if (page == "PROGRAMME") switchPage(1);
                else if (page == "EXECUTION") switchPage(2);
            });

    // ExecutionPage : bouton Charger → ouvre le gestionnaire
    connect(m_executionPage, &ExecutionPage::requestOpenFile,
            this, [this](){
                m_previousPage = m_currentPage;
                m_fileBrowserPage->setFilterType(EazyFileType::Unknown);
                m_fileBrowserPage->setLectureSeule(true);       // choisir seulement
                switchPage(5);
            });

    // SimulationPage : bouton Charger NC → ouvre le gestionnaire
    connect(m_simPage, &SimulationPage::requestOpenFile,
            this, [this](){
                m_previousPage = m_currentPage; // memoriser qu on vient de sim
                m_fileBrowserPage->setFilterType(EazyFileType::NC);
                m_fileBrowserPage->setLectureSeule(true);
                switchPage(5);
            });

    // ── Signaux SimulationPage ────────────────────────────────
    connect(m_simPage, &SimulationPage::loadEncRequested, this, [this](){
        // Ouvrir le gestionnaire de fichiers filtre sur .enc
        m_fileBrowserPage->setFilterType(EazyFileType::ENC);
        m_fileBrowserPage->setLectureSeule(true);
        m_previousPage = m_currentPage;     // le programme sera chargé DANS la simulation
        switchPage(5);
    });
    connect(m_simPage, &SimulationPage::cycleStartRequested, this, [this](){
        // Départ cycle : le programme doit être chargé ET confirmé par CNC12
        // (avant : chargement puis départ cycle 200 ms après, à l'aveugle).
        if (repriseBloqueDepart()) return;
        if (departApresStop()) return;
        const QString path = m_executionPage->currentNcPath();
        if (!path.isEmpty() && bridge && bridge->isLoaded()) {
            chargerDansCnc12(path, [this](bool ok){ if (ok) vcp->cycleStart(); });
        } else {
            vcp->cycleStart();
        }
    });
    connect(m_simPage, &SimulationPage::resetRequested,
            this, [this](){ vcp->reset(); });
    connect(m_simPage, &SimulationPage::gotoLineRequested,
            this, [this](int /*line*/){ /* TODO: bridge->gotoLine(line) */ });

    // Signal auto : ProgrammePage → ExecutionPage + SimulationPage
    // Déclenché à chaque modification de bloc si machine à l'arrêt
    connect(m_programmePage, &ProgrammePage::gCodeReady,
            this, &MainWindow::onGCodeReady);
    connect(m_programmePage, &ProgrammePage::simGCodeReady, this,
            [this](const QVector<BlockData> &blocks, const QVector<GCodeLine> &gcode, const QString &){
                if (!m_simPage) return;
                QString encPath = m_programmePage->currentEncPath();
                if (!memeProgramme(m_simPage->chemin(), encPath)) return;   // la simulation garde le sien
                QString ncDir = encPath.isEmpty() ? QString() : QFileInfo(encPath).absolutePath();
                m_simPage->setNomProgramme(QFileInfo(encPath).completeBaseName());
                m_simPage->load(blocks, gcode, ncDir);
            });

    // ── Base outils ───────────────────────────────────────────
    // 01/01/2027 : tools.json dans Documents\EazyNC (gardé d'une version à l'autre)
    const QString toolsJson = ToolDatabase::fichierCommun();
    ToolDatabase::instance().init(bridge, toolsJson);
    ToolDatabase::instance().load();

    // ── Connexion : UnitEditor → ToolTableDialog ─────────────
    connect(m_programmePage->unitEditor(),
            &UnitEditor::openToolTable,
            this, [this](bool byName) {
                openToolTableDialog(byName,
                                    [this](const ToolData &tool){
                                        m_programmePage->unitEditor()->applyToolData(tool);
                                    });
                // Tableau refermé : on revient aux softkeys du bloc (sinon
                // « Sélectionner dans tableau » restait affiché)
                QTimer::singleShot(150, this, [this]{
                    m_programmePage->unitEditor()->actualiserSoftkeys();
                });
            });



    // ── Signal softkeys contextuels de l'UnitEditor ──────────
    // Créer une page contextuelle dédiée dans softkeyStack
    m_ctxSoftkeyPage = new QWidget(this);
    m_ctxSoftkeyPage->setStyleSheet("QWidget { background: #D6D6D6; }");
    m_ctxSoftkeyLayout = new QHBoxLayout(m_ctxSoftkeyPage);
    m_ctxSoftkeyLayout->setContentsMargins(2,2,2,2);
    m_ctxSoftkeyLayout->setSpacing(3);
    ui->softkeyStack->addWidget(m_ctxSoftkeyPage);
    m_ctxSoftkeyPageIndex = ui->softkeyStack->indexOf(m_ctxSoftkeyPage);
    // Softkeys de la page Configuration : APRÈS la page contextuelle (la page
    // Fichiers utilise l'index 7 du softkeyStack)
    ui->softkeyStack->addWidget(m_configPage->softkeyBar());
    m_skIdxConfig = ui->softkeyStack->indexOf(m_configPage->softkeyBar());

    connect(m_programmePage->unitEditor(),
            SIGNAL(softkeyContextChanged(UnitEditor::SoftkeyContext,QStringList,int,QString)),
            this,
            SLOT(onUnitEditorSoftkeyContext(UnitEditor::SoftkeyContext,QStringList,int,QString)));

    // ── API D'ABORD (avant les connects qui l'utilisent) ─────
    vcp    = new VcpController(this);
    bridge = new CentroidBridgeWrapper(this);
    // 24/12/2026 : mode hors ligne (Configuration > Liaison CNC12) : EazyNC ne lance
    // pas CNC12 et ne s'y connecte pas (programmation, simulation, G-code seulement)
    // (main.cpp a pu demander « Hors ligne » au démarrage si CNC12 n'était pas lancé)
    const bool horsLigne = QSettings("EazyNC", "EazyNC").value("liaison/horsLigne", false).toBool()
                           || qApp->property("horsLigneSession").toBool();
    if (horsLigne) qDebug() << "[CNC12] mode hors ligne : pas de lancement ni de connexion";
    else bridge->init();
    // journal de diagnostic (fenêtres, jog, vitesses mesurées) : lecture seule
    Diagnostic::instance().demarrer(bridge, this);
    // Événements CNC12 -> page Exécution
    connect(bridge, &CentroidBridgeWrapper::messageCnc, this, [this](const QString &t) {
        m_msgParEvenements = true;
        ajouterMessageCnc(t);
    });
    connect(bridge, &CentroidBridgeWrapper::questionM2xx, this,
            [this](int codeM, int, const QString &t, bool attend) {
        afficherQuestionM2xx(codeM, t, attend);
        ajouterMessageCnc(QString("M%1 : %2").arg(codeM).arg(QString(t).replace("\\n", " ")));
    });
    connect(bridge, &CentroidBridgeWrapper::questionM2xxEffacee, this, [this] { fermerQuestionM2xx(); });
    // Ce que CNC12 exécute au niveau 0 : un programme, ou une commande (MDI,
    // origines, POM… : C:\cncm\system\command_file_*.txt)
    connect(bridge, &CentroidBridgeWrapper::ligneJob, this, [this](int, int niveau, const QString &f) {
        if (niveau != 0) return;
        // page d'où la commande est partie (Manuel ou MDI) : on y reste jusqu'à la fin
        if (m_jobNiveau0.isEmpty()) m_pageJob = (m_currentPage == 0 || m_currentPage == 3) ? m_currentPage : 3;
        m_jobNiveau0 = f;
    });
    connect(bridge, &CentroidBridgeWrapper::programmeTermine, this, [this](const QString &p) {
        m_jobNiveau0.clear();
        // 29/12/2026 : programme interrompu (Stop, TOOL CHECK…) : CNC12 dit
        // NO_JOB_RUNNING au lieu du nom du programme -> on regarde si Z monte
        if (p.trimmed().compare("NO_JOB_RUNNING", Qt::CaseInsensitive) == 0)
            m_abandonT = QDateTime::currentMSecsSinceEpoch();
        if (QFileInfo(p).fileName().startsWith("command_file", Qt::CaseInsensitive)) return;   // fin d'une commande MDI
        ajouterMessageCnc(TRF("Programme terminé : %1").arg(QFileInfo(p).fileName()));
    });
    connect(bridge, &CentroidBridgeWrapper::connexionPerdue, this, [this] {
        m_cncPerdu = true;
        ajouterMessageCnc(QString::fromUtf8("Connexion à CNC12 perdue — relancer EazyNC après CNC12"));
    });
    // CNC12 mis à jour depuis la dernière compilation ? (DLL d'EazyNC différente
    // de celle de CNC12) -> prévenir au lieu de se tromper sans rien dire.
    // Outils : relire la table CNC12 une fois connecté (CNC12 maître des hauteurs H)
    auto relireOutils = [this]() {
        ToolDatabase::instance().setBridge(bridge);
        ToolDatabase::instance().load();
    };
    auto verifierDllCnc12 = [this, relireOutils]() {
        relireOutils();
        auto empreinte = [](const QString &f) {
            QFile x(f);
            return x.open(QIODevice::ReadOnly) ? QCryptographicHash::hash(x.readAll(), QCryptographicHash::Md5) : QByteArray();
        };
        const QByteArray cnc = empreinte(Cnc12::chemin("CentroidAPI.dll"));
        const QByteArray nous = empreinte(QCoreApplication::applicationDirPath() + "/CentroidAPI.dll");
        if (!cnc.isEmpty() && cnc != nous)
            QTimer::singleShot(1500, this, [this]{
                QMessageBox::warning(this, "CNC12",
                    QString::fromUtf8("CNC12 a été mis à jour depuis la dernière compilation d'EazyNC.\n\n"
                                      "Recompile EazyNC pour reprendre la nouvelle CentroidAPI.dll, "
                                      "puis vérifie la liaison (DRO, chargement d'un programme)."));
            });
    };
    if (bridge->isLoaded()) {
        verifierDllCnc12();
    }
#ifdef WITH_CENTROID_API
    else if (!horsLigne) {
        // ── Démarrage auto de CNC12 ──────────────────────────────
        // CNC12 pas lancé -> on le lance (comme start.bat), puis on réessaie
        // la connexion toutes les 3 s en arrière-plan (max ~2 min) pour ne
        // pas figer EazyNC pendant que CNC12 démarre.
        auto connecteA = std::make_shared<qint64>(-1);   // ms depuis le lancement
        if (!CentroidBridgeWrapper::cnc12Lance() && CentroidBridgeWrapper::lancerCnc12()) {
            m_cnc12LanceParEazy = true;
            // CNC12 démarre en arrière-plan : EazyNC reste devant pendant le
            // démarrage (max 45 s, ou 8 s après la connexion).
            auto chrono = std::make_shared<QElapsedTimer>(); chrono->start();
            auto garde = new QTimer(this);
            garde->setInterval(300);
            connect(garde, &QTimer::timeout, this, [this, garde, chrono, connecteA]() {
                const qint64 t = chrono->elapsed();
                // CNC12 met parfois plus d'une minute à démarrer et prend le premier plan
                // quand sa fenêtre principale apparaît : on garde EazyNC devant jusqu'à
                // 20 s après la connexion (max 3 min)
                if (t > 180000 || (*connecteA >= 0 && t > *connecteA + 20000)) {
                    garde->stop(); garde->deleteLater(); return;
                }
                if (*connecteA < 0 && bridge->isLoaded()) *connecteA = t;
                CentroidBridgeWrapper::ramenerDevant(winId());
            });
            garde->start();
        }
        auto essais  = std::make_shared<int>(0);
        auto enCours = std::make_shared<bool>(false);
        auto minuteur = new QTimer(this);
        minuteur->setInterval(3000);
        connect(minuteur, &QTimer::timeout, this, [this, essais, enCours, minuteur, verifierDllCnc12]() {
            if (*enCours || bridge->isLoaded()) return;
            if (++*essais > 40) {
                minuteur->stop(); minuteur->deleteLater();
                qDebug() << "[CNC12] pas de connexion après 2 min";
                ajouterMessageCnc(QString::fromUtf8("CNC12 ne répond pas : relancer EazyNC une fois CNC12 démarré"));
                return;
            }
            *enCours = true;
            // 30/12/2026 : connexion ET premiers échanges dans ce fil (plus rien de
            // bloquant sur la fenêtre) ; 4 s d'attente quand le tuyau répond pour la
            // première fois : CNC12 vient d'être lancé et finit de démarrer.
            auto revs = std::make_shared<std::pair<int,int>>(-1, -1);
            auto veilleur = new QFutureWatcher<bool>(this);
            connect(veilleur, &QFutureWatcher<bool>::finished, this,
                    [this, veilleur, enCours, minuteur, verifierDllCnc12, revs]() {
                *enCours = false;
                const bool ok = veilleur->result();
                veilleur->deleteLater();
                if (!ok || bridge->isLoaded()) return;
                minuteur->stop(); minuteur->deleteLater();
                bridge->marquerConnecte(revs->first, revs->second);
                verifierDllCnc12();
                ajouterMessageCnc(QString::fromUtf8("CNC12 connecté"));
            });
            veilleur->setFuture(QtConcurrent::run([revs]() {
                if (!CentroidBridgeWrapper::essayerPipe()) return false;
                CentroidBridgeWrapper::preparerConnexion(&revs->first, &revs->second, 4000);
                return true;
            }));
        });
        minuteur->start();
    }
#endif
    state.load("CentroidBridgeState.dll");
    vcp->setApi(bridge);

    // ── État CNC12 : barre du haut + gestionnaire de fichiers ──
    // (les deux étiquettes affichaient un texte figé : « connexion… » en
    //  haut, « CNC12 connecté » en vert dans les fichiers, même sans machine)
    {
        auto chrono = std::make_shared<QElapsedTimer>(); chrono->start();
        auto majEtatCnc = [this, chrono, horsLigne]{
            const bool ok = bridge && bridge->isLoaded() && !m_cncPerdu;
#ifdef WITH_CENTROID_API
            const bool attente = !ok && !m_cncPerdu && !horsLigne && chrono->elapsed() < 125000;
#else
            const bool attente = false;
#endif
            QString txt, fond, bord;
            if (ok)           { txt = TRF("CNC12 connecté");     fond = "#00AA00"; bord = "#008800"; }
            else if (attente) { txt = TRF("CNC12 : connexion…"); fond = "#E08A00"; bord = "#B06A00"; }
            else if (horsLigne) { txt = TRF("Hors ligne (sans CNC12)"); fond = "#3060A0"; bord = "#204880"; }
            else              { txt = TRF("CNC12 non connecté"); fond = "#808080"; bord = "#606060"; }
            const QString st = QString("color:#FFFFFF;font-size:9pt;font-weight:bold;background-color:%1;"
                                       "border:1px solid %2;padding:2px 8px;margin:2px 4px;").arg(fond, bord);
            QList<QLabel*> lbls{ ui->lblConnectionStatus };
            if (m_fileBrowserPage) lbls << m_fileBrowserPage->findChild<QLabel*>("lblConnStatus");
            for (QLabel *l : lbls) {
                if (!l || l->text() == txt) continue;
                l->setText(txt); l->setStyleSheet(st);
            }
        };
        majEtatCnc();
        auto t = new QTimer(this);
        connect(t, &QTimer::timeout, this, majEtatCnc);
        t->start(1000);
    }

    // ── NAVIGATION ───────────────────────────────────────────
    setupNavigation();
    setupSoftkeys();
    setupVcp();
    setupMdi();
    setupDroButtons();

    // ── ICÔNES ───────────────────────────────────────────────
    setFullIcon(ui->btnSpindleStart, ":/icons/broche_marche.png", QSize(98,98));
    setFullIcon(ui->btnSpindleStop,  ":/icons/broche_stop.png",   QSize(98,98));
    setFullIcon(ui->btnCycleStart,   ":/icons/cycle_go.png",      QSize(129,128));
    setFullIcon(ui->btnCycleStop,    ":/icons/cycle_red.png",      QSize(129,128));

    // ── DIALS ────────────────────────────────────────────────
    ui->dialFeedOverride->setStyleSheet(DIAL_STYLE);
    ui->dialFeedOverride->setRange(0, 200);
    ui->dialFeedOverride->setValue(100);
    ui->dialFeedOverride->setNotchesVisible(true);
    ui->dialFeedOverride->setNotchTarget(10.0);

    ui->dialSpindleOverride->setStyleSheet(DIAL_STYLE);
    ui->dialSpindleOverride->setRange(0, 200);
    ui->dialSpindleOverride->setValue(100);
    ui->dialSpindleOverride->setNotchesVisible(true);
    ui->dialSpindleOverride->setNotchTarget(10.0);

    ui->dialMdiFeedOverride->setStyleSheet(DIAL_STYLE);
    ui->dialMdiFeedOverride->setRange(0, 200);
    ui->dialMdiFeedOverride->setValue(100);
    ui->dialMdiSpindleOverride->setStyleSheet(DIAL_STYLE);
    ui->dialMdiSpindleOverride->setRange(0, 200);
    ui->dialMdiSpindleOverride->setValue(100);
    // 22/12/2026 : pupitre MDI réduit aux variateurs de broche et d'avance
    // (− / + et pourcentage, gros boutons pour le tactile). Le jog, M3/M4,
    // marche/arrêt broche et les potards sont dans le Mode manuel.
    // On garde HOLD (pause des axes) et RESET : sans eux, rien n'arrêterait
    // une ligne MDI lancée depuis cette page.
    for (QWidget *w : std::initializer_list<QWidget *>{
             ui->dialMdiSpindleOverride, ui->dialMdiFeedOverride,
             ui->btnMdiSpindleCW, ui->btnMdiSpindleCCW, ui->btnMdiSpindleAutoMan,
             ui->btnMdiSpindleStart, ui->btnMdiSpindleStop,
             ui->btnMdiJogYPlus, ui->btnMdiJogZPlus, ui->btnMdiJogXMinus, ui->btnMdiJogXPlus,
             ui->btnMdiJogYMinus, ui->btnMdiJogZMinus, ui->btnMdiJogX1, ui->btnMdiJogX10,
             ui->btnMdiJogX100, ui->btnMdiJogIncCont, ui->btnMdiJogRapid, ui->btnMdiJogMPG,
             ui->btnMdiCycleStart, ui->btnMdiCycleStop })
        if (w) w->hide();
    for (QWidget *w : std::initializer_list<QWidget *>{
             ui->btnMdiSpindleMinus, ui->btnMdiSpindlePlus, ui->btnMdiFeedMinus, ui->btnMdiFeedPlus,
             ui->btnMdiFeedHold, ui->btnMdiCycleReset })
        if (w) {
            // le thème impose « min-height:22px » : la hauteur passe par le style
            w->setStyleSheet("QPushButton{min-height:60px;font-size:14pt;}");
            w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        }
    // Titre « 100 % AVANCE OVR » au-dessus de F− / F+ (dans le .ui il était dessous,
    // et F− / F+ semblaient faire partie de la broche)
    if (ui->btnMdiFeedMinus && ui->lblMdiDialFeed && ui->btnMdiFeedMinus->parentWidget()) {
        // Cherche, dans tout l'arbre des layouts, la boîte qui contient les deux rangées
        std::function<QBoxLayout *(QLayout *)> chercher = [&](QLayout *l) -> QBoxLayout * {
            if (!l) return nullptr;
            auto *vb = qobject_cast<QBoxLayout *>(l);
            if (vb) {
                int iB = -1, iT = -1;
                for (int i = 0; i < vb->count(); ++i) {
                    QLayoutItem *it = vb->itemAt(i);
                    QLayout *sl = it->layout();
                    if (it->widget() == ui->btnMdiFeedMinus || (sl && sl->indexOf(ui->btnMdiFeedMinus) >= 0)) iB = i;
                    if (it->widget() == ui->lblMdiDialFeed || (sl && sl->indexOf(ui->lblMdiDialFeed) >= 0)) iT = i;
                }
                if (iB >= 0 && iT > iB) {
                    QLayoutItem *titre = vb->takeAt(iT);
                    vb->insertItem(iB, titre);
                    vb->insertSpacing(iB, 14);              // sépare broche et avance
                    return vb;
                }
            }
            for (int i = 0; i < l->count(); ++i)
                if (QBoxLayout *r = chercher(l->itemAt(i)->layout())) return r;
            return nullptr;
        };
        for (QWidget *w = ui->btnMdiFeedMinus->parentWidget(); w; w = w->parentWidget())
            if (chercher(w->layout())) break;
    }
    for (QLabel *l : { ui->lblMdiDialSpindle, ui->lblMdiDialFeed })
        if (l) l->setStyleSheet("QLabel{font-size:18pt;font-weight:900;color:#3a8f34;background:transparent;}");

    connect(ui->dialFeedOverride, &QDial::valueChanged, this, [this](int val) {
        QString c = (val<=50)?"#d06010":(val<=100)?"#3a8f34":"#c02020";
        ui->lblDialFeed->setText(QString("%1%").arg(val));
        Theme::poser(ui->lblDialFeed, QString("QLabel{color:%1;font-size:16pt;font-weight:900;background:transparent;}").arg(c));
    });
    connect(ui->dialSpindleOverride, &QDial::valueChanged, this, [this](int val) {
        QString c = (val<=50)?"#d06010":(val<=100)?"#3a8f34":"#c02020";
        ui->lblDialSpindle->setText(QString("%1%").arg(val));
        Theme::poser(ui->lblDialSpindle, QString("QLabel{color:%1;font-size:16pt;font-weight:900;background:transparent;}").arg(c));
    });

    // ── PAGE MODE MANUEL : mise en page ──────────────────────
    construirePageManuel();
    construirePageMdi();
    // boutons VCP de Centroid posés sur Manuel / MDI (Configuration → Disposition)
    for (PageModulable *pg : { m_pageManuel, m_pageMdi }) {
        if (!pg) continue;
        connect(pg, &PageModulable::boutonVcp, this, [this](int code, bool appui, bool jogAxe){
            if (code == VcpEvent::CYCLE_STOP) {             // Stop de Centroid = notre stop
                if (appui) arretProgramme();
                return;
            }
            // 25/12/2026 : Départ cycle posé sur Manuel / MDI ne lance rien : on va
            // sur la page Exécution, qui montre le programme chargé ; on le lance là
            if (code == VcpEvent::CYCLE_START && appui && validerQuestionM2xx("CYCLE START du VCP")) return;
            if (code == VcpEvent::CYCLE_START && m_currentPage == 3) {
                // 25/12/2026 : sur la page MDI, Départ cycle = « Exécuter ligne » du
                // programme MDI (comme le ▶ départ de la page MDI) : il ne lance
                // jamais le programme chargé. Programme en arrêt avance : il ne
                // le reprend pas d'ici, il bascule sur Exécution (cas ci-dessous)
                if (!appui) return;
                if (commandeEnCours()) {                       // ligne MDI en pause : on la reprend
                    CrashHandler::journal("Depart cycle (bouton Centroid) sur la page MDI : reprise de la commande");
                    vcp->cycleStart();
                    return;
                }
                if (!(bridge && bridge->isLoaded() && bridge->programmeEnCours())) {
                    CrashHandler::journal("Depart cycle (bouton Centroid) sur la page MDI : ligne MDI");
                    if (m_mdi) m_mdi->executerLigne();
                    return;
                }
            }
            if (code == VcpEvent::CYCLE_START) {
                if (!appui) return;
                if (commandeEnCours()) {                       // commande (POM, MDI…) en pause : reprise
                    CrashHandler::journal("Depart cycle (bouton Centroid) : reprise de la commande en cours");
                    vcp->cycleStart();
                    return;
                }
                CrashHandler::journal(QString("Depart cycle (bouton Centroid) sur la page %1 : refuse, bascule sur Execution")
                                          .arg(m_currentPage == 3 ? "MDI" : "Manuel"));
                switchPage(2);
                const QString prog = (bridge && bridge->isLoaded()) ? QFileInfo(bridge->programmeCharge()).fileName() : QString();
                alerte(QString::fromUtf8("EazyNC : Départ cycle demandé hors de la page Exécution — rien n'est lancé. "
                                                    "Vérifie le programme%1 et appuie sur Départ ici pour le lancer.")
                                      .arg(prog.isEmpty() ? QString() : QString::fromUtf8(" « %1 »").arg(prog)));
                return;
            }
            vcp->boutonVcp(code, appui, jogAxe);
        });
        connect(pg, &PageModulable::macroVcp, this, [this](const QString &m){
            sendCommand(QString("G65 \"%1\"").arg(m));
        });
    }

    // ── ÉTAT INITIAL ─────────────────────────────────────────
    refreshIncCont();
    refreshLentRapide();
    refreshManAuto();
    refreshJogSteps();

    if (ui->gaugeSpindleSpeed) {
        ui->gaugeSpindleSpeed->setMinimum(0);
        ui->gaugeSpindleSpeed->setMaximum(200);
        ui->gaugeSpindleSpeed->setValue(100);
    }

    // ── TIMER ─────────────────────────────────────────────────
    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateDisplay);
    timer->start(100);

    // ── Mesure de réactivité (25/12/2026) : retard de la boucle d'événements par
    // page. Un appui de bouton attend que la boucle soit libre ; si une page la
    // tient (dessin 3D, lectures CNC12…), le bouton répond en retard.
    {
        auto *sonde = new QTimer(this);
        sonde->setTimerType(Qt::PreciseTimer);
        auto *chrono = new QElapsedTimer; chrono->start();
        struct Stat { qint64 n = 0, somme = 0, maxi = 0, lents = 0; };
        auto *stats = new QHash<int, Stat>;
        auto *bilan = new QElapsedTimer; bilan->start();
        connect(sonde, &QTimer::timeout, this, [this, chrono, stats, bilan] {
            const qint64 retard = qMax<qint64>(0, chrono->restart() - 20);
            Stat &s = (*stats)[m_currentPage];
            ++s.n; s.somme += retard; s.maxi = qMax(s.maxi, retard); if (retard > 50) ++s.lents;
            if (bilan->elapsed() < 5000) return;
            bilan->restart();
            static const char *noms[] = {"Manuel", "Programme", "Execution", "MDI", "Simulation", "Fichiers"};
            for (auto it = stats->begin(); it != stats->end(); ++it) {
                if (!it->n) continue;
                const QString nom = (it.key() >= 0 && it.key() < 6) ? noms[it.key()] : QString::number(it.key());
                CrashHandler::journal(QString("Reactivite page %1 : retard moyen %2 ms, maxi %3 ms, %4 blocages > 50 ms sur %5 mesures | affichage moy %6 ms")
                                          .arg(nom).arg(double(it->somme) / it->n, 0, 'f', 1).arg(it->maxi)
                                          .arg(it->lents).arg(it->n).arg(m_dureeAffMoy, 0, 'f', 1));
            }
            stats->clear();
        });
        sonde->start(20);
    }

    // DRO rapides : positions seules, ~40 fois par seconde (le reste à 10/s)
    m_droTimer = new QTimer(this);
    m_droTimer->setTimerType(Qt::PreciseTimer);
    connect(m_droTimer, &QTimer::timeout, this, &MainWindow::refreshDroRapide);
    m_droTimer->start(25);

    // Origine active (nom du tableau des origines) : 1 fois par seconde
    {
        auto *tOrig = new QTimer(this);
        connect(tOrig, &QTimer::timeout, this, &MainWindow::majOrigineActive);
        tOrig->start(1000);
    }

    // Infos en haut à droite : largeur fixe, sinon quand l'avance passe de
    // « 0 » à « 3200 » le texte s'élargit et pousse les onglets
    {
        const QFontMetrics fm(ui->lblTopFeed->font());
        ui->lblTopTool->setFixedWidth(fm.horizontalAdvance("T999") + 12);
        ui->lblTopFeed->setFixedWidth(fm.horizontalAdvance("F: 99999 mm/m") + 12);
        ui->lblTopSpindle->setFixedWidth(fm.horizontalAdvance("S: 99999 rpm") + 12);
        for (QLabel *l : { ui->lblTopTool, ui->lblTopFeed, ui->lblTopSpindle })
            l->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
    // 30/12/2026 (Jb) : T / F / S en haut ne servaient à rien (déjà sur les pages) :
    // le logo complet d'EazySmartNC à leur place
    if (auto *lay = qobject_cast<QBoxLayout*>(ui->lblTopTool->parentWidget()->layout())) {
        const int idx = lay->indexOf(ui->lblTopTool);
        if (idx >= 0) {
            auto *logo = new QLabel(ui->lblTopTool->parentWidget());
            logo->setObjectName("logoBandeau");
            const int h = 50;
            QPixmap pm(":/icons/eazysmartnc-bandeau.png");
            const qreal dpr = devicePixelRatioF();
            pm = pm.scaledToHeight(qRound(h * dpr), Qt::SmoothTransformation);
            pm.setDevicePixelRatio(dpr);
            logo->setPixmap(pm);
            logo->setFixedHeight(h);
            logo->setStyleSheet("background:transparent;border:none;");
            logo->setToolTip("EazySmartNC");
            lay->insertWidget(idx, logo);
            lay->insertSpacing(idx + 1, 12);
        }
    }
    for (QLabel *l : { ui->lblTopTool, ui->lblTopFeed, ui->lblTopSpindle }) l->hide();

    // Bouton mode clair / sombre, au bout des onglets
    if (auto *lay = qobject_cast<QBoxLayout*>(ui->tabFichiers->parentWidget()->layout())) {
        m_btnTheme = new QToolButton(ui->tabFichiers->parentWidget());
        m_btnTheme->setFocusPolicy(Qt::NoFocus);
        m_btnTheme->setFixedWidth(150);         // le texte change : largeur fixe, les onglets ne bougent pas
        lay->insertWidget(lay->indexOf(ui->tabFichiers) + 1, m_btnTheme);
        connect(m_btnTheme, &QToolButton::clicked, this, [this]{ Theme::setSombre(!Theme::sombre()); appliquerTheme(); });
        m_btnConfig = new QToolButton(ui->tabFichiers->parentWidget());
        m_btnConfig->setFocusPolicy(Qt::NoFocus);
        m_btnConfig->setFixedWidth(160);
        m_btnConfig->setText(QString::fromUtf8("⚙ Configuration"));
        lay->insertWidget(lay->indexOf(m_btnTheme) + 1, m_btnConfig);
        connect(m_btnConfig, &QToolButton::clicked, this, [this]{ ouvrirConfiguration(); });
    }

    switchPage(0);
    appliquerTheme();

    // Chaque page reprend son dernier programme (rien n'est envoyé en départ cycle)
    QTimer::singleShot(0, this, [this]{
        const QString prog = Recents::dernier("programme");
        if (!prog.isEmpty()) m_programmePage->loadEncFile(prog);
        const QString sim = Recents::dernier("simulation");
        if (!sim.isEmpty() && m_simPage) m_simPage->loadNcFile(sim);
        const QString exe = Recents::dernier("execution");
        if (!exe.isEmpty()) m_executionPage->loadRawFile(exe);
    });
}

// Le .nc d'une page est-il celui du .enc donné ? (même dossier, même nom)
bool MainWindow::memeProgramme(const QString &nc, const QString &enc)
{
    if (nc.isEmpty() || enc.isEmpty()) return false;
    const QFileInfo fn(nc), fe(enc);
    return fn.absolutePath().compare(fe.absolutePath(), Qt::CaseInsensitive) == 0
        && fn.completeBaseName().compare(fe.completeBaseName(), Qt::CaseInsensitive) == 0;
}

// Quitter EazyNC ferme aussi CNC12 (proprement, comme sa croix).
// Refusé si un programme tourne : on ne coupe pas la machine en plein usinage.
void MainWindow::closeEvent(QCloseEvent *e)
{
#ifdef WITH_CENTROID_API
    if (CentroidBridgeWrapper::cnc12Lance()) {
        if (bridge && bridge->isLoaded() && bridge->programmeEnCours()) {
            QMessageBox::warning(this, "EazyNC",
                QString::fromUtf8("Un programme est en cours dans CNC12.\nArrête-le avant de quitter EazyNC."));
            e->ignore();
            return;
        }
        if (bridge) bridge->manivelleTourneePlc(false, 0.0);
        // 28/12/2026 : jamais de programme de reprise laissé dans CNC12 (rallumé
        // seul, CNC12 le garderait chargé et un Départ repartirait dans la matière)
        if (bridge && bridge->isLoaded() && estFichierReprise(bridge->programmeCharge())) {
            const QString reprise = bridge->programmeCharge();
            const QString origine = programmeOrigine(reprise);
            QString err;
            bool charge = false;
            if (QFileInfo::exists(origine) && bridge->envoyerProgramme(origine, &err)) {
                QElapsedTimer t; t.start();
                const QString cible = CentroidBridgeWrapper::cheminCnc(origine);
                while (t.elapsed() < 8000 && !charge) {
                    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents, 100);
                    QThread::msleep(100);
                    charge = bridge->programmeCharge().compare(cible, Qt::CaseInsensitive) == 0;
                }
            }
            const bool efface = QFile::remove(reprise);
            CrashHandler::journal(QString("Quitter : programme de reprise %1 -> origine %2 chargee %3, reprise effacee %4")
                                  .arg(reprise, origine).arg(charge).arg(efface));
        }
        if (CentroidBridgeWrapper::lanceParQtCreator()) {
            CrashHandler::journal("Quitter EazyNC : lance depuis Qt Creator, CNC12 reste ouvert");
        } else {
            CrashHandler::journal("Quitter EazyNC : fermeture de CNC12 demandee");
            CentroidBridgeWrapper::fermerCnc12();
        }
    }
#endif
    e->accept();
}

MainWindow::~MainWindow()
{
    if (m_mpgTourne) m_mpgTourne->rendre(QString());   // MpgClient relancé, boucle arrêtée
    if (bridge) bridge->manivelleTourneePlc(false, 0.0);   // manivelle tournée PLC coupée
    if (bridge && bridge->isLoaded()) bridge->ecrireSkinMot(11, 0);   // feu vert : plus d'avis, CNC12 normal
    delete ui;
}

// ═════════════════════════════════════════════════════════════
//  PAGE MODE MANUEL — mise en page
//  Gauche : un cadre par axe (pièce en gros, machine et reste),
//           outil / avance / broche, messages CNC12 (une seule zone).
//  Droite : pupitre par blocs (Broche, Déplacement, Avance, Cycle).
//  Les widgets du .ui sont gardés (mêmes connexions), seulement rangés.
// ═════════════════════════════════════════════════════════════
namespace {
const char *VERT   = "#A6CE39";     // thème : vert du site (actif)
const char *ROUGE  = "#E24B4A";
const char *ORANGE = "#FF9A2E";     // thème : orange de « Générer G-code »
const char *BLEU   = "#378ADD";

const QString STYLE_JAUGE_VERTE =
    "QProgressBar{background:#FFFFFF;border:1px solid #808080;border-radius:3px;}"
    "QProgressBar::chunk{background:#3a8f34;border-radius:2px;}";

// Une ligne « en grand » : titre vert, valeur (S … / F …), pourcentage à
// droite et barre du pourcentage dessous. Retourne la ligne suivante.
static int grosBrocheAvance(QWidget *p, QGridLayout *g, int ligne, const QString &titre,
                            QLabel *&val, QLabel *&pct, QProgressBar *&bar, int taille)
{
    const QString mono = "'IBM Plex Mono','Consolas','Courier New',monospace";
    auto *t = new QLabel(titre, p);
    t->setStyleSheet("QLabel{color:#3a8f34;font-weight:bold;font-size:9pt;background:transparent;border:none;}");
    val = new QLabel(p);
    val->setStyleSheet(QString("QLabel{font-family:%1;font-size:%2pt;font-weight:bold;color:#13263A;"
                               "background:transparent;border:none;}").arg(mono).arg(taille));
    pct = new QLabel("100%", p);
    pct->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    pct->setStyleSheet("QLabel{font-size:16pt;font-weight:900;color:#3a8f34;background:transparent;border:none;}");
    bar = new QProgressBar(p);
    bar->setRange(0, 200);
    bar->setValue(100);
    bar->setTextVisible(false);
    bar->setFixedHeight(16);
    bar->setStyleSheet(STYLE_JAUGE_VERTE);
    g->addWidget(t, ligne++, 0, 1, 2);
    auto *h = new QHBoxLayout; h->addWidget(val, 1); h->addWidget(pct);
    g->addLayout(h, ligne++, 0, 1, 2);
    g->addWidget(bar, ligne++, 0, 1, 2);
    return ligne;
}

// Même chose en éléments séparés (pages réglables) : titre + valeur + %, puis la barre.
// La valeur prend la taille de sa case (police auto).
static QWidget *grosValeur(QWidget *p, const QString &titre, QLabel *&val, QLabel *&pct)
{
    const QString mono = "'IBM Plex Mono','Consolas','Courier New',monospace";
    auto *w = new QWidget(p);
    auto *v = new QVBoxLayout(w); v->setContentsMargins(4, 0, 4, 0); v->setSpacing(0);
    auto *t = new QLabel(titre, w);
    t->setStyleSheet("QLabel{color:#3a8f34;font-weight:bold;font-size:9pt;background:transparent;border:none;}");
    val = new QLabel(w);
    val->setStyleSheet(QString("QLabel{font-family:%1;font-weight:bold;color:#13263A;"
                               "background:transparent;border:none;}").arg(mono));
    val->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    pct = new QLabel("100%", w);
    pct->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    pct->setStyleSheet("QLabel{font-size:16pt;font-weight:900;color:#3a8f34;background:transparent;border:none;}");
    auto *h = new QHBoxLayout; h->setSpacing(6); h->addWidget(val, 1); h->addWidget(pct);
    v->addWidget(t);
    v->addLayout(h, 1);
    policeAutoLabel(val, 0.8, "S 24000 tr/min");
    return w;
}

static QWidget *grosBarre(QWidget *p, QProgressBar *&bar)
{
    bar = new QProgressBar(p);
    bar->setRange(0, 200);
    bar->setValue(100);
    bar->setTextVisible(false);
    bar->setStyleSheet(STYLE_JAUGE_VERTE);
    return bar;
}

QString styleBouton(const char *couleur, bool allume, int taille = 9)
{
    QString fond = "#EBEBEB", texte = "#202020", bord = "#8A8A8A";
    if (allume && couleur) {
        fond = couleur;
        texte = (QString(couleur) == ORANGE) ? "#2A1500" : (QString(couleur) == VERT) ? "#1E2A0A" : "#FFFFFF";
        bord = QColor(couleur).darker(140).name();
    }
    return QString("QPushButton,QToolButton{background:%1;color:%2;border:1px solid %3;border-radius:5px;"
                   "font-weight:bold;font-size:%4pt;padding:3px;}"
                   "QPushButton:hover,QToolButton:hover{border:1px solid #000000;}"
                   "QPushButton:pressed,QToolButton:pressed{background:#C8C8C8;}")
        .arg(fond, texte, bord).arg(taille);
}

QFrame *cadreVert(QWidget *parent, const QString &titre, QLayout *contenu)
{
    auto *f = new QFrame(parent);
    f->setObjectName("cadreManuel");
    f->setStyleSheet("QFrame#cadreManuel{background:#F4F4F4;border:2px solid #3a8f34;border-radius:6px;}");
    auto *v = new QVBoxLayout(f);
    v->setContentsMargins(8, 4, 8, 6);
    v->setSpacing(4);
    if (!titre.isEmpty()) {
        auto *t = new QLabel(titre, f);
        t->setStyleSheet("QLabel{color:#3a8f34;font-weight:bold;font-size:9pt;background:transparent;border:none;}");
        v->addWidget(t);
    }
    v->addLayout(contenu);
    return f;
}

// Icônes des boutons doubles LENT / RAPIDE (dessins EazyNC) : tortue et lièvre
QIcon iconeSvg(const char *svg, const QString &couleur = "#2b2b2b")
{
    QSvgRenderer r{QByteArray(svg).replace("#2b2b2b", couleur.toLatin1())};
    const QSize t = (r.viewBoxF().size() * 3).toSize();   // garde les proportions du dessin
    QPixmap pm(t.isValid() ? t : QSize(96, 60));
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    r.render(&p);
    return QIcon(pm);
}
const char *SVG_TORTUE =
    "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 40'>"
    "<path d='M8 29 Q11 9 31 8 Q50 8 54 29 Z' fill='#2b2b2b'/>"
    "<path d='M16 28 Q19 16 31 15 Q43 16 46 28 M31 15 L31 28 M21 21 L41 21' stroke='#EBEBEB' stroke-width='1.6' fill='none'/>"
    "<circle cx='58' cy='25' r='5' fill='#2b2b2b'/>"
    "<rect x='13' y='28' width='6' height='7' rx='2' fill='#2b2b2b'/>"
    "<rect x='42' y='28' width='6' height='7' rx='2' fill='#2b2b2b'/>"
    "<path d='M8 27 L2 30 L8 30 Z' fill='#2b2b2b'/></svg>";
const char *SVG_LIEVRE =
    "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 40'>"
    "<path d='M2 14 L12 14 M0 21 L10 21 M3 28 L12 28' stroke='#2b2b2b' stroke-width='2' stroke-linecap='round'/>"
    "<ellipse cx='32' cy='25' rx='15' ry='8' fill='#2b2b2b' transform='rotate(-10 32 25)'/>"
    "<circle cx='49' cy='16' r='6' fill='#2b2b2b'/>"
    "<ellipse cx='44' cy='6' rx='2.6' ry='8' fill='#2b2b2b' transform='rotate(-35 44 6)'/>"
    "<ellipse cx='48' cy='5' rx='2.6' ry='8' fill='#2b2b2b' transform='rotate(-20 48 5)'/>"
    "<circle cx='17' cy='21' r='3.5' fill='#2b2b2b'/>"
    "<path d='M20 29 L8 35 L11 37 L24 32 Z' fill='#2b2b2b'/>"
    "<path d='M40 29 L52 34 L50 36 L37 32 Z' fill='#2b2b2b'/>"
    "<circle cx='51' cy='15' r='1.2' fill='#EBEBEB'/></svg>";

// Icônes x1 / x10 / x100 : vague serrée = lent, vague large = rapide (esprit TNC)
const char *SVG_X1   = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 24'><polyline points='2.0,12.0 2.5,10.4 3.0,9.0 3.5,7.8 4.0,6.8 4.5,6.2 5.0,6.0 5.5,6.2 6.0,6.8 6.5,7.8 7.0,9.0 7.5,10.4 8.0,12.0 8.5,13.6 9.0,15.0 9.5,16.2 10.0,17.2 10.5,17.8 11.0,18.0 11.5,17.8 12.0,17.2 12.5,16.2 13.0,15.0 13.5,13.6 14.0,12.0 14.5,10.4 15.0,9.0 15.5,7.8 16.0,6.8 16.5,6.2 17.0,6.0 17.5,6.2 18.0,6.8 18.5,7.8 19.0,9.0 19.5,10.4 20.0,12.0 20.5,13.6 21.0,15.0 21.5,16.2 22.0,17.2 22.5,17.8 23.0,18.0 23.5,17.8 24.0,17.2 24.5,16.2 25.0,15.0 25.5,13.6 26.0,12.0 26.5,10.4 27.0,9.0 27.5,7.8 28.0,6.8 28.5,6.2 29.0,6.0 29.5,6.2 30.0,6.8 30.5,7.8 31.0,9.0 31.5,10.4 32.0,12.0 32.5,13.6 33.0,15.0 33.5,16.2 34.0,17.2 34.5,17.8 35.0,18.0 35.5,17.8 36.0,17.2 36.5,16.2 37.0,15.0 37.5,13.6 38.0,12.0 38.5,10.4 39.0,9.0 39.5,7.8 40.0,6.8 40.5,6.2 41.0,6.0 41.5,6.2 42.0,6.8 42.5,7.8 43.0,9.0 43.5,10.4 44.0,12.0 44.5,13.6 45.0,15.0 45.5,16.2 46.0,17.2 46.5,17.8 47.0,18.0 47.5,17.8 48.0,17.2 48.5,16.2 49.0,15.0 49.5,13.6 50.0,12.0 50.5,10.4 51.0,9.0 51.5,7.8 52.0,6.8 52.5,6.2 53.0,6.0 53.5,6.2 54.0,6.8 54.5,7.8 55.0,9.0 55.5,10.4 56.0,12.0 56.5,13.6 57.0,15.0 57.5,16.2 58.0,17.2 58.5,17.8 59.0,18.0 59.5,17.8 60.0,17.2 60.5,16.2 61.0,15.0 61.5,13.6 62.0,12.0' fill='none' stroke='#2b2b2b' stroke-width='2.6' stroke-linejoin='round' stroke-linecap='round'/></svg>";
const char *SVG_X10  = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 24'><polyline points='2.0,12.0 2.5,11.2 3.0,10.4 3.5,9.7 4.0,9.0 4.5,8.3 5.0,7.8 5.5,7.2 6.0,6.8 6.5,6.5 7.0,6.2 7.5,6.1 8.0,6.0 8.5,6.1 9.0,6.2 9.5,6.5 10.0,6.8 10.5,7.2 11.0,7.8 11.5,8.3 12.0,9.0 12.5,9.7 13.0,10.4 13.5,11.2 14.0,12.0 14.5,12.8 15.0,13.6 15.5,14.3 16.0,15.0 16.5,15.7 17.0,16.2 17.5,16.8 18.0,17.2 18.5,17.5 19.0,17.8 19.5,17.9 20.0,18.0 20.5,17.9 21.0,17.8 21.5,17.5 22.0,17.2 22.5,16.8 23.0,16.2 23.5,15.7 24.0,15.0 24.5,14.3 25.0,13.6 25.5,12.8 26.0,12.0 26.5,11.2 27.0,10.4 27.5,9.7 28.0,9.0 28.5,8.3 29.0,7.8 29.5,7.2 30.0,6.8 30.5,6.5 31.0,6.2 31.5,6.1 32.0,6.0 32.5,6.1 33.0,6.2 33.5,6.5 34.0,6.8 34.5,7.2 35.0,7.8 35.5,8.3 36.0,9.0 36.5,9.7 37.0,10.4 37.5,11.2 38.0,12.0 38.5,12.8 39.0,13.6 39.5,14.3 40.0,15.0 40.5,15.7 41.0,16.2 41.5,16.8 42.0,17.2 42.5,17.5 43.0,17.8 43.5,17.9 44.0,18.0 44.5,17.9 45.0,17.8 45.5,17.5 46.0,17.2 46.5,16.8 47.0,16.2 47.5,15.7 48.0,15.0 48.5,14.3 49.0,13.6 49.5,12.8 50.0,12.0 50.5,11.2 51.0,10.4 51.5,9.7 52.0,9.0 52.5,8.3 53.0,7.8 53.5,7.2 54.0,6.8 54.5,6.5 55.0,6.2 55.5,6.1 56.0,6.0 56.5,6.1 57.0,6.2 57.5,6.5 58.0,6.8 58.5,7.2 59.0,7.8 59.5,8.3 60.0,9.0 60.5,9.7 61.0,10.4 61.5,11.2 62.0,12.0' fill='none' stroke='#2b2b2b' stroke-width='2.6' stroke-linejoin='round' stroke-linecap='round'/></svg>";
const char *SVG_X100 = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 24'><polyline points='2.0,12.0 2.5,11.6 3.0,11.2 3.5,10.9 4.0,10.5 4.5,10.1 5.0,9.8 5.5,9.4 6.0,9.1 6.5,8.8 7.0,8.5 7.5,8.2 8.0,7.9 8.5,7.6 9.0,7.4 9.5,7.1 10.0,6.9 10.5,6.7 11.0,6.6 11.5,6.4 12.0,6.3 12.5,6.2 13.0,6.1 13.5,6.0 14.0,6.0 14.5,6.0 15.0,6.0 15.5,6.0 16.0,6.1 16.5,6.2 17.0,6.3 17.5,6.4 18.0,6.6 18.5,6.7 19.0,6.9 19.5,7.1 20.0,7.4 20.5,7.6 21.0,7.9 21.5,8.2 22.0,8.5 22.5,8.8 23.0,9.1 23.5,9.4 24.0,9.8 24.5,10.1 25.0,10.5 25.5,10.9 26.0,11.2 26.5,11.6 27.0,12.0 27.5,12.4 28.0,12.8 28.5,13.1 29.0,13.5 29.5,13.9 30.0,14.2 30.5,14.6 31.0,14.9 31.5,15.2 32.0,15.5 32.5,15.8 33.0,16.1 33.5,16.4 34.0,16.6 34.5,16.9 35.0,17.1 35.5,17.3 36.0,17.4 36.5,17.6 37.0,17.7 37.5,17.8 38.0,17.9 38.5,18.0 39.0,18.0 39.5,18.0 40.0,18.0 40.5,18.0 41.0,17.9 41.5,17.8 42.0,17.7 42.5,17.6 43.0,17.4 43.5,17.3 44.0,17.1 44.5,16.9 45.0,16.6 45.5,16.4 46.0,16.1 46.5,15.8 47.0,15.5 47.5,15.2 48.0,14.9 48.5,14.6 49.0,14.2 49.5,13.9 50.0,13.5 50.5,13.1 51.0,12.8 51.5,12.4 52.0,12.0 52.5,11.6 53.0,11.2 53.5,10.9 54.0,10.5 54.5,10.1 55.0,9.8 55.5,9.4 56.0,9.1 56.5,8.8 57.0,8.5 57.5,8.2 58.0,7.9 58.5,7.6 59.0,7.4 59.5,7.1 60.0,6.9 60.5,6.7 61.0,6.6 61.5,6.4 62.0,6.3' fill='none' stroke='#2b2b2b' stroke-width='2.6' stroke-linejoin='round' stroke-linecap='round'/></svg>";

// Moitié gauche / droite d'un bouton double : coins arrondis côté extérieur seulement
QString styleMoitie(const char *couleur, bool allume, bool gauche)
{
    return styleBouton(couleur, allume, 9) + (gauche
        ? "QPushButton{border-top-right-radius:0px;border-bottom-right-radius:0px;border-right:none;}"
        : "QPushButton{border-top-left-radius:0px;border-bottom-left-radius:0px;}");
}

// Carré coupé en diagonale au centre de la croix X / Y : tortue en haut à gauche
// (jog lent, allumée en vert), lièvre en bas à droite (jog rapide, allumé en
// orange). Un clic sur l'une ou l'autre moitié bascule le mode.
class BoutonDiagonal : public QWidget
{
public:
    std::function<void(bool rapide)> clic;
    explicit BoutonDiagonal(QWidget *p) : QWidget(p)
    {
        // 21/12/2026 : même largeur que les boutons Y (colonne du milieu de la croix)
        setMinimumHeight(66);
        setMinimumWidth(66);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setCursor(Qt::PointingHandCursor);
        setToolTip(QString::fromUtf8("Un clic bascule : tortue (x1, lent) ↔ lièvre (x100, vitesse maxi)"));
    }
    // « allume » : la copie dans Mon VCP voit le changement et se redessine
    void setRapide(bool r) { if (r != m_rapide) { m_rapide = r; setProperty("allume", r); update(); } }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        const bool sombre = Theme::sombre();
        const QColor eteint = sombre ? QColor("#2B3038") : QColor("#EBEBEB");
        const QColor bord   = sombre ? QColor("#5A616B") : QColor("#8A8A8A");
        QPainterPath cadre; cadre.addRoundedRect(r, 5, 5);
        p.setClipPath(cadre);
        const QPolygonF hautGauche({ r.topLeft(), r.topRight(), r.bottomLeft() });
        const QPolygonF basDroite({ r.topRight(), r.bottomRight(), r.bottomLeft() });
        p.setPen(Qt::NoPen);
        p.setBrush(m_rapide ? eteint : QColor(VERT));   p.drawPolygon(hautGauche);
        p.setBrush(m_rapide ? QColor(ORANGE) : eteint); p.drawPolygon(basDroite);
        p.setClipping(false);
        p.setPen(QPen(bord, 1)); p.setBrush(Qt::NoBrush);
        p.drawLine(r.bottomLeft(), r.topRight());
        p.drawRoundedRect(r, 5, 5);
        auto dessin = [&](const char *svg, bool allume, const QRectF &zone) {
            const QString c = (!allume && sombre) ? "#E6E6E6" : "#2b2b2b";
            QSvgRenderer rd{QByteArray(svg).replace("#2b2b2b", c.toLatin1())};
            rd.render(&p, zone);
        };
        // Dessins à proportions gardées (1,62 : 1), même si le bouton s'élargit
        const double h = r.height();
        const double ih = h * 0.37, iw = ih * 1.62;
        dessin(SVG_TORTUE, !m_rapide, QRectF(r.left() + 6, r.top() + 4, iw, ih));
        dessin(SVG_LIEVRE, m_rapide,  QRectF(r.right() - iw - 6, r.bottom() - ih - 4, iw, ih));
    }
    void mousePressEvent(QMouseEvent *e) override
    {
        // 26/12/2026 : comme CNC12, un clic n'importe où bascule tortue <-> lièvre
        // (avant il fallait viser la moitié de l'animal voulu)
        Q_UNUSED(e);
        if (clic) clic(!m_rapide);
    }
private:
    bool m_rapide = false;
};

// 22/12/2026 : pupitre tactile. Les boutons du Mode manuel prennent toute la
// hauteur libre de la colonne (plus de vide en bas) : hauteur mini h + 14,
// ils s'agrandissent avec l'écran.
void bouton(QWidget *b, int h = 34)
{
    b->setMinimumSize(0, h + 14);
    b->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    b->show();
}

// Couleurs des messages, comme CNC12 : 9xxx défaut (rouge), 7xxx/8xxx alerte
// (orange), 4xxx-6xxx info (vert) ; messages CNC à 3 chiffres selon le texte.
// Retour : {fond, texte}
// 29/12/2026 (Jb) : couleurs des messages prises chez CNC12 : thème choisi
// dans son Color Picker (C:\cncm\ColorPicker.txt -> resources\colors\*.xml),
// un fond et un texte par famille de numéro (100, 200… 1100, 2000… 9000).
// Sans fichier de thème : « Centroid 2026 », intégré à CNC12.
QPair<QString, QString> couleurMessageCnc12(const QString &msg, bool demande)
{
    static QHash<QString, QPair<QString, QString>> familles;
    static QPair<QString, QString> defaut;
    static qint64 lu = 0;
    const qint64 t = QDateTime::currentMSecsSinceEpoch();
    if (lu == 0 || t - lu > 10000) {                        // relu toutes les 10 s au plus
        lu = t;
        familles.clear();
        // Thème « Centroid 2026 » (intégré à CNC12, relevé dans son Color Picker)
        const QPair<QString, QString> jaune{ "#020223", "#FFEA00" }, jaune2{ "#020223", "#FFF700" };
        defaut = { "#020223", "#F0F4FF" };
        for (const char *f : {"100s", "200s", "500s", "600s", "700s", "800s", "900s", "1000s"}) familles.insert(f, jaune);
        for (const char *f : {"1100s", "2000s", "3000s", "5000s", "6000s"}) familles.insert(f, jaune2);
        familles.insert("300s",  { "#040447", "#F0F4FF" });
        familles.insert("400s",  { "#B71C1C", "#F0F4FF" });
        familles.insert("4000s", { "#007600", "#FFFFFF" });
        familles.insert("7000s", { "#020223", "#FFFFFF" });
        familles.insert("8000s", { "#FEE000", "#000000" });
        familles.insert("9000s", { "#B71C1C", "#FFFFFF" });
        QFile fc(Cnc12::chemin("ColorPicker.txt"));
        QString theme;
        if (fc.open(QIODevice::ReadOnly | QIODevice::Text)) theme = QString::fromLocal8Bit(fc.readAll()).trimmed();
        QFile ft(theme);
        if (!theme.isEmpty() && ft.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QString x = QString::fromUtf8(ft.readAll());
            auto val = [&x](const QString &balise) {
                const auto m = QRegularExpression(QString("<%1>\\s*([0-9a-fA-F]{6})\\s*</%1>").arg(balise)).match(x);
                return m.hasMatch() ? "#" + m.captured(1).toUpper() : QString();
            };
            const QString mb = val("messageBackgroundColor"), mt = val("messageTextColor");
            if (!mb.isEmpty() && !mt.isEmpty()) defaut = { mb, mt };
            for (const char *f : {"100s", "200s", "300s", "400s", "500s", "600s", "700s", "800s", "900s", "1000s",
                                  "1100s", "2000s", "3000s", "4000s", "5000s", "6000s", "7000s", "8000s", "9000s"}) {
                const QString b = val(QString("background%1Color").arg(f)), c = val(QString("font%1Color").arg(f));
                if (!b.isEmpty() && !c.isEmpty()) familles.insert(f, { b, c });
            }
        }
    }
    static const QRegularExpression reNum(R"(^(?:\d\d:\d\d:\d\d\s+)?(\d{3,4})\b)");
    const auto m = reNum.match(msg.trimmed());
    if (m.hasMatch()) {
        const int n = m.captured(1).toInt();
        const QString f = n < 1000 ? QString("%1s").arg(n / 100 * 100)
                        : n < 1100 ? QString("1000s") : n < 2000 ? QString("1100s")
                        : QString("%1s").arg(n / 1000 * 1000);
        if (familles.contains(f)) return familles.value(f);
        return defaut;
    }
    // message d'EazySmartNC (sans numéro) : une action demandée = couleur des avertissements
    if (demande) return familles.value("8000s", { "#FEE000", "#000000" });
    return defaut;
}

// Style des zones de message (pages Manuel / MDI) : gros, gras, couleurs CNC12
static QString styleMessageCnc12(const QPair<QString, QString> &c)
{
    return QString("QLabel{background:%1;color:%2;border-radius:4px;padding:6px 10px;font-size:14pt;font-weight:bold;}")
        .arg(c.first, c.second);
}

QPair<QString, QString> couleurMessage(const QString &msg)
{
    static const QRegularExpression reNum(R"(^(?:\d\d:\d\d:\d\d\s+)?(\d{3,4})\b)");
    const auto m = reNum.match(msg.trimmed());
    const QString n = m.hasMatch() ? m.captured(1) : QString();
    const QString s = msg.toLower();
    const bool rouge = (n.size() == 4 && n[0] == '9') || s.contains("e-stop") || s.contains("urgence")
                    || s.contains("reset initiated") || s.contains("fault") || s.contains("limite");
    const bool orange = (n.size() == 4 && (n[0] == '7' || n[0] == '8')) || s.contains("warning") || s.contains("tripped");
    const bool vert = (n.size() == 4 && n[0] >= '4' && n[0] <= '6') || s.contains("cleared");
    if (rouge)  return {"#FCEBEB", "#A32D2D"};
    if (orange) return {"#FAEEDA", "#854F0B"};
    if (vert)   return {"#EAF3DE", "#3B6D11"};
    return {"#E6F1FB", "#0C447C"};
}

QString demandeDepuisMessage(const QString &m)
{
    const QString s = m.toLower();
    if (s.contains("press reset") || s.contains("reset to clear") || s.contains("reset to continue")
        || s.contains("appuyez sur reset")
        || s.contains("appuyer sur reset"))
        return "reset";
    if (s.contains("cycle start") || s.contains(QString::fromUtf8("départ cycle")) || s.contains("depart cycle"))
        return "start";
    if (s.contains("feed hold"))
        return "hold";
    return QString();
}
} // namespace


void MainWindow::construirePageManuel()
{
    QWidget *p = ui->pageManuel;
    delete p->layout();
    for (QWidget *w : p->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
        w->hide();

    // 25/12/2026 : page faite d'éléments séparés, réglable dans Configuration →
    // Disposition comme la page Exécution (disposition d'origine = celle d'avant)
    auto *racine = new QHBoxLayout(p);
    racine->setContentsMargins(2, 2, 2, 2);
    m_pageManuel = new PageModulable("manuel", p);
    racine->addWidget(m_pageManuel);
    PageModulable *pm = m_pageManuel;
    m_pupitre.clear();
    m_pupitreIds.clear();
    auto fixe = [pm](const char *id, QWidget *w) { pm->ajouterFixe(QString::fromLatin1(id), new ConteneurElt(w)); };

    const QString mono = "'IBM Plex Mono','Consolas','Courier New',monospace";
    // taille des gros chiffres : suit la case (police auto)
    const QString styleGros  = QString("QLabel{font-family:%1;font-weight:bold;color:#13263A;"
                                       "background:transparent;border:none;padding-right:10px;}").arg(mono);
    const QString stylePetit = QString("QLabel{font-family:%1;font-size:12pt;color:#303030;background:transparent;border:none;}").arg(mono);
    const QString styleTitre = "QLabel{color:#6a6a7a;font-size:8pt;font-weight:bold;background:transparent;border:none;}";
    const QString styleVert  = "QLabel{color:#3a8f34;font-weight:bold;font-size:9pt;background:transparent;border:none;}";

    // ── Haut gauche : gros DRO, un cadre par axe ────────────
    {
        auto *g54 = new QLabel("G54", p);
        // 28/12/2026 : plus gros (icône 3D ROT 30 px), on voyait mal
        g54->setStyleSheet("QLabel{color:#3a8f34;font-weight:bold;font-size:11pt;background:transparent;border:none;}");
        m_lblOrigineActive = g54;
        g54->setTextFormat(Qt::RichText);
        g54->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        g54->setToolTip(QString::fromUtf8("Origine pièce active (Gestion pt origine).\n"
                                          "Icône : origine droite / origine tournée (ROT) / tournée, jog et manivelle suivent la pièce (3D ROT)"));
        auto *tp = new QLabel(Unites::texteCnc(QString::fromUtf8("Position pièce (mm) · clic sur l'axe pour l'origine")), p); tp->setStyleSheet(styleTitre);
        tp->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        fixe("origine_active", g54);
        fixe("titre_manuel", tp);
        const char *idsDro[3] = { "dro_origine_x", "dro_origine_y", "dro_origine_z" };
        int iDro = 0;
        const std::pair<QPushButton*, QLabel*> axes[3] = {
            { ui->btnWorkX, ui->lblWorkX }, { ui->btnWorkY, ui->lblWorkY }, { ui->btnWorkZ, ui->lblWorkZ } };
        // Cadre bleu ciel ; bouton d'axe bleu foncé sur toute la hauteur
        // du cadre (orange pendant la saisie de l'origine de cet axe)
        for (const auto &a : axes) {
            auto *f = new QFrame(p);
            f->setObjectName("cadreDro");
            f->setStyleSheet("QFrame#cadreDro{background:#E3EEFA;border:2px solid #3E6E9E;border-radius:7px;}");
            auto *h = new QHBoxLayout(f); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(0);
            a.first->setParent(f);
            a.first->setMinimumSize(92, 0);
            a.first->setMaximumSize(92, QWIDGETSIZE_MAX);
            a.first->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
            a.first->setToolTip(QString::fromUtf8("Origine : valeur, tangence ou centrage"));
            a.first->show();
            a.second->setParent(f);
            a.second->setStyleSheet(styleGros);
            a.second->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            a.second->setMinimumSize(0, 0);
            a.second->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
            a.second->show();
            policeAutoLabel(a.second, 0.62, "-0000.0000");
            h->addWidget(a.first);
            h->addWidget(a.second, 1);
            fixe(idsDro[iDro++], f);
        }
        majBoutonsAxes();
    }

    // ── Infos + messages ────────────────────────────────────
    {
        const QString styleVal = "QLabel{font-size:10pt;font-weight:bold;color:#000000;background:transparent;border:none;}";
        auto info = [&](const char *id, const QString &titre, QLabel *val) {
            auto *w = new QWidget(p);
            auto *h = new QHBoxLayout(w); h->setContentsMargins(4, 0, 4, 0); h->setSpacing(10);
            auto *t = new QLabel(titre, w); t->setStyleSheet(styleTitre);
            val->setParent(w); val->setStyleSheet(styleVal); val->show();
            h->addWidget(t); h->addWidget(val, 1);
            fixe(id, w);
        };
        info("info_prog", "Programme", ui->lblJobName);
        info("info_outil", "Outil", ui->lblTool);
        // 23/12/2026 : broche et avance en grand, chacune avec la barre de
        // son pourcentage (override), à la place des petites lignes
        ui->lblFeedrate->hide(); ui->lblSpindle->hide();
        fixe("vitesse", grosValeur(p, "Broche", m_grosS, m_pctS));
        fixe("barre_s", grosBarre(p, m_barS));
        fixe("avance", grosValeur(p, "Avance", m_grosF, m_pctF));
        fixe("barre_f", grosBarre(p, m_barF));
        majGrosBrocheAvance();
        ui->lblMdiGCodes->setStyleSheet(QString("QLabel{font-family:%1;font-size:8pt;color:#606060;background:transparent;border:none;}").arg(mono));
        ui->lblMdiGCodes->setWordWrap(true);
        ui->lblMdiGCodes->show();
        fixe("codes_g", ui->lblMdiGCodes);

        m_lblMsgDernier = new QLabel(p);
        m_lblMsgDernier->setWordWrap(true);
        m_lblMsgDernier->setText(QString::fromUtf8("Aucun message"));
        Theme::poser(m_lblMsgDernier, styleMessageCnc12(couleurMessageCnc12(QString(), false)));
        ui->txtMessages->setReadOnly(true);
        ui->txtMessages->setStyleSheet(QString("QTextEdit{background:#FFFFFF;border:1px solid #B0B0B0;border-radius:4px;"
                                               "font-family:%1;font-size:9pt;color:#404040;}").arg(mono));
        ui->txtMessages->clear();
        ui->txtMessages->show();
        // messages : les mêmes sur Mode manuel et MDI (comme le pupitre)
        for (auto [id, w] : { std::pair<const char *, QWidget *>{ "messages", ui->txtMessages },
                              std::pair<const char *, QWidget *>{ "message", m_lblMsgDernier } }) {
            auto *c = new ConteneurElt(w);
            m_pupitre.insert(QString::fromLatin1(id), c);
            m_pupitreIds << QString::fromLatin1(id);
            pm->ajouterFixe(QString::fromLatin1(id), c);
        }
    }

    // ── Bas gauche : reste + machine (compact) et vue 3D ────
    {
        // Reste à parcourir | Machine : deux éléments, chiffres moyens
        const QString styleNom = QString("QLabel{font-family:%1;font-size:15pt;font-weight:bold;color:#3E4C59;"
                                         "background:transparent;border:none;}").arg(mono);
        const QString styleVal = QString("QLabel{font-family:%1;font-size:15pt;font-weight:bold;color:#1C232A;"
                                         "background:transparent;border:none;}").arg(mono);
        auto colonne = [&](const char *id, const QString &titre, QLabel *x, QLabel *y, QLabel *z) {
            auto *w = new QWidget(p);
            auto *g = new QGridLayout(w); g->setContentsMargins(4, 0, 4, 0); g->setVerticalSpacing(0); g->setHorizontalSpacing(10);
            auto *t = new QLabel(titre, p);
            t->setStyleSheet("QLabel{color:#3a8f34;font-weight:bold;font-size:9pt;background:transparent;border:none;}");
            g->addWidget(t, 0, 0, 1, 2);
            const char *noms = "XYZ";
            QLabel *vals[3] = { x, y, z };
            for (int i = 0; i < 3; ++i) {
                auto *n = new QLabel(QString(QChar(noms[i])), w); n->setStyleSheet(styleNom);
                vals[i]->setParent(w);
                vals[i]->setStyleSheet(styleVal); vals[i]->setAlignment(Qt::AlignRight | Qt::AlignVCenter); vals[i]->show();
                g->addWidget(n, i + 1, 0); g->addWidget(vals[i], i + 1, 1);
            }
            g->setColumnStretch(1, 1);
            fixe(id, w);
        };
        colonne("reste", QString::fromUtf8("Reste à parcourir"), ui->lblDTGX, ui->lblDTGY, ui->lblDTGZ);
        colonne("machine", "Machine", ui->lblMachineX, ui->lblMachineY, ui->lblMachineZ);

        // Vue 3D : brut, pièce du programme chargé et fraise à sa vraie position
        m_simManuel = new Sim3DWidget(p);
        m_simManuel->setObjectName("simManuel");
        m_simManuel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        if (QWidget *tp = m_simManuel->findChild<QWidget *>("tpBar")) tp->hide();
        m_simManuel->setShowTool(true);
        m_simManuel->setShowToolPath(false);
        m_simManuel->setStockOpaque(true);
        fixe("vue3d", m_simManuel);
        connect(m_simManuel, &Sim3DWidget::parcoursPret, this, [this]{
            const int l = m_executionPage ? m_executionPage->ligneCourante() : 0;
            if (l > 1) m_simManuel->seekToLine(l - 1);
        });
        if (m_executionPage)
            connect(m_executionPage, &ExecutionPage::lignesChargees, this, [this]{
                m_vueManuelAJour = false;
                if (m_currentPage == 0) QTimer::singleShot(0, this, [this]{ chargerVueManuel(); });
            });
    }

    // ── Bas droite : IMD caché / origines ───────────────────
    m_zoneImd = new ZoneImd(p);
    m_zoneImd->posPiece = [this](int axe) { return bridge ? bridge->getWorkDro(axe) : 0.0; };
    // Palpage rotation (ROT) : points en coordonnées machine, angle écrit dans CNC12
    m_zoneImd->posMachine = [this](int axe) { return bridge ? bridge->getMachineDro(axe) : 0.0; };
    if (bridge) connect(bridge, &CentroidBridgeWrapper::ligneJob, this, [this]{ m_jogDemarre = true; });
    m_zoneImd->wcsActif = [this]() { return (bridge && bridge->connecte()) ? bridge->wcsActif() : 0; };
    m_zoneImd->ecrireRotation = [this](int no, double angle) {
        if (!bridge || !bridge->connecte()) return -1;
        const int rc = bridge->ecrireAngleCsr(no, angle);
        if (rc == 0) {                                  // angle palpé : 3D ROT redevient actif
            OriginesStore::instance().at(no).rotInactive = false;
            OriginesStore::instance().at(no).spcSuspendu = 0.0;
        }
        OriginesStore::instance().relireUne(bridge, no);
        return rc;
    };
    // ── Manivelle tournée (3D ROT) : EazyNC prend la manivelle quand une
    //    rotation est active en manuel (réglage « Automatique » dans Configuration)
    m_mpgTourne = new MpgTourne(bridge, this);
    connect(m_mpgTourne, &MpgTourne::message, this, [this](const QString &t) {
        ajouterMessageCnc(QString::fromUtf8("EazyNC : ") + t);
        if (m_zoneImd) m_zoneImd->ajouterHistorique(t);
    });
    connect(m_mpgTourne, &MpgTourne::etatChange, this, [this](bool actif) {
        // manivelle tournée : DRO rapides ralentis (10/s) pour laisser la place à la manivelle
        if (m_droTimer) m_droTimer->setInterval(actif ? 150 : 25);
        if (timer) timer->setInterval(actif ? 400 : 100);          // affichage général : 2,5/s
        majOrigineActive();
    });
    if (bridge) bridge->avantCommande = [this] {
        if (m_mpgTourne && m_mpgTourne->actif())
            m_mpgTourne->rendre(TRF("Manivelle : rendue à CNC12 le temps d'une commande"));
    };
    {
        auto *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this] {
            if (!m_mpgTourne) return;
            bool voulu = false;
            double angle = 0.0;
            QString raison;
            // 21/12/2026 : le jog (VCP, clavier, manivelle, boutons EazyNC) passe
            // TOUJOURS par le PLC (trois avances x1 / x10 / x100), avec l'angle du
            // 3D ROT quand il est actif, 0° sinon. Toutes les pages.
            static double angleConnu = 0.0;
            if (!MpgTourne::reglageAuto()) raison = "reglage manivelle pas en Automatique";
            // 27/12/2026 : PLC d'origine de Centroid (PLC EazySmartNC pas installé) :
            // pas de jog par le PLC, CNC12 garde son jog et sa manivelle
            // 28/12/2026 : PLC « sécurité » seul (sans le bloc 3D ROT) : idem
            else if (!PlcInstall::plcRotInstalle()) raison = "PLC EazySmartNC complet (3D ROT) pas installe";
            // 01/01/2027 : PLC complet d'avant le 30/12/2026 : avec un x1 à 0,001 mm
            // dans le Wizard, son jog continu ne bouge pas. On le dit une fois.
            if (PlcInstall::plcCompletAncien()) {
                static bool ditAncien = false;
                if (!ditAncien) {
                    ditAncien = true;
                    const QString t = TRF("Votre PLC EazySmartNC complet date d'avant le 30 décembre 2026. Réinstallez-le : "
                                          "Configuration → Liaison CNC12 → Fonctions et installation… "
                                          "Sinon le jog peut être trop lent ou ne pas bouger (pas x1 du Wizard à 0,001).");
                    ajouterMessageCnc(t);
                    QTimer::singleShot(3000, this, [this, t] {
                        auto *mb = new QMessageBox(QMessageBox::Warning, "EazySmartNC", t, QMessageBox::Ok, this);
                        mb->setAttribute(Qt::WA_DeleteOnClose);
                        mb->setModal(false);
                        mb->show();
                    });
                }
            }
            // 27/12/2026 (PC du garage) : cadence du PLC non mesurée (W60 = 1 au lieu
            // d'environ 50) -> le PLC ne sait pas à quelle vitesse avancer, le jog
            // tourné ne bouge plus du tout. On laisse alors le jog à CNC12 et on le dit.
            else if (bridge && bridge->connecte() && bridge->motPlc(60, 0) > 0 && bridge->motPlc(60, 0) < 20) {
                raison = QString("cadence PLC non mesuree (W60 = %1)").arg(bridge->motPlc(60, 0));
                static bool dit = false;
                if (!dit) {
                    dit = true;
                    ajouterMessageCnc(TRF("EazyNC : le PLC EazySmartNC ne mesure pas sa cadence : jog par le PLC coupé, "
                                          "le jog reste celui de CNC12. Coupez la carte Acorn 30 s puis relancez CNC12."));
                }
            }
            else if (!bridge || !bridge->connecte()) raison = "CNC12 non connecte";
            else {
                voulu = true;
                // 30/12/2026 : jog et manivelle TOURNÉS retirés (essais au comparateur
                // du 30/12 : CNC12 suit la consigne du PLC à 51 cycles/s avec un retard
                // différent sur X et Y, l'outil part de travers ou zigzague ; trop
                // dangereux pour longer une paroi). Le jog reste par le PLC mais
                // TOUJOURS en axes machine (angle 0), même avec une rotation active.
                angleConnu = 0.0;
                angle = 0.0;
                {
                    static bool rotDit = false;
                    const bool rot = m_cacheWcs >= 1 && std::fabs(m_cacheAngle) > 1e-6;
                    if (rot && !rotDit)
                        ajouterMessageCnc(TRF("Rotation active : le jog et la manivelle restent en axes machine."));
                    rotDit = rot;
                }
            }
            // Anti-rebond (20/12/2026) : une lecture ratée (origine ou angle illisible
            // un instant) ne coupe plus le mode tourné ; il faut 1 s d'affilée,
            // sauf en quittant la page (coupure tout de suite).
            {
                static int nonVoulu = 0;
                static double dernierAngle = 0.0;
                if (voulu) { nonVoulu = 0; dernierAngle = angle; }
                else if (m_plcRotDemande && m_currentPage == 0 && ++nonVoulu < 4) { voulu = true; angle = dernierAngle; }
                else if (m_plcRotDemande) CrashHandler::journal("Mode tourne coupe : " + raison);
            }
            // 19/12/2026 : la manivelle tournée passe par le PLC (MPG piloté par le PLC,
            // bloc EazyNC dans acorn_mill_plc.src). L'ancienne boucle (MpgClient fermé
            // + macro G65) n'est plus utilisée.
            m_mpgTourne->piloter(false, 0.0);
            {
                static int dejaOn = -1;
                static double dejaAngle = 1e9;
                const int on = voulu ? 1 : 0;
                // 21/12/2026 : avances de jog lues dans cncmcfg.xml -> renvoyées au PLC
                // si la config CNC12 change (fichier modifié) ou si CNC12 se reconnecte
                // (après un redémarrage de CNC12, les mots du PLC repartent à 0).
                static QDateTime dejaCfg;
                static bool dejaConnecte = false;
                const QDateTime cfg = QFileInfo(Cnc12::fichierCfg()).lastModified();
                const bool connecteMaintenant = bridge && bridge->connecte();
                bool renvoyer = false;
                if (cfg != dejaCfg) { renvoyer = dejaCfg.isValid(); dejaCfg = cfg; }
                // 30/12/2026 : vitesses du jog continu changées dans Configuration
                static int dejaVersJog = PlcInstall::versionJog();
                if (PlcInstall::versionJog() != dejaVersJog) { renvoyer = true; dejaVersJog = PlcInstall::versionJog(); }
                if (connecteMaintenant && !dejaConnecte) renvoyer = true;
                dejaConnecte = connecteMaintenant;
                if (renvoyer && voulu) dejaOn = -1;
                if (on != dejaOn || (voulu && std::fabs(angle - dejaAngle) > 1e-6)) {
                    if (bridge && bridge->manivelleTourneePlc(voulu, angle)) {
                        if (on && dejaOn != 1) for (double &c : m_plcJogCrans) c = 0.0;   // FW4..6 remis à 0
                        dejaOn = on; dejaAngle = angle;
                        m_plcRotDemande = (on == 1);
                    }
                }
                // Défaut d'exécution PLC : état (W51) et adresse (W62) copiés par le PLC d'origine
                if (bridge && bridge->connecte()) {
                    static int derEtat = -2, derAdr = -2;
                    const int etat = bridge->motPlc(51, -1), adr = bridge->motPlc(62, -1);
                    if (etat != derEtat || adr != derAdr) {
                        CrashHandler::journal(QString("PLC defaut : W51 (etat) = %1, W62 (adresse) = %2").arg(etat).arg(adr));
                        derEtat = etat; derAdr = adr;
                    }
                }
                // Limite dynamique (20/12/2026) : courses et échelle de position envoyées au PLC
                if (bridge && bridge->connecte()) limitesDynamiquesPlc();
                // Diagnostic (20/12/2026) : positions pièce et machine pendant le mode tourné
                if (m_plcRotDemande && bridge) {
                    static double der[6] = { 1e9, 1e9, 1e9, 1e9, 1e9, 1e9 };
                    double v[6];
                    for (int k = 0; k < 3; ++k) { v[k] = bridge->getWorkDro(k); v[3 + k] = bridge->getMachineDro(k); }
                    bool change = false;
                    for (int k = 0; k < 6; ++k) if (std::fabs(v[k] - der[k]) > 0.005) change = true;
                    if (change) {
                        CrashHandler::journal(QString("ROT PLC pos piece X%1 Y%2 Z%3 | machine X%4 Y%5 Z%6 | angle %7")
                                                  .arg(v[0], 0, 'f', 3).arg(v[1], 0, 'f', 3).arg(v[2], 0, 'f', 3)
                                                  .arg(v[3], 0, 'f', 3).arg(v[4], 0, 'f', 3).arg(v[5], 0, 'f', 3).arg(angle, 0, 'f', 4));
                        for (int k = 0; k < 6; ++k) der[k] = v[k];
                    }
                }
            }
            // Une fois connecté : si CNC12 doit avoir MpgClient (paramètre 218) et qu'il
            // manque (ex. EazyNC arrêté pendant qu'il avait la manivelle), on le relance.
            // 30/12/2026 : pas quand EazySmartNC vient de lancer CNC12 : CNC12 démarre
            // lui-même MpgClient (manivelle sans fil). Le relancer par-dessus pendant
            // ce démarrage, avec un MpgClient en erreur (« MPG Client: Error! », dongle
            // absent), a précédé un gel complet du PC chez Jb.
            if (!m_mpgVerifie && !m_mpgTourne->actif() && bridge && bridge->connecte()) {
                m_mpgVerifie = true;
                if (m_cnc12LanceParEazy)
                    CrashHandler::journal("MpgClient : CNC12 lance par EazySmartNC, il gere lui-meme MpgClient (pas de relance)");
                else if (bridge->variableSysteme(9218, 0.0) > 0.5 && !MpgTourne::mpgClientTourne()
                    && MpgTourne::lancerMpgClient())
                    ajouterMessageCnc(TRF("EazyNC : MpgClient (manivelle) était arrêté, il est relancé"));
            }
        });
        t->start(250);
    }
    // Palpage coin : angle + origine X/Y (coin en coordonnées machine) en une seule écriture
    // Coin sans ROT : X / Y du coin seulement, la rotation de l'origine ne change pas
    m_zoneImd->ecrireCoin = [this](int no, double x, double y) {
        if (!bridge || !bridge->connecte()) return -1;
        const int rc = bridge->ecrireOrigines({ { no, 0, x }, { no, 1, y } });
        OriginesStore::instance().relireUne(bridge, no);
        return rc;
    };
    m_zoneImd->ecrireRotationCoin = [this](int no, double angle, double x, double y) {
        if (!bridge || !bridge->connecte()) return -1;
        const int rc = bridge->ecrireOrigines({ { no, 0, x }, { no, 1, y }, { no, 3, angle } });
        if (rc == 0) {
            OriginesStore::instance().at(no).rotInactive = false;
            OriginesStore::instance().at(no).spcSuspendu = 0.0;
        }
        OriginesStore::instance().relireUne(bridge, no);
        return rc;
    };
    // Softkeys du palpage (fonctions, ROT…) : une page de plus dans la pile des softkeys
    ui->softkeyStack->addWidget(m_zoneImd->barreSoftkeys());
    m_skIdxPalpage = ui->softkeyStack->indexOf(m_zoneImd->barreSoftkeys());
    connect(m_zoneImd, &ZoneImd::barrePalpage, this, [this](bool visible) {
        m_palpageVisible = visible;
        if (m_currentPage == 0) ui->softkeyStack->setCurrentIndex(visible ? m_skIdxPalpage : 0);
    });
    m_zoneImd->libelleOrigine = [](int no) { return OriginesStore::instance().libelle(no); };
    m_zoneImd->origineVerrouillee = [](int no) { return OriginesStore::instance().at(no).locked; };
    m_zoneImd->diametreOutil = [this]() {
        double d = state.isLoaded() ? state.getDiameterOffsetAmount() : 0.0;
        if (d <= 0.0) {                                     // pas de D dans CNC12 : table EazyNC
            const int t = state.isLoaded() ? state.getToolNumber() : 0;
            for (const ToolData &e : ToolDatabase::instance().tools())
                if (e.T == t) { d = 2.0 * e.Routil; break; }
        }
        return d;
    };
    m_zoneImd->nomOutil = [this]() {
        if (!state.isLoaded()) return QString("Outil inconnu");
        const QString desc = state.getToolDescription().trimmed();
        return QString("T%1%2").arg(state.getToolNumber()).arg(desc.isEmpty() ? QString() : QString::fromUtf8(" · ") + desc);
    };
    connect(m_zoneImd, &ZoneImd::commande, this, [this](const QString &cmd) {
        // M3 / M4 : broche en AUTO confirmée avant d'envoyer
        avecBrocheAuto(cmd, [this, cmd]() {
        if (!bridge || !bridge->isLoaded()) { m_zoneImd->ajouterHistorique(QString::fromUtf8("CNC12 non connecté")); return; }
        // Envoi direct : cette version de CNC12 refuse toujours (code 1) le
        // mode « attendre Départ cycle » de l'API
        const int rc = bridge->sendMdiCommand(cmd, false);
        Diagnostic::instance().commandeEnvoyee("IMD " + cmd, rc);
        if (rc != 0) {
            const QString prog = QFileInfo(bridge->programmeCharge()).fileName();
            const QString msg = QString::fromUtf8("%1 — REFUSÉ par CNC12 (code %2) : rien n'a été exécuté. "
                                                  "N'appuie PAS sur Départ cycle : ça lancerait le programme chargé%3.")
                                    .arg(cmd, QString::number(rc), prog.isEmpty() ? QString() : QString::fromUtf8(" « %1 »").arg(prog));
            m_zoneImd->ajouterHistorique(QString::fromUtf8("⚠ ") + msg);
            ui->txtMdiHistory->append(QString("<span style='color:#C62828;font-weight:bold;'>⚠ %1</span>").arg(msg.toHtmlEscaped()));
            ajouterMessageCnc(QString::fromUtf8("⚠ IMD ") + msg);
            return;
        }
        ui->txtMdiHistory->append(QString("<span style='color:#0000AA;'>%1</span>").arg(cmd.toHtmlEscaped()));
        });
    });
    connect(m_zoneImd, &ZoneImd::definirOrigine, this, [this](int axe, double pos, const QString &resume, int wcs) {
        if (!bridge || !bridge->isLoaded()) { m_zoneImd->ajouterHistorique(QString::fromUtf8("CNC12 non connecté")); return; }
        const QString a = QString(QChar("XYZ"[qBound(0, axe, 2)]));
        const int act = bridge->wcsActif();
        const int no = wcs > 0 ? wcs : act;
        auto erreur = [this](const QString &msg) {
            m_zoneImd->ajouterHistorique(QString::fromUtf8("⚠ ") + msg);
            ajouterMessageCnc(msg);
        };
        if (no >= 1 && no <= 18 && OriginesStore::instance().at(no).locked) {
            erreur(QString::fromUtf8("Origine %1 : %2 est verrouillée (Gestion pt origine)")
                       .arg(a, OriginesStore::instance().libelle(no)));
            return;
        }
        int rc;
        if (wcs <= 0 || wcs == act) {
            // Origine active : G92 (CNC12 l'enregistre dans le tableau)
            rc = bridge->setWorkOffset(axe, pos);
        } else {
            // Autre origine du tableau : valeur = position machine du zéro pièce
            //   X/Y : machine − pos   Z : (machine − longueur outil) − pos
            double ang = 0.0;
            if (axe < 2 && bridge->lireAngleCsr(wcs, ang) && qAbs(ang) > 1e-6) {
                erreur(QString::fromUtf8("Origine %1 : %2 a une rotation (%3°) — écris dans l'origine active, "
                                         "ou active %2 avant de palper")
                           .arg(a, OriginesStore::instance().libelle(wcs)).arg(ang, 0, 'f', 4));
                return;
            }
            double v = 0.0;
            if (!bridge->positionPourOrigine(axe, v)) rc = -1;
            else rc = bridge->ecrireOrigine(wcs, axe, v - pos);
            OriginesStore::instance().relireUne(bridge, wcs);
        }
        if (rc == 0) {
            m_zoneImd->ajouterHistorique(resume + QString::fromUtf8("  → ") +
                                         (no >= 1 ? OriginesStore::instance().libelle(no) : QString::fromUtf8("origine active")));
            return;
        }
        const QString msg = rc == 7
            ? QString::fromUtf8("Origine %1 refusée : CNC12 est en mode IMD ou un programme tourne — "
                                "fais Échap dans CNC12 puis recommence").arg(a)
            : rc == -99 ? QString::fromUtf8("Origine %1 : la valeur relue n'est pas celle voulue, vérifie dans CNC12").arg(a)
                        : QString::fromUtf8("Origine %1 refusée par CNC12 (code %2)").arg(a).arg(rc);
        erreur(msg);
    });
    fixe("zone_imd", m_zoneImd);
    connect(m_zoneImd, &ZoneImd::origineActive, this, [this](int axe){ m_axeOrigine = axe; majBoutonsAxes(); });

    // ── Pupitre : chaque bouton est un élément (mêmes boutons sur la page MDI) ──
    auto pupitre = [&](const char *id, QWidget *w) {
        // le pupitre est aussi sur la page MDI : même conteneur pour les deux pages
        auto *c = new ConteneurElt(w);
        m_pupitre.insert(QString::fromLatin1(id), c);
        m_pupitreIds << QString::fromLatin1(id);
        pm->ajouterFixe(QString::fromLatin1(id), c);
    };
    auto jauge = [&](const char *id, QLabel *lbl, QProgressBar *g) {
        auto *w = new QWidget(p);
        auto *h = new QHBoxLayout(w); h->setContentsMargins(2, 0, 2, 0); h->setSpacing(8);
        lbl->setParent(w); g->setParent(w);
        lbl->setStyleSheet("QLabel{color:#404040;font-size:8pt;font-weight:bold;background:transparent;border:none;}");
        lbl->show();
        g->setTextVisible(false);
        g->setRange(0, 200);             // override 0-200 %, comme les barres vertes de CNC12
        g->setStyleSheet(STYLE_JAUGE_VERTE);
        g->setMinimumHeight(0);
        g->setMaximumHeight(QWIDGETSIZE_MAX);
        g->show();
        h->addWidget(lbl); h->addWidget(g, 1);
        pupitre(id, w);
    };
    // 22/12/2026 : plus de potard rond (peu pratique au doigt) : le pourcentage
    // seul, en gros, entre les boutons − et +
    auto molette = [&](const char *id, QDial *d, QLabel *lbl) {
        d->hide();
        lbl->setAlignment(Qt::AlignCenter); lbl->show();
        pupitre(id, lbl);
    };

    // Broche
    {
        jauge("jauge_s", ui->lblSpindleOverride, ui->gaugeSpindleSpeed);
        for (QWidget *b : { (QWidget*)ui->btnSpindleCW, (QWidget*)ui->btnSpindleCCW, (QWidget*)ui->btnSpindleAutoMan,
                            (QWidget*)ui->btnSpindleMinus, (QWidget*)ui->btnSpindlePlus,
                            (QWidget*)ui->btnSpindleStart, (QWidget*)ui->btnSpindleStop })
            bouton(b);
        ui->btnSpindleStart->setIcon(QIcon()); ui->btnSpindleStart->setText(QString::fromUtf8("▶ marche"));
        ui->btnSpindleStop->setIcon(QIcon());  ui->btnSpindleStop->setText(QString::fromUtf8("■ arrêt"));
        ui->btnSpindleStart->setToolButtonStyle(Qt::ToolButtonTextOnly);
        ui->btnSpindleStop->setToolButtonStyle(Qt::ToolButtonTextOnly);
        ui->btnSpindleCW->setText("M3");
        ui->btnSpindleCCW->setText("M4");
        pupitre("br_m3", ui->btnSpindleCW);
        pupitre("br_m4", ui->btnSpindleCCW);
        pupitre("br_auto", ui->btnSpindleAutoMan);
        pupitre("br_moins", ui->btnSpindleMinus);
        molette("br_pct", ui->dialSpindleOverride, ui->lblDialSpindle);
        pupitre("br_plus", ui->btnSpindlePlus);
        pupitre("br_marche", ui->btnSpindleStart);
        pupitre("br_arret", ui->btnSpindleStop);
    }
    // Déplacement
    {
        for (QWidget *b : { (QWidget*)ui->btnJogYPlus, (QWidget*)ui->btnJogZPlus, (QWidget*)ui->btnJogXMinus,
                            (QWidget*)ui->btnJogXPlus, (QWidget*)ui->btnJogYMinus, (QWidget*)ui->btnJogZMinus,
                            (QWidget*)ui->btnJogX1, (QWidget*)ui->btnJogX10, (QWidget*)ui->btnJogX100,
                            (QWidget*)ui->btnJogIncCont, (QWidget*)ui->btnJogRapid, (QWidget*)ui->btnJogMPG })
            bouton(b, 38);
        ui->btnJogX1->setText(QString::fromUtf8("×1"));
        ui->btnJogX10->setText(QString::fromUtf8("×10"));
        ui->btnJogX100->setText(QString::fromUtf8("×100"));
        // Disposition des axes comme CNC12 (croix X / Y, Z à part) : disposition d'origine
        pupitre("jog_yp", ui->btnJogYPlus);  pupitre("jog_zp", ui->btnJogZPlus);
        pupitre("jog_xm", ui->btnJogXMinus); pupitre("jog_xp", ui->btnJogXPlus);
        pupitre("jog_ym", ui->btnJogYMinus); pupitre("jog_zm", ui->btnJogZMinus);
        // x1 / x10 / x100 : vague + valeur
        ui->btnJogX1->setIcon(iconeSvg(SVG_X1));     ui->btnJogX1->setIconSize(QSize(30, 12));
        ui->btnJogX10->setIcon(iconeSvg(SVG_X10));   ui->btnJogX10->setIconSize(QSize(30, 12));
        ui->btnJogX100->setIcon(iconeSvg(SVG_X100)); ui->btnJogX100->setIconSize(QSize(30, 12));
        pupitre("jog_x1", ui->btnJogX1); pupitre("jog_x10", ui->btnJogX10); pupitre("jog_x100", ui->btnJogX100);
        // Boutons doubles : INC | CONT, la moitié active allumée
        // (un seul bouton bascule ne montrait pas clairement l'état)
        ui->btnJogIncCont->hide(); ui->btnJogRapid->hide();
        {
            auto *w = new QWidget(p);
            m_btnInc = new QPushButton(w); m_btnCont = new QPushButton(w);
            bouton(m_btnInc, 38); bouton(m_btnCont, 38);
            for (QPushButton *b : { m_btnInc, m_btnCont }) { b->setMinimumSize(0, 0); }
            auto *h = new QHBoxLayout(w); h->setSpacing(0); h->setContentsMargins(0, 0, 0, 0);
            h->addWidget(m_btnInc); h->addWidget(m_btnCont);
            pupitre("jog_inc", w);
        }
        m_btnInc->setText("INC"); m_btnCont->setText("CONT");
        m_btnInc->setToolTip(QString::fromUtf8("Jog incrémental (un pas par appui)"));
        m_btnCont->setToolTip(QString::fromUtf8("Jog continu"));
        pupitre("jog_mpg", ui->btnJogMPG);
        // Lent / rapide : carré en diagonale au centre de la croix
        auto *diag = new BoutonDiagonal(p);
        // 21/12/2026 : trois avances x1 / x10 / x100. Tortue = x1 ou x10 (un clic
        // bascule x10 <-> x1), lièvre = x100 (vitesse maxi). x1 / x10 allument la
        // tortue, x100 le lièvre.
        diag->clic = [this](bool rapide) {
            // Sans le jog par le PLC (PLC EazySmartNC décoché ou absent) : la
            // vitesse du jog continu est le LENT / RAPIDE de CNC12
            if (!m_plcRotDemande) {
                vcp->toggleRapid(); modeRapid = !modeRapid;
                refreshJogSteps();
                return;
            }
            // tortue = x1 (lent), lièvre = x100 (vitesse maxi) ; x10 : bouton x10
            if (rapide) { vcp->setX100(); jogStep = 100; }
            else        { vcp->setX1();   jogStep = 1; }
            refreshJogSteps();
        };
        m_btnLentRapide = diag;
        pupitre("jog_lent", diag);
        // Boutons doubles (INC | CONT) : 26/12/2026, comme CNC12, un clic sur
        // n'importe quelle moitié bascule le mode (plus besoin de viser)
        auto choisir = [this](QPushButton *b, bool voulu, bool *etat, bool rapide) {
            if (!b) return;
            Q_UNUSED(voulu);
            connect(b, &QPushButton::clicked, this, [this, etat, rapide]() {
                if (rapide) vcp->toggleRapid(); else vcp->toggleIncCont();
                *etat = !*etat;
                if (!rapide && vcp) vcp->setIncremental(modeInc);
                majCouleursPupitre(true);
            });
        };
        choisir(m_btnInc,    true,  &modeInc,   false);
        choisir(m_btnCont,   false, &modeInc,   false);
    }
    // Avance
    {
        jauge("jauge_f", ui->lblFeedOverride, ui->gaugeFeedOverride);
        bouton(ui->btnFeedMinus); bouton(ui->btnFeedPlus);
        pupitre("av_moins", ui->btnFeedMinus);
        molette("av_pct", ui->dialFeedOverride, ui->lblDialFeed);
        pupitre("av_plus", ui->btnFeedPlus);
    }
    // Cycle
    {
        // Comme le pupitre CNC12 (26/12/2026) : « Feed hold » (pause des axes) en grand,
        // « ■ Stop » (= Cycle Cancel, le Stop de CNC12) et RESET en dessous
        bouton(ui->btnCycleStart, 54); bouton(ui->btnFeedHold, 54);
        bouton(ui->btnCycleStop, 38);  bouton(ui->btnCycleReset, 38);
        ui->btnCycleStart->setIcon(QIcon()); ui->btnCycleStart->setText(QString::fromUtf8("▶ départ"));
        ui->btnFeedHold->setIcon(QIcon());   ui->btnFeedHold->setText(QString::fromUtf8("❚❚ Feed hold"));
        ui->btnCycleStop->setIcon(QIcon());  ui->btnCycleStop->setText(QString::fromUtf8("■ Stop"));
        ui->btnCycleStart->setToolButtonStyle(Qt::ToolButtonTextOnly);
        ui->btnCycleStop->setToolButtonStyle(Qt::ToolButtonTextOnly);
        ui->btnFeedHold->setToolTip(QString::fromUtf8("Pause des axes (Feed Hold), comme FEED HOLD de CNC12"));
        ui->btnCycleStop->setToolTip(QString::fromUtf8("Stop (Cycle Cancel), comme le Stop de CNC12"));
        // Pas de ▶ départ en Mode manuel : il lançait le programme chargé dans
        // CNC12 (dangereux). M, S, F s'exécutent tout de suite ; le programme
        // se lance depuis la page Exécution.
        ui->btnCycleStart->hide();
        pupitre("btn_arret", ui->btnFeedHold);
        pupitre("btn_stop", ui->btnCycleStop);
        pupitre("btn_reset", ui->btnCycleReset);
        // POM = bouton RESET HOME du pupitre CNC12 : un appui, CNC12 refait les points de référence
        m_btnPom = new QPushButton(QString::fromUtf8("⌂ POM  (points de référence)"), p);
        bouton(m_btnPom, 38);
        pupitre("btn_pom", m_btnPom);
        connect(m_btnPom, &QPushButton::clicked, this, [this]{
            if (!bridge || !bridge->isLoaded()) { ajouterMessageCnc(QString::fromUtf8("CNC12 non connecté")); return; }
            // Même commande que resources/vcp/Buttons/reset_home, lancée tout de suite comme le VCP
            const QString cmd = QString::fromLatin1("G65 \"#400\\system\\home_machine_cycle.cnc\"");
            Diagnostic::instance().commandeEnvoyee("POM " + cmd, bridge->sendMdiCommand(cmd, false));
            m_pomLancee = true; m_pomVueEnCours = false;
            qDebug() << "[POM]" << cmd;
        });
    }
    // (plus d'espace vide en bas : les boutons prennent la hauteur)

    // Bouton demandé effacé au clic
    connect(ui->btnCycleReset,  &QPushButton::clicked, this, [this]{ if (m_demande == "reset") m_demande.clear(); });
    connect(ui->btnCycleStart,  &QToolButton::clicked, this, [this]{ if (m_demande == "start") m_demande.clear(); });
    connect(ui->btnFeedHold,    &QPushButton::clicked, this, [this]{ if (m_demande == "hold")  m_demande.clear(); });

    majCouleursPupitre(true);
    m_pageManuel->rechargerDisposition();
}

void MainWindow::ajouterMessageCnc(const QString &brut)
{
    const QString msg = brut.trimmed();
    if (msg.isEmpty() || msg == m_dernierMsg) return;
    // 25/12/2026 : les messages vont sur les trois pages (Manuel, MDI, Exécution)
    if (m_executionPage) {
        m_executionPage->updateMessages(msg);
        const auto c = couleurMessageCnc12(msg, !demandeDepuisMessage(msg).isEmpty());
        m_executionPage->setCouleursMessage(c.first, c.second);
    }
    if (!m_dernierMsg.isEmpty()) {
        m_histMsg.prepend(m_dernierMsg);
        while (m_histMsg.size() > 100) m_histMsg.removeLast();
    }
    m_dernierMsg = QDateTime::currentDateTime().toString("HH:mm:ss") + "  " + msg;
    // Messages rejoués depuis msg_log.txt au démarrage d'EazyNC : historique
    // seulement, ils ne redemandent pas RESET (CNC12 a pu être remis en marche
    // depuis). L'état réel (SV_STOP) décide.
    const QString dem = demandeDepuisMessage(msg);
    if (!m_rejeuMsgLog) m_demande = dem;
    const bool afficherDemande = !dem.isEmpty() && !m_rejeuMsgLog;
    if (m_lblMsgDernier) {
        static const QHash<QString, QString> nom = {
            { "reset", "RESET" }, { "start", QString::fromUtf8("DÉPART CYCLE") }, { "hold", "STOP" } };
        if (afficherDemande) {
            m_lblMsgDernier->setText(QString::fromUtf8("⚠  %1      → appuyer sur %2").arg(msg.toHtmlEscaped(), nom.value(dem)));
            Theme::poser(m_lblMsgDernier, styleMessageCnc12(couleurMessageCnc12(msg, true)));
        } else {
            m_lblMsgDernier->setText(msg.toHtmlEscaped());
            Theme::poser(m_lblMsgDernier, styleMessageCnc12(couleurMessageCnc12(msg, false)));
        }
    }
    if (ui->txtMessages) {
        QString html;
        for (const QString &l : std::as_const(m_histMsg)) {
            const QString sans = l.mid(l.indexOf("  ") + 2);           // sans l'heure
            const auto col = couleurMessage(sans);
            html += QString("<div style='color:%1;'>%2</div>").arg(col.second, l.toHtmlEscaped());
        }
        ui->txtMessages->setHtml(html);
    }
    majCouleursPupitre(true);
}

void MainWindow::majCouleursPupitre(bool forcer)
{
    const bool phase = (QDateTime::currentMSecsSinceEpoch() / 500) % 2 == 0;
    // États lus dans CNC12 au plus toutes les 300 ms. Voyants du panneau
    // (sorties PLC, acorn_mill_plc.src) : l'affichage suit CNC12, pas nos clics.
    enum { OUT_AUTO = 1058, OUT_CW = 1063, OUT_CCW = 1068, OUT_BROCHE = 1073,
           OUT_INCR = 1082, OUT_X1 = 1083, OUT_X10 = 1084, OUT_X100 = 1085, OUT_MPG = 1086,
           OUT_RAPIDE = 1094, OUT_HOLD = 1104 };
    static qint64 tLu = 0;
    static bool enCours = false, hold = false, broche = false, cw = false, ccw = false;
    const qint64 maintenant = QDateTime::currentMSecsSinceEpoch();
    const bool cnc = bridge && bridge->isLoaded();
    if (forcer || maintenant - tLu > 300) {
        tLu = maintenant;
        enCours = cnc && bridge->programmeEnCours();
        if (cnc) {
            hold    = bridge->voyant(OUT_HOLD);
            broche  = bridge->voyant(OUT_BROCHE) || bridge->memoire(202);   // OUT1073 jamais piloté dans le PLC Acorn : SpindleEnableOut_M (MEM202)
            cw      = bridge->voyant(OUT_CW);
            ccw     = bridge->voyant(OUT_CCW);
            modeInc   = bridge->voyant(OUT_INCR);
            // Voyant 1094 allumé = jog LENT (PLC Centroid : SET à la mise sous tension
            // si le rapide n'est pas le défaut, SET au palpeur déclenché) : inversé ici
            modeRapid = !bridge->voyant(OUT_RAPIDE);
            modeMPG   = bridge->voyant(OUT_MPG);
            modeMan   = !bridge->voyant(OUT_AUTO);
            if (bridge->voyant(OUT_X1)) jogStep = 1;
            else if (bridge->voyant(OUT_X10)) jogStep = 10;
            else if (bridge->voyant(OUT_X100)) jogStep = 100;
            if (vcp) vcp->setIncremental(modeInc);
            // État réel de CNC12 : MEM527 = écho de SV_STOP (1 = arrêt d'urgence / reset à faire)
            const bool enStop = bridge->memoire(527);
            static int stopAvant = -1;
            if (int(enStop) != stopAvant) { stopAvant = enStop; qDebug() << "[CNC12] SV_STOP =" << enStop; }
            if (enStop) m_demande = "reset";                 // clignote jusqu'à ce que CNC12 soit vraiment prêt
            else if (m_demande == "reset") {
                m_demande.clear();
                if (m_lblMsgDernier && m_lblMsgDernier->text().contains(QString::fromUtf8("→ appuyer sur RESET"))) {
                    const QString t = m_dernierMsg.mid(m_dernierMsg.indexOf("  ") + 2);
                    m_lblMsgDernier->setText(t.toHtmlEscaped());
                    Theme::poser(m_lblMsgDernier, styleMessageCnc12(couleurMessageCnc12(t, false)));
                }
            }
            m_cncEnStop = enStop;
        } else {
            hold = false; broche = false; cw = false; ccw = false;
        }
        ui->btnJogIncCont->setText(modeInc ? "INCR" : "CONT");
        ui->btnJogRapid->setText(modeRapid ? "RAPIDE" : "LENT");
        ui->btnSpindleAutoMan->setText(modeMan ? "MAN" : "AUTO");
    }

    auto poser = [&](QWidget *b, const char *couleur, bool actif, const QString &demande = QString()) {
        if (!b) return;
        const bool clignote = !demande.isEmpty() && m_demande == demande;
        const bool allume = clignote ? phase : actif;
        const QString st = styleBouton(couleur, allume, b == ui->btnCycleStart || b == ui->btnFeedHold ? 12 : 9);
        if (!forcer && m_styleBtn.value(b) == st) return;
        m_styleBtn[b] = st;
        Theme::poser(b, st);
    };
    poser(ui->btnCycleStart, VERT, enCours, "start");
    poser(ui->btnCycleStop,  ROUGE, false);
    poser(ui->btnFeedHold,   ORANGE, hold, "hold");
    poser(ui->btnCycleReset, BLEU, false, "reset");
    poser(m_btnPom, BLEU, false, "pom");
    majBoutonsCadrePom();
    poser(ui->btnSpindleStart, VERT, broche);
    poser(ui->btnSpindleStop,  ROUGE, false);
    poser(ui->btnSpindleCW,  VERT, broche && cw);     // sens allumé seulement broche en marche
    poser(ui->btnSpindleCCW, VERT, broche && ccw);
    poser(ui->btnSpindleAutoMan, BLEU, !modeMan);
    poser(ui->btnSpindleMinus, nullptr, false);
    poser(ui->btnSpindlePlus,  nullptr, false);
    poser(ui->btnFeedMinus, nullptr, false);
    poser(ui->btnFeedPlus,  nullptr, false);
    poser(ui->btnJogX1,   BLEU, jogStep == 1);
    poser(ui->btnJogX10,  BLEU, jogStep == 10);
    poser(ui->btnJogX100, BLEU, jogStep == 100);
    auto poserMoitie = [&](QPushButton *b, const char *couleur, bool actif, bool gauche) {
        if (!b) return;
        const QString st = styleMoitie(couleur, actif, gauche);
        if (!forcer && m_styleBtn.value(b) == st) return;
        m_styleBtn[b] = st;
        Theme::poser(b, st);
    };
    // Couleur des dessins : foncé sur fond clair / vert / orange, blanc sur bleu,
    // clair sur bouton éteint en mode sombre (sinon invisibles)
    auto poserIcone = [&](QAbstractButton *b, const char *svg, const char *couleur, bool allume) {
        if (!b) return;
        QString c = "#2b2b2b";
        if (allume && couleur && QString(couleur) == BLEU) c = "#FFFFFF";
        else if (!allume && Theme::sombre()) c = "#E6E6E6";
        if (!forcer && b->property("icoCouleur").toString() == c) return;
        b->setProperty("icoCouleur", c);
        b->setIcon(iconeSvg(svg, c));
    };
    poserIcone(ui->btnJogX1,   SVG_X1,   BLEU, jogStep == 1);
    poserIcone(ui->btnJogX10,  SVG_X10,  BLEU, jogStep == 10);
    poserIcone(ui->btnJogX100, SVG_X100, BLEU, jogStep == 100);
    if (m_btnLentRapide) {
        static_cast<BoutonDiagonal *>(m_btnLentRapide)->setRapide(m_plcRotDemande ? jogStep == 100 : modeRapid);
        if (forcer) m_btnLentRapide->update();     // changement de thème
    }
    poserMoitie(m_btnInc,    BLEU,   modeInc,    true);
    poserMoitie(m_btnCont,   BLEU,   !modeInc,   false);
    poser(ui->btnJogMPG,   BLEU, modeMPG);
    for (QWidget *b : { (QWidget*)ui->btnJogXPlus, (QWidget*)ui->btnJogXMinus, (QWidget*)ui->btnJogYPlus,
                        (QWidget*)ui->btnJogYMinus, (QWidget*)ui->btnJogZPlus, (QWidget*)ui->btnJogZMinus })
        poser(b, nullptr, false);
}


// ─────────────────────────────────────────────────────────────
//  NAVIGATION ONGLETS
// ─────────────────────────────────────────────────────────────
// Petites icônes des onglets, dessinées (couleur du texte de l'onglet)
static QIcon iconeOnglet(int page, const QColor &c)
{
    const int s = 22;
    QPixmap px(s * 2, s * 2);
    px.setDevicePixelRatio(2.0);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(c, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    switch (page) {
    case 0: {   // Mode manuel : une main (doigts levés)
        QPainterPath m;
        // doigts (de gauche à droite), puis la paume et le pouce
        const double xs[4] = { 6.0, 9.2, 12.4, 15.6 };
        const double hauts[4] = { 6.0, 3.0, 2.5, 4.5 };
        for (int k = 0; k < 4; ++k)
            m.addRoundedRect(QRectF(xs[k] - 1.4, hauts[k], 2.8, 11.5 - hauts[k]), 1.4, 1.4);
        m.addRoundedRect(QRectF(4.6, 9.5, 12.4, 9.5), 3.5, 3.5);
        QPainterPath pouce;
        pouce.moveTo(5.2, 14.5);
        pouce.cubicTo(3.6, 12.6, 1.6, 10.6, 2.6, 9.4);
        pouce.cubicTo(3.6, 8.4, 5.4, 10.2, 6.6, 11.8);
        m.addPath(pouce);
        p.setBrush(c);
        p.setPen(Qt::NoPen);
        p.drawPath(m.simplified());
        break; }
    case 2: {   // Exécution : départ cycle
        QPainterPath tr; tr.moveTo(7, 4); tr.lineTo(18, 11); tr.lineTo(7, 18); tr.closeSubpath();
        p.setBrush(c); p.drawPath(tr);
        break; }
    case 3:     // MDI : ligne de commande
        p.drawRoundedRect(QRectF(2.5, 4, 17, 14), 2, 2);
        p.drawPolyline(QPolygonF({QPointF(6, 8), QPointF(9, 11), QPointF(6, 14)}));
        p.drawLine(QPointF(11, 14), QPointF(16, 14));
        break;
    case 1:     // Programme : feuille avec des lignes
        p.drawPolygon(QPolygonF({QPointF(5, 2.5), QPointF(13, 2.5), QPointF(17, 6.5), QPointF(17, 19.5), QPointF(5, 19.5)}));
        p.drawLine(QPointF(8, 9), QPointF(14, 9));
        p.drawLine(QPointF(8, 12.5), QPointF(14, 12.5));
        p.drawLine(QPointF(8, 16), QPointF(12, 16));
        break;
    case 4: {   // Simulation : cube
        const QPointF a(11, 3), b(19, 7), cc(19, 15), d(11, 19), e(3, 15), f(3, 7), m(11, 11);
        p.drawPolygon(QPolygonF({a, b, cc, d, e, f}));
        p.drawLine(f, m); p.drawLine(b, m); p.drawLine(m, d);
        break; }
    case 5:     // Fichiers : dossier
        p.drawPolygon(QPolygonF({QPointF(2.5, 6), QPointF(8, 6), QPointF(10, 8), QPointF(19.5, 8),
                                 QPointF(19.5, 18), QPointF(2.5, 18)}));
        p.drawLine(QPointF(2.5, 10.5), QPointF(19.5, 10.5));
        break;
    }
    p.end();
    return QIcon(px);
}

void MainWindow::setupNavigation()
{
    // 26/12/2026 : ordre des onglets Manuel, Exécution, MDI, Programme,
    // Simulation, Fichiers (les numéros de page ne changent pas)
    if (auto *lay = qobject_cast<QBoxLayout *>(ui->tabModeManuel->parentWidget()->layout())) {
        const QList<QToolButton *> ordre = { ui->tabModeManuel, ui->tabExecution, ui->tabMDI,
                                             ui->tabProgrammation, ui->tabSimulation, ui->tabFichiers };
        int debut = lay->count();
        for (QToolButton *b : ordre) debut = qMin(debut, lay->indexOf(b));
        for (QToolButton *b : ordre) lay->removeWidget(b);
        for (int i = 0; i < ordre.size(); ++i) lay->insertWidget(debut + i, ordre[i]);
    }
    for (QToolButton *b : { ui->tabModeManuel, ui->tabProgrammation, ui->tabExecution,
                            ui->tabMDI, ui->tabSimulation, ui->tabFichiers }) {
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setIconSize(QSize(22, 22));
    }
    connect(ui->tabModeManuel,    &QToolButton::clicked, this, [this](){ switchPage(0); });
    connect(ui->tabProgrammation, &QToolButton::clicked, this, [this](){ switchPage(1); });
    connect(ui->tabExecution,     &QToolButton::clicked, this, [this](){ switchPage(2); });
    connect(ui->tabMDI,           &QToolButton::clicked, this, [this](){ switchPage(3); });
    connect(ui->tabSimulation,    &QToolButton::clicked, this, [this](){ switchPage(4); });
    connect(ui->tabFichiers,      &QToolButton::clicked, this, [this](){
        m_previousPage = m_currentPage;
        m_fileBrowserPage->setFilterType(EazyFileType::Unknown);    // onglet Fichiers : tous les types
        m_fileBrowserPage->setLectureSeule(false);
        switchPage(5);
    });
}

// ─────────────────────────────────────────────────────────────
//  VCP — boutons communs Manuel + MDI
// ─────────────────────────────────────────────────────────────
void MainWindow::setupVcp()
{
    // ── FEED OVERRIDE Manuel ──────────────────────────────────
    connect(ui->btnFeedPlus,  &QPushButton::pressed,  this, [this](){ vcp->feedPlus(true); });
    connect(ui->btnFeedPlus,  &QPushButton::released, this, [this](){ vcp->feedPlus(false); });
    connect(ui->btnFeedMinus, &QPushButton::pressed,  this, [this](){ vcp->feedMinus(true); });
    connect(ui->btnFeedMinus, &QPushButton::released, this, [this](){ vcp->feedMinus(false); });
    connect(ui->btnFeedHold,  &QPushButton::clicked,  this, [this](){ vcp->feedHold(); });
    connect(ui->btnSpindlePlus,  &QPushButton::pressed,  this, [this](){ vcp->spindlePlus(true); });
    connect(ui->btnSpindlePlus,  &QPushButton::released, this, [this](){ vcp->spindlePlus(false); });
    connect(ui->btnSpindleMinus, &QPushButton::pressed,  this, [this](){ vcp->spindleMinus(true); });
    connect(ui->btnSpindleMinus, &QPushButton::released, this, [this](){ vcp->spindleMinus(false); });

    // ── FEED OVERRIDE MDI (memes actions) ────────────────────
    connect(ui->btnMdiFeedPlus,  &QPushButton::pressed,  this, [this](){ vcp->feedPlus(true); });
    connect(ui->btnMdiFeedPlus,  &QPushButton::released, this, [this](){ vcp->feedPlus(false); });
    connect(ui->btnMdiFeedMinus, &QPushButton::pressed,  this, [this](){ vcp->feedMinus(true); });
    connect(ui->btnMdiFeedMinus, &QPushButton::released, this, [this](){ vcp->feedMinus(false); });
    connect(ui->btnMdiFeedHold,  &QPushButton::clicked,  this, [this](){ vcp->feedHold(); });
    connect(ui->btnMdiSpindlePlus,  &QPushButton::pressed,  this, [this](){ vcp->spindlePlus(true); });
    connect(ui->btnMdiSpindlePlus,  &QPushButton::released, this, [this](){ vcp->spindlePlus(false); });
    connect(ui->btnMdiSpindleMinus, &QPushButton::pressed,  this, [this](){ vcp->spindleMinus(true); });
    connect(ui->btnMdiSpindleMinus, &QPushButton::released, this, [this](){ vcp->spindleMinus(false); });

    // ── BI-ÉTAT Manuel ────────────────────────────────────────
    connect(ui->btnJogIncCont, &QPushButton::clicked, this, [this](){
        vcp->toggleIncCont(); modeInc=!modeInc; refreshIncCont();
    });
    connect(ui->btnJogRapid, &QPushButton::clicked, this, [this](){
        vcp->toggleRapid(); modeRapid=!modeRapid; refreshLentRapide();
    });
    connect(ui->btnSpindleAutoMan, &QPushButton::clicked, this, [this](){
        vcp->toggleManAuto(); modeMan=!modeMan; refreshManAuto();
    });

    // ── BI-ÉTAT MDI ───────────────────────────────────────────
    connect(ui->btnMdiJogIncCont, &QPushButton::clicked, this, [this](){
        vcp->toggleIncCont(); modeInc=!modeInc;
        ui->btnMdiJogIncCont->setText(modeInc ? "INC" : "CONT");
        ui->btnMdiJogIncCont->setStyleSheet(modeInc ? S_INC : S_CONT);
    });
    connect(ui->btnMdiJogRapid, &QPushButton::clicked, this, [this](){
        vcp->toggleRapid(); modeRapid=!modeRapid;
        ui->btnMdiJogRapid->setText(modeRapid ? "RAPIDE" : "LENT");
        ui->btnMdiJogRapid->setStyleSheet(modeRapid ? S_RAPID : S_LENT);
    });

    // ── JOG AXES Manuel ──────────────────────────────────────
    connect(ui->btnJogXPlus, &QPushButton::pressed,  this, [this](){ jogAxe(0, +1, true); });
    connect(ui->btnJogXPlus, &QPushButton::released, this, [this](){ jogAxe(0, +1, false); });
    connect(ui->btnJogXMinus, &QPushButton::pressed,  this, [this](){ jogAxe(0, -1, true); });
    connect(ui->btnJogXMinus, &QPushButton::released, this, [this](){ jogAxe(0, -1, false); });
    connect(ui->btnJogYPlus, &QPushButton::pressed,  this, [this](){ jogAxe(1, +1, true); });
    connect(ui->btnJogYPlus, &QPushButton::released, this, [this](){ jogAxe(1, +1, false); });
    connect(ui->btnJogYMinus, &QPushButton::pressed,  this, [this](){ jogAxe(1, -1, true); });
    connect(ui->btnJogYMinus, &QPushButton::released, this, [this](){ jogAxe(1, -1, false); });
    connect(ui->btnJogZPlus, &QPushButton::pressed,  this, [this](){ jogAxe(2, +1, true); });
    connect(ui->btnJogZPlus, &QPushButton::released, this, [this](){ jogAxe(2, +1, false); });
    connect(ui->btnJogZMinus, &QPushButton::pressed,  this, [this](){ jogAxe(2, -1, true); });
    connect(ui->btnJogZMinus, &QPushButton::released, this, [this](){ jogAxe(2, -1, false); });

    // ── JOG AXES MDI (memes axes) ────────────────────────────
    connect(ui->btnMdiJogXPlus, &QPushButton::pressed,  this, [this](){ jogAxe(0, +1, true); });
    connect(ui->btnMdiJogXPlus, &QPushButton::released, this, [this](){ jogAxe(0, +1, false); });
    connect(ui->btnMdiJogXMinus, &QPushButton::pressed,  this, [this](){ jogAxe(0, -1, true); });
    connect(ui->btnMdiJogXMinus, &QPushButton::released, this, [this](){ jogAxe(0, -1, false); });
    connect(ui->btnMdiJogYPlus, &QPushButton::pressed,  this, [this](){ jogAxe(1, +1, true); });
    connect(ui->btnMdiJogYPlus, &QPushButton::released, this, [this](){ jogAxe(1, +1, false); });
    connect(ui->btnMdiJogYMinus, &QPushButton::pressed,  this, [this](){ jogAxe(1, -1, true); });
    connect(ui->btnMdiJogYMinus, &QPushButton::released, this, [this](){ jogAxe(1, -1, false); });
    connect(ui->btnMdiJogZPlus, &QPushButton::pressed,  this, [this](){ jogAxe(2, +1, true); });
    connect(ui->btnMdiJogZPlus, &QPushButton::released, this, [this](){ jogAxe(2, +1, false); });
    connect(ui->btnMdiJogZMinus, &QPushButton::pressed,  this, [this](){ jogAxe(2, -1, true); });
    connect(ui->btnMdiJogZMinus, &QPushButton::released, this, [this](){ jogAxe(2, -1, false); });

    // ── JOG PAS Manuel ───────────────────────────────────────
    connect(ui->btnJogX1,   &QPushButton::clicked, this, [this](){ vcp->setX1();   jogStep=1;   refreshJogSteps(); });
    connect(ui->btnJogX10,  &QPushButton::clicked, this, [this](){ vcp->setX10();  jogStep=10;  refreshJogSteps(); });
    connect(ui->btnJogX100, &QPushButton::clicked, this, [this](){ vcp->setX100(); jogStep=100; refreshJogSteps(); });
    connect(ui->btnJogMPG,  &QPushButton::clicked, this, [this](){ vcp->toggleMPG(); modeMPG=!modeMPG; majCouleursPupitre(true); });

    // ── JOG PAS MDI ──────────────────────────────────────────
    connect(ui->btnMdiJogX1,   &QPushButton::clicked, this, [this](){ vcp->setX1();   jogStep=1; });
    connect(ui->btnMdiJogX10,  &QPushButton::clicked, this, [this](){ vcp->setX10();  jogStep=10; });
    connect(ui->btnMdiJogX100, &QPushButton::clicked, this, [this](){ vcp->setX100(); jogStep=100; });
    connect(ui->btnMdiJogMPG,  &QPushButton::clicked, this, [this](){ vcp->toggleMPG(); modeMPG=!modeMPG; });

    // ── BROCHE Manuel ────────────────────────────────────────
    connect(ui->btnSpindleCW,    &QPushButton::clicked, this, [this](){ vcp->spindleCW(); });
    connect(ui->btnSpindleCCW,   &QPushButton::clicked, this, [this](){ vcp->spindleCCW(); });
    connect(ui->btnSpindleStop,  &QPushButton::clicked, this, [this](){ vcp->spindleStop(); });
    connect(ui->btnSpindleStart, &QPushButton::clicked, this, [this](){ vcp->spindleStart(); });

    // ── BROCHE MDI ───────────────────────────────────────────
    connect(ui->btnMdiSpindleCW,    &QPushButton::clicked, this, [this](){ vcp->spindleCW(); });
    connect(ui->btnMdiSpindleCCW,   &QPushButton::clicked, this, [this](){ vcp->spindleCCW(); });
    connect(ui->btnMdiSpindleStop,  &QToolButton::clicked, this, [this](){ vcp->spindleStop(); });
    connect(ui->btnMdiSpindleStart, &QToolButton::clicked, this, [this](){ vcp->spindleStart(); });

    // ── CYCLE Manuel ──────────────────────────────────────────
    // ▶ départ du Mode manuel : ne lance JAMAIS le programme chargé dans
    // CNC12 (avant : il le démarrait, c'était dangereux). Il reprend
    // seulement un mouvement en cours arrêté par HOLD. Le programme se
    // lance depuis la page Exécution.
    connect(ui->btnCycleStart, &QToolButton::clicked, this, [this](){
        if (bridge && bridge->isLoaded() && bridge->programmeEnCours()) { vcp->cycleStart(); return; }
        ajouterMessageCnc(QString::fromUtf8("▶ départ : rien à reprendre. En Mode manuel, il ne lance pas le programme "
                                            "(la commande Broche s'exécute tout de suite ; le programme se lance depuis la page Exécution)."));
    });
    connect(ui->btnCycleStop,  &QToolButton::clicked, this, [this](){ arretProgramme(); });
    connect(ui->btnCycleReset, &QPushButton::clicked, this, [this](){ vcp->reset(); });

    // ── CYCLE MDI ────────────────────────────────────────────
    // ▶ départ de la page MDI : exécute la ligne choisie du programme MDI.
    // Il ne lance JAMAIS le programme chargé dans CNC12 ; il reprend
    // seulement un mouvement en cours arrêté par HOLD.
    connect(ui->btnMdiCycleStart, &QToolButton::clicked, this, [this](){
        if (commandeEnCours()) { vcp->cycleStart(); return; }    // ligne MDI en pause : reprise
        // programme en arrêt avance : on le reprend depuis la page Exécution
        if (bridge && bridge->isLoaded() && bridge->programmeEnCours()) {
            switchPage(2);
            alerte(QString::fromUtf8("EazyNC : un programme est en cours (arrêt avance) — reprends-le ici avec Départ"));
            return;
        }
        if (m_mdi) m_mdi->executerLigne();
    });
    connect(ui->btnMdiCycleStop,  &QToolButton::clicked, this, [this](){ arretProgramme(); });
    connect(ui->btnMdiCycleReset, &QPushButton::clicked, this, [this](){ vcp->reset(); });
}

// ─────────────────────────────────────────────────────────────
//  MDI — saisie et validation de commande
// ─────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────
//  M3 / M4 : la macro M3/M4 de CNC12 attend en boucle la broche en AUTO
//  (« Select Auto Spindle ») et bloque tout derrière. Le bouton AUTO/MAN
//  est une BASCULE, et la carte Acorn remet le correcteur broche à 10 %
//  à chaque passage en MAN (100 % en AUTO). Donc : on lit l'état avec la
//  même variable que la macro (#61058), on n'appuie QUE si la broche est
//  vraiment en MAN, et on n'envoie la commande qu'une fois AUTO confirmé.
// ─────────────────────────────────────────────────────────────
// État AUTO de la broche : #61058 si l'API le donne, sinon le voyant OUT1058
// (le même que celui qui affiche AUTO/MAN dans le pupitre). 1 = AUTO, 0 = MAN, -1 = inconnu.
int MainWindow::etatBrocheAuto() const
{
    if (!bridge || !bridge->isLoaded()) return -1;
    const double v = bridge->variableSysteme(61058, -1.0);
    if (v > -0.5) return v >= 0.5 ? 1 : 0;
    return bridge->voyant(1058) ? 1 : 0;
}

void MainWindow::avecBrocheAuto(const QString &cmd, std::function<void()> suite)
{
    static const QRegularExpression reM34("(^|[^0-9])M0*[34](?![0-9])", QRegularExpression::CaseInsensitiveOption);
    if (!cmd.contains(reM34) || !bridge || !bridge->isLoaded()) { suite(); return; }
    if (etatBrocheAuto() != 0) { suite(); return; }             // AUTO (ou inconnu) : on envoie
    // MAN : on ne touche JAMAIS au bouton AUTO/MAN (il remet le correcteur à 10 %)
    ajouterMessageCnc(QString::fromUtf8("Broche en MAN : passe en AUTO, puis renvoie %1").arg(cmd));
}

void MainWindow::verifBrocheAuto(const QString &cmd, std::function<void()> suite, int essai)
{
    if (etatBrocheAuto() == 1) {
        modeMan = false;
        refreshManAuto();
        suite();
        return;
    }
    if (essai >= 15) {                                          // 1,5 s sans AUTO : on n'envoie rien, on ne rebascule pas
        ajouterMessageCnc(QString::fromUtf8("AUTO non confirmé : %1 n'est pas envoyé. Vérifie le bouton AUTO/MAN.").arg(cmd));
        return;
    }
    QTimer::singleShot(100, this, [this, cmd, suite, essai]{ verifBrocheAuto(cmd, suite, essai + 1); });
}

// ─────────────────────────────────────────────────────────────
//  PAGE MDI : même thème que le Mode manuel
//  gauche : position pièce (cadres bleus), outil / avance / broche,
//  journal ; centre : programme MDI ; droite : le pupitre du Mode
//  manuel (broche, déplacement, avance, cycle), déplacé d'une page
//  à l'autre (un seul pupitre, mêmes boutons, mêmes états).
// ─────────────────────────────────────────────────────────────
void MainWindow::construirePageMdi()
{
    QWidget *p = ui->pageMdi;
    delete p->layout();
    for (QWidget *w : p->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
        w->hide();

    // 25/12/2026 : page faite d'éléments séparés (Configuration → Disposition)
    auto *racine = new QHBoxLayout(p);
    racine->setContentsMargins(2, 2, 2, 2);
    m_pageMdi = new PageModulable("mdi", p);
    racine->addWidget(m_pageMdi);
    PageModulable *pm = m_pageMdi;
    auto fixe = [pm](const char *id, QWidget *w) { pm->ajouterFixe(QString::fromLatin1(id), new ConteneurElt(w)); };

    const QString mono = "'IBM Plex Mono','Consolas','Courier New',monospace";
    const QString styleTitre = "QLabel{color:#6a6a7a;font-size:8pt;font-weight:bold;background:transparent;border:none;}";

    // ── Position ────────────────────────────────────────────
    {
        auto *tp = new QLabel(Unites::texteCnc(QString::fromUtf8("Position pièce (mm)")), p);
        tp->setStyleSheet(styleTitre);
        fixe("titre_manuel", tp);
        const std::pair<QPushButton*, QLabel*> axes[3] = {
            { ui->btnMdiWorkX, ui->lblMdiWorkX }, { ui->btnMdiWorkY, ui->lblMdiWorkYDro }, { ui->btnMdiWorkZ, ui->lblMdiWorkZDro } };
        const char *ids[3] = { "dro_origine_x", "dro_origine_y", "dro_origine_z" };
        const char *noms = "XYZ";
        for (int i = 0; i < 3; ++i) {
            auto *f = new QFrame(p);
            f->setObjectName("cadreDro");
            f->setStyleSheet("QFrame#cadreDro{background:#E3EEFA;border:2px solid #3E6E9E;border-radius:7px;}");
            auto *h = new QHBoxLayout(f); h->setContentsMargins(0, 0, 0, 0); h->setSpacing(0);
            QPushButton *b = axes[i].first;
            QLabel *l = axes[i].second;
            b->setParent(f);
            b->setText(QString(QChar(noms[i])));
            b->setFixedWidth(58);
            b->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
            Theme::poser(b, "QPushButton{background:#2F5C8A;color:#FFFFFF;font-size:20pt;font-weight:bold;border:none;"
                            "border-right:2px solid #3E6E9E;border-top-left-radius:5px;border-bottom-left-radius:5px;}"
                            "QPushButton:hover{background:#3A6C9E;}QPushButton:pressed{background:#24496E;}");
            b->show();
            l->setParent(f);
            l->setStyleSheet(QString("QLabel{font-family:%1;font-weight:bold;color:#13263A;"
                                     "background:transparent;border:none;padding-right:8px;}").arg(mono));
            l->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            l->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
            l->show();
            policeAutoLabel(l, 0.55, "-0000.0000");
            h->addWidget(b);
            h->addWidget(l, 1);
            fixe(ids[i], f);
        }
    }
    // ── Outil, broche, avance ───────────────────────────────
    {
        const QString styleVal = "QLabel{font-size:10pt;font-weight:bold;color:#000000;background:transparent;border:none;}";
        auto *w = new QWidget(p);
        auto *h = new QHBoxLayout(w); h->setContentsMargins(4, 0, 4, 0); h->setSpacing(10);
        auto *t = new QLabel("Outil", w); t->setStyleSheet(styleTitre);
        ui->lblMdiTool2->setParent(w);
        ui->lblMdiTool2->setStyleSheet(styleVal); ui->lblMdiTool2->show();
        h->addWidget(t); h->addWidget(ui->lblMdiTool2, 1);
        fixe("info_outil", w);
        // 23/12/2026 : broche et avance en grand avec la barre du pourcentage
        ui->lblMdiFeedrate2->hide(); ui->lblMdiSpindle2->hide();
        fixe("vitesse", grosValeur(p, "Broche", m_grosS2, m_pctS2));
        fixe("barre_s", grosBarre(p, m_barS2));
        fixe("avance", grosValeur(p, "Avance", m_grosF2, m_pctF2));
        fixe("barre_f", grosBarre(p, m_barF2));
        majGrosBrocheAvance();
    }
    // ── Journal ─────────────────────────────────────────────
    ui->txtMdiHistory->setReadOnly(true);
    ui->txtMdiHistory->setStyleSheet(QString("QTextEdit{background:#FFFFFF;border:1px solid #B0B0B0;border-radius:4px;"
                                             "font-family:%1;font-size:9pt;color:#404040;}").arg(mono));
    ui->txtMdiHistory->show();
    fixe("journal_mdi", ui->txtMdiHistory);

    // ── Programme MDI ───────────────────────────────────────
    if (m_mdi) {
        m_mdi->show();
        fixe("editeur_mdi", m_mdi);
    }
    // ── Pupitre : les mêmes boutons que le Mode manuel ──────
    for (const QString &id : std::as_const(m_pupitreIds))
        pm->ajouterFixe(id, m_pupitre.value(id));
    m_pageMdi->rechargerDisposition();
}

void MainWindow::rechargerDispositions()
{
    if (m_executionPage) m_executionPage->rechargerDisposition();
    if (m_pageMdi) m_pageMdi->rechargerDisposition();
    if (m_pageManuel) m_pageManuel->rechargerDisposition();
    // le pupitre retourne sur la page affichée
    if (m_currentPage == 3) placerPupitre(true); else placerPupitre(false);
}

void MainWindow::placerPupitre(bool mdi)
{
    // le pupitre (mêmes boutons) passe sur la page affichée, à sa place dans
    // la disposition de cette page
    PageModulable *pg = mdi ? m_pageMdi : m_pageManuel;
    if (pg) pg->prendreFixes();
}

void MainWindow::setupMdi()
{
    // ── Programme MDI façon $MDI de la TNC (remplace la saisie d'une ligne) ──
    //  Plusieurs lignes gardées, ligne choisie au clic ou aux flèches,
    //  exécution pas à pas, softkeys de saisie G0/G1/G2-G3/S M/T M6/G54.
    m_mdi = new MdiEditor(ui->pageMdi);
    ui->txtMdiInput->hide();
    ui->btnMdiSend->hide();
    for (QLabel *l : ui->pageMdi->findChildren<QLabel*>()) {
        if (l->text() == QLatin1String("Commande G-code :")) l->hide();
        else if (l->text() == QLatin1String("Historique MDI")) l->setText(QString::fromUtf8("Journal (lignes envoyées)"));
    }
    // Le programme MDI prend le centre de la page, en grand (comme un
    // éditeur) ; à gauche les cotes et le journal des lignes envoyées
    std::function<QBoxLayout*(QLayout*)> chercher = [&](QLayout *lay) -> QBoxLayout* {
        if (!lay) return nullptr;
        if (auto *b = qobject_cast<QBoxLayout*>(lay); b && b->indexOf(ui->txtMdiHistory) >= 0) return b;
        for (int i = 0; i < lay->count(); ++i)
            if (QBoxLayout *r = chercher(lay->itemAt(i)->layout())) return r;
        return nullptr;
    };
    auto *pageLay = qobject_cast<QBoxLayout*>(ui->pageMdi->layout());
    QBoxLayout *centre = (pageLay && pageLay->count() > 1) ? qobject_cast<QBoxLayout*>(pageLay->itemAt(1)->layout()) : nullptr;
    if (centre) {
        for (int i = centre->count() - 1; i >= 0; --i)      // le vide du bas laisse la place
            if (centre->itemAt(i)->spacerItem()) delete centre->takeAt(i);
        centre->addWidget(m_mdi, 1);
        pageLay->setStretch(0, 2);
        pageLay->setStretch(1, 5);
        if (QBoxLayout *gauche = chercher(pageLay)) gauche->setStretchFactor(ui->txtMdiHistory, 1);
    } else if (QBoxLayout *col = chercher(ui->pageMdi->layout())) {
        const int i = col->indexOf(ui->txtMdiHistory);   // repli : colonne de gauche
        col->insertWidget(qMax(0, i - 1), m_mdi, 1);
        ui->txtMdiHistory->setMaximumHeight(110);
    }

    // Softkeys du MDI : une page de plus dans la pile
    ui->softkeyStack->addWidget(m_mdi->barreSoftkeys());
    m_skIdxMdi = ui->softkeyStack->indexOf(m_mdi->barreSoftkeys());

    // Une ligne à exécuter : CNC12 attend ▶ Départ cycle (comme la TNC)
    connect(m_mdi, &MdiEditor::commande, this, [this](const QString &cmd) {
        // M3 / M4 : broche en AUTO confirmée avant d'envoyer
        avecBrocheAuto(cmd, [this, cmd]() {
        if (!bridge || !bridge->isLoaded()) {
            ui->txtMdiHistory->append(QString::fromUtf8("<span style='color:#C62828;font-weight:bold;'>%1 — CNC12 non connecté : rien envoyé</span>")
                                          .arg(cmd.toHtmlEscaped()));
            m_mdi->ligneEnvoyee(false);
            return;
        }
        // Exécution directe (CNC12 refuse le mode « attendre Départ cycle »)
        const int rc = bridge->sendMdiCommand(cmd, false);
        Diagnostic::instance().commandeEnvoyee("MDI " + cmd, rc);
        if (rc != 0) {
            const QString prog = QFileInfo(bridge->programmeCharge()).fileName();
            const QString msg = QString::fromUtf8("%1 — REFUSÉ par CNC12 (code %2) : rien n'a été exécuté. "
                                                  "N'appuie PAS sur Départ cycle : ça lancerait le programme chargé%3.")
                                    .arg(cmd, QString::number(rc), prog.isEmpty() ? QString() : QString::fromUtf8(" « %1 »").arg(prog));
            ui->txtMdiHistory->append(QString("<span style='color:#C62828;font-weight:bold;'>⚠ %1</span>").arg(msg.toHtmlEscaped()));
            ajouterMessageCnc(QString::fromUtf8("⚠ MDI ") + msg);
            m_mdi->ligneEnvoyee(false);
            return;
        }
        ui->txtMdiHistory->append(QString::fromUtf8("<span style='color:#0000AA;'>%1</span>").arg(cmd.toHtmlEscaped()));
        m_mdi->ligneEnvoyee(true);
        });
    });
}

// ─────────────────────────────────────────────────────────────
//  DRO WORK — X Y Z cliquables pour modifier l'origine pièce
//  CNC_Wcs_SetWorkpieceLocation(axis, value) :
//  Definit la coordonnee piece courante = value
//  (l'origine se deplace en consequence)
// ─────────────────────────────────────────────────────────────
void MainWindow::setupDroButtons()
{
    // Manuel : origine dans la zone IMD (valeur, tangence, centrage)
    connect(ui->btnWorkX, &QPushButton::clicked, this, [this](){ if (m_zoneImd) m_zoneImd->origine(0); });
    connect(ui->btnWorkY, &QPushButton::clicked, this, [this](){ if (m_zoneImd) m_zoneImd->origine(1); });
    connect(ui->btnWorkZ, &QPushButton::clicked, this, [this](){ if (m_zoneImd) m_zoneImd->origine(2); });

    // MDI — meme comportement
    connect(ui->btnMdiWorkX, &QPushButton::clicked, this, [this](){
        bool ok;
        double val = QInputDialog::getDouble(this, "Origine X",
                                             "Definir X piece a :", bridge->getWorkDro(0), -99999, 99999, 4, &ok);
        if (ok) bridge->setWorkOffset(0, val);
    });
    connect(ui->btnMdiWorkY, &QPushButton::clicked, this, [this](){
        bool ok;
        double val = QInputDialog::getDouble(this, "Origine Y",
                                             "Definir Y piece a :", bridge->getWorkDro(1), -99999, 99999, 4, &ok);
        if (ok) bridge->setWorkOffset(1, val);
    });
    connect(ui->btnMdiWorkZ, &QPushButton::clicked, this, [this](){
        bool ok;
        double val = QInputDialog::getDouble(this, "Origine Z",
                                             "Definir Z piece a :", bridge->getWorkDro(2), -99999, 99999, 4, &ok);
        if (ok) bridge->setWorkOffset(2, val);
    });
}

// ─────────────────────────────────────────────────────────────
//  SOFTKEYS PAR PAGE
// ─────────────────────────────────────────────────────────────
void MainWindow::setupSoftkeys()
{
    // Fleches < > inactives pour l'instant (pagination future)
    // ui->sk_prev_0 etc. pas connectees

    // ── Manuel : M / S / F ───────────────────────────────────
    // Ces commandes utilisent CNC_Job_RunCommand
    // Format: "M8" / "S1000" / "F500"
    // Une seule commande manuelle : la broche (S ? puis M3 / M4 / M5),
    // guidée comme le MDI. Plus de M / S / F séparés, plus d'avance F.
    ui->sk_M_0->setText(QString::fromUtf8("Broche\nS · M3/M4/M5"));
    connect(ui->sk_M_0, &QToolButton::clicked, this, [this](){ if (m_zoneImd) m_zoneImd->saisirBroche(); });
    // Position repos (24/12/2026) : EazyNC fait sa propre position repos,
    // la même chez tout le monde sans toucher au park.mac de CNC12 :
    // Z d'abord, puis X et Y ensemble, en rapide, en coordonnées machine
    // (valeurs réglées dans Configuration, 0 = origine machine).
    // EazyNC écrit la petite macro C:\cncm\system\eazync_repos.cnc puis la lance.
    ui->sk_S_0->setText(QString::fromUtf8("Position\nrepos"));
    ui->sk_S_0->setEnabled(true);
    ui->sk_S_0->setStyleSheet(          // jaune comme la touche PARK de CNC12
        "QToolButton{ background:#FFC20E; color:#2A1E00; font-size:9pt; font-weight:bold;"
        "  border:1px solid #B88A00; border-bottom:2px solid #8A6700; border-radius:4px; padding:2px 4px; margin:3px 2px; }"
        "QToolButton:hover{ background:#FFD24D; }"
        "QToolButton:pressed{ background:#E0A800; }");
    connect(ui->sk_S_0, &QToolButton::clicked, this, [this] {
        QSettings cfg("EazyNC", "EazyNC");
        const double z = 0.0;                       // Z toujours tout en haut (Z0 machine)
        const double x = cfg.value("repos/X", 0.0).toDouble();
        const double y = cfg.value("repos/Y", 0.0).toDouble();
        auto n = [](double v) { return QString::number(v, 'f', 4); };
        const auto r = QMessageBox::question(this, trf(QString::fromUtf8("Position repos")),
            trf(QString::fromUtf8("Envoyer la machine en position repos ?\n\n"
                                  "1) Z remonte en rapide à Z %1 machine\n"
                                  "2) puis X et Y ensemble à X %2  Y %3 machine")).arg(n(z), n(x), n(y)),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (r != QMessageBox::Yes) return;
        const QString chemin = Cnc12::chemin("system/eazync_repos.cnc");
        QFile f(chemin);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            ajouterMessageCnc(QString::fromUtf8("⚠ Position repos : impossible d'écrire %1").arg(QDir::toNativeSeparators(chemin)));
            return;
        }
        QTextStream t(&f);
        t << "; EazyNC - position repos (ecrite par EazyNC, reglee dans Configuration)\n"
          << "IF #50001\n"
          << "IF #4201 || #4202 THEN GOTO 1000\n"
          << "G90\n"
          << "G0 G53 Z" << n(z) << "\n"
          << "G0 G53 X" << n(x) << " Y" << n(y) << "\n"
          << "N1000\n";
        f.close();
        sendCommand(QString::fromUtf8("G65 \"#400\\system\\eazync_repos.cnc\""));
    });
    ui->sk_F_0->setText(QString());
    ui->sk_F_0->setEnabled(false);
    // Palpage manuel (tangence avec rayon outil, centrage cavité / îlot)
    ui->sk_orig_0->setText(QString::fromUtf8("Palpage\nmanuel"));
    connect(ui->sk_orig_0, &QToolButton::clicked, this, [this](){ if (m_zoneImd) m_zoneImd->palpage(); });
    // Gestion des points d'origine (tableau Preset façon TNC)
    ui->sk_e1_0->setText(QString::fromUtf8("Gestion\npt origine"));
    ui->sk_e1_0->setEnabled(true);
    connect(ui->sk_e1_0, &QToolButton::clicked, this, &MainWindow::ouvrirOrigines);
    // 3D ROT : rotation de base de l'origine active, Actif / Inactif
    ui->sk_e2_0->setText("3D ROT");
    ui->sk_e2_0->setEnabled(true);
    connect(ui->sk_e2_0, &QToolButton::clicked, this, [this] {
        Rot3DDialog dlg(bridge, this);
        dlg.exec();
        majOrigineActive();
    });
    // Ordre TNC : … Palpage | Gestion pt origine | … | Tableau outil
    if (auto *lay = qobject_cast<QBoxLayout*>(ui->sk_tbl_0->parentWidget()->layout())) {
        lay->removeWidget(ui->sk_tbl_0);
        lay->insertWidget(lay->indexOf(ui->sk_quit_0), ui->sk_tbl_0);
    }
    poserLogoTableauOutil(ui->sk_tbl_0);
    poserLogoTableauOutil(ui->sk_exec_tableau);
    connect(ui->sk_tbl_0, &QToolButton::clicked, this, [this](){
        // Tableau outil depuis Mode Manuel — pas de callback UnitEditor
        // On ouvre juste pour consulter/modifier les offsets
        openToolTableDialog(false, nullptr);
    });
    connect(ui->sk_quit_0, &QToolButton::clicked, this, [this](){ close(); });

    // ── Programme — Charger / Enregistrer ───────────────────────
    // Fix texte invisible au clic : surcharger le :pressed du style global
    ui->sk_charger_1->setStyleSheet(
        "QToolButton{"
        "  background:#EBEBEB; color:#000000; font-size:9pt; font-weight:bold;"
        "  border:1px solid #808080;"
        "  border-bottom:2px solid #606060;"
        "  border-radius:4px; padding:2px 4px; margin:3px 2px;"
        "}"
        "QToolButton:hover{ background:#DBDBDB; color:#000000; border-color:#404040; }"
        "QToolButton:pressed{ background:#C8C8C8; color:#000000; }"
        "QToolButton::menu-indicator{ width:0; }"
        );
    // sk_charger_1 : menu Nouveau / Charger
    {
        auto *menu = new QMenu(this);
        menu->addAction("Charger (.enc)...", this, [this](){
            // Ouvrir le gestionnaire de fichiers (le .enc s'ouvrira dans la page Programme)
            m_previousPage = 1;
            m_fileBrowserPage->setFilterType(EazyFileType::ENC);   // depuis Programme : seulement les .enc
            m_fileBrowserPage->setLectureSeule(false);
            switchPage(5);
        });
        ui->sk_charger_1->setMenu(menu);
        ui->sk_charger_1->setPopupMode(QToolButton::InstantPopup);
    }
    ui->sk_enregistrer_1->setVisible(false);      // le programme s'enregistre tout seul
    connect(ui->sk_enregistrer_1, &QToolButton::clicked, this, [this](){
        m_programmePage->saveCurrentBlock();   // flush bloc actif avant écriture
        m_programmePage->saveEncFile();
    });

    // ── « Générer G-code » à côté de « Enreg. .enc » ─────────────
    //  Enreg. = .enc seul (instantané) ; Générer = calcul + .nc +
    //  Exécution + Simulation. Orange tant que le G-code n'est pas à jour.
    {
        m_skGenerer = new QToolButton(ui->sk_enregistrer_1->parentWidget());
        m_skGenerer->setObjectName("sk_generer_1");
        m_skGenerer->setSizePolicy(ui->sk_enregistrer_1->sizePolicy());
        m_skGenerer->setMinimumWidth(ui->sk_enregistrer_1->minimumWidth());
        m_skGenerer->setMaximumWidth(ui->sk_enregistrer_1->maximumWidth());
        m_skGenerer->setText(QString::fromUtf8("Générer\nG-code"));
        m_skGenerer->setToolButtonStyle(Qt::ToolButtonTextOnly);
        m_skGenerer->setAutoRaise(true);
        if (auto *lay = qobject_cast<QBoxLayout*>(ui->sk_enregistrer_1->parentWidget()->layout()))
            lay->insertWidget(lay->indexOf(ui->sk_enregistrer_1) + 1, m_skGenerer);
        connect(m_skGenerer, &QToolButton::clicked, this, [this](){ m_programmePage->genererGCode(); });
        auto style = [this](bool aJour) {
            m_skGenerer->setStyleSheet(aJour ? QString() :
                "QToolButton{ background:#FF9A2E; color:#000000; font-size:9pt; font-weight:bold;"
                "  border:1px solid #B86A10; border-bottom:2px solid #8A4F0A; border-radius:4px; padding:2px 4px; margin:3px 2px; }"
                "QToolButton:hover{ background:#FFB45C; }");
            m_skGenerer->setToolTip(aJour ? QString::fromUtf8("G-code à jour")
                                          : QString::fromUtf8("Le programme a changé : G-code à régénérer"));
        };
        connect(m_programmePage, &ProgrammePage::gcodeAJourChanged, this, style);
        style(m_programmePage->gcodeAJour());
    }

    // ── « Tableau outil » en Programmation : édition complète de la table
    //  (le tableau ouvert depuis un bloc ne sert qu'à choisir l'outil)
    {
        auto *skTab = new QToolButton(ui->sk_enregistrer_1->parentWidget());
        skTab->setObjectName("sk_tableau_1");
        skTab->setSizePolicy(ui->sk_enregistrer_1->sizePolicy());
        skTab->setMinimumWidth(ui->sk_enregistrer_1->minimumWidth());
        skTab->setMaximumWidth(ui->sk_enregistrer_1->maximumWidth());
        skTab->setAutoRaise(true);
        poserLogoTableauOutil(skTab);
        if (auto *lay = qobject_cast<QBoxLayout*>(ui->sk_enregistrer_1->parentWidget()->layout()))
            lay->insertWidget(lay->indexOf(m_skGenerer) + 1, skTab);
        connect(skTab, &QToolButton::clicked, this, [this](){
            openToolTableDialog(false, nullptr);
            // L'outil a pu changer (nom, rayon) : le bloc affiché se remet à jour
            m_programmePage->unitEditor()->rafraichirOutil();
        });
    }

    // ── Page 1A : BlkForm | Tous usinages | Sélect. ─────────
    connect(ui->sk_blkform_1, &QToolButton::clicked, this, [this](){ m_programmePage->insertBlkForm(); });
    connect(ui->sk_poche_1,   &QToolButton::clicked, this, [this](){ showCycleNav(m_skIdx_familles); });
    connect(ui->sk_select_1,  &QToolButton::clicked, this, [this](){ m_selReturnPage = 0; enterSelectionMode(); });
    ui->sk_select_1->hide();                      // doublon : Sélect. bloc est sur la barre ▷
    connect(ui->sk_next_1a,   &QToolButton::clicked, this, [this](){ showProgPage(1); });
    connect(ui->sk_prev_1a,   &QToolButton::clicked, this, [this](){ /* page 0 */ });

    // Icônes page principale
    setSoftkeyIcon(ui->sk_blkform_1, ":/unit/blk_form.png",
                   "Définir le brut");
    setSoftkeyIcon(ui->sk_poche_1,   ":/unit/tous les cycle usinage.png",
                   "Tous les usinages");

    // sk_trou_1 et sk_contour_1 inutilisés sur la page principale — masqués
    ui->sk_trou_1->hide();
    ui->sk_contour_1->hide();

    // ── Navigation hiérarchique des cycles ────────────────────
    setupProgSoftkeys();

    // ── Programme — page 1B (edition) ────────────────────────
    // Barre « ▷ » (edition) facon TNC :
    //   ◁ | SÉLECT. BLOC | COUPER BLOC | INSÉRER BLOC | COPIER BLOC | SUPPRIMER BLOC
    ui->sk_copier_1->setText("SÉLECT.\nBLOC");
    ui->sk_coller_1->setText("COUPER\nBLOC");
    ui->sk_couper_1->setText("INSÉRER\nBLOC");
    ui->sk_suppr_1->setText("COPIER\nBLOC");
    ui->sk_ins_1->setText("SUPPRIMER\nBLOC");
    for (QToolButton *b : {ui->sk_copier_1, ui->sk_coller_1, ui->sk_couper_1, ui->sk_suppr_1, ui->sk_ins_1}) {
        b->setIcon(QIcon()); b->setToolButtonStyle(Qt::ToolButtonTextOnly);
    }
    ui->sk_couper_1->setEnabled(false);          // Insérer : grise tant que rien n'est copie
    ui->sk_next_1b->hide();                       // l'enregistrement est sur la barre principale
    connect(ui->sk_copier_1, &QToolButton::clicked, this, [this](){ m_selReturnPage = 1; enterSelectionMode(); });
    connect(ui->sk_coller_1, &QToolButton::clicked, this, [this](){ m_programmePage->cutBlock(); });
    connect(ui->sk_couper_1, &QToolButton::clicked, this, [this](){ m_programmePage->pasteBlock(); });
    connect(ui->sk_suppr_1,  &QToolButton::clicked, this, [this](){ m_programmePage->copyBlock(); });
    connect(ui->sk_ins_1,    &QToolButton::clicked, this, [this](){ m_programmePage->deleteBlock(); });
    connect(ui->sk_prev_1b,  &QToolButton::clicked, this, [this](){ showProgPage(0); });

    // ── Programme — page 1C (sélection) style iTNC 530 ───────
    // sk_sel_up     = Quitter sélection
    // sk_sel_down   = Marquer bloc suivant
    // sk_sel_copier = Copier  (→ clipboard, quitte sélection)
    // sk_sel_couper = Découper (→ clipboard + delete, quitte sélection)
    connect(ui->sk_sel_up,     &QToolButton::clicked, this, &MainWindow::exitSelectionMode);
    connect(ui->sk_sel_down,   &QToolButton::clicked, this, [this](){ m_programmePage->selectNextBlock(); });
    connect(ui->sk_sel_copier, &QToolButton::clicked, this, [this](){
        m_programmePage->copyBlock();
        exitSelectionMode();
    });
    connect(ui->sk_sel_couper, &QToolButton::clicked, this, [this](){
        m_programmePage->cutBlock();
        exitSelectionMode();
    });
    // ── Barre de selection facon TNC :
    //    Quitter sélection | Couper | Insérer | Copier | Bloc suivant
    //    Insérer est grise tant que rien n'a ete copie ou coupe.
    {
        auto *lay = qobject_cast<QBoxLayout*>(ui->sk_sel_up->parentWidget()->layout());
        if (lay) {
            const QList<QWidget*> order{ ui->sk_sel_up, ui->sk_sel_couper, ui->sk_sel_ins,
                                         ui->sk_sel_copier, ui->sk_sel_down };
            int idx = lay->indexOf(ui->sk_sel_up);
            for (QWidget *w : order) { lay->removeWidget(w); lay->insertWidget(idx++, w); }
        }
        ui->sk_sel_up->setText("QUITTER\nSÉLECTION");
        ui->sk_sel_couper->setText("COUPER\nBLOC");
        ui->sk_sel_ins->setText("INSÉRER\nBLOC");
        ui->sk_sel_copier->setText("COPIER\nBLOC");
        ui->sk_sel_down->setText("BLOC\nSUIVANT ▼");
        ui->sk_sel_ins->setEnabled(false);
        ui->sk_sel_ins->hide();                   // doublon : Insérer est sur la barre ▷
        connect(ui->sk_sel_ins, &QToolButton::clicked, this, [this](){
            m_programmePage->pasteBlock();
            exitSelectionMode();
        });
    }
    // ── « Insérer dernier bloc » : un seul bouton, tout a droite avant ▷
    {
        auto *lay = qobject_cast<QBoxLayout*>(ui->sk_next_1a->parentWidget()->layout());
        if (lay) {
            lay->removeWidget(ui->sk_contour_1);
            lay->insertWidget(lay->indexOf(ui->sk_next_1a), ui->sk_contour_1);
        }
        ui->sk_contour_1->setIcon(QIcon());
        ui->sk_contour_1->setText("INSÉRER\nDERNIER\nBLOC");
        ui->sk_contour_1->setToolButtonStyle(Qt::ToolButtonTextOnly);
        ui->sk_contour_1->setEnabled(false);
        ui->sk_contour_1->hide();                 // doublon : Insérer est sur la barre ▷
        connect(ui->sk_contour_1, &QToolButton::clicked, this, [this](){ m_programmePage->pasteBlock(); });
    }
    // Etat grise / actif des boutons d'insertion
    connect(m_programmePage, &ProgrammePage::clipboardChanged, this, [this](bool has){
        ui->sk_sel_ins->setEnabled(has);
        ui->sk_contour_1->setEnabled(has);
        ui->sk_couper_1->setEnabled(has);         // INSÉRER BLOC de la barre ▷
    });

    // ── Softkeys page Exécution ──────────────────────────────
    {
        struct Sk { QToolButton *b; const char *txt; };
        const Sk sks[] = { {ui->sk_exec_e1, "CHARGER\nPROGRAMME"}, {ui->sk_exec_e2, "BLOCS /\nG-CODE"},
                           {ui->sk_exec_e3, "AGRANDIR\n3D"},       {ui->sk_exec_e4, "MESSAGES\nCNC12"},
                           {ui->sk_exec_goto, "CHERCHER\nLIGNE"},
                           {ui->sk_exec_e5, "EXÉCUTER\nCE BLOC"}, {ui->sk_exec_e6, "EXÉCUTER À\nPARTIR DU BLOC"} };
        for (const Sk &k : sks) { k.b->setText(QString::fromUtf8(k.txt)); k.b->setEnabled(true); }
    }
    // 30/12/2026 (Jb) : softkey « ALERTES MACHINE (n) » sur la page Exécution, visible
    // seulement s'il y a des alertes ; ouvre le compte rendu (ce qui se passe,
    // conséquence, solution). Aussi : clic sur l'encadré rouge de la 3D, et la
    // 3e page de softkeys de la Simulation.
    if (auto *lay = qobject_cast<QBoxLayout*>(ui->skPage_execution->layout())) {
        auto *b = new QToolButton(ui->skPage_execution);
        b->setObjectName("sk_exec_alertes");
        b->setSizePolicy(ui->sk_exec_e1->sizePolicy());
        b->setMinimumSize(ui->sk_exec_e1->minimumSize());
        b->setStyleSheet("QToolButton{background:#B42318;color:white;font-weight:bold;}");
        b->hide();
        lay->addWidget(b);
        connect(b, &QToolButton::clicked, this, [this]{
            if (m_executionPage && m_executionPage->vue3D()) m_executionPage->vue3D()->montrerCompteRenduAlertes();
        });
        auto *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this, b]{
            const int n = (m_executionPage && m_executionPage->vue3D()) ? m_executionPage->vue3D()->nbAlertesMachine() : 0;
            b->setVisible(n > 0);
            const QString txt = TRF("ALERTES\nMACHINE (%1)").arg(n);
            if (n > 0 && b->text() != txt) b->setText(txt);
        });
        t->start(1000);
    }
    // Exécuter un bloc seul / à partir d'un bloc : programme partiel fabriqué
    // dans le G-code complet, chargé dans CNC12 (jamais de départ cycle).
    auto executerPartiel = [this](bool seul) {
        if (bridge && bridge->isLoaded() && bridge->programmeEnCours()) {
            QMessageBox::information(this, QString::fromUtf8("Exécuter un bloc"),
                                     QString::fromUtf8("Un programme tourne dans CNC12 : attendez la fin ou arrêtez-le."));
            return;
        }
        if (m_executionPage->blocChoisi() < 0) {
            QMessageBox::information(this, QString::fromUtf8("Exécuter un bloc"),
                                     QString::fromUtf8("Touchez d'abord un bloc dans la liste des blocs (il passe en bleu)."));
            return;
        }
        const QString nom = m_executionPage->nomBlocChoisi();
        const QString complet = m_executionPage->currentNcPath();
        QString err;
        const QString chemin = m_executionPage->fabriquerPartiel(seul, &err);
        if (chemin.isEmpty()) { QMessageBox::warning(this, QString::fromUtf8("Exécuter un bloc"), err); return; }
        m_executionPage->loadRawFile(chemin);
        m_executionPage->setInfoCnc12(QString::fromUtf8("%1 « %2 » — programme complet : %3")
                                          .arg(seul ? QString::fromUtf8("bloc seul") : QString::fromUtf8("à partir de"), nom,
                                               QFileInfo(complet).fileName()));
        if (bridge && bridge->isLoaded()) chargerDansCnc12(chemin, nullptr);
    };
    connect(ui->sk_exec_e5, &QToolButton::clicked, this, [executerPartiel]{ executerPartiel(true); });
    connect(ui->sk_exec_e6, &QToolButton::clicked, this, [executerPartiel]{ executerPartiel(false); });
    connect(ui->sk_exec_e1, &QToolButton::clicked, this, [this](){
        m_previousPage = m_currentPage;
        m_fileBrowserPage->setFilterType(EazyFileType::Unknown);    // .enc (son .nc) ou .nc
        m_fileBrowserPage->setLectureSeule(true);                   // depuis Exécution : choisir seulement
        switchPage(5);
    });
    connect(ui->sk_exec_e2, &QToolButton::clicked, this, [this](){ m_executionPage->basculerBlocsGcode(); });
    connect(ui->sk_exec_e3, &QToolButton::clicked, this, [this](){ m_executionPage->basculerAgrandir3D(); });
    connect(ui->sk_exec_e4, &QToolButton::clicked, this, [this](){ m_executionPage->montrerMessages(); });
    connect(ui->sk_exec_tableau, &QToolButton::clicked, this,
            [this](){ openToolTableDialog(false, nullptr); });
    connect(ui->sk_exec_goto, &QToolButton::clicked, this, [this](){
        // Affiche la ligne dans le G-code (ne déplace pas la machine)
        bool ok = false;
        const int l = QInputDialog::getInt(this, QString::fromUtf8("Chercher une ligne"),
                                           QString::fromUtf8("Ligne du G-code :"), 1, 1, 9999999, 1, &ok);
        if (ok) m_executionPage->chercherLigne(l);
    });

    // ── Softkeys page Simulation — 2 pages (flèches < >) ─────
    //
    // PAGE 1 (défaut) : vue et actions fréquentes
    //   e1=Play  e2=Pause  e3=Reset  e4=Goto  e5=Fit All  e6=Zoom+  e7=Zoom-  e8=Brut
    // PAGE 2 : chargement, affichage, mesure
    //   e1=Charger .enc  e2=Charger .nc  e3=Plein/Transparent  e4=Rapides G0
    //   e4=Chemin outil  e5=Rapides G0  e6=Plan 2D/3D  e7=Mesure  e8=Effacer mesure
    //
    m_simSkPage = 0;  // page courante

    // ── Bouton bi-état Transparent/Plein (remplace l'ancien curseur %) ──
    // L'ancien widget custom "− Brut + / XX%" est supprimé : il avait des
    // défauts d'affichage à certains pourcentages. À la place, sk_e3_3 en
    // page 2 devient un bouton qui bascule entre 30% (transparent, sans
    // défaut) et opaque.
    m_skStockAlpha = nullptr;

    auto applySimSoftkeys = std::make_shared<std::function<void()>>();
    *applySimSoftkeys = [this, applySimSoftkeys]{
        auto setSk = [this](QToolButton *b, const QString &txt, std::function<void()> fn){
            if(!b) return;
            b->setText(txt);
            b->setEnabled(!txt.isEmpty());
            b->disconnect();
            if(fn) connect(b, &QToolButton::clicked, this, fn);
        };
        if (m_simSkPage == 0) {
            // PAGE 1
            setSk(ui->sk_e1_3, "▶ Play",   [this]{ if(m_simPage) m_simPage->skPlay();   });
            setSk(ui->sk_e2_3, "⏸ Pause",  [this]{ if(m_simPage) m_simPage->skPause();  });
            setSk(ui->sk_e3_3, "↺ Reset",  [this]{ if(m_simPage) m_simPage->skReset();  });
            setSk(ui->sk_e4_3, "Goto ligne",[this]{ if(m_simPage) m_simPage->skGoto();   });
            setSk(ui->sk_e5_3, "Fit All",  [this]{ if(m_simPage) m_simPage->fitAll();   });
            setSk(ui->sk_e6_3, "Zoom +",   [this]{ if(m_simPage) m_simPage->view()->zoomIn();  });
            setSk(ui->sk_e7_3, "Zoom -",   [this]{ if(m_simPage) m_simPage->view()->zoomOut(); });
            setSk(ui->sk_e8_3, "Brut",     [this]{ if(m_simPage) m_simPage->toggleStock(); });
            if (ui->sk_e3_3) ui->sk_e3_3->show();
        } else if (m_simSkPage == 1) {
            // PAGE 2
            setSk(ui->sk_e1_3, "Charger .enc",[this]{ if(m_simPage) m_simPage->skLoadEnc(); });
            setSk(ui->sk_e2_3, "Charger .nc", [this]{ if(m_simPage) m_simPage->skLoadNc();  });
            setSk(ui->sk_e4_3, "Chemin outil",[this]{ if(m_simPage) m_simPage->togglePath(); });
            setSk(ui->sk_e5_3, "Rapides G0",  [this]{ if(m_simPage) m_simPage->toggleRapids(); });
            setSk(ui->sk_e6_3, "Plan 2D/3D",  [this]{ if(m_simPage) m_simPage->togglePlanView(); });
            setSk(ui->sk_e7_3, "Mesure",      [this]{ if(m_simPage) m_simPage->skMesure();     });
            setSk(ui->sk_e8_3, "Effacer mes.",[this]{ if(m_simPage) m_simPage->skClearMesure(); });
            // Matière pleine ↔ transparente : le libellé montre le mode actuel
            auto stockLabel = [this]{
                return (m_simPage && m_simPage->isStockOpaque())
                       ? QString("Matière\nPleine") : QString("Matière\nTransp.");
            };
            setSk(ui->sk_e3_3, stockLabel(), [this, stockLabel]{
                if(!m_simPage) return;
                m_simPage->toggleStockMode();
                if(ui->sk_e3_3) ui->sk_e3_3->setText(stockLabel());
            });
            if (ui->sk_e3_3) ui->sk_e3_3->show();
        } else {
            // PAGE 3 : la machine (table, courses, palpeur d'outil)
            auto machLabel = []{
                return MachineGeo::i().afficher ? QString::fromUtf8("Machine\nAffichée") : QString::fromUtf8("Machine\nCachée");
            };
            setSk(ui->sk_e1_3, machLabel(), [this, machLabel]{
                MachineGeo &g = MachineGeo::i();
                g.afficher = !g.afficher; ++g.version; g.enregistrer();
                for (Sim3DWidget *w : findChildren<Sim3DWidget*>()) w->update();
                if (ui->sk_e1_3) ui->sk_e1_3->setText(machLabel());
            });
            setSk(ui->sk_e2_3, QString::fromUtf8("Réglages\nmachine"), [this]{ reglagesMachine(); });
            for (QToolButton *b : {ui->sk_e4_3, ui->sk_e5_3, ui->sk_e6_3, ui->sk_e7_3, ui->sk_e8_3})
                setSk(b, QString(), nullptr);
            // 30/12/2026 (Jb) : compte rendu des alertes (ce qui se passe, solution)
            setSk(ui->sk_e3_3, QString::fromUtf8("Alertes\nmachine"), [this]{
                if (m_simPage) m_simPage->view()->montrerCompteRenduAlertes();
            });
            if (ui->sk_e3_3) ui->sk_e3_3->show();
        }
    };

    (*applySimSoftkeys)();

    // Flèches prev/next : bascule entre page 0 et page 1
    if (ui->sk_prev_3) {
        connect(ui->sk_prev_3, &QToolButton::clicked, this, [this, applySimSoftkeys]{
            m_simSkPage = (m_simSkPage + 2) % 3;
            (*applySimSoftkeys)();
        });
    }
    if (ui->sk_next_3) {
        connect(ui->sk_next_3, &QToolButton::clicked, this, [this, applySimSoftkeys]{
            m_simSkPage = (m_simSkPage + 1) % 3;
            (*applySimSoftkeys)();
        });
    }

    // ── Pupitre de la page Exécution (le jog / broche / corrections sont sur Mode manuel) ──
    connect(m_executionPage, &ExecutionPage::feedHoldRequested,  this, [this](){ vcp->feedHold(); });
    connect(m_executionPage, &ExecutionPage::cycleStopRequested, this, [this](){ arretProgramme(); });
    connect(m_executionPage, &ExecutionPage::resetRequested,     this, [this](){ vcp->reset(); });
    // Boutons VCP de Centroid posés sur la page (Configuration → Disposition)
    connect(m_executionPage, &ExecutionPage::boutonVcp, this, [this](int code, bool appui, bool jogAxe){
        // Départ cycle de Centroid posé sur Exécution : mêmes contrôles que notre
        // bouton Départ (programme chargé et confirmé par CNC12)
        if (code == VcpEvent::CYCLE_START) {
            if (appui) emit m_executionPage->cycleStartRequested();
            return;
        }
        if (code == VcpEvent::CYCLE_STOP) {                 // Stop de Centroid = notre stop
            if (appui) arretProgramme();
            return;
        }
        vcp->boutonVcp(code, appui, jogAxe);
    });
    connect(m_executionPage, &ExecutionPage::macroVcp, this, [this](const QString &m){
        sendCommand(QString("G65 \"%1\"").arg(m));
    });

    // CYCLE START depuis bouton interne ExecutionPage (avec loadFile)
    connect(m_executionPage, &ExecutionPage::cycleStartRequested, this, [this](){
        // 29/12/2026 : question de CNC12 ouverte (M200 / M224 de la macro M6…) :
        // le Départ (bouton d'EazySmartNC ou CYCLE START du VCP posé sur la page)
        // valide la fenêtre, comme le Départ de la manivelle
        if (validerQuestionM2xx("bouton Depart / VCP")) return;
        // Départ cycle : le programme doit être chargé ET confirmé par CNC12
        // (avant : chargement puis départ cycle 200 ms après, à l'aveugle).
        if (repriseBloqueDepart()) return;
        if (departApresStop()) return;
        const QString path = m_executionPage->currentNcPath();
        if (!path.isEmpty() && bridge && bridge->isLoaded()) {
            chargerDansCnc12(path, [this](bool ok){ if (ok) vcp->cycleStart(); });
        } else {
            vcp->cycleStart();
        }
    });

    // ── GARDE-FOU programme : CNC12 doit avoir chargé CE QUI EST AFFICHÉ ──
    // Avant : ouvrir un programme (page Exécution OU page Programme) l'affichait
    // sans l'envoyer à CNC12 ; le Départ cycle du pupitre relançait l'ancien
    // (ex. le martyr) -> outil dans la matière. Vérifié à chaque changement de
    // programme + chaque seconde ; voir verifierProgrammeCnc12().
    {
        auto *garde = new QTimer(this);
        garde->setInterval(1000);
        connect(garde, &QTimer::timeout, this, &MainWindow::verifierProgrammeCnc12);
        garde->start();
        connect(m_executionPage, &ExecutionPage::programmeChange, this, &MainWindow::verifierProgrammeCnc12);
    }
    // Reprise au point d'arrêt : bouton orange « Dégagement manuel » pendant
    // un arrêt avance, puis « Aborder la position »
    {
        auto *t = new QTimer(this);
        t->setInterval(300);
        connect(t, &QTimer::timeout, this, &MainWindow::majReprise);
        t->start();
    }
    // Feu vert du Départ cycle (PLC EazyNC) : toutes les 200 ms
    {
        vcp->avantDepart = [this]{
            m_passeDroit = QDateTime::currentMSecsSinceEpoch() + 1500;
            majFeuVert();
        };
        auto *t = new QTimer(this);
        t->setInterval(200);
        connect(t, &QTimer::timeout, this, &MainWindow::majFeuVert);
        t->start();
    }

    // Page Programme : un .enc ouvert devient LE programme (Exécution + CNC12),
    // sauf si un programme tourne (on ne touche à rien pendant l'usinage).
    // Page Programme : ouvrir un .enc ne change PLUS l'Exécution ni CNC12 (on peut
    // programmer pendant qu'un autre programme usine). Seul cas : c'est justement le
    // programme chargé en Exécution et son G-code n'est pas à jour -> on prévient.
    connect(m_programmePage, &ProgrammePage::encOuvert, this, [this](const QString &nc, bool aJour){
        Recents::setDernier("programme", m_programmePage->currentEncPath());
        if (aJour || QFileInfo(nc) != QFileInfo(m_executionPage->currentNcPath())) return;
        m_executionPage->setPerime(trf(QString::fromUtf8(
            "« %1 » : G-code pas à jour (page Programme → Générer G-code).")).arg(QFileInfo(nc).completeBaseName()));
    });
    // Programme modifié sans régénérer : CNC12 a encore l'ancienne version
    connect(m_programmePage, &ProgrammePage::gcodeAJourChanged, this, [this](bool aJour){
        if (aJour) return;                                   // la génération recharge tout (onGCodeReady)
        const QString enc = m_programmePage->currentEncPath();
        if (enc.isEmpty()) return;
        const QFileInfo fe(enc);
        const QString nc = fe.absolutePath() + "/" + fe.completeBaseName() + ".nc";
        if (QFileInfo(nc) != QFileInfo(m_executionPage->currentNcPath())) return;
        m_executionPage->setPerime(trf(QString::fromUtf8(
            "« %1 » MODIFIÉ dans la page Programme : G-code pas régénéré.")).arg(fe.completeBaseName()));
    });
}

void MainWindow::verifierProgrammeCnc12()
{
    if (!m_executionPage) return;
    if (!bridge || !bridge->isLoaded()) { m_executionPage->setAlerteCnc12(QString()); return; }
    const QString voulu  = m_executionPage->currentNcPath();
    const QString charge = bridge->programmeCharge();
    const QString nomCharge = charge.isEmpty() ? QString::fromUtf8("aucun programme") : QFileInfo(charge).fileName();
    // Programme ouvert mais .nc pas à jour : on ne charge RIEN, on prévient
    if (!m_executionPage->perime().isEmpty()) {
        m_executionPage->setAlerteCnc12(QString::fromUtf8("⚠ %1\nCNC12 a « %2 » chargé. NE PAS faire Départ cycle.")
                                        .arg(m_executionPage->perime(), nomCharge));
        return;
    }
    if (voulu.isEmpty() || !QFileInfo::exists(voulu)) { m_executionPage->setAlerteCnc12(QString()); return; }
    const QString cible = CentroidBridgeWrapper::cheminCnc(voulu);
    if (charge.compare(cible, Qt::CaseInsensitive) == 0) { m_executionPage->setAlerteCnc12(QString()); return; }
    const QString nomVoulu = QFileInfo(voulu).fileName();
    if (bridge->programmeEnCours()) {
        m_executionPage->setAlerteCnc12(trf(QString::fromUtf8(
            "⚠ CNC12 EXÉCUTE « %1 » — ce n'est PAS le programme affiché (« %2 »).")).arg(nomCharge, nomVoulu));
        return;
    }
    m_executionPage->setAlerteCnc12(trf(QString::fromUtf8(
        "⚠ CNC12 a « %1 » chargé, pas « %2 » : envoi en cours… NE PAS faire Départ cycle.")).arg(nomCharge, nomVoulu));
    // un essai toutes les 25 s max pour le même fichier (le chargement attend 20 s la confirmation)
    if (m_gardeEssai.isValid() && m_gardeCible == cible && m_gardeEssai.elapsed() < 25000) return;
    CrashHandler::journal(QString("Garde-fou : CNC12 a %1 au lieu de %2 -> chargement").arg(charge, cible));
    chargerDansCnc12(voulu, nullptr);
}

// ─────────────────────────────────────────────────────────────
//  NAVIGATION SOUS-PAGES PROGRAMME
// ─────────────────────────────────────────────────────────────
// Indices softkeyStack : 0=Manuel 1=skPage_programme 2=skPage_prog_edit
//                        3=skPage_prog_sel 4=MDI 5=Simulation 6=Fichiers
// (les 3 pages prog sont aux indices 1, 2, 3 du softkeyStack)
// ─────────────────────────────────────────────────────────────
//  TABLEAU OUTIL — ouvre le dialogue, callback optionnel
// ─────────────────────────────────────────────────────────────
void MainWindow::openToolTableDialog(bool byName,
                                     std::function<void(const ToolData&)> callback)
{
    auto *dlg = new ToolTableDialog(this);
    dlg->setByName(byName);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    // Avec un callback, on vient de la Programmation : choix seulement
    dlg->setLectureSeule(bool(callback));
    dlg->setModeChoix(bool(callback));
    if (callback) dlg->allerAOutil(m_programmePage->unitEditor()->outilCourant());

    if (callback) {
        connect(dlg, &ToolTableDialog::toolSelected,
                this, [callback](const ToolData &tool) {
                    callback(tool);
                });
    }

    dlg->exec();
}

// ─────────────────────────────────────────────────────────────
//  Chargement d'un .nc dans CNC12, confirmé : on attend que CNC12
//  annonce ce programme comme chargé (20 s max), puis fini(true).
// ─────────────────────────────────────────────────────────────
void MainWindow::chargerDansCnc12(const QString &path, std::function<void(bool)> fini)
{
    const QString cible = CentroidBridgeWrapper::cheminCnc(path);
    auto dejaCharge = [this, cible]{
        return bridge->programmeCharge().compare(cible, Qt::CaseInsensitive) == 0;
    };
    // Déjà chargé et le fichier n'a pas changé depuis : rien à renvoyer
    const QDateTime mt = QFileInfo(path).lastModified();
    if (dejaCharge() && m_dernierEnvoi.first.compare(cible, Qt::CaseInsensitive) == 0 && m_dernierEnvoi.second == mt) {
        m_executionPage->setInfoCnc12(QString::fromUtf8("chargé dans CNC12 ✓"));
        if (fini) fini(true);
        return;
    }
    QString err;
    const bool dejaParti = m_gardeEssai.isValid() && m_gardeEssai.elapsed() < 20000
                           && m_gardeCible.compare(cible, Qt::CaseInsensitive) == 0
                           && !(m_dernierEnvoi.first.compare(cible, Qt::CaseInsensitive) == 0
                                && m_dernierEnvoi.second == mt);   // pas encore confirmé pour ce fichier
    if (dejaParti) qDebug() << "[CNC12] chargement déjà en cours :" << cible << "(pas de renvoi)";
    else if (!bridge->envoyerProgramme(path, &err)) {
        m_executionPage->setInfoCnc12(QString::fromUtf8("non envoyé : ") + err);
        if (fini) QMessageBox::warning(this, "CNC12", err);
        if (fini) fini(false);
        return;
    }
    m_executionPage->setInfoCnc12(QString::fromUtf8("chargement dans CNC12…"));
    if (!dejaParti) { m_gardeEssai.start(); m_gardeCible = cible; }   // le garde-fou ne renvoie pas pendant ce chargement
    auto *t = new QTimer(this);
    auto debut = std::make_shared<QElapsedTimer>(); debut->start();
    t->setInterval(250);
    connect(t, &QTimer::timeout, this, [=]{
        if (dejaCharge()) {
            t->stop(); t->deleteLater();
            m_dernierEnvoi = qMakePair(cible, mt);
            m_executionPage->setInfoCnc12(QString::fromUtf8("chargé dans CNC12 ✓"));
            qDebug() << "[CNC12] programme chargé en" << debut->elapsed() << "ms :" << cible;
            if (fini) fini(true);
        } else if (debut->elapsed() > 20000) {
            t->stop(); t->deleteLater();
            const QString m2 = QString::fromUtf8("CNC12 n'a pas confirmé le chargement (20 s, code %1)").arg(bridge->dernierCodeLoad());
            m_executionPage->setInfoCnc12(m2);
            qDebug() << "[CNC12]" << m2 << "— chargé :" << bridge->programmeCharge();
            if (fini) { QMessageBox::warning(this, "CNC12", m2); fini(false); }
        }
    });
    t->start();
}

void MainWindow::onGCodeReady(const QVector<BlockData>  &blocks,
                              const QVector<GCodeLine>  &gcode,
                              const QString             &name)
{
    // Chaque page a SON programme. La génération ne touche l'Exécution (et CNC12)
    // que si c'est justement le programme qui y est chargé, et seulement après accord.
    const QString enc = m_programmePage ? m_programmePage->currentEncPath() : QString();
    if (!enc.isEmpty()) Recents::setDernier("programme", enc);
    if (!enc.isEmpty() && memeProgramme(m_executionPage->currentNcPath(), enc)) {
        const QFileInfo fe(enc);
        const QString nc = fe.absolutePath() + "/" + fe.completeBaseName() + ".nc";
        if (bridge && bridge->isLoaded() && bridge->programmeEnCours()) {
            m_executionPage->setPerime(trf(QString::fromUtf8(
                "« %1 » régénéré pendant l'usinage : la nouvelle version sera à recharger après.")).arg(fe.completeBaseName()));
        } else if (QMessageBox::question(this, QString::fromUtf8("Nouvelle version"),
                       trf(QString::fromUtf8("« %1 » est le programme chargé en Exécution.\n\n"
                                         "Recharger la nouvelle version dans l'Exécution et dans CNC12 ?"))
                           .arg(fe.completeBaseName()),
                       QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes) == QMessageBox::Yes) {
            m_executionPage->offerProgram(blocks, gcode, name);
            m_executionPage->setNcPath(nc);
            if (bridge && bridge->isLoaded()) chargerDansCnc12(nc, nullptr);   // chargement seul, jamais de départ cycle
        } else {
            m_executionPage->setPerime(trf(QString::fromUtf8(
                "« %1 » régénéré mais PAS rechargé : l'Exécution a l'ancienne version.")).arg(fe.completeBaseName()));
        }
    }

    // ── Mise à jour simulateur 3D : seulement s'il montre déjà ce programme ──
    if (m_simPage && memeProgramme(m_simPage->chemin(), enc)) {
        // Le dossier où chercher les sous-fichiers .cnc = dossier du .enc
        QString encPath = m_programmePage ? m_programmePage->currentEncPath() : QString();
        QString ncDir = encPath.isEmpty() ? QString() : QFileInfo(encPath).absolutePath();
        m_simPage->setNomProgramme(QFileInfo(encPath).completeBaseName());
        m_simPage->load(blocks, gcode, ncDir);
    }
}

void MainWindow::showProgPage(int subPage)
{
    // subPage 0→index 1, 1→index 2, 2→index 3
    m_progSkPage = subPage;
    ui->softkeyStack->setCurrentIndex(1 + subPage);
}

// ─────────────────────────────────────────────────────────────
//  ENTRÉE / SORTIE DU MODE SÉLECTION
// ─────────────────────────────────────────────────────────────
void MainWindow::enterSelectionMode()
{
    m_programmePage->beginSelection();
    showProgPage(2); // affiche les softkeys de sélection
}

void MainWindow::exitSelectionMode()
{
    m_programmePage->cancelSelection();
    showProgPage(m_selReturnPage); // retour a la barre d'ou on venait
}

// ─────────────────────────────────────────────────────────────
//  SWITCH PAGE
// ─────────────────────────────────────────────────────────────
// 25/12/2026 : alerte bien visible (bandeau rouge, gros texte, au milieu en haut
// de l'écran), qui reste aussi dans les messages. Disparaît seule après 6 s ou au clic.
void MainWindow::alerte(const QString &texte)
{
    ajouterMessageCnc(texte);
    if (!m_bandeauAlerte) {
        m_bandeauAlerte = new QPushButton(this);
        m_bandeauAlerte->setStyleSheet("QPushButton{background:#C62828;color:#FFFFFF;font-size:18pt;font-weight:bold;"
                                       "border:3px solid #FFFFFF;border-radius:10px;padding:16px 24px;text-align:center;}");
        m_bandeauAlerte->setCursor(Qt::PointingHandCursor);
        m_bandeauAlerte->setFocusPolicy(Qt::NoFocus);
        connect(m_bandeauAlerte, &QPushButton::clicked, m_bandeauAlerte, &QWidget::hide);
        m_minuteurAlerte = new QTimer(this);
        m_minuteurAlerte->setSingleShot(true);
        connect(m_minuteurAlerte, &QTimer::timeout, m_bandeauAlerte, &QWidget::hide);
    }
    QString t = texte;
    if (t.startsWith("EazyNC : ")) t = t.mid(9);
    // retour à la ligne au tiret pour un texte long
    t.replace(QString::fromUtf8(" — "), "\n");
    t.replace(". ", ".\n");
    m_bandeauAlerte->setText(QString::fromUtf8("⚠  ") + t);
    const int w = qMin(width() - 40, 1200);
    m_bandeauAlerte->setFixedWidth(w);
    m_bandeauAlerte->adjustSize();
    m_bandeauAlerte->move((width() - w) / 2, 90);
    m_bandeauAlerte->raise();
    m_bandeauAlerte->show();
    m_minuteurAlerte->start(6000);
}

// ─────────────────────────────────────────────────────────────
//  Reprise au point d'arrêt (« Aborder à nouveau le contour » de la TNC)
//  Arrêt avance -> bouton orange DÉGAGEMENT MANUEL : EazySmartNC note la
//  ligne et la position, fabrique le programme de reprise, puis fait
//  Cycle Cancel. On dégage l'outil (jogs libres) ; Départ cycle est refusé
//  jusqu'à ABORDER LA POSITION, qui charge le programme de reprise :
//  Départ cycle -> l'outil revient au point d'arrêt et l'usinage reprend (plus de M0),
//  Le programme d'origine n'est jamais modifié.
// ─────────────────────────────────────────────────────────────
void MainWindow::majReprise()
{
    // 28/12/2026 (Jb) : plus de boutons par-dessus le VCP : comme sur la TNC,
    // les choix apparaissent dans la barre de softkeys du bas (page Exécution)
    if (!m_skReprise) {
        m_skReprise = new QWidget(this);
        auto *lay = new QHBoxLayout(m_skReprise);
        lay->setContentsMargins(2, 2, 2, 2);
        lay->setSpacing(3);
        auto sk = [this, lay](const QString &t, const QString &fond) {
            auto *b = new QToolButton(m_skReprise);
            b->setText(t);
            b->setToolButtonStyle(Qt::ToolButtonTextOnly);
            b->setFocusPolicy(Qt::NoFocus);
            b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            b->setStyleSheet(QString("QToolButton{background:%1;color:#FFFFFF;font-size:11pt;font-weight:bold;"
                                     "border:1px solid #707070;border-radius:3px;margin:2px;}"
                                     "QToolButton:pressed{border:3px solid #0000FF;}").arg(fond));
            lay->addWidget(b, 1);
            return b;
        };
        // 29/12/2026 (Jb) : après un Stop : CONTINUER L'USINAGE, DÉGAGEMENT MANUEL
        // (TOOL CHECK de CNC12), STOP INTERNE ; après le dégagement : REPRENDRE LE
        // CYCLE (reprise de CNC12 : début de la ligne interrompue)
        m_skContinuer   = sk(TRF("▶  CONTINUER\nL'USINAGE"), "#2E7D32");
        m_skDegagement  = sk(TRF("⚠  DÉGAGEMENT MANUEL\nTOOL CHECK · Z monte tout droit"), "#E67E00");
        m_skReprendre   = sk(QString(), "#2E7D32");
        m_skStopInterne = sk(TRF("■  STOP\nINTERNE"), "#C62828");
        // 28/12/2026 : abordage axe par axe : X / Y / Z choisit l'axe (Départ cycle le fait
        // partir), ABORDER = tous les axes dans l'ordre inverse du dégagement
        for (int k = 0; k < 3; ++k) {
            m_skAxe[k] = sk(QString::fromUtf8("AXE\n%1").arg(QChar("XYZ"[k])), "#37474F");
            m_skAxe[k]->setCheckable(true);
            m_skAxe[k]->setStyleSheet(m_skAxe[k]->styleSheet() + "QToolButton:checked{background:#FFA726;color:#1E252B;}");
            connect(m_skAxe[k], &QToolButton::clicked, this, [this, k]{
                m_axeChoisi = (m_axeChoisi == k) ? -1 : k;
                majReprise();
            });
        }
        m_skAborder     = sk(QString(), "#E67E00");
        m_skAbandon     = sk(QString::fromUtf8("ABANDONNER\nLA REPRISE"), "#5B6B7A");
        for (int k = 0; k < 4; ++k) {                       // cases vides, comme la TNC
            auto *vide = new QWidget(m_skReprise);
            vide->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            lay->addWidget(vide, 1);
        }
        connect(m_skStopInterne, &QToolButton::clicked, this, [this]{
            // 28/12/2026 : avant, rien n'était envoyé si CNC12 ne disait pas « programme
            // en cours » (pause après un Stop hors EazySmartNC) : le Départ suivant
            // reprenait l'usinage. Maintenant le Cycle Cancel part toujours.
            if (!bridge || !bridge->isLoaded()) return;
            CrashHandler::journal(QString("Stop interne (softkey) -> Cycle Cancel (programme en cours %1, commande %2, arret avance %3)")
                .arg(bridge->programmeEnCours()).arg(commandeEnCours()).arg(bridge->voyant(1104)));
            m_repriseEtat = 0;
            m_stopPause = false;
            m_repriseCnc = false;
            m_repriseCncRetourT = 0;
            vcp->cycleStop();
            // 28/12/2026 : contrôle 1,5 s plus tard ; programme encore en route ->
            // arrêt avance tout de suite, puis Cycle Cancel encore une fois
            QTimer::singleShot(1500, this, [this]{
                // arrêté = plus de programme ET plus d'arrêt avance (voyant 1104) :
                // un programme en pause peut ne pas se dire « en cours »
                if (!bridge || !bridge->isLoaded() || commandeEnCours()
                    || (!bridge->programmeEnCours() && !bridge->voyant(1104))) {
                    CrashHandler::journal("Stop interne : programme arrete");
                    return;
                }
                CrashHandler::journal(QString("Stop interne : programme encore en cours (arret avance %1) -> arret avance + Cycle Cancel")
                                      .arg(bridge->voyant(1104)));
                if (!bridge->voyant(1104)) vcp->feedHold();
                QTimer::singleShot(300, this, [this]{ vcp->cycleStop(); });
            });
            ajouterMessageCnc(TRF("EazyNC : stop interne — programme arrêté"));
            majReprise();
        });
        // 29/12/2026 : notre dégagement (abordage X → Y → Z, programme de reprise au
        // point exact) est mis de côté : degagementManuel() reste dans le code
        connect(m_skDegagement, &QToolButton::clicked, this, [this]{ degagementCnc12(); });
        connect(m_skContinuer, &QToolButton::clicked, this, [this]{ departApresStop(); });
        connect(m_skReprendre, &QToolButton::clicked, this, [this]{ reprendreCycleCnc(); });
        connect(m_skAborder, &QToolButton::clicked, this, [this]{ m_axeChoisi = -1; aborderAxe(); });
        connect(m_skAbandon, &QToolButton::clicked, this, [this]{
            if (commandeEnCours()) vcp->cycleStop();         // un axe en route : on l'arrête
            m_repriseEtat = 0;
            m_axeChoisi = -1;
            m_aborderFini = false;
            ajouterMessageCnc(QString::fromUtf8("EazyNC : reprise au point d'arrêt abandonnée"));
            majReprise();
        });
        ui->softkeyStack->addWidget(m_skReprise);
        m_skIdxReprise = ui->softkeyStack->indexOf(m_skReprise);
    }
    const bool cnc = bridge && bridge->isLoaded();
    // Notre stop fini (programme arrêté, ou reparti par un autre Départ cycle)
    if (m_stopPause && (!cnc || !bridge->programmeEnCours())) m_stopPause = false;
    if (m_stopPause && QDateTime::currentMSecsSinceEpoch() - m_stopT > 2000 && !bridge->voyant(1104)) {
        m_stopPause = false;
        alerte(QString::fromUtf8("Programme reparti sans passer par EazySmartNC — vérifie que la broche tourne"));
    }
    const bool pause = cnc && m_repriseEtat == 0 && m_stopPause && !commandeEnCours();
    if (m_repriseCnc && !cnc) m_repriseCnc = false;
    const bool avant = m_skRepriseVoulue;
    m_skRepriseVoulue = pause || m_repriseEtat == 2 || m_repriseCnc;
    m_skContinuer->setVisible(pause);
    m_skStopInterne->setVisible(pause || m_repriseCnc);
    m_skDegagement->setVisible(pause);
    m_skReprendre->setVisible(m_repriseCnc);
    if (m_repriseCnc) {
        lireRepriseCnc();
        const QString l = m_repriseCncLigne > 0 ? QString("  L%1").arg(m_repriseCncLigne) : QString();
        m_skReprendre->setText(m_repriseCncAppuis == 0
            ? TRF("▶  REPRENDRE LE CYCLE%1\n1/2 : chercher la ligne").arg(l)
            : TRF("▶  REPRENDRE LE CYCLE%1\n2/2 : revenir et usiner").arg(l));
    }
    m_skAborder->setVisible(m_repriseEtat == 2);
    m_skAbandon->setVisible(m_repriseEtat == 2);
    for (int k = 0; k < 3; ++k) {
        // 28/12/2026 (Jb) : choix des axes mis de côté pour l'instant ; l'abordage
        // se fait toujours un axe après l'autre, X puis Y puis Z
        m_skAxe[k]->setVisible(false);
        m_skAxe[k]->setChecked(m_axeChoisi == k);
    }
    if (m_repriseEtat == 2)
        m_skAborder->setText(QString::fromUtf8("⚑  ABORDER  L%1\nX → Y → Z").arg(m_repriseLigne));
    // La barre « reprise » remplace celle de l'Exécution tant qu'elle sert
    if (m_skRepriseVoulue) {
        if (m_currentPage == 2 && ui->softkeyStack->currentIndex() != m_skIdxReprise)
            ui->softkeyStack->setCurrentIndex(m_skIdxReprise);
        else if (m_currentPage != 2 && !avant)
            alerte(TRF("Programme en pause : les choix (Continuer, Dégagement manuel, Reprendre le cycle, Stop interne) "
                       "sont dans les softkeys de la page Exécution"));
    } else if (ui->softkeyStack->currentIndex() == m_skIdxReprise) {
        ui->softkeyStack->setCurrentIndex(4);                // softkeys normales de l'Exécution
    }
    majCadreAborder();
}

// Stop pendant un programme (comme le stop CN de la TNC) : pause + broche
// arrêtée, puis STOP INTERNE ou DÉGAGEMENT MANUEL. Sans programme (commande
// MDI, POM…) ou deuxième appui : Cycle Cancel comme avant.
void MainWindow::arretProgramme()
{
    const bool prog = bridge && bridge->isLoaded() && bridge->programmeEnCours() && !commandeEnCours();
    m_repriseCncRetourT = 0;                                 // Stop : le cadre du retour s'efface
    if (m_repriseCnc) {                                      // reprise CNC12 en attente : Stop = on l'abandonne
        m_repriseCnc = false;
        CrashHandler::journal("Stop pendant la reprise CNC12 -> reprise abandonnee");
        if (!prog) { vcp->cycleStop(); majReprise(); return; }
    }
    if (!prog) { vcp->cycleStop(); return; }
    if (m_stopPause) {                                       // deuxième appui : stop interne
        qDebug() << "[REPRISE] stop une 2e fois -> stop interne (Cycle Cancel)";
        m_stopPause = false;
        vcp->cycleStop();
        ajouterMessageCnc(TRF("EazyNC : stop interne — programme arrêté"));
        majReprise();
        return;
    }
    m_brocheAvantStop = bridge->memoire(202) || bridge->voyant(1073);   // MEM202 = SpindleEnableOut_M (broche en marche)
    if (!bridge->voyant(1104)) vcp->feedHold();
    QTimer::singleShot(300, this, [this]{ if (m_stopPause) vcp->spindleStop(); });
    m_stopPause = true;
    m_stopT = QDateTime::currentMSecsSinceEpoch();
    qDebug() << "[REPRISE] stop -> arret avance + broche arretee (broche avant :" << m_brocheAvantStop << ")";
    ajouterMessageCnc(TRF("EazyNC : stop — programme en pause, broche arrêtée. Continuer l'usinage (ou Départ cycle), "
                          "Dégagement manuel ou Stop interne"));
    majReprise();
}

bool MainWindow::departApresStop()
{
    if (!m_stopPause) return false;
    if (!bridge || !bridge->isLoaded() || !bridge->programmeEnCours()) { m_stopPause = false; return false; }
    if (m_departAttente) return true;                        // déjà demandé : on attend la broche
    m_departAttente = true;
    // PLC Acorn : pendant l'arrêt avance la broche est coupée ; notre stop broche
    // pose SpindlePause_M, que seul un appui sur Broche marche efface. Broche
    // marche en mode AUTO ne démarre que si M3 / M4 est actif dans le programme.
    // On démarre la broche, on attend qu'elle tourne (MEM202, SpindleEnableOut_M) puis le temps
    // qu'elle prenne sa vitesse, et seulement après : Départ cycle.
    const bool auto_ = bridge->voyant(1058);
    if (auto_ || m_brocheAvantStop) vcp->spindleStart();
    ajouterMessageCnc(TRF("EazyNC : broche remise en route — départ quand elle est à vitesse"));
    qDebug() << "[REPRISE] depart apres stop : broche marche (auto" << auto_ << ", avant" << m_brocheAvantStop << ")";
    auto *t = new QTimer(this);
    auto *depuis = new QElapsedTimer;
    auto *tourne = new qint64(-1);                           // heure où la broche s'est mise à tourner
    depuis->start();
    t->setInterval(100);
    connect(t, &QTimer::timeout, this, [this, t, depuis, tourne]{
        auto fin = [this, t, depuis, tourne]{ m_departAttente = false; t->stop(); t->deleteLater(); delete depuis; delete tourne; };
        if (!m_stopPause || !bridge || !bridge->isLoaded() || !bridge->programmeEnCours()) { fin(); return; }
        const bool broche = bridge->memoire(202) || bridge->voyant(1073);
        if (broche && *tourne < 0) *tourne = depuis->elapsed();
        if (*tourne >= 0) {
            const int montee = qRound(QSettings("EazyNC", "EazyNC").value("broche/montee", 8.0).toDouble() * 1000);
            if (depuis->elapsed() - *tourne < montee) return;   // le temps de prendre sa vitesse (Configuration)
            qDebug() << "[REPRISE] broche en route depuis" << montee << "ms -> Depart cycle";
        } else {
            if (depuis->elapsed() < 2000) return;
            // pas de M3 / M4 actif à cet endroit du programme : rien à attendre
            qDebug() << "[REPRISE] broche non commandee a cet endroit -> Depart cycle";
        }
        m_stopPause = false;
        vcp->cycleStart();
        majReprise();
        fin();
    });
    t->start();
    return true;
}

// ─────────────────────────────────────────────────────────────
//  Feu vert du Départ cycle (26/12/2026). Le PLC EazyNC refuse tout Départ
//  cycle (manivelle, bouton, clavier, fenêtre VCP de CNC12) quand EazySmartNC
//  dit non (SV_SKINNING_DATA_W_11 < 0). Ce mot est aussi un battement : fermé ou planté, le PLC revient au fonctionnement de CNC12 au
//  bout de 2 s. Un Départ refusé lève MEM1010 : EazySmartNC fait alors ce
//  que ferait son propre Départ sur la page en cours.
// ─────────────────────────────────────────────────────────────
void MainWindow::majFeuVert()
{
    if (!bridge || !bridge->isLoaded()) return;
    m_vie = (m_vie + 1) % 30000;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    bool ok;
    const bool question = m_dlgM2xx && m_dlgM2xx->isVisible() && m_dlgM2xxOk;
    if (now < m_passeDroit) ok = true;                              // Départ envoyé par EazySmartNC
    else if (question) ok = false;                                  // message CNC12 ouvert : Départ = Continuer
    else if (commandeEnCours()) ok = true;                          // déplacement d'abordage en pause : il reprend
    else if (m_repriseCnc) ok = false;                              // reprise CNC12 : Départ = REPRENDRE LE CYCLE
    else if (m_repriseEtat == 2) ok = false;                        // dégagement : Départ = aborder (EazySmartNC)
    else if (repriseInterdite()) ok = false;                        // programme de reprise périmé : jamais relancé
    else if (m_stopPause) ok = false;                               // notre stop : la broche d'abord
    else if (!MachineGeo::i().prisOrigine) ok = true;               // POM à faire : CNC12 demande Départ
    else if (commandeEnCours()) ok = true;                          // ligne MDI, origine, POM en pause
    else ok = (m_currentPage == 2);                                 // Exécution seulement
    // W_11 (le PLC n'a que W_1 à W_12) : battement qui change à chaque fois,
    // positif = Départ autorisé, négatif = Départ refusé.
    // Fonction décochée (PLC EazySmartNC) : pas de battement -> le PLC laisse
    // passer tous les Départs, comme CNC12 d'origine.
    const bool feuVert = PlcInstall::feuVert();
    if (feuVert) {
        bridge->ecrireSkinMot(11, ok ? (m_vie + 1) : -(m_vie + 1));
        m_feuVertEcrit = ok ? 1 : 2;
    }
    // Départ refusé par le PLC : on fait ce que ferait notre Départ sur la page en cours
    const bool refus = feuVert && bridge->memoire(1010);
    if (refus && !m_refusVu) {
        m_refusVu = true;
        CrashHandler::journal(QString("Depart cycle hors EazySmartNC refuse par le PLC (page %1)").arg(m_currentPage));
        if (question) {
            // M200 / M224 de CNC12 (changement d'outil...) : le Départ de la
            // manivelle valide la fenêtre, comme le bouton Continuer
            CrashHandler::journal("Depart manivelle -> valide le message CNC12");
            QTimer::singleShot(0, m_dlgM2xxOk, &QPushButton::click);
        } else if (repriseBloqueDepart()) {
        } else if (m_stopPause) {
            departApresStop();                                       // la broche d'abord, puis Départ
        } else if (m_currentPage == 3) {
            if (m_mdi) m_mdi->executerLigne();                       // page MDI : la ligne MDI, jamais le programme
        } else {
            switchPage(2);
            alerte(QString::fromUtf8("Départ cycle refusé — il appartient à la page Exécution. "
                                     "Vérifie le programme et appuie sur Départ ici pour le lancer."));
        }
    } else if (!refus && m_refusVu) {
        m_refusVu = false;
    }
    // Broche demandée en MDI (M3 / M4) : le PLC la garde en route après la ligne.
    // Oubliée dès qu'un programme démarre ou que la broche s'est arrêtée
    // (M5, Broche arrêt, Stop, arrêt d'urgence : le PLC la coupe).
    int dir = PlcInstall::brocheMdi() ? bridge->brocheMdi() : 0;
    // (programme connu et qui n'est pas une commande : entre l'envoi d'une ligne
    // MDI et le moment où CNC12 dit quel fichier il exécute, le nom est encore
    // vide -> avant, la demande était oubliée là et la broche coupait en fin de ligne)
    // 28/12/2026 : programme de reprise (broche lancée pendant l'abordage) : la
    // demande est gardée 3 s après le départ, le temps que le M3 du programme
    // prenne le relais. Avant, la broche coupait un instant au Départ et l'outil
    // repartait dans la matière broche pas à vitesse (la tempo est retirée).
    if (dir && bridge->programmeEnCours() && !m_jobNiveau0.isEmpty() && !commandeEnCours()) {
        if (m_aborderFini && !m_brocheRelaisT) {
            m_brocheRelaisT = now;
            CrashHandler::journal("Broche MDI : programme de reprise lance -> demande gardee 3 s (relais du M3)");
        }
        if (!m_brocheRelaisT || now - m_brocheRelaisT > 3000) {
            CrashHandler::journal("Broche MDI : programme lance -> demande oubliee");
            bridge->setBrocheMdi(0); dir = 0;
            m_brocheRelaisT = 0;
        }
    } else if (!dir || !bridge->programmeEnCours()) {
        m_brocheRelaisT = 0;
    }
    // Nouveau M3 / M4 : la demande retombe un tour (200 ms) pour que le PLC la
    // voie comme neuve (après un Stop, il refuse une demande restée levée)
    bool coupure = false;
    if (bridge->brocheMdiSeq() != m_brocheSeqVu) { m_brocheSeqVu = bridge->brocheMdiSeq(); coupure = true; }
    if (dir && !bridge->programmeEnCours()) {
        if (bridge->memoire(202) || bridge->voyant(1073)) m_brocheOffDepuis = 0;   // MEM202 : broche en marche
        else if (!m_brocheOffDepuis) m_brocheOffDepuis = now;
        else if (now - m_brocheOffDepuis > 1500) {
            CrashHandler::journal(QString("Broche MDI : arretee (M5, arret broche, stop ou arret d'urgence) -> demande oubliee"
                                          "  [PLC demande %1 pret %2 gardee %3 feed hold %4]")
                                      .arg(bridge->memoire(1011)).arg(bridge->memoire(1012)).arg(bridge->memoire(1013))
                                      .arg(bridge->voyant(1104)));
            bridge->setBrocheMdi(0); dir = 0; m_brocheOffDepuis = 0;
        }
    } else m_brocheOffDepuis = 0;
    // Programme lancé (pas une commande MDI) : W_12 + 8 -> le PLC change le Stop
    // de la manivelle, du clavier ou du pupitre en pause (MEM1016) et EazySmartNC
    // propose Stop interne / Dégagement manuel, comme avec son propre Stop
    const bool prog = PlcInstall::stopManivelle()
                      && bridge->programmeEnCours() && !m_jobNiveau0.isEmpty() && !commandeEnCours();
    if (prog && !bridge->voyant(1104)) m_brocheVue = bridge->memoire(202) || bridge->voyant(1073);
    // front montant seulement : MEM1016 reste à 1 toute la pause, et encore un
    // instant après notre Départ (le temps que l'arrêt avance tombe). Avant, ça
    // refaisait une pause et coupait la broche juste après la reprise.
    const bool arretExt = bridge->memoire(1016);
    if (prog && arretExt && !m_arretExtAvant && !m_stopPause && m_repriseEtat == 0) arretExterne();
    m_arretExtAvant = arretExt;
    // W_12 : 1 = refus vu (+) 2 = broche M3 gardée, 4 = broche M4 gardée (+) 8 = programme en cours
    if (coupure) dir = 0;
    bridge->ecrireSkinMot(12, (m_refusVu ? 1 : 0) + (dir == 3 ? 2 : dir == 4 ? 4 : 0)
                              + (prog && m_repriseEtat == 0 ? 8 : 0));
}

void MainWindow::arretExterne()
{
    m_brocheAvantStop = m_brocheVue;
    QTimer::singleShot(300, this, [this]{ if (m_stopPause) vcp->spindleStop(); });
    m_stopPause = true;
    m_stopT = QDateTime::currentMSecsSinceEpoch();
    CrashHandler::journal(QString("Stop hors EazySmartNC (manivelle, clavier...) -> pause + choix (broche avant : %1)")
                              .arg(m_brocheAvantStop));
    ajouterMessageCnc(QString::fromUtf8("EazyNC : stop — programme en pause, broche arrêtée. Départ cycle, "
                                        "Stop interne ou Dégagement manuel (un 2e Stop à la manivelle = stop interne)"));
    majReprise();
}

// ─────────────────────────────────────────────────────────────
//  Reprise par CNC12 (29/12/2026, Jb). DÉGAGEMENT MANUEL = TOOL CHECK de CNC12 :
//  le programme s'arrête, Z monte, CNC12 ouvre « Reprendre le cycle » et laisse
//  jogger. REPRENDRE LE CYCLE (ou Départ) : 1er appui, CNC12 cherche la ligne ;
//  2e appui, il revient au début de la ligne, remet la broche et repart.
// ─────────────────────────────────────────────────────────────
void MainWindow::degagementCnc12(bool envoyer)
{
    if (!bridge || !bridge->isLoaded()) return;
    if (envoyer)
        CrashHandler::journal(QString("Degagement manuel -> TOOL CHECK de CNC12 (programme en cours %1, arret avance %2)")
                              .arg(bridge->programmeEnCours()).arg(bridge->voyant(1104)));
    else
        CrashHandler::journal("TOOL CHECK fait hors EazySmartNC (VCP, Ctrl+T, manivelle) -> reprise CNC12 suivie");
    m_stopPause = false;
    m_repriseCnc = true;
    m_repriseCncAppuis = 0;
    m_repriseCncLigne = 0;
    m_repriseCncCibleOk = false;
    m_repriseCncApprox = false;
    m_repriseCncJobMtime = 0;
    m_abandonT = 0;
    if (envoyer) vcp->toolCheck();
    // 29/12/2026 (Jb) : rappel, sans rien bloquer : Z sort tout droit
    alerte(TRF("TOOL CHECK : Z remonte tout droit — attention rainure en T, gorge, filetage. "
               "Dégage à la main, puis REPRENDRE LE CYCLE (ou Départ)"));
    if (m_currentPage != 2) switchPage(2);
    preparerCadreAborder();
    majReprise();
    QTimer::singleShot(1500, this, [this]{ if (m_repriseCnc) majReprise(); });   // ligne notée par CNC12
}

void MainWindow::reprendreCycleCnc()
{
    if (!m_repriseCnc || !bridge || !bridge->isLoaded()) return;
    lireRepriseCnc();
    ++m_repriseCncAppuis;
    CrashHandler::journal(QString("Reprendre le cycle (CNC12) : depart %1, ligne %2, retour X%3 Y%4 Z%5%6")
                          .arg(m_repriseCncAppuis).arg(m_repriseCncLigne)
                          .arg(m_repriseCncCible[0]).arg(m_repriseCncCible[1]).arg(m_repriseCncCible[2])
                          .arg(m_repriseCncCibleOk ? (m_repriseCncApprox ? " (approx.)" : "") : " (inconnu)"));
    vcp->cycleStart();
    if (m_repriseCncAppuis == 1) {
        ajouterMessageCnc(TRF("EazyNC : CNC12 cherche la ligne %1 — REPRENDRE LE CYCLE (ou Départ) "
                              "encore une fois pour revenir au point et usiner").arg(m_repriseCncLigne));
    } else {
        m_repriseCnc = false;
        // 29/12/2026 (Jb) : le cadre reste pendant le retour, pour suivre le « reste »
        m_repriseCncRetourT = QDateTime::currentMSecsSinceEpoch();
        m_repriseCncArriveT = 0;
        ajouterMessageCnc(TRF("EazyNC : CNC12 revient au début de la ligne %1 et reprend l'usinage")
                              .arg(m_repriseCncLigne));
    }
    majReprise();
    majCadreAborder();
}

// Ligne notée par CNC12 dans cncm.job.xml et point de retour : la fin du
// dernier mouvement avant cette ligne, dans le programme de la page Exécution
void MainWindow::lireRepriseCnc()
{
    const QString xml = Cnc12::chemin("cncm.job.xml");
    const QFileInfo fx(xml);
    if (!fx.exists()) return;
    const qint64 mt = fx.lastModified().toMSecsSinceEpoch();
    if (mt == m_repriseCncJobMtime) return;
    m_repriseCncJobMtime = mt;
    QFile f(xml);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    const QString t = QString::fromLocal8Bit(f.readAll());
    const auto mLigne = QRegularExpression("<line_number stack_level=\"0\">(\\d+)</line_number>").match(t);
    const auto mNiv = QRegularExpression("<program_stack_level>(\\d+)</program_stack_level>").match(t);
    const auto mFic = QRegularExpression("<job_file_path stack_level=\"0\">([^<]*)</job_file_path>").match(t);
    if (!mLigne.hasMatch()) return;
    m_repriseCncLigne = mLigne.captured(1).toInt();
    m_repriseCncCibleOk = false;
    m_repriseCncApprox = mNiv.hasMatch() && mNiv.captured(1).toInt() > 0;   // arrêt dans un sous-programme
    const QString nc = m_executionPage->currentNcPath();
    if (nc.isEmpty() || !mFic.hasMatch()
        || QFileInfo(mFic.captured(1).trimmed()).fileName().compare(QFileInfo(nc).fileName(), Qt::CaseInsensitive) != 0)
        return;
    QFile g(nc);
    if (!g.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    double pos[3] = {0, 0, 0};
    bool connu[3] = {false, false, false};
    bool inc = false;
    static const QRegularExpression reMot("([GXYZM])\\s*([-+]?\\d*\\.?\\d+)");
    static const QRegularExpression reCom("\\([^)]*\\)");
    int n = 0;
    while (!g.atEnd() && ++n < m_repriseCncLigne) {
        QString l = QString::fromLatin1(g.readLine()).toUpper();
        l.remove(reCom);
        const int pv = l.indexOf(';');
        if (pv >= 0) l.truncate(pv);
        bool g53 = false, ignore = false;
        double v[3]; bool a[3] = {false, false, false};
        for (auto it = reMot.globalMatch(l); it.hasNext(); ) {
            const auto m = it.next();
            const QChar c = m.captured(1)[0];
            const double x = m.captured(2).toDouble();
            if (c == 'G') {
                const int gi = qRound(x * 10);
                if (gi == 900) inc = false;
                else if (gi == 910) inc = true;
                else if (gi == 530) g53 = true;
                else if (gi == 280 || gi == 300 || gi == 100 || gi == 920) ignore = true;
                else if (gi == 410 || gi == 420 || (gi >= 730 && gi <= 890 && gi != 800) || gi == 650 || gi == 920)
                    m_repriseCncApprox = true;                    // correction de rayon, cycle, macro
            } else if (c == 'M') {
                if (qRound(x) == 98) m_repriseCncApprox = true;   // sous-programme
            } else {
                const int k = c == 'X' ? 0 : c == 'Y' ? 1 : 2;
                v[k] = x; a[k] = true;
            }
        }
        // G53 (repère machine, ex. « G53 Z0 » après le M6) : l'axe déplacé n'est plus
        // connu en repère pièce jusqu'au prochain mouvement absolu sur cet axe
        if (g53) { for (int k = 0; k < 3; ++k) if (a[k]) connu[k] = false; continue; }
        if (ignore) continue;
        for (int k = 0; k < 3; ++k) {
            if (!a[k]) continue;
            if (inc) { pos[k] += v[k]; m_repriseCncApprox = m_repriseCncApprox || !connu[k]; }
            else pos[k] = v[k];
            connu[k] = true;
        }
    }
    if (connu[0] && connu[1]) {
        for (int k = 0; k < 3; ++k) m_repriseCncCible[k] = pos[k];
        if (!connu[2]) m_repriseCncApprox = true;
        m_repriseCncCibleOk = true;
    }
    CrashHandler::journal(QString("Reprise CNC12 : ligne %1, retour X%2 Y%3 Z%4%5")
                          .arg(m_repriseCncLigne).arg(pos[0]).arg(pos[1]).arg(pos[2])
                          .arg(m_repriseCncCibleOk ? (m_repriseCncApprox ? " (approx.)" : "") : " (inconnu)"));
}

// 28/12/2026 : un programme de reprise (…-REPRISE-Lnn.nc) ne sert qu'une fois,
// juste après son abordage. Resté chargé dans CNC12 (fin de la reprise, stop
// interne, EazySmartNC ou CNC12 relancés), un Départ repartirait en pleine
// matière à l'ancien point d'arrêt.
bool MainWindow::estFichierReprise(const QString &chemin)
{
    static const QRegularExpression re("-REPRISE-L\\d+\\.nc$", QRegularExpression::CaseInsensitiveOption);
    return re.match(chemin).hasMatch();
}

bool MainWindow::repriseInterdite()
{
    if (!bridge || !bridge->isLoaded() || bridge->programmeEnCours() || commandeEnCours()) return false;
    if (m_stopPause || bridge->voyant(1104)) return false;           // programme en pause : Départ = il continue
    if (m_repriseEtat == 2 || m_aborderFini) return false;           // abordage en cours ou tout juste fini
    return estFichierReprise(bridge->programmeCharge());
}

QString MainWindow::programmeOrigine(const QString &reprise)
{
    const QFileInfo fi(reprise);
    QString base = fi.completeBaseName();
    base.remove(QRegularExpression("-REPRISE-L\\d+$", QRegularExpression::CaseInsensitiveOption));
    return fi.absolutePath() + "/" + base + ".nc";
}

// Remet le programme d'origine dans CNC12 (et sur la page Exécution), puis
// efface le fichier de reprise, qui ne doit plus jamais être lancé.
void MainWindow::retourProgrammeOrigine(const QString &raison)
{
    const QString reprise = bridge ? bridge->programmeCharge() : QString();
    if (!estFichierReprise(reprise)) return;
    const QString origine = programmeOrigine(reprise);
    CrashHandler::journal(QString("Reprise perimee (%1) : %2 -> programme d'origine %3").arg(raison, reprise, origine));
    if (!QFileInfo::exists(origine)) {
        alerte(QString::fromUtf8("Départ refusé — CNC12 a encore le programme de reprise « %1 ». "
                                 "Ouvre le programme d'origine avant de relancer.").arg(QFileInfo(reprise).fileName()));
        return;
    }
    alerte(QString::fromUtf8("Départ refusé — « %1 » était un programme de reprise déjà utilisé. "
                             "Le programme d'origine « %2 » est rechargé : vérifie-le, puis Départ.")
               .arg(QFileInfo(reprise).fileName(), QFileInfo(origine).fileName()));
    m_executionPage->loadRawFile(origine);
    switchPage(2);
    chargerDansCnc12(origine, [reprise](bool ok){
        if (ok && QFile::remove(reprise)) CrashHandler::journal("Reprise perimee effacee : " + reprise);
    });
}

bool MainWindow::repriseBloqueDepart()
{
    if (m_repriseCnc) {
        if (m_currentPage != 2) switchPage(2);
        reprendreCycleCnc();
        return true;
    }
    if (repriseInterdite()) { retourProgrammeOrigine("Depart"); return true; }
    if (m_repriseEtat != 2) return false;
    // 28/12/2026 : pendant le dégagement, Départ cycle = aborder (axe choisi ou ordre auto)
    if (m_currentPage != 2) {
        switchPage(2);
        alerte(QString::fromUtf8("Dégagement manuel en cours — aborde la position depuis la page Exécution "
                                 "(softkeys X / Y / Z, ou Départ cycle)"));
        return true;
    }
    aborderAxe();
    return true;
}

void MainWindow::degagementManuel()
{
    // Comme le stop interne de la TNC : pas de question, on arrête
    if (!bridge || !bridge->isLoaded() || !bridge->programmeEnCours() || commandeEnCours()) return;
    const QString nc = m_executionPage->currentNcPath();
    const QString job = bridge->programmeCharge();
    if (nc.isEmpty() || (!job.isEmpty() && QFileInfo(job).fileName().compare(QFileInfo(nc).fileName(), Qt::CaseInsensitive) != 0)) {
        alerte(QString::fromUtf8("Reprise impossible — le programme qui tourne dans CNC12 n'est pas celui de la page Exécution"));
        return;
    }
    // Position et ligne lues MAINTENANT (avant le Cycle Cancel)
    Reprise::Arret a;
    m_executionPage->positionsArret(a.machine, a.piece, a.reste);
    a.ligneCnc = m_executionPage->ligneCourante();
    QFile f(nc);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) { alerte(QString::fromUtf8("Reprise impossible — programme illisible : ") + nc); return; }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Latin1);
    std::vector<std::string> lignes;
    while (!ts.atEnd()) lignes.push_back(ts.readLine().toStdString());
    f.close();
    Reprise::Options o;
    o.outilEnBroche = state.getToolNumber();
    o.tempoBroche = QSettings("EazyNC", "EazyNC").value("broche/montee", 8.0).toDouble();          // outil déjà en broche : pas de T M6 ni de question
    const Reprise::Resultat r = Reprise::fabriquer(lignes, a, QFileInfo(nc).fileName().toStdString(), o);
    qDebug().noquote() << QString("[REPRISE] arret : ligne CNC12 %1, piece X%2 Y%3 Z%4, machine X%5 Y%6, reste X%7 Y%8 Z%9, outil en broche T%10")
                          .arg(a.ligneCnc).arg(a.piece[0]).arg(a.piece[1]).arg(a.piece[2])
                          .arg(a.machine[0]).arg(a.machine[1]).arg(a.reste[0]).arg(a.reste[1]).arg(a.reste[2]).arg(o.outilEnBroche);
    if (!r.ok) {
        qDebug().noquote() << "[REPRISE] refus :" << QString::fromStdString(r.erreur);
        alerte(QString::fromStdString(r.erreur) + QString::fromUtf8(" — le programme reste en pause : Départ cycle pour continuer"));
        return;
    }
    m_repriseTexte = QString::fromStdString(r.programme);
    m_repriseSource = nc;
    m_repriseLigne = r.ligne;
    m_repriseResume = QString::fromStdString(r.resume);
    for (int k = 0; k < 3; ++k) { m_aborderCible[k] = r.cible[k]; m_aborderCibleMachine[k] = r.cibleMachine[k]; m_repriseArret[k] = a.piece[k]; }
    CrashHandler::journal(QString("Reprise : point d'arret piece X%1 Y%2 Z%3 (machine X%4 Y%5), ligne CNC12 %6")
                              .arg(a.piece[0], 0, 'f', 3).arg(a.piece[1], 0, 'f', 3).arg(a.piece[2], 0, 'f', 3)
                              .arg(a.machine[0], 0, 'f', 3).arg(a.machine[1], 0, 'f', 3).arg(a.ligneCnc));
    CrashHandler::journal(QString("Reprise : abordage piece X%1 Y%2 Z%3 (machine X%4 Y%5), reprise ligne %6 : %7 | %8")
                              .arg(r.cible[0], 0, 'f', 3).arg(r.cible[1], 0, 'f', 3).arg(r.cible[2], 0, 'f', 3)
                              .arg(r.cibleMachine[0], 0, 'f', 3).arg(r.cibleMachine[1], 0, 'f', 3)
                              .arg(r.ligne).arg(QString::fromStdString(r.texteLigne).trimmed(), QString::fromStdString(r.resume)));
    m_aborderSansZ = r.sansZ;
    m_repriseEtat = 2;
    m_stopPause = false;
    qDebug().noquote() << QString("[REPRISE] ligne %1 : %2 (%3) -> Cycle Cancel")
                          .arg(r.ligne).arg(QString::fromStdString(r.texteLigne).trimmed(), m_repriseResume);
    vcp->cycleStop();
    // 28/12/2026 (Jb) : abordage axe par axe. On retient l'ordre dans lequel
    // chaque axe QUITTE le point d'arrêt (pas tous les allers-retours du
    // changement de plaquettes) : Départ cycle revient dans l'ordre inverse.
    for (int k = 0; k < 3; ++k) m_arretMachine[k] = a.machine[k];
    m_ordreDepart.clear();
    m_axeChoisi = -1;
    m_brocheAbordT = 0;
    m_aborderPouces = QRegularExpression(R"(^G20\b)", QRegularExpression::MultilineOption).match(m_repriseTexte).hasMatch();
    {
        static const QRegularExpression reS(R"(^S([0-9.]+)\s+M0?([34]))", QRegularExpression::MultilineOption);
        const auto ms = reS.match(m_repriseTexte);
        m_aborderS = ms.hasMatch() ? ms.captured(1).toDouble() : 0.0;
        m_aborderSens = ms.hasMatch() ? ms.captured(2).toInt() : 0;
    }
    preparerCadreAborder();
    ajouterMessageCnc(QString::fromUtf8("EazyNC : dégagement manuel — programme arrêté ligne %1. Dégage l'outil, "
                                        "puis aborde la position (axe X / Y / Z, ou Départ cycle)").arg(r.ligne));
    majReprise();
}

void MainWindow::aborderPosition()
{
    aborderAxe();
}

// Cadre « Aborder la position » (créé une fois)
void MainWindow::preparerCadreAborder()
{
    if (!m_cadreAborder) {
        m_cadreAborder = new QFrame(this);
        m_cadreAborder->setObjectName("cadreAborder");
        m_cadreAborder->setStyleSheet("#cadreAborder{background:#1E252B;border:3px solid #E67E00;border-radius:10px;}"
                                      "QLabel{color:#FFFFFF;background:transparent;}");
        auto *v = new QVBoxLayout(m_cadreAborder);
        v->setContentsMargins(18, 12, 18, 14);
        v->setSpacing(6);
        auto *titre = new QLabel(QString::fromUtf8("ABORDER LA POSITION"), m_cadreAborder);
        m_aborderTitre = titre;
        titre->setStyleSheet("color:#E67E00;font-size:15pt;font-weight:bold;");
        v->addWidget(titre);
        for (int k = 0; k < 4; ++k) {
            auto *l = new QLabel(m_cadreAborder);
            l->setTextFormat(Qt::RichText);
            l->setStyleSheet("font-family:Consolas,monospace;font-size:20pt;font-weight:bold;");
            v->addWidget(l);
            m_aborderLignes[k] = l;
        }
        m_aborderBroche = new QLabel(m_cadreAborder);
        m_aborderBroche->setTextFormat(Qt::RichText);
        m_aborderBroche->setStyleSheet("font-family:Consolas,monospace;font-size:16pt;font-weight:bold;");
        v->addWidget(m_aborderBroche);
        m_aborderEtat = new QLabel(m_cadreAborder);
        m_aborderEtat->setWordWrap(true);
        m_aborderEtat->setStyleSheet("color:#FFD54F;font-size:12pt;font-weight:bold;");
        v->addWidget(m_aborderEtat);
    }
    m_aborderAxes.clear();
    m_aborderEtape = 0;
    m_aborderArretDepuis = 0;
    m_aborderParti = false;
    m_aborderVuAuPoint = false;
    majCadreAborder();
}

// Ordre automatique : inverse de l'ordre dans lequel les axes ont quitté le point
// d'arrêt ; un axe qui n'a pas bougé (mais n'est pas à sa cible) passe avant,
// Z (s'il n'a pas bougé) en dernier.
QVector<int> MainWindow::ordreAbordage() const
{
    // 28/12/2026 (Jb) : ordre fixe, un axe à la fois : X, puis Y, puis Z
    // (l'ordre inverse du dégagement reviendra plus tard)
    QVector<int> o{0, 1, 2};
    if (m_aborderSansZ) o.removeAll(2);
    return o;
}

bool MainWindow::axeAborde(int k, const double piece[3]) const
{
    return std::fabs(piece[k] - m_aborderCible[k]) < (k == 2 ? 0.02 : 0.01);
}

// Départ cycle (ou softkey) pendant le dégagement : un axe vers sa position,
// lentement. Axe choisi (softkey X / Y / Z) ou le suivant dans l'ordre auto.
// Stop pendant le déplacement puis Départ cycle : le même axe repart.
void MainWindow::aborderAxe()
{
    if (m_repriseEtat != 2) return;
    if (!bridge || !bridge->isLoaded()) return;
    if (commandeEnCours()) { vcp->cycleStart(); return; }       // déplacement en pause : il reprend
    if (bridge->programmeEnCours()) {
        alerte(QString::fromUtf8("CNC12 exécute quelque chose — attends la fin avant d'aborder la position"));
        return;
    }
    double mach[3], piece[3], reste[3];
    m_executionPage->positionsArret(mach, piece, reste);
    const double k = m_aborderPouces ? 1.0 / 25.4 : 1.0;
    const double fXY = QSettings("EazyNC", "EazyNC").value("reprise/avanceXY", 1000.0).toDouble() * k;
    const double fZ = MachineGeo::jogLentZ() * k;
    const bool sousPoint = !m_aborderSansZ && piece[2] < m_aborderCible[2] - 0.001;
    int axe = m_axeChoisi;
    m_abordAuto = axe < 0;                                         // Départ sans axe choisi : tout l'abordage
    if (axe < 0)
        for (int a : ordreAbordage()) if (!axeAborde(a, piece)) { axe = a; break; }
    if (axe < 0) { finaliserAbordage(); return; }                 // tout est déjà en place
    double cible = m_aborderCible[axe];
    // Jamais de X / Y sous la hauteur du point d'arrêt : Z remonte d'abord
    if (axe != 2 && sousPoint) {
        if (m_axeChoisi >= 0) {
            alerte(QString::fromUtf8("L'outil est plus bas que le point d'arrêt : aborde d'abord Z"));
            return;
        }
        axe = 2;
        cible = m_aborderCible[2] + 2.0 * k;
    }
    // Même repère et même correction de longueur que le programme de reprise
    static const QRegularExpression reWcs(R"(^G2[01] G90 G17 G40 G80 (G5[0-9.]+(?: P\d+)?))", QRegularExpression::MultilineOption);
    static const QRegularExpression reH(R"(^G43 H(\d+))", QRegularExpression::MultilineOption);
    const auto mw = reWcs.match(m_repriseTexte);
    const auto mh = reH.match(m_repriseTexte);
    const QString etat = (mw.hasMatch() ? " " + mw.captured(1) : QString())
                       + (mh.hasMatch() ? " G43 H" + mh.captured(1) : QString());
    QString ligne = QString("%1 G90%5 G1 %2%3 F%4").arg(m_aborderPouces ? "G20" : "G21")
                        .arg(QChar("XYZ"[axe])).arg(cible, 0, 'f', 4).arg(axe == 2 ? fZ : fXY, 0, 'f', 1).arg(etat);
    // La broche démarre avec le premier déplacement (elle prend sa vitesse pendant l'abordage)
    if ((m_aborderSens == 3 || m_aborderSens == 4) && state.getSpindleSpeed() < 1.0) {
        if (bridge->voyant(1058)) vcp->spindleStart();            // pause broche de notre Stop : à effacer
        ligne = QString("S%1 M%2 ").arg(qRound(m_aborderS)).arg(m_aborderSens) + ligne;
        if (!m_brocheAbordT) m_brocheAbordT = QDateTime::currentMSecsSinceEpoch();
    }
    m_axeEnCours = axe;
    m_axeParti = false;
    m_axeEnvoiT = QDateTime::currentMSecsSinceEpoch();
    qDebug().noquote() << "[REPRISE] aborder axe" << QChar("XYZ"[axe]) << ":" << ligne;
    CrashHandler::journal("Reprise : aborder " + ligne);
    sendCommand(ligne);
    majCadreAborder();
}

// Tous les axes sont à leur place : programme de reprise sans aucun déplacement
// d'abordage (broche, arrosage, fin de montée en vitesse), chargé dans CNC12.
// Départ cycle : l'usinage reprend au point.
void MainWindow::finaliserAbordage()
{
    if (m_repriseEtat != 2) return;
    const int debut = m_repriseTexte.lastIndexOf(QStringLiteral("( EAZYNC ABORD DEBUT )"));
    static const QRegularExpression reBloc(R"(\( EAZYNC ABORD DEBUT \)\n(.*?)\( EAZYNC ABORD FIN \)\n)",
                                           QRegularExpression::DotMatchesEverythingOption);
    const auto mb = debut >= 0 ? reBloc.match(m_repriseTexte, debut) : QRegularExpressionMatch();
    if (mb.hasMatch()) {
        const double montee = QSettings("EazyNC", "EazyNC").value("broche/montee", 8.0).toDouble();
        const double deja = m_brocheAbordT ? (QDateTime::currentMSecsSinceEpoch() - m_brocheAbordT) / 1000.0 : 0.0;
        const double reste = qMax(0.0, montee - deja);
        QString b = "( EAZYNC ABORD DEBUT )\n( position abordee axe par axe par EazySmartNC )\n";
        for (const QString &l : mb.captured(1).split('\n')) {
            const QString t = l.trimmed();
            if (t.startsWith('S') || t.startsWith("M7") || t.startsWith("M8")) b += t + "\n";
        }
        if (m_aborderSens == 3 || m_aborderSens == 4)
            b += reste >= 0.1 ? QString("G4 P%1  ( fin de la montee en vitesse )\n").arg(reste, 0, 'f', 1)
                              : QString("( montee en vitesse faite pendant l'abordage )\n");
        b += "( EAZYNC ABORD FIN )\n";
        m_repriseTexte.replace(mb.capturedStart(), mb.capturedLength(), b);
    }
    const QFileInfo fi(m_repriseSource);
    QString base = fi.completeBaseName();
    base.remove(QRegularExpression("-REPRISE-L\\d+$"));
    const QString chemin = fi.absolutePath() + "/" + base + QString("-REPRISE-L%1.nc").arg(m_repriseLigne);
    QFile f(chemin);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        alerte(QString::fromUtf8("Reprise impossible — écriture refusée : ") + chemin);
        return;
    }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Latin1);
    ts << m_repriseTexte;
    f.close();
    m_repriseEtat = 0;
    m_axeChoisi = -1;
    majReprise();
    m_executionPage->loadRawFile(chemin);
    m_executionPage->setInfoCnc12(QString::fromUtf8("REPRISE ligne %1 de %2").arg(m_repriseLigne).arg(fi.fileName()));
    if (bridge && bridge->isLoaded()) chargerDansCnc12(chemin, nullptr);
    switchPage(2);
    qDebug().noquote() << "[REPRISE] position abordee, charge :" << chemin;
    suivreReprise();
    m_aborderFini = true;
    m_aborderParti = false;
    m_aborderArretDepuis = 0;
    majCadreAborder();
}

// Une ligne du cadre : « X  +80.100   reste  -12.345 », ou « ✓ X » une fois atteint
QString MainWindow::texteAxeAborder(const AxeAborder &ax, const double mach[3], const double piece[3], bool courant) const
{
    if (ax.valide)
        return QString::fromUtf8("<span style='color:#66BB6A'>✓ %1</span>").arg(ax.nom.toHtmlEscaped());
    double cible = ax.cible, reste = 0.0;
    if (ax.type == 3) reste = 0.0 - mach[2];
    else if (ax.type == 2) reste = ax.cible - piece[2];
    else { reste = ax.cible - mach[ax.type]; cible = m_aborderCible[ax.type]; }   // affiché en position pièce
    const QString coul = courant ? "#FFFFFF" : "#8A8A8A";
    const QString val = ax.type == 3 ? QString("G53 Z0") : QString::number(cible, 'f', 3);
    return QString("<span style='color:%1'>%2&nbsp;&nbsp;%3&nbsp;&nbsp;&nbsp;<span style='font-size:11pt'>reste</span>&nbsp;%4</span>")
        .arg(coul, ax.nom.toHtmlEscaped(), val, QString::number(reste, 'f', 3));
}

// 28/12/2026 : position du cadre « Aborder la position » qui ne cache ni un VCP
// ni un bouton machine, quelle que soit la disposition de la page Exécution :
// coins de la vue 3D d'abord, puis coins de la page.
QPoint MainWindow::placeCadreLibre(const QSize &t)
{
    QList<QRect> interdits;
    QWidget *page = m_executionPage;
    if (page) {
        static const QStringList prefixes = { "elt_vcp_", "elt_monvcp", "elt_br_", "elt_jog_", "elt_av_",
                                              "elt_btn_", "elt_jauge_" };
        for (QWidget *e : page->findChildren<QWidget *>()) {
            if (!e->isVisible()) continue;
            const QString n = e->objectName();
            bool bloque = false;
            for (const QString &p : prefixes) if (n.startsWith(p)) { bloque = true; break; }
            if (bloque) interdits << QRect(e->mapTo(this, QPoint(0, 0)), e->size());
        }
    }
    auto libre = [&](const QRect &r) {
        if (!rect().contains(r)) return false;
        for (const QRect &i : interdits) if (i.intersects(r)) return false;
        return true;
    };
    QList<QRect> zones;
    if (QWidget *vue = m_executionPage ? m_executionPage->vue3d() : nullptr)
        if (vue->isVisible()) zones << QRect(vue->mapTo(this, QPoint(0, 0)), vue->size());
    if (page && page->isVisible()) zones << QRect(page->mapTo(this, QPoint(0, 0)), page->size());
    for (const QRect &z : zones) {
        const QRect in = z.adjusted(12, 12, -12, -12);
        const QPoint coins[4] = { QPoint(in.right() - t.width(), in.bottom() - t.height()),
                                  QPoint(in.left(), in.bottom() - t.height()),
                                  QPoint(in.right() - t.width(), in.top()),
                                  QPoint(in.left(), in.top()) };
        for (const QPoint &c : coins) if (libre(QRect(c, t))) return c;
    }
    // Rien de libre : en bas à gauche de la fenêtre, au-dessus des softkeys
    return QPoint(24, height() - t.height() - 150);
}

// Suit l'abordage : DRO « reste » de chaque axe, coche quand il est atteint, puis il disparaît
void MainWindow::majCadreAborder()
{
    if (!m_cadreAborder) return;
    // Retour de CNC12 (après le 2e Départ) : le cadre reste jusqu'à l'arrivée au
    // point (+2 s), 3 min au plus, ou jusqu'à un Stop
    if (m_repriseCncRetourT) {
        const qint64 t = QDateTime::currentMSecsSinceEpoch();
        if (t - m_repriseCncRetourT > 180000 || (m_repriseCncArriveT && t - m_repriseCncArriveT > 2000))
            m_repriseCncRetourT = 0;
    }
    const bool retour = m_repriseCncRetourT != 0;
    if (m_repriseEtat != 2 && !m_aborderFini && !m_repriseCnc && !retour) { m_cadreAborder->hide(); return; }
    double mach[3], piece[3], reste[3];
    m_executionPage->positionsArret(mach, piece, reste);
    if (m_aborderTitre)
        m_aborderTitre->setText((m_repriseCnc || retour) ? TRF("REPRENDRE LE CYCLE (CNC12)")
                                             : TRF("ABORDER LA POSITION"));
    if (m_repriseCnc || retour) {
        // 29/12/2026 : reprise de CNC12 : il revient au début de la ligne notée
        // (fin de la ligne d'avant), X et Y ensemble, puis il repart
        for (QLabel *l : m_aborderLignes) if (l) l->hide();
        QLabel *l0 = m_aborderLignes[0];
        l0->setText(QString("<span style='color:#B0BEC5;font-size:13pt'>%1</span>").arg(TRF("Retour au début de la ligne %1%2"))
                        .arg(m_repriseCncLigne > 0 ? QString::number(m_repriseCncLigne) : QString("?"))
                        .arg(m_repriseCncApprox ? TRF(" (position approximative)") : QString()));
        l0->show();
        if (m_repriseCncCibleOk) {
            bool tous = true;
            for (int a = 0; a < 3; ++a) {
                QLabel *l = m_aborderLignes[a + 1];
                const double d = m_repriseCncCible[a] - piece[a];
                const bool ok = std::fabs(d) < (a == 2 ? 0.02 : 0.01);
                tous = tous && ok;
                l->setText(ok ? QString::fromUtf8("<span style='color:#66BB6A'>✓ %1&nbsp;&nbsp;%2</span>")
                                    .arg(QChar("XYZ"[a])).arg(m_repriseCncCible[a], 0, 'f', 3)
                              : QString("<span style='color:#FFFFFF'>%1&nbsp;&nbsp;%2&nbsp;&nbsp;&nbsp;<span style='font-size:11pt'>%4</span>&nbsp;%3</span>")
                                    .arg(QChar("XYZ"[a])).arg(m_repriseCncCible[a], 0, 'f', 3).arg(d, 0, 'f', 3).arg(TRF("reste")));
                l->show();
            }
            if (retour && tous && !m_repriseCncArriveT) m_repriseCncArriveT = QDateTime::currentMSecsSinceEpoch();
        } else if (retour && QDateTime::currentMSecsSinceEpoch() - m_repriseCncRetourT > 8000) {
            m_repriseCncRetourT = 0;                       // point inconnu : pas de suivi
        }
        if (m_aborderBroche) m_aborderBroche->setText(QString());
        if (retour) m_aborderEtat->setText(m_repriseCncArriveT
            ? TRF("Point atteint : l'usinage reprend")
            : TRF("CNC12 revient au début de la ligne : X et Y ensemble, puis Z. Main sur l'arrêt avance"));
        else m_aborderEtat->setText(m_repriseCncAppuis == 0
            ? TRF("Dégage à la main (jog, manivelle), puis REPRENDRE LE CYCLE ou Départ : CNC12 cherche la ligne")
            : TRF("REPRENDRE LE CYCLE ou Départ : CNC12 revient (X et Y ensemble), remet la broche et repart"));
        m_cadreAborder->adjustSize();
        const int w = qMax(360, m_cadreAborder->sizeHint().width());
        m_cadreAborder->setFixedWidth(w);
        m_cadreAborder->adjustSize();
        m_cadreAborder->move(placeCadreLibre(m_cadreAborder->size()));
        if (m_currentPage != 2) { m_cadreAborder->hide(); return; }
        if (!m_cadreAborder->isVisible()) m_cadreAborder->show();
        m_cadreAborder->raise();
        return;
    }
    const bool enCours = bridge && bridge->isLoaded() && bridge->programmeEnCours();
    for (QLabel *l : m_aborderLignes) if (l) l->hide();
    if (m_repriseEtat == 2) {
        // Axes dans l'ordre prévu ; ✓ quand l'axe est en place ; axe choisi en orange
        const QVector<int> o = ordreAbordage();
        int prochain = -1;
        for (int a : o) if (!axeAborde(a, piece)) { prochain = a; break; }
        for (int i = 0; i < o.size() && i < 4; ++i) {
            const int a = o[i];
            QLabel *l = m_aborderLignes[i];
            const QString nom = QString("%1. %2").arg(i + 1).arg(QChar("XYZ"[a]));
            if (axeAborde(a, piece)) {
                l->setText(QString::fromUtf8("<span style='color:#66BB6A'>✓ %1</span>").arg(nom));
            } else {
                const QString coul = a == m_axeChoisi ? "#FFA726" : (m_axeChoisi < 0 && a == prochain) ? "#FFFFFF" : "#8A8A8A";
                l->setText(QString("<span style='color:%1'>%2&nbsp;&nbsp;%3&nbsp;&nbsp;&nbsp;<span style='font-size:11pt'>reste</span>&nbsp;%4</span>")
                               .arg(coul, nom, QString::number(m_aborderCible[a], 'f', 3),
                                    QString::number(m_aborderCible[a] - piece[a], 'f', 3)));
            }
            l->show();
        }
        bool tout = true;
        for (int a : o) if (!axeAborde(a, piece)) tout = false;
        if (commandeEnCours())
            m_aborderEtat->setText(QString::fromUtf8("Abordage en cours… (Stop puis Départ cycle : il repart)"));
        else if (tout)
            m_aborderEtat->setText(QString::fromUtf8("Position abordée — Départ cycle pour reprendre l'usinage"));
        else if (m_axeChoisi >= 0)
            m_aborderEtat->setText(QString::fromUtf8("Départ cycle : aborder %1").arg(QChar("XYZ"[m_axeChoisi])));
        else
            m_aborderEtat->setText(QString::fromUtf8("Départ cycle : axe suivant dans l'ordre (ou softkey X / Y / Z)"));
        // Fin d'un déplacement (CNC12 met ~1 s à démarrer une commande : on attend
        // de l'avoir vue partir, 3 s au plus).
        //  - axe en place, mode auto : l'axe suivant part tout seul (un Départ cycle
        //    finit tout l'abordage) ; tous en place : programme de reprise prêt ;
        //  - axe pas en place (Stop pendant le déplacement) : on s'arrête là ; un
        //    nouveau Départ cycle reprend et termine l'abordage.
        if (commandeEnCours()) m_axeParti = true;
        const bool finCmd = m_axeEnCours >= 0 && !commandeEnCours()
                            && (m_axeParti || QDateTime::currentMSecsSinceEpoch() - m_axeEnvoiT > 3000);
        if (finCmd) {
            const int a = m_axeEnCours;
            m_axeEnCours = -1;
            m_axeParti = false;
            const bool atteint = axeAborde(a, piece) || (a == 2 && piece[2] > m_aborderCible[2]);
            if (m_axeChoisi >= 0 && axeAborde(m_axeChoisi, piece)) { m_axeChoisi = -1; majReprise(); }
            if (tout) QTimer::singleShot(0, this, [this]{ finaliserAbordage(); });
            else if (atteint && m_abordAuto) QTimer::singleShot(200, this, [this]{ aborderAxe(); });
            else if (!atteint) m_abordAuto = false;                 // Stop : on attend un nouveau Départ cycle
        }
    } else {
        // Programme de reprise chargé : le cadre reste jusqu'à ce que l'usinage reparte
        if (enCours) m_aborderParti = true;
        if (m_aborderParti && !enCours) {
            const qint64 t = QDateTime::currentMSecsSinceEpoch();
            if (m_aborderArretDepuis == 0) m_aborderArretDepuis = t;
            else if (t - m_aborderArretDepuis > 2000) m_aborderFini = false;    // fini ou annulé
        }
        if (enCours) m_aborderArretDepuis = 0;
        const double d = std::hypot(piece[0] - m_aborderCible[0], piece[1] - m_aborderCible[1]);
        if (m_aborderParti && enCours && d > 0.1) m_aborderFini = false;        // l'outil a quitté le point
        m_aborderEtat->setText(m_aborderParti ? QString::fromUtf8("Reprise de l'usinage…")
                                              : QString::fromUtf8("Position abordée — Départ cycle pour reprendre l'usinage"));
        if (!m_aborderFini) { m_cadreAborder->hide(); return; }
    }
    if (m_aborderBroche) {
        const int reel = qRound(state.getSpindleSpeed());
        if (m_aborderSens == 3 || m_aborderSens == 4)
            m_aborderBroche->setText(QString::fromUtf8("<span style='color:#4FC3F7'>Broche&nbsp;&nbsp;M%1 %2&nbsp;&nbsp;S %3</span>"
                                                       "&nbsp;&nbsp;<span style='font-size:11pt;color:#B0BEC5'>réelle</span>"
                                                       "&nbsp;<span style='color:%4'>%5</span>")
                                         .arg(m_aborderSens).arg(m_aborderSens == 3 ? QString::fromUtf8("↻") : QString::fromUtf8("↺"))
                                         .arg(qRound(m_aborderS))
                                         .arg(reel >= 0.95 * m_aborderS ? "#66BB6A" : "#FFD54F").arg(reel));
        else
            m_aborderBroche->setText(QString::fromUtf8("<span style='color:#B0BEC5'>Broche arrêtée à cet endroit</span>"));
    }
    m_cadreAborder->adjustSize();
    const int w = qMax(360, m_cadreAborder->sizeHint().width());
    m_cadreAborder->setFixedWidth(w);
    m_cadreAborder->adjustSize();
    // L'utilisateur arrange sa page (Configuration > Disposition) : on cherche un
    // coin libre, jamais sur un VCP ni sur un bouton machine (jog, broche, avance…)
    m_cadreAborder->move(placeCadreLibre(m_cadreAborder->size()));
    if (m_currentPage != 2) { m_cadreAborder->hide(); return; }
    if (!m_cadreAborder->isVisible()) m_cadreAborder->show();
    m_cadreAborder->raise();
}

// ─────────────────────────────────────────────────────────────
//  Suivi de la reprise dans le journal (27/12/2026) : position réellement
//  atteinte à la fin de l'abordage, puis passage de l'outil au point d'arrêt
//  (distance mini) et trajectoire autour de lui : on voit si l'usinage
//  (hélice, contour) reprend bien sur le même chemin.
// ─────────────────────────────────────────────────────────────
void MainWindow::suivreReprise()
{
    if (!m_suiviReprise) {
        m_suiviReprise = new QTimer(this);
        m_suiviReprise->setInterval(100);
        connect(m_suiviReprise, &QTimer::timeout, this, [this] {
            static bool parti = false, abordeNote = false, passe = false;
            static double dMini = 1e9, dMiniAvant = 1e9;
            static int ligneMini = 0, ticks = 0;
            static qint64 dernierPt = 0;
            if (m_suiviReprise->property("neuf").toBool()) {
                m_suiviReprise->setProperty("neuf", false);
                parti = abordeNote = passe = false; dMini = dMiniAvant = 1e9; ligneMini = 0; ticks = 0; dernierPt = 0;
            }
            if (++ticks > 36000) { m_suiviReprise->stop(); return; }            // 1 h maxi
            const bool enCours = bridge && bridge->isLoaded() && bridge->programmeEnCours();
            if (enCours) parti = true;
            double mach[3], piece[3], reste[3];
            m_executionPage->positionsArret(mach, piece, reste);
            if (parti && !enCours) {
                CrashHandler::journal(QString("Reprise suivi : fin du programme, distance mini au point d'arret %1 mm (ligne CNC12 %2)%3")
                                          .arg(dMini, 0, 'f', 3).arg(ligneMini).arg(passe ? "" : " -- point d'arret JAMAIS repasse"));
                m_suiviReprise->stop();
                return;
            }
            if (!parti) return;
            // fin de l'abordage : outil arrivé sur la position à aborder
            const double dCible = std::sqrt(std::pow(piece[0] - m_aborderCible[0], 2) + std::pow(piece[1] - m_aborderCible[1], 2)
                                            + (m_aborderSansZ ? 0.0 : std::pow(piece[2] - m_aborderCible[2], 2)));
            if (!abordeNote && dCible < 0.02) {
                abordeNote = true;
                CrashHandler::journal(QString("Reprise suivi : position abordee atteinte piece X%1 Y%2 Z%3 (ecart %4 mm), machine X%5 Y%6 Z%7")
                                          .arg(piece[0], 0, 'f', 3).arg(piece[1], 0, 'f', 3).arg(piece[2], 0, 'f', 3).arg(dCible, 0, 'f', 3)
                                          .arg(mach[0], 0, 'f', 3).arg(mach[1], 0, 'f', 3).arg(mach[2], 0, 'f', 3));
            }
            if (!abordeNote) return;
            const double d = std::sqrt(std::pow(piece[0] - m_repriseArret[0], 2) + std::pow(piece[1] - m_repriseArret[1], 2)
                                       + std::pow(piece[2] - m_repriseArret[2], 2));
            if (d < dMini) { dMini = d; ligneMini = m_executionPage->ligneCourante(); }
            // trajectoire près du point d'arrêt (5 mm), un point toutes les 200 ms
            const qint64 t = QDateTime::currentMSecsSinceEpoch();
            if (d < 5.0 && t - dernierPt > 200) {
                dernierPt = t;
                CrashHandler::journal(QString("Reprise suivi : outil X%1 Y%2 Z%3 a %4 mm du point d'arret (ligne CNC12 %5)")
                                          .arg(piece[0], 0, 'f', 3).arg(piece[1], 0, 'f', 3).arg(piece[2], 0, 'f', 3)
                                          .arg(d, 0, 'f', 3).arg(m_executionPage->ligneCourante()));
            }
            // passage : l'outil s'est approché puis repart
            if (!passe && dMini < 5.0 && d > dMini + 1.0) {
                passe = true;
                CrashHandler::journal(QString("Reprise suivi : point d'arret repasse, ecart mini %1 mm (ligne CNC12 %2) -> %3")
                                          .arg(dMini, 0, 'f', 3).arg(ligneMini)
                                          .arg(dMini < 0.05 ? "meme chemin" : "ATTENTION : chemin different"));
            }
            (void)dMiniAvant;
        });
    }
    m_suiviReprise->setProperty("neuf", true);
    m_suiviReprise->start();
}

bool MainWindow::commandeEnCours()
{
    return bridge && bridge->isLoaded() && bridge->programmeEnCours()
        && QFileInfo(m_jobNiveau0).fileName().startsWith("command_file", Qt::CaseInsensitive);
}

void MainWindow::switchPage(int index)
{
    // 25/12/2026 : comme sur la TNC, pas de Mode manuel ni de MDI tant qu'un
    // programme est en cours ou en pause (Feed Hold) : on l'arrête d'abord
    // Commande en cours (MDI, origines, POM…) : on reste sur sa page (Manuel ou
    // MDI) jusqu'à la fin, comme pour un programme
    // (même en passant par Programme, Simulation ou Fichiers)
    if ((index == 0 || index == 2 || index == 3) && index != m_pageJob && commandeEnCours()) {
        const QString ici = m_pageJob == 0 ? QString::fromUtf8("Mode manuel") : QStringLiteral("MDI");
        CrashHandler::journal("Changement de page refuse : commande en cours");
        alerte(QString::fromUtf8("EazyNC : commande en cours en %1 — attends la fin ou arrête-la avant de changer de page").arg(ici));
        return;
    }
    if ((index == 0 || index == 3) && index != m_currentPage
        && bridge && bridge->isLoaded() && bridge->programmeEnCours() && !commandeEnCours()) {
        const QString nom = index == 0 ? QString::fromUtf8("Mode manuel") : QStringLiteral("MDI");
        CrashHandler::journal(QString("Page %1 refusee : programme en cours").arg(index == 0 ? "Manuel" : "MDI"));
        alerte(QString::fromUtf8("EazyNC : programme en cours (ou en pause) — attends la fin ou stoppe le programme en cours avant d'aller en %1").arg(nom));
        if (m_currentPage == 0 || m_currentPage == 3) index = 2;      // déjà sur Manuel / MDI : on va sur Exécution
        else return;
    }
    if (index != 0 && m_mpgTourne && m_mpgTourne->actif())
        m_mpgTourne->rendre(TRF("Manivelle : la main revient à CNC12 (axes machine)"));
    // stackedPages : 0=Manuel 1=Programme 2=Exécution 3=MDI 4=Simulation
    // softkeyStack : 0=Manuel 1=skProg 2=skProgEdit 3=skProgSel 4=Exec 5=MDI 6=Sim

    // Sérialise le bloc courant en mémoire en quittant la page Programme
    if (m_currentPage == 1 && index != 1 && m_programmePage)
        m_programmePage->saveCurrentBlock();  // mémoire seulement, pas de disque

    // En quittant le Programme vers Exécution / Simulation : G-code à jour ?
    if (m_currentPage == 1 && (index == 2 || index == 4) && m_programmePage
        && !m_programmePage->gcodeAJour()) {
        QMessageBox mb(QMessageBox::Question, QString::fromUtf8("G-code"),
                       QString::fromUtf8("Le G-code n'est pas à jour.\nLe générer maintenant ?"),
                       QMessageBox::NoButton, this);
        QPushButton *oui = mb.addButton("Oui", QMessageBox::YesRole);
        mb.addButton("Non", QMessageBox::NoRole);
        mb.setDefaultButton(oui);
        mb.exec();
        if (mb.clickedButton() == oui && !m_programmePage->genererGCode())
            return;                         // calcul annulé : on reste sur le Programme
    }

    m_currentPage = index;
    if (index == 0) placerPupitre(false);          // le pupitre suit la page
    else if (index == 3) placerPupitre(true);
    ui->stackedPages->setCurrentIndex(index);

    if (index == 0) {
        ui->softkeyStack->setCurrentIndex(m_palpageVisible && m_skIdxPalpage >= 0 ? m_skIdxPalpage : 0);
        if (!m_vueManuelAJour) QTimer::singleShot(0, this, [this]{ chargerVueManuel(); });
    } else if (index == 1) {
        if (m_programmePage) m_programmePage->actualiserUnites();   // unité changée dans la Configuration
        // Programme → sous-page courante (0=insertion 1=edit 2=sélection)
        ui->softkeyStack->setCurrentIndex(1 + m_progSkPage);
        // softkeys d'un champ restées d'avant : on remet d'accord avec l'écran
        if (m_programmePage && m_programmePage->unitEditor())
            QTimer::singleShot(0, this, [this]{ m_programmePage->unitEditor()->actualiserSoftkeys(); });
    } else if (index == 2) {
        // Exécution → skPage_execution (index 4), ou la barre de reprise
        // (Stop interne / Dégagement / Aborder) si un choix est en attente
        ui->softkeyStack->setCurrentIndex(m_skRepriseVoulue && m_skIdxReprise >= 0 ? m_skIdxReprise : 4);
    } else if (index == m_idxConfig) {
        ui->softkeyStack->setCurrentIndex(m_skIdxConfig);
        if (m_configPage) m_configPage->majInfos();
    } else {
        // MDI(3)→ softkeys du programme MDI  Sim(4)→6  Fichiers(5)→7
        if (index == 3 && m_skIdxMdi >= 0) ui->softkeyStack->setCurrentIndex(m_skIdxMdi);
        else ui->softkeyStack->setCurrentIndex(index + 2);
        // Pour la page fichiers, les softkeys sont dans FileBrowserPage elle-meme
    }

    // Quand on quitte la page Programme, revenir à la sous-page insertion
    // pour qu'au retour on ne soit pas bloqué sur la page édition
    if (m_currentPage != 1)
        m_progSkPage = 0;

    updateTabStyles(index);

    const QStringList modes = {"MODE MANUEL","PROGRAMME","EXECUTION","MDI","SIMULATION","FICHIERS"};
    // lblMode supprime du UI


}

void MainWindow::updateTabStyles(int active)
{
    // Thème : onglet actif vert, les autres bleu-gris
    const Theme::Pal &t = Theme::pal();
    const QString styleOn = QString(
        "QToolButton{background-color:%1;color:%2;border:1px solid %1;border-radius:6px;"
        "font-size:10pt;font-weight:bold;padding:8px 20px;margin:3px 2px 2px 2px;}").arg(t.actif, t.actifTexte);
    const QString styleOff = QString(
        "QToolButton{background-color:%1;color:%2;border:1px solid %1;border-radius:6px;"
        "font-size:10pt;font-weight:bold;padding:8px 20px;margin:3px 2px 2px 2px;}"
        "QToolButton:hover{background-color:%3;}").arg(t.onglet, t.ongletTexte, t.ongletSurvol);
    QList<QToolButton*> tabs = {
        ui->tabModeManuel, ui->tabProgrammation, ui->tabExecution,
        ui->tabMDI, ui->tabSimulation, ui->tabFichiers
    };
    for (int i = 0; i < tabs.size(); ++i) {
        tabs[i]->setStyleSheet(i == active ? styleOn : styleOff);
        tabs[i]->setIcon(iconeOnglet(i, QColor(i == active ? t.actifTexte : t.ongletTexte)));
    }
    if (m_btnConfig) {
        const bool on = (active == m_idxConfig && m_idxConfig >= 0);
        m_btnConfig->setStyleSheet(QString(
            "QToolButton{background:%1;color:%2;border:1px solid %3;border-radius:6px;font-size:9pt;font-weight:bold;"
            "padding:6px 12px;margin:3px 2px 2px 2px;}QToolButton:hover{background:%4;}")
            .arg(on ? t.actif : t.onglet, on ? t.actifTexte : t.ongletTexte, on ? t.actif : t.onglet, on ? t.actif : t.ongletSurvol));
    }
}

void MainWindow::ouvrirConfiguration(int rubrique)
{
    if (!m_configPage || m_idxConfig < 0) return;
    if (m_currentPage != m_idxConfig) m_previousPage = m_currentPage;
    switchPage(m_idxConfig);
    if (rubrique >= 0) m_configPage->ouvrir(ConfigPage::Rubrique(rubrique));
    // Aperçu 3D : même programme que la vue Manuel / Exécution, outil réel
    if (Sim3DWidget *a = m_configPage->apercu()) QTimer::singleShot(300, a, [a]{ a->fitAll(); });
}

// ── Thème clair / sombre : barre du haut, softkeys, page Manuel ──
void MainWindow::appliquerTheme()
{
    const Theme::Pal &t = Theme::pal();
    updateTabStyles(m_currentPage);
    if (m_configPage) m_configPage->appliquerTheme();
    if (m_btnTheme) {
        m_btnTheme->setText(Theme::sombre() ? QString::fromUtf8("☀ Mode clair") : QString::fromUtf8("☾ Mode sombre"));
        m_btnTheme->setStyleSheet(QString(
            "QToolButton{background:%1;color:%2;border:1px solid %3;border-radius:6px;font-size:9pt;font-weight:bold;"
            "padding:6px 12px;margin:3px 2px 2px 8px;}QToolButton:hover{background:%4;}")
            .arg(Theme::sombre() ? "#E4E8EC" : "#2E3943", Theme::sombre() ? "#2C3742" : "#E6EBE6",
                 Theme::sombre() ? "#B7C2CC" : "#1B2127", Theme::sombre() ? "#FFFFFF" : "#3A4651"));
    }
    // Barre des onglets (et infos en haut à droite)
    if (QWidget *barre = ui->tabModeManuel->parentWidget()) {
        if (barre->objectName().isEmpty()) barre->setObjectName("barreOnglets");
        barre->setStyleSheet(QString("QWidget#%1{background:%2;}QWidget#%1 QLabel{color:%3;}").arg(barre->objectName(), t.fond, t.texte));
    }
    if (QWidget *cw = centralWidget()) {
        if (cw->objectName().isEmpty()) cw->setObjectName("zoneCentrale");
        cw->setStyleSheet(QString("QWidget#%1{background:%2;}").arg(cw->objectName(), t.fond));
    }
    // Softkeys (toutes les pages) : bleu-gris ; « Générer G-code » garde son orange
    ui->softkeyStack->setStyleSheet(QString(
        "QPushButton[softkey=\"true\"],QToolButton[softkey=\"true\"]{background:%1;color:%2;border:1px solid %3;border-radius:6px;}"
        "QPushButton[softkey=\"true\"]:hover,QToolButton[softkey=\"true\"]:hover{background:%4;}"
        "QPushButton[softkey=\"true\"]:checked{background:%5;color:%6;border-color:%5;}")
        .arg(t.btn, t.btnTexte, t.btnBord, t.btnSurvol, t.actif, t.actifTexte));
    // Page Manuel : fond + champs sans style propre, puis conversion de tous les styles
    ui->pageManuel->setObjectName("pageManuel");
    Theme::poser(ui->pageManuel,
        "QWidget#pageManuel{background:#E8E8E8;}"
        "QLineEdit{background:#FFFFFF;color:#000000;border:1px solid #B0B0B0;}"
        "QTextEdit{background:#FFFFFF;color:#000000;}"
        "QLabel{color:#000000;}");
    Theme::appliquer(ui->pageManuel);
    // Page MDI : même thème (le pupitre est partagé avec le Mode manuel)
    ui->pageMdi->setObjectName("pageMdi");
    Theme::poser(ui->pageMdi,
        "QWidget#pageMdi{background:#E8E8E8;}"
        "QLineEdit{background:#FFFFFF;color:#000000;border:1px solid #B0B0B0;}"
        "QTextEdit{background:#FFFFFF;color:#000000;}"
        "QLabel{color:#000000;}");
    Theme::appliquer(ui->pageMdi);
    majCouleursPupitre(true);
    majBoutonsAxes();
}

// ─────────────────────────────────────────────────────────────
//  BOUTONS BI-ÉTAT
// ─────────────────────────────────────────────────────────────
// Page Mode manuel : couleurs posées par majCouleursPupitre()
void MainWindow::refreshIncCont()
{
    ui->btnJogIncCont->setText(modeInc ? "INC" : "CONT");
    majCouleursPupitre(true);
}
void MainWindow::refreshLentRapide()
{
    ui->btnJogRapid->setText(modeRapid ? "RAPIDE" : "LENT");
    majCouleursPupitre(true);
}
void MainWindow::refreshManAuto()
{
    ui->btnSpindleAutoMan->setText(modeMan ? "MAN" : "AUTO");
    majCouleursPupitre(true);
}
void MainWindow::refreshJogSteps()
{
    majCouleursPupitre(true);
}

// ─────────────────────────────────────────────────────────────
//  DRO — rafraichissement 100ms
// ─────────────────────────────────────────────────────────────
void MainWindow::refreshWorkDro()
{
    double x = bridge->getWorkDro(0);
    double y = bridge->getWorkDro(1);
    double z = bridge->getWorkDro(2);
    // Manuel
    ui->lblWorkX->setText(QString::asprintf("%+.4f", x));
    ui->lblWorkY->setText(QString::asprintf("%+.4f", y));
    ui->lblWorkZ->setText(QString::asprintf("%+.4f", z));
    // MDI — meme valeurs
    ui->lblMdiWorkX->setText(QString::asprintf("%+.4f", x));
    ui->lblMdiWorkYDro->setText(QString::asprintf("%+.4f", y));
    ui->lblMdiWorkZDro->setText(QString::asprintf("%+.4f", z));
}
void MainWindow::refreshMachineDro()
{
    ui->lblMachineX->setText(QString::asprintf("%+.4f", bridge->getMachineDro(0)));
    ui->lblMachineY->setText(QString::asprintf("%+.4f", bridge->getMachineDro(1)));
    ui->lblMachineZ->setText(QString::asprintf("%+.4f", bridge->getMachineDro(2)));
}
void MainWindow::refreshDTG()
{
    for (int a = 0; a < 3; ++a) m_dtg[a] = bridge->getDroDTG(a);
    ui->lblDTGX->setText(QString::asprintf("%+.4f", m_dtg[0]));
    ui->lblDTGY->setText(QString::asprintf("%+.4f", m_dtg[1]));
    ui->lblDTGZ->setText(QString::asprintf("%+.4f", m_dtg[2]));
}

// DRO rapides : pièce et machine (2 appels CNC12), ~40 fois par seconde.
// Les DRO défilent en continu et la fraise 3D suit la machine (MPG, jog,
// MDI, programme). Le reste (POM, courses, messages…) reste à 10/s.
void MainWindow::refreshDroRapide()
{
    if (!bridge || !bridge->isLoaded()) return;
    // Mesures (journal toutes les 2 s) : durée des lectures, cadence réelle,
    // DRO poussés par CNC12 (pour choisir la source la plus rapide)
    static QElapsedTimer bilan; static int nTic = 0, nChg = 0, nPousse = 0; static qint64 sumNs = 0, maxNs = 0;
    static double avant[3] = {1e9, 1e9, 1e9}, pousseAvant[3] = {1e9, 1e9, 1e9};
    if (!bilan.isValid()) bilan.start();
    QElapsedTimer chrono; chrono.start();
    double w[3], m[3];
    for (int a = 0; a < 3; ++a) { w[a] = bridge->getWorkDro(a); m[a] = bridge->getMachineDro(a); }
    const qint64 ns = chrono.nsecsElapsed(); sumNs += ns; maxNs = qMax(maxNs, ns); ++nTic;
    if (w[0] != avant[0] || w[1] != avant[1] || w[2] != avant[2]) { ++nChg; for (int a = 0; a < 3; ++a) avant[a] = w[a]; }
    (void)pousseAvant;
    if (bilan.elapsed() > 2000) {
        const double s = bilan.elapsed() / 1000.0;
        if (m_dureeAffMax > 100 || maxNs > 50e6)           // journal seulement si ça bloque
        qDebug().noquote() << QString("[DRO] %1 lectures/s (moy %2 ms, max %3 ms) | pos changee %4/s | DRO pousse change %5/s | affichage %6 ms (max %7)")
            .arg(nTic / s, 0, 'f', 1).arg(nTic ? sumNs / nTic / 1e6 : 0.0, 0, 'f', 1).arg(maxNs / 1e6, 0, 'f', 1)
            .arg(nChg / s, 0, 'f', 1).arg(nPousse / s, 0, 'f', 1)
            .arg(m_dureeAffMoy, 0, 'f', 1).arg(m_dureeAffMax, 0, 'f', 1);
        nTic = nChg = nPousse = 0; sumNs = maxNs = 0; m_dureeAffMax = 0; bilan.restart();
    }
    ui->lblWorkX->setText(QString::asprintf("%+.4f", w[0]));
    ui->lblWorkY->setText(QString::asprintf("%+.4f", w[1]));
    ui->lblWorkZ->setText(QString::asprintf("%+.4f", w[2]));
    ui->lblMdiWorkX->setText(QString::asprintf("%+.4f", w[0]));
    ui->lblMdiWorkYDro->setText(QString::asprintf("%+.4f", w[1]));
    ui->lblMdiWorkZDro->setText(QString::asprintf("%+.4f", w[2]));
    ui->lblMachineX->setText(QString::asprintf("%+.4f", m[0]));
    ui->lblMachineY->setText(QString::asprintf("%+.4f", m[1]));
    ui->lblMachineZ->setText(QString::asprintf("%+.4f", m[2]));
    if (m_executionPage && m_currentPage == 2) {
        m_executionPage->updateDro(w[0], w[1], w[2], m[0], m[1], m[2], m_dtg[0], m_dtg[1], m_dtg[2]);
    }
    // 28/12/2026 : dégagement : ordre dans lequel les axes quittent le point d'arrêt
    if (m_repriseEtat == 2)
        for (int k = 0; k < 3; ++k)
            if (!m_ordreDepart.contains(k) && std::fabs(m[k] - m_arretMachine[k]) > 0.05) {
                m_ordreDepart << k;
                CrashHandler::journal(QString("Reprise : l'axe %1 quitte le point d'arret").arg(QChar("XYZ"[k])));
            }
    if (m_repriseEtat == 2 || m_aborderFini || m_repriseCnc || m_repriseCncRetourT) majCadreAborder();     // cadre Aborder, en direct
    // 29/12/2026 : TOOL CHECK appuyé ailleurs (VCP de CNC12, Ctrl+T, manivelle) :
    // le programme s'arrête (NO_JOB_RUNNING) et Z monte seul à son origine, X et
    // Y sans bouger -> même suivi que la softkey DÉGAGEMENT MANUEL
    {
        static qint64 basT = 0;
        static double basXY[2] = {0, 0};
        const qint64 t = QDateTime::currentMSecsSinceEpoch();
        const double u = Unites::cncPouces() ? 1.0 / 25.4 : 1.0;      // seuils en mm, machine en pouces
        if (bridge->programmeEnCours() && !commandeEnCours() && m[2] < -5.0 * u) {
            basT = t; basXY[0] = m[0]; basXY[1] = m[1];
        }
        if (m_abandonT && t - m_abandonT > 6000) m_abandonT = 0;
        if (m_abandonT && !m_repriseCnc && m_repriseEtat == 0 && basT && t - basT < 10000
            && !bridge->programmeEnCours() && m[2] > -2.0 * u
            && std::hypot(m[0] - basXY[0], m[1] - basXY[1]) < 0.05 * u && !state.getJogState()) {
            m_abandonT = 0;
            degagementCnc12(false);
        }
    }
    // Barre de reprise affichée : on la retire dès que la pause est finie
    // (programme reparti ou arrêté par CNC12), sans attendre un autre événement
    if (m_skRepriseVoulue && m_repriseEtat != 2 && !(m_stopPause && bridge && bridge->programmeEnCours())) majReprise();
    if (m_simManuel && m_currentPage == 0) {
        m_simManuel->setLiveToolPos(QVector3D(float(w[0]), float(w[1]), float(w[2])));
        if ((nTic % 40) == 1 && state.isLoaded()) m_simManuel->setLiveToolNumber(state.getToolNumber());
    }
    if (m_configPage && m_currentPage == m_idxConfig) {
        Sim3DWidget *a = m_configPage->apercu();
        a->setLiveToolPos(QVector3D(float(w[0]), float(w[1]), float(w[2])));
        if ((nTic % 40) == 1 && state.isLoaded()) a->setLiveToolNumber(state.getToolNumber());
    }
}

// Vue 3D de la page Manuel : même programme que la page Exécution
void MainWindow::chargerVueManuel()
{
    if (m_vueManuelAJour || !m_simManuel || !m_executionPage) return;
    const QVector<GCodeLine> &lignes = m_executionPage->lignes();
    if (lignes.isEmpty()) return;
    m_vueManuelAJour = true;
    const StockData brut = SimulationPage::stockDepuisGcode(lignes);
    if (brut.valid) {
        m_simManuel->setStock(brut);
        m_simManuel->onRebuildHeightmap();
    }
    m_simManuel->fitAll();
    m_simManuel->buildMovesOnlyAsync(lignes, SimulationPage::rayonOutil(lignes));
}

// Boutons X / Y / Z des gros DRO : bleu foncé, orange pendant l'origine
void MainWindow::majBoutonsAxes()
{
    QPushButton *b[3] = { ui->btnWorkX, ui->btnWorkY, ui->btnWorkZ };
    for (int a = 0; a < 3; ++a) {
        const bool orange = (a == m_axeOrigine);
        Theme::poser(b[a], QString(
            "QPushButton{background:%1;color:%2;font-size:30pt;font-weight:bold;border:none;"
            "border-right:2px solid #3E6E9E;border-top-left-radius:5px;border-bottom-left-radius:5px;}"
            "QPushButton:hover{background:%3;}QPushButton:pressed{background:%4;}")
            .arg(orange ? "#FF9A2E" : "#2F5C8A", orange ? "#2A1500" : "#FFFFFF",
                 orange ? "#FFB45C" : "#3A6C9E", orange ? "#E07000" : "#24496E"));
    }
}

// ─────────────────────────────────────────────────────────────
//  STATE
// ─────────────────────────────────────────────────────────────
void MainWindow::refreshTool()
{
    // 30/12/2026 (Jb) : le nom de l'outil en broche partout, comme sur la page
    // Exécution : « T25 · fraise hss d12 3dts » (avant : « T25 H25 »)
    const QString desc = state.getToolDescription().trimmed();
    QString t = QString("T%1").arg(state.getToolNumber());
    if (!desc.isEmpty()) t += QString::fromUtf8(" · ") + desc;
    ui->lblTool->setText(t);
    ui->lblTopTool->setText(QString("T%1").arg(state.getToolNumber()));
    ui->lblMdiTool2->setText(t);
}
void MainWindow::refreshFeedrate()
{
    int f = qRound(state.getFeedrate());
    QString fs = Unites::texteCnc(QString("%1 mm/min").arg(f));     // unité de CNC12
    ui->lblFeedrate->setText(fs);
    ui->lblTopFeed->setText(Unites::texteCnc(QString("F: %1 mm/m").arg(f)));
    ui->lblMdiFeedrate2->setText(fs);
    majGrosBrocheAvance();
}
void MainWindow::refreshFeedOverride()
{
    int v = state.getFeedOverride();
    ui->dialFeedOverride->blockSignals(true);
    ui->dialFeedOverride->setValue(v);
    ui->dialFeedOverride->blockSignals(false);
    QString c = (v<=50)?"#d06010":(v<=100)?"#3a8f34":"#c02020";
    QString lbl = QString("%1%").arg(v);
    ui->lblDialFeed->setText(lbl);
    Theme::poser(ui->lblDialFeed, QString("QLabel{color:%1;font-size:16pt;font-weight:900;background:transparent;}").arg(c));
    ui->lblMdiDialFeed->setText(lbl);
    if (ui->gaugeFeedOverride) ui->gaugeFeedOverride->setValue(qBound(0, v, 200));
    ui->lblFeedOverride->setText(QString("F: %1%").arg(v));
    if (ui->gaugeMdiFeedOverride) ui->gaugeMdiFeedOverride->setValue(v);
    majGrosBrocheAvance();
}
void MainWindow::refreshSpindle()
{
    int rpm = qRound(state.getSpindleSpeed());
    QString ss = QString("%1 tr/min").arg(rpm);
    ui->lblSpindle->setText(ss);
    ui->lblTopSpindle->setText(QString("S: %1 rpm").arg(rpm));
    ui->lblMdiSpindle2->setText(ss);
    // Override broche = variable système CNC12 #25016 (et pas l'override d'avance)
    int ovr = (bridge && bridge->isLoaded()) ? qRound(bridge->variableSysteme(25016, 100.0)) : 100;
    ui->dialSpindleOverride->blockSignals(true);
    ui->dialSpindleOverride->setValue(qBound(0, ovr, 200));
    ui->dialSpindleOverride->blockSignals(false);
    QString c = (ovr<=50)?"#d06010":(ovr<=100)?"#3a8f34":"#c02020";
    QString lo = QString("%1%").arg(ovr);
    ui->lblDialSpindle->setText(lo);
    Theme::poser(ui->lblDialSpindle, QString("QLabel{color:%1;font-size:16pt;font-weight:900;background:transparent;}").arg(c));
    ui->lblMdiDialSpindle->setText(lo);
    ui->lblSpindleOverride->setText(QString("S: %1%").arg(ovr));
    if (ui->gaugeSpindleSpeed) ui->gaugeSpindleSpeed->setValue(qBound(0, ovr, 200));
    majGrosBrocheAvance();
}

// Mode manuel : S et F en grand + pourcentage et barre (couleurs du pupitre :
// orange ≤ 50 %, vert jusqu'à 100 %, rouge au-dessus)
void MainWindow::majGrosBrocheAvance()
{
    if (!m_grosS || !m_grosF) return;   // (page MDI : facultative)
    const int rpm = qRound(state.getSpindleSpeed());
    const int f   = qRound(state.getFeedrate());
    const int ovS = (bridge && bridge->isLoaded()) ? qRound(bridge->variableSysteme(25016, 100.0)) : 100;
    const int ovF = (bridge && bridge->isLoaded()) ? state.getFeedOverride() : 100;
    for (QLabel *l : { m_grosS, m_grosS2 }) if (l) l->setText(QString("S %1 %2").arg(rpm).arg(trf("tr/min")));
    for (QLabel *l : { m_grosF, m_grosF2 }) if (l) l->setText(Unites::texteCnc(QString("F %1 mm/min").arg(f)));
    auto poserPct = [](QLabel *l, QProgressBar *b, int v) {
        const QString c = (v <= 50) ? "#d06010" : (v <= 100) ? "#3a8f34" : "#c02020";
        l->setText(QString("%1%").arg(v));
        Theme::poser(l, QString("QLabel{font-size:16pt;font-weight:900;color:%1;background:transparent;border:none;}").arg(c));
        b->setValue(qBound(0, v, 200));
        Theme::poser(b, QString("QProgressBar{background:#FFFFFF;border:1px solid #808080;border-radius:3px;}"
                                "QProgressBar::chunk{background:%1;border-radius:2px;}").arg(c));
    };
    poserPct(m_pctS, m_barS, ovS);
    poserPct(m_pctF, m_barF, ovF);
    if (m_pctS2) poserPct(m_pctS2, m_barS2, ovS);
    if (m_pctF2) poserPct(m_pctF2, m_barF2, ovF);
}
void MainWindow::refreshMessages()
{
    static QString last;
    // Au 1er passage : messages affichés par CNC12 avant que EazyNC soit connecté
    // (démarrage de CNC12 : « Software Exited, Cycle E-Stop/Reset… », etc.)
    static bool demarrageLu = false;
    if (!demarrageLu) {
        demarrageLu = true;
        QFile f(Cnc12::chemin("msg_log.txt"));
        if (f.open(QIODevice::ReadOnly)) {
            const QStringList lignes = QString::fromLocal8Bit(f.readAll()).split('\n');
            int dep = -1;
            for (int i = lignes.size() - 1; i >= 0; --i)
                if (lignes[i].contains(" 199 CNC Started")) { dep = i; break; }
            static const QRegularExpression reL(R"(^\(\d+\)\s+\S+\s+\d+:\d+:\d+\s+(\d+ .+|PLC Program change.+)$)");
            if (dep >= 0)
                for (int i = dep + 1; i < lignes.size(); ++i) {
                    const auto m = reL.match(lignes[i].trimmed());
                    if (!m.hasMatch()) continue;
                    const QString t = m.captured(1).trimmed();
                    if (t.startsWith("199 ") || t == last) continue;   // pas de doublon
                    if (t.startsWith("PLC Program change")) { avertirPlcModifie(); continue; }
                    if (t.startsWith("9039 ")) m_pomRequise = true;     // CNC12 a été éteint
                    if (t.contains("(n50001)")) m_pomRequise = false;   // POM refaites depuis (X en dernier)
                    m_rejeuMsgLog = true;
                    ajouterMessageCnc(t);
                    m_rejeuMsgLog = false;
                    last = t;
                }
        }
    }
    // Fin de msg_log.txt surveillée (toutes les 2 s) : l'avertissement « PLC
    // modifié » de CNC12 (fenêtre « F1 pour continuer ») n'arrive pas par l'API.
    {
        static QElapsedTimer t;
        static qint64 taille = -1;
        if (!t.isValid() || t.elapsed() > 2000) {
            t.start();
            QFile f(Cnc12::chemin("msg_log.txt"));
            const qint64 n = f.size();
            if (taille < 0 || n < taille) taille = n;          // 1er passage (lu au-dessus) ou fichier recréé
            else if (n > taille && f.open(QIODevice::ReadOnly)) {
                f.seek(taille);
                const QString neuf = QString::fromLocal8Bit(f.readAll());
                taille = n;
                if (neuf.contains("PLC Program change")) avertirPlcModifie();
            }
        }
    }
    // Lecture de la fenêtre messages de CNC12 : ~300 ms à chaque fois (elle
    // renvoie TOUT l'historique) -> bloquait l'affichage (DRO à 2 images/s).
    // Les messages arrivent par les événements CNC12 (messageCnc) : on ne
    // relit la fenêtre qu'en secours, toutes les 15 s, tant qu'aucun
    // événement message n'est arrivé.
    static QElapsedTimer dernierePoll;
    if (m_msgParEvenements) return;
    if (dernierePoll.isValid() && dernierePoll.elapsed() < 15000) return;
    dernierePoll.start();
    QString msg = state.getLastMessage();
    if (!msg.isEmpty() && msg != last) {
        last = msg;
        ajouterMessageCnc(msg);
    }
}

// ─────────────────────────────────────────────────────────────
//  SOFTKEYS CONTEXTUELS
// ─────────────────────────────────────────────────────────────
void MainWindow::onUnitEditorSoftkeyContext(
    UnitEditor::SoftkeyContext ctx,
    QStringList labels,
    int activeIndex,
    QString activeValue)
{
    // Vider la page contextuelle — destruction IMMÉDIATE (pas deleteLater)
    // pour éviter qu'un ancien bouton encore vivant (détruit seulement au
    // prochain passage de la boucle d'événements) intercepte un clic
    // destiné au nouveau bouton reconstruit à la même position → décalage
    // de clic ressenti ("je clique et ça active le bouton de droite").
    while (m_ctxSoftkeyLayout->count() > 0) {
        QLayoutItem *item = m_ctxSoftkeyLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->setParent(nullptr);
            delete item->widget();
        }
        delete item;
    }

    if (ctx == UnitEditor::SK_NONE || labels.isEmpty()) {
        // Retour à la page normale programme
        if (m_currentPage == 1)
            ui->softkeyStack->setCurrentIndex(1 + m_progSkPage);
        return;
    }

    // Icônes pour les modes modèle de points (SK_POINTS, index 4-8)
    static const QStringList ptIcons = {
        "", "", "", "",                              // Nouveau Fichier Éditer DXF — pas d'icône
        ":/unit/point.png",
        ":/unit/ligne.png",
        ":/unit/grille.png",
        ":/unit/cercle.png",
        ":/unit/cercle partiel.png",
        ":/unit/smartnc_unit_pattern.png"           // Tableau
    };

    // Remplir la page contextuelle avec les boutons
    for (int i = 0; i < labels.size(); ++i) {
        auto *btn = new QToolButton(m_ctxSoftkeyPage);
        btn->setAutoRaise(true);
        btn->setFixedSize(116, 68);
        btn->setFixedSize(116, 68);

        bool isActive = (i == activeIndex);

        // Essayer de mettre une icône si disponible
        QString iconPath = (ctx == UnitEditor::SK_POINTS && i < ptIcons.size())
                               ? ptIcons[i] : "";
        QPixmap px(iconPath);
        if (!px.isNull()) {
            btn->setIcon(QIcon(px));
            btn->setIconSize(QSize(112, 64));
            btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
            btn->setToolTip(labels[i]);
        } else {
            btn->setToolButtonStyle(Qt::ToolButtonTextOnly);
            QString label = labels[i];
            if (isActive && !activeValue.isEmpty())
                label += "\n" + activeValue;
            btn->setText(label);
        }
        if (ctx == UnitEditor::SK_TOOL) {                       // « Sélectionner dans tableau »
            poserLogoTableauOutil(btn);
            btn->setText(trf(QString::fromUtf8("Sélectionner")));
        }

        btn->setStyleSheet(isActive ?
                               "QToolButton {"
                               "  background:#D0EED0; color:#000000;"
                               "  font-size:9pt; font-weight:bold;"
                               "  border:2px solid #00AA00;"
                               "  border-radius:4px; padding:0px; margin:2px;"
                               "}"
                               "QToolButton:hover { background:#BBDDBB; border-color:#007700; }"
                                    :
                               "QToolButton {"
                               "  background:#EBEBEB; color:#000000;"
                               "  font-size:9pt; font-weight:bold;"
                               "  border:1px solid #808080;"
                               "  border-radius:4px; padding:0px; margin:2px;"
                               "}"
                               "QToolButton:hover { background:#DBDBDB; border-color:#404040; }");

        const int idx = i;
        connect(btn, &QToolButton::clicked, this, [this, idx](){
            if (m_programmePage && m_programmePage->unitEditor())
                m_programmePage->unitEditor()->onSoftkeyPressed(idx);
        });

        // Survol → afficher dans le cadre AIDE
        struct SKHover : QObject {
            ProgrammePage *pp; QString label; QString icon;
            SKHover(ProgrammePage *p, const QString &l, const QString &ic, QObject *parent)
                : QObject(parent), pp(p), label(l), icon(ic) {}
            bool eventFilter(QObject*, QEvent *e) override {
                if (e->type() == QEvent::Enter)
                    pp->showHelp(icon.isEmpty()
                        ? "sk_" + label.simplified().replace(" ","_").toLower()
                        : "_png_" + icon);
                if (e->type() == QEvent::Leave)
                    pp->showHelp(QString());
                return false;
            }
        };
        btn->installEventFilter(new SKHover(m_programmePage, labels[i], iconPath, btn));

        m_ctxSoftkeyLayout->addWidget(btn);
    }

    // Afficher la page contextuelle
    ui->softkeyStack->setCurrentIndex(m_ctxSoftkeyPageIndex);
}

// ─────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────
//  showSaveOverlay — overlay "Sauvegarde..." plein écran
// ─────────────────────────────────────────────────────────────
void MainWindow::showSaveOverlay()
{
    if (!m_saveOverlay) {
        m_saveOverlay = new QLabel(this);
        m_saveOverlay->setAlignment(Qt::AlignCenter);
        m_saveOverlay->setText("  Sauvegarde...");
        m_saveOverlay->setStyleSheet(
            "QLabel{"
            "  background:rgba(14,18,22,0.82);"
            "  color:#56d44e;"
            "  font-family:'IBM Plex Mono',monospace;"
            "  font-size:11pt; font-weight:700;"
            "  border:1px solid #3a8f34; border-radius:8px;"
            "  padding:10px 28px;"
            "}");
        m_saveOverlay->setFixedSize(240, 52);
        m_saveOverlay->raise();
    }
    m_saveOverlay->move((width()-240)/2, (height()-52)/2);
    m_saveOverlay->show();
    m_saveOverlay->raise();
    QTimer::singleShot(1200, this, [this](){
        if (m_saveOverlay) m_saveOverlay->hide();
    });
}

void MainWindow::updateDisplay()
{
    QElapsedTimer chronoAff; chronoAff.start();
    struct Fin { MainWindow *w; QElapsedTimer &c; ~Fin() {
        const double ms = c.nsecsElapsed() / 1e6;
        w->m_dureeAffMoy = 0.9 * w->m_dureeAffMoy + 0.1 * ms; w->m_dureeAffMax = qMax(w->m_dureeAffMax, ms); } } fin{this, chronoAff};
    // Mesure par étape (journal toutes les 20 passes) : quelle lecture CNC12 bloque ?
    static QMap<QString, double> acc; static int nPasse = 0; static QElapsedTimer seg; seg.start();
    auto T = [&](const char *n) { acc[n] += seg.nsecsElapsed() / 1e6; seg.restart(); };
    struct Bilan { ~Bilan() { if (++nPasse % 20) return; QStringList l;
        for (auto it = acc.cbegin(); it != acc.cend(); ++it) if (it.value() / 20 > 20.0) l << QString("%1 %2").arg(it.key()).arg(it.value() / 20, 0, 'f', 0);
        if (!l.isEmpty()) { qDebug().noquote() << "[AFF] lent, ms par passe :" << l.join(" | ");
                            CrashHandler::journal("[AFF] lent, ms par passe : " + l.join(" | ")); } acc.clear(); } } bilanAff;
    // Événements CNC12 (messages, fin de programme, M2XX…) : lus à chaque
    // rafraîchissement. Sécurité : pile « non traités » vidée toutes les ~10 s.
    if (bridge && bridge->isLoaded()) {
        bridge->traiterEvenements();
        if ((++m_ticsAffichage % 100) == 0) bridge->viderMessages();
    }
    T("evenements");
    refreshDTG();                   // pièce + machine : refreshDroRapide (40/s)
    T("dtg");
    majCouleursPupitre();
    // voyants des boutons Centroid posés sur Manuel / MDI (page affichée seulement)
    if (bridge && bridge->isLoaded())
        for (PageModulable *pg : { m_pageManuel, m_pageMdi })
            if (pg && pg->isVisible()) pg->majVoyantsVcp([this](int s){ return s < 0 ? bridge->memoire(-s) : bridge->voyant(s); });
    T("pupitre");
    if (!state.isLoaded()) return;
    // Broche mini / maxi de CNC12 pour borner S dans les données de coupe (30/12/2026)
    if ((m_ticsAffichage % 100) == 3)
        DonneesCoupe::setBrocheMaxi(state.getHighRangeSpindleSpeedMin(), state.getHighRangeSpindleSpeedMax());
    if ((m_ticsAffichage % 5) == 0) {
        const QString nomPgm = state.getJobName();
        ui->lblJobName->setText(nomPgm.isEmpty() ? QString("Aucun programme") : nomPgm);
        QStringList g;
        const int n = state.refreshActiveGCodes() >= 0 ? state.getActiveGCodesCount() : 0;
        for (int i = 0; i < n && i < 24; ++i) g << state.getActiveGCode(i);
        ui->lblMdiGCodes->setText(QString::fromUtf8("G-codes actifs : ") + (g.isEmpty() ? QString::fromUtf8("—") : g.join(' ')));
        if (m_zoneImd) {
            QStringList mm; QString ss, ff;
            for (const QString &c : g) {
                if (c.startsWith('M')) mm << c;
                else if (c.startsWith('S')) ss = c.mid(1);
                else if (c.startsWith('F')) ff = c.mid(1);
            }
            if (ss.startsWith('-')) ss.clear();
            const double sReel = state.getSpindleSpeed();
            m_zoneImd->setValeursActives(mm.join(' '), ss.isEmpty() ? QString::number(qRound(sReel)) : ss, ff);
        }
    }
    T("gcodesActifs");
    refreshFeedOverride();
    T("feedOvr");
    refreshSpindle();
    T("broche");
    refreshFeedrate();
    T("avance");
    refreshTool();
    T("outil");
    refreshMessages();
    T("messages");
    QString job = state.getJobName();
    setWindowTitle(job.isEmpty() ? "EazyNC" : QString("EazyNC - %1").arg(job));
    T("job");

    // ── Géométrie machine pour les vues 3D (table, courses, palpeur) ──
    if (bridge && bridge->isLoaded()) {
        MachineGeo &g = MachineGeo::i();
        const int av = g.version;
        // décalage machine -> pièce de l'outil en broche (DRO pièce − DRO machine)
        double wd[3], md[3];
        for (int a = 0; a < 3; ++a) { wd[a] = bridge->getWorkDro(a); md[a] = bridge->getMachineDro(a); }
        g.setOffset(QVector3D(float(wd[0] - md[0]), float(wd[1] - md[1]), float(wd[2] - md[2])));
        if ((m_ticsAffichage % 20) == 1) {               // POM faites ? (toutes les ~2 s)
            const bool pom = bridge->variableSysteme(23701, 0.0) > 0.5 && bridge->variableSysteme(23702, 0.0) > 0.5
                          && bridge->variableSysteme(23703, 0.0) > 0.5;
            if (pom != g.prisOrigine) { g.prisOrigine = pom; ++g.version; }
            majCadrePom(pom);
        }
        // Rotation de base (CSR) sur l'origine active : « pièce − machine » n'est plus un simple
        // décalage, le calcul des courses ci-dessous serait faux -> on garde les dernières
        // courses calculées sans rotation (mémorisées).
        double angleActif = 0.0;
        {
            const int act = bridge->wcsActif();
            if (act >= 1) bridge->lireAngleCsr(act, angleActif);
        }
        if (std::fabs(angleActif) > 1e-6) {
            if (!g.coursesOk) {
                QSettings s("EazyNC", "EazyNC");
                bool ok = false;
                if (s.contains("machine/coursesMin")) {
                    const QStringList mn = s.value("machine/coursesMin").toString().split(';');
                    const QStringList mx = s.value("machine/coursesMax").toString().split(';');
                    if (mn.size() == 3 && mx.size() == 3) {
                        for (int a = 0; a < 3; ++a) { g.cMin[a] = mn[a].toDouble(); g.cMax[a] = mx[a].toDouble(); }
                        ok = true;
                    }
                }
                if (!ok) {                      // courses + / − des paramètres CNC12 (repère machine)
                    ok = true;
                    for (int a = 0; a < 3; ++a) {
                        const double p = bridge->variableSysteme(23601 + a, 0.0), mo = bridge->variableSysteme(23501 + a, 0.0);
                        g.cMax[a] = qMax(p, mo); g.cMin[a] = qMin(p, mo);
                        if (g.cMax[a] - g.cMin[a] < 1.0) ok = false;
                    }
                }
                if (ok) {
                    g.coursesOk = true; ++g.version;
                    CrashHandler::journal(QString("Courses (rotation active) X %1/%2 Y %3/%4 Z %5/%6")
                        .arg(g.cMin[0]).arg(g.cMax[0]).arg(g.cMin[1]).arg(g.cMax[1]).arg(g.cMin[2]).arg(g.cMax[2]));
                }
            }
        } else
        if (!(g.coursesOk && g.prisOrigine) ? (m_ticsAffichage % 20) == 1 : (m_ticsAffichage % 300) == 1) {
            // courses : positions des limites logicielles (repère machine)
            bool ok = true;
            double mn[3], mx[3];
            for (int a = 0; a < 3; ++a) {
                // positions des limites dans le repère pièce actif (« local ») -> repère machine
                const double o = wd[a] - md[a];
                mx[a] = bridge->variableSysteme(26201 + a, 0.0) - o;
                mn[a] = bridge->variableSysteme(26301 + a, 0.0) - o;
                if (std::fabs(mx[a] - mn[a]) < 1.0) {           // repli : courses + / −
                    const double p = bridge->variableSysteme(23601 + a, 0.0), m = bridge->variableSysteme(23501 + a, 0.0);
                    mx[a] = qMax(p, m); mn[a] = qMin(p, m);
                }
                if (mx[a] < mn[a]) std::swap(mx[a], mn[a]);
                if (mx[a] - mn[a] < 1.0) ok = false;
            }
            bool chg = ok != g.coursesOk;
            for (int a = 0; a < 3 && ok; ++a)
                if (std::fabs(mn[a] - g.cMin[a]) > 0.01 || std::fabs(mx[a] - g.cMax[a]) > 0.01) chg = true;
            if (ok) for (int a = 0; a < 3; ++a) { g.cMin[a] = mn[a]; g.cMax[a] = mx[a]; }
            g.coursesOk = ok;
            if (ok && chg) CrashHandler::journal(QString("Courses X %1/%2 Y %3/%4 Z %5/%6  (CNC12 travel X %7/%8 Y %9/%10)")
                .arg(mn[0]).arg(mx[0]).arg(mn[1]).arg(mx[1]).arg(mn[2]).arg(mx[2])
                .arg(bridge->variableSysteme(23501, 0.0)).arg(bridge->variableSysteme(23601, 0.0))
                .arg(bridge->variableSysteme(23502, 0.0)).arg(bridge->variableSysteme(23602, 0.0)));
            if (ok && chg && g.prisOrigine) {              // mémorisées pour les moments où une rotation est active
                QSettings s("EazyNC", "EazyNC");
                s.setValue("machine/coursesMin", QString("%1;%2;%3").arg(mn[0], 0, 'f', 4).arg(mn[1], 0, 'f', 4).arg(mn[2], 0, 'f', 4));
                s.setValue("machine/coursesMax", QString("%1;%2;%3").arg(mx[0], 0, 'f', 4).arg(mx[1], 0, 'f', 4).arg(mx[2], 0, 'f', 4));
            }
            // palpeur d'outil : point de référence 3 (G30 P3 de la macro M6)
            const double px = bridge->variableSysteme(26403, 0.0), py = bridge->variableSysteme(26503, 0.0);
            const bool pok = std::fabs(px) > 1e-6 || std::fabs(py) > 1e-6;
            if (pok != g.palpOk || std::fabs(px - g.palpX) > 0.01 || std::fabs(py - g.palpY) > 0.01) chg = true;
            g.palpOk = pok; g.palpX = px; g.palpY = py;
            if (chg) {
                ++g.version;
                qDebug().noquote() << QString("[MACHINE] courses X %1/%2 Y %3/%4 Z %5/%6 (%7)  palpeur X %8 Y %9 (%10)")
                    .arg(g.cMin[0]).arg(g.cMax[0]).arg(g.cMin[1]).arg(g.cMax[1]).arg(g.cMin[2]).arg(g.cMax[2])
                    .arg(g.coursesOk ? "ok" : "absentes").arg(g.palpX).arg(g.palpY).arg(g.palpOk ? "ok" : "absent")
                    + QString("  decalage %1 %2 %3").arg(g.off.x()).arg(g.off.y()).arg(g.off.z())
                    + (g.prisOrigine ? QString() : QString("  -- POM non faites"));
            }
        }
        if (g.version != av) {
            for (Sim3DWidget *w : findChildren<Sim3DWidget*>()) w->update();
            if (m_simManuel && !m_vueManuelAJour) m_simManuel->fitAll();   // sans programme : cadre la machine
        }
    }
    T("geoMachine");

    // ── Mise à jour DRO page Exécution ───────────────────────
    if (m_executionPage) {
        if (bridge && !bridge->isLoaded())
            m_executionPage->updateDro(
                bridge->getWorkDro(0),    bridge->getWorkDro(1),    bridge->getWorkDro(2),
                bridge->getMachineDro(0), bridge->getMachineDro(1), bridge->getMachineDro(2),
                bridge->getDroDTG(0),     bridge->getDroDTG(1),     bridge->getDroDTG(2));
        // Vitesse broche : CNC12 n'a pas de codeur ici -> on lit la vitesse calculée
        // (#25009, S × override), sinon la vitesse programmée (#4119)
        {
            int rpm = qRound(state.getSpindleSpeed());
            if (rpm <= 0 && bridge && bridge->isLoaded() && (bridge->memoire(202) || bridge->voyant(1073))) {   // broche en marche (MEM202 / OUT1073)
                rpm = qRound(bridge->variableSysteme(25009, 0.0));
                if (rpm <= 0) rpm = qRound(bridge->variableSysteme(4119, 0.0) * bridge->variableSysteme(25016, 100.0) / 100.0);
            }
            // override broche = #25016 (avant : l'override d'avance était passé par erreur)
            const int ovrS = (bridge && bridge->isLoaded()) ? qRound(bridge->variableSysteme(25016, 100.0)) : 100;
            m_executionPage->updateSpindle(rpm, ovrS);
        }
        if (bridge && bridge->isLoaded())
            m_executionPage->majVoyantsVcp([this](int s){ return s < 0 ? bridge->memoire(-s) : bridge->voyant(s); });
    T("execBroche");
        m_executionPage->updateFeed(
            state.getFeedrate(), state.getFeedOverride());
        {
            const int h = state.getCurrentHeightOffsetNumber();
            const ToolData *td = h > 0 ? ToolDatabase::instance().toolByT(h) : nullptr;
            m_executionPage->updateTool(state.getToolNumber(), h, state.getToolDescription(),
                                        td ? td->Long : qQNaN());
        }
        // (messages : par les événements CNC12, voir messageCnc — plus de lecture ici)
    T("execInfos");

        // Ligne exécutée → blocs fait / en cours, avancement, vue 3D
        // Pendant une macro (M6 palpage, G65...) CNC12 donne la ligne DANS la macro :
        // on ne garde que les lignes du programme principal (niveau de pile le plus bas).
        int line=0, prog=0, stack=0;
        if (state.getCurrentLineInfo(line, prog, stack)) {
            static int pileMain = -1;
            const bool enCours = bridge && bridge->programmeEnCours();
            if (!enCours) pileMain = -1;
            if (pileMain < 0 || stack < pileMain) pileMain = stack;
            if (stack == pileMain)
                m_executionPage->setLigneCourante(line, enCours);
                for (PageModulable *pg : { m_pageManuel, m_pageMdi }) if (pg) pg->setUsinageEnCours(enCours);
        }
    }
    T("execLigne");
}

// ─────────────────────────────────────────────────────────────
//  showCycleNav — afficher une page de navigation cycles
// ─────────────────────────────────────────────────────────────
void MainWindow::showCycleNav(int pageIdx)
{
    if (pageIdx < 0) return;
    m_navHistory.append(ui->softkeyStack->currentIndex());
    ui->softkeyStack->setCurrentIndex(pageIdx);
}

// ─────────────────────────────────────────────────────────────
//  Helper : créer une page softkey dynamique avec boutons icônes
// ─────────────────────────────────────────────────────────────
static QWidget* makeSKPage(QStackedWidget *stack,
                           const QVector<QPair<QString,QString>> &btns,
                           QVector<QToolButton*> &out,
                           ProgrammePage *pp = nullptr)
{
    auto *page = new QWidget;
    auto *lay  = new QHBoxLayout(page);
    lay->setContentsMargins(2,2,2,2);
    lay->setSpacing(3);
    out.clear();
    for (auto &[icon, tip] : btns) {
        auto *btn = new QToolButton;
        btn->setToolTip(tip);
        btn->setToolButtonStyle(Qt::ToolButtonIconOnly);
        btn->setFixedSize(116, 68);
        QPixmap px(icon);
        if (!px.isNull()) {
            btn->setIcon(QIcon(px));
            btn->setIconSize(QSize(1000,1000));
        } else {
            btn->setText(tip);
            btn->setToolButtonStyle(Qt::ToolButtonTextOnly);
            btn->setStyleSheet("font-size:7pt;");
        }
        if (!px.isNull())
            // Icône seule : pas de cadre, fond léger au survol / à l'appui,
            // fin séparateur entre les softkeys
            btn->setStyleSheet(
                "QToolButton{border:none;border-right:1px solid rgba(128,128,128,90);"
                "border-radius:0px;padding:2px;margin:2px 0px;background:transparent;}"
                "QToolButton:hover{background:rgba(166,206,57,0.22);border-radius:4px;}"
                "QToolButton:pressed{background:rgba(166,206,57,0.45);border-radius:4px;}");
        else
            btn->setStyleSheet(btn->styleSheet() +
                               "QToolButton{border:1px solid #909090;border-radius:3px;"
                               "padding:0px;margin:2px;}"
                               "QToolButton:hover{border:2px solid #0000CC;}"
                               "QToolButton:pressed{border:3px solid #0000FF;background:rgba(0,0,200,0.1);}");

        // Survol → cadre AIDE
        if (pp) {
            struct BtnHover : QObject {
                ProgrammePage *pp; QString icon; QString label;
                BtnHover(ProgrammePage *p, const QString &ic, const QString &lbl, QObject *parent)
                    : QObject(parent), pp(p), icon(ic), label(lbl) {}
                bool eventFilter(QObject*, QEvent *e) override {
                    if (e->type() == QEvent::Enter)
                        pp->showHelp(icon.isEmpty()
                            ? "sk_" + label.simplified().replace(" ","_").toLower()
                            : "_png_" + icon);
                    if (e->type() == QEvent::Leave)
                        pp->showHelp(QString());
                    return false;
                }
            };
            btn->installEventFilter(new BtnHover(pp, icon, tip, btn));
        }

        lay->addWidget(btn);
        out.append(btn);
    }
    stack->addWidget(page);
    return page;
}

// ─────────────────────────────────────────────────────────────
//  setupProgSoftkeys — 4 familles + sous-pages
// ─────────────────────────────────────────────────────────────
void MainWindow::setupProgSoftkeys()
{
    auto *stack = ui->softkeyStack;
    QVector<QToolButton*> btns;

    // ── Helper retour ─────────────────────────────────────────
    auto addBack = [&](QWidget *pg, bool toFam = false) {
        auto *b = new QToolButton; b->setText("<");
        qobject_cast<QHBoxLayout*>(pg->layout())->insertWidget(0, b);
        if (toFam)
            connect(b, &QToolButton::clicked, this, [this]{ showCycleNav(m_skIdx_familles); });
        else
            connect(b, &QToolButton::clicked, this, [this]{ m_navHistory.clear(); showProgPage(0); });
    };

    // ── Page FAMILLES ─────────────────────────────────────────
    auto *pgFam = makeSKPage(stack, {
                                     {":/unit/tout les cycles poches tenons.png", "Poche / Tenon"},
                                     {":/unit/tous les cycle percage.png",         "Perçage"},
                                     {":/unit/tous les cycle filet.png",           "Filetage"},
                                     {":/unit/tous les cycle de contour.png",      "Contour"},
                                     {":/u3d/mixte.png",                           "Usinage 3D"},
                                     {":/unit/insertion_nc.png",                   QString::fromUtf8("Insérer .nc")},
                                     {":/unit/titre_chapitre.png",                 QString::fromUtf8("Titre")},
                                     }, btns, m_programmePage);
    m_skIdx_familles = stack->indexOf(pgFam);
    connect(btns[5], &QToolButton::clicked, this, [this]{
        // Insertion d'un programme .nc externe (Fusion, autre FAO…)
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertInsertNc();
    });
    connect(btns[6], &QToolButton::clicked, this, [this]{
        // Titre de chapitre (articulation) entre les blocs
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertTitre();
    });
    btns[4]->setStyleSheet(btns[4]->styleSheet().replace("font-size:7pt;", "font-size:12pt;font-weight:bold;"));
    addBack(pgFam, false);


    connect(btns[0], &QToolButton::clicked, this, [this]{ showCycleNav(m_skIdx_poches); });
    connect(btns[1], &QToolButton::clicked, this, [this]{
        // Perçage — ouvre la sous-page de la famille perçage
        showCycleNav(m_skIdx_percage);
    });
    connect(btns[2], &QToolButton::clicked, this, [this]{
        // Filetage — taraudage (porte-taraud flottant G84 / G74)
        showCycleNav(m_skIdx_filetage);
    });
    connect(btns[3], &QToolButton::clicked, this, [this]{
        // Contour — ouvre la famille des usinages de contour
        showCycleNav(m_skIdx_contour);
    });
    connect(btns[4], &QToolButton::clicked, this, [this]{
        // Usinage 3D — une opération 3D = un bloc
        showCycleNav(m_skIdx_3d);
    });

    // ── Page POCHE / TENON ────────────────────────────────────
    auto *pgPoch = makeSKPage(stack, {
                                      {":/unit/fraisage de poche rectangulaire.png", "Poche rect."},
                                      {":/unit/fraisage de poche circulaire.png",    "Poche circ."},
                                      {":/unit/fraisage de trou.png",                "Fraisage trou"},
                                      {":/unit/surfacage.png",                       QString::fromUtf8("Surfaçage")},
                                      {":/unit/rainure rectangulaire.png",           "Rainure"},
                                      {":/unit/rainure circulaire.png",              "Rainure circ."},
                                      {":/unit/tenon rectangulaire.png",             "Tenon rect."},
                                      }, btns, m_programmePage);
    m_skIdx_poches = stack->indexOf(pgPoch);
    connect(btns[6], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertTenonRect();
    });
    connect(btns[5], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertRainureCirc();
    });
    connect(btns[4], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertRainure();
    });
    connect(btns[3], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertSurfacage();
    });
    addBack(pgPoch, true);

    connect(btns[0], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertPocheRect();
    });
    connect(btns[1], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertPocheCirc();
    });
    connect(btns[2], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertFraisageTrou();
    });

    // ── Page CONTOUR (famille usinages de contour) ────────────
    //    Contournage pour l'instant ; la poche de forme viendra ici.
    auto *pgCont = makeSKPage(stack, {
                                      {":/unit/trace de contour.png",       "Contour"},
                                      {":/unit/cycle de contournage.png",   QString::fromUtf8("Détourage")},
                                      {":/unit/fraisage de poche contour.png", "Poche contour"},
                                      }, btns, m_programmePage);
    m_skIdx_contour = stack->indexOf(pgCont);
    addBack(pgCont, true);
    connect(btns[0], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertContour();
    });
    connect(btns[1], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertDetourage();
    });
    connect(btns[2], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertPocheContour();
    });

    // ── Page USINAGE 3D (famille 3D : un bloc par opération) ──
    auto *pg3D = makeSKPage(stack, {
                                    {":/u3d/ebauche.png",  QString::fromUtf8("Ébauche 3D")},
                                    {":/u3d/contour.png",  QString::fromUtf8("Contournage 3D")},
                                    {":/u3d/zconst.png",   QString::fromUtf8("Finition Z constant")},
                                    {":/u3d/balayage.png", QString::fromUtf8("Finition balayage")},
                                    {":/u3d/escargot.png", QString::fromUtf8("Finition escargot")},
                                    {":/u3d/mixte.png",    QString::fromUtf8("Finition mixte")},
                                    }, btns, m_programmePage);
    m_skIdx_3d = stack->indexOf(pg3D);
    for (QToolButton *b : std::as_const(btns))      // softkeys texte, lisibles
        b->setStyleSheet(b->styleSheet().replace("font-size:7pt;", "font-size:12pt;font-weight:bold;"));
    addBack(pg3D, true);
    {
        const QList<QPair<QString, int>> types = {{"ebauche", -1}, {"contour", -1}, {"zconst", -1},
                                                  {"balayage", 0}, {"balayage", 1}, {"mixte", -1}};
        for (int i = 0; i < types.size(); ++i) {
            const QString t = types[i].first; const int motif = types[i].second;
            connect(btns[i], &QToolButton::clicked, this, [this, t, motif]{
                m_navHistory.clear(); showProgPage(0);
                if (t == "contour") m_programmePage->insertContour3D();   // bloc Contour, contour pris sur le STEP
                else m_programmePage->insertUsinage3D(t, motif);
            });
        }
    }

    // ── Page PERÇAGE (famille perçage) ────────────────────────
    auto *pgPerc = makeSKPage(stack, {
                                      {":/unit/pointage.png", "Pointage"},
                                      {":/unit/percage.png", "Perçage"},
                                      {":/unit/alesage a l'alesoir.png", QString::fromUtf8("Alésage")},
                                      }, btns, m_programmePage);
    m_skIdx_percage = stack->indexOf(pgPerc);
    addBack(pgPerc, true);
    connect(btns[0], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertPointage();
    });
    connect(btns[1], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertPercage();
    });
    connect(btns[2], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertAlesage();
    });

    // ── Page FILETAGE (taraudage) ─────────────────────────────
    auto *pgFil = makeSKPage(stack, {
                                     {":/unit/filetage avec foret fileter.png", "Taraudage"},
                                     {":/unit/filetage avec fraise a fileter.png", QString::fromUtf8("Filetage intérieur à la fraise à fileter")},
                                     {":/unit/filetage exterieur.png", QString::fromUtf8("Filetage extérieur à la fraise à fileter")},
                                     }, btns, m_programmePage);
    m_skIdx_filetage = stack->indexOf(pgFil);
    addBack(pgFil, true);
    connect(btns[0], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertTaraudage();
    });
    connect(btns[1], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertFraisageFilet(false);
    });
    connect(btns[2], &QToolButton::clicked, this, [this]{
        m_navHistory.clear(); showProgPage(0);
        m_programmePage->insertFraisageFilet(true);
    });
}

// ─────────────────────────────────────────────────────────────
//  Fenêtre des messages de macro CNC12 (M0, M1, M200, M201, M224, M225...)
//  Même rôle que la boîte de CNC12 : lire le message, répondre (valeur pour
//  M224), continuer (= Départ cycle) ou annuler. Se ferme toute seule si on
//  répond directement dans CNC12.
// ─────────────────────────────────────────────────────────────
void MainWindow::fermerQuestionM2xx()
{
    m_dlgM2xxOk = nullptr;
    if (m_dlgM2xx) { m_dlgM2xx->close(); m_dlgM2xx->deleteLater(); m_dlgM2xx = nullptr; }
}

bool MainWindow::validerQuestionM2xx(const char *source)
{
    if (!(m_dlgM2xx && m_dlgM2xx->isVisible() && m_dlgM2xxOk)) return false;
    CrashHandler::journal(QString("Depart (%1) -> valide le message CNC12").arg(source));
    QTimer::singleShot(0, m_dlgM2xxOk, &QPushButton::click);
    return true;
}

void MainWindow::afficherQuestionM2xx(int codeM, const QString &texte0, bool attend)
{
    fermerQuestionM2xx();
    QString texte = texte0;
    texte.replace("\\n", "\n").replace("\\t", "    ");
    // Changement d'outil (macro M6) : on ajoute l'outil demandé et son nom
    // (#4120 = outil appelé par T.. M6)
    if (texte.contains("outil", Qt::CaseInsensitive) || texte.contains("tool", Qt::CaseInsensitive)) {
        double v = 0.0;
        if (bridge && bridge->lireVariable(4120, v) && v >= 1 && v <= ToolDatabase::MAX_TOOLS) {
            const int T = int(v + 0.5);
            const ToolData *td = ToolDatabase::instance().toolByT(T);
            QString nom = td ? td->description.trimmed() : QString();
            if (td && td->Routil > 0) nom += QString::fromUtf8("%1Ø%2").arg(nom.isEmpty() ? "" : "  ·  ")
                                                .arg(td->Routil * 2.0, 0, 'g', 4);
            texte += QString::fromUtf8("\n\nOutil à mettre : T%1%2").arg(T).arg(nom.isEmpty() ? QString() : "  —  " + nom);
        }
    }
    const bool saisie = (codeM == 224);           // M224 : CNC12 attend une valeur
    const bool info   = (codeM == 225 && !attend); // M225 : message temporisé

    auto *dlg = new QDialog(this, Qt::Dialog | Qt::WindowStaysOnTopHint | Qt::WindowTitleHint);
    dlg->setAttribute(Qt::WA_DeleteOnClose, false);
    dlg->setWindowTitle(QString::fromUtf8("Message CNC12 — M%1").arg(codeM));
    dlg->setStyleSheet("QDialog{background:#F4F4F4;border:3px solid #EF9F27;}"
                       "QLabel#txt{font-size:15pt;color:#000000;}"
                       "QLabel#titre{font-size:10pt;font-weight:bold;color:#9A5A00;}"
                       "QLineEdit{font-family:'IBM Plex Mono','Consolas',monospace;font-size:20pt;padding:4px 8px;"
                       "border:2px solid #378ADD;border-radius:4px;background:#FFFFFF;}"
                       "QPushButton{font-size:13pt;font-weight:bold;padding:10px 22px;border-radius:6px;border:1px solid #707070;}");
    auto *v = new QVBoxLayout(dlg);
    v->setContentsMargins(24, 18, 24, 18);
    v->setSpacing(14);
    auto *titre = new QLabel(QString::fromUtf8("CNC12 attend ta réponse"), dlg);
    if (!attend) titre->setText(QString::fromUtf8("Message de CNC12"));
    titre->setObjectName("titre");
    v->addWidget(titre);
    auto *lbl = new QLabel(texte, dlg);
    lbl->setObjectName("txt");
    lbl->setWordWrap(true);
    lbl->setMinimumWidth(520);
    v->addWidget(lbl);
    QLineEdit *edit = nullptr;
    if (saisie) {
        edit = new QLineEdit(dlg);
        edit->setPlaceholderText(QString::fromUtf8("valeur"));
        v->addWidget(edit);
    }
    auto *h = new QHBoxLayout;
    h->addStretch(1);
    auto *bAnnuler = new QPushButton(QString::fromUtf8("✕ Annuler le cycle"), dlg);
    bAnnuler->setStyleSheet("QPushButton{background:#FBE3E3;color:#A32D2D;}");
    auto *bOk = new QPushButton(saisie ? QString::fromUtf8("✓ Valider")
                                       : QString::fromUtf8("▶ Continuer (Départ cycle)"), dlg);
    bOk->setStyleSheet("QPushButton{background:#639922;color:#FFFFFF;}");
    bOk->setDefault(true);
    if (!info) { h->addWidget(bAnnuler); h->addWidget(bOk); }
    else {
        auto *bFermer = new QPushButton(QString::fromUtf8("Fermer"), dlg);
        connect(bFermer, &QPushButton::clicked, this, [this] { fermerQuestionM2xx(); });
        h->addWidget(bFermer);
    }
    v->addLayout(h);

    connect(bOk, &QPushButton::clicked, this, [this, edit] {
        double val = 0.0;
        if (edit) {
            bool ok = false;
            const QString t = edit->text().trimmed().replace(',', '.');
            val = t.isEmpty() ? 0.0 : t.toDouble(&ok);
            if (!t.isEmpty() && !ok) { edit->selectAll(); edit->setFocus(); return; }
        }
        if (bridge) bridge->repondreM2xx(true, val);
        fermerQuestionM2xx();
    });
    connect(bAnnuler, &QPushButton::clicked, this, [this] {
        if (bridge) bridge->repondreM2xx(false, 0.0);
        fermerQuestionM2xx();
    });
    if (edit) connect(edit, &QLineEdit::returnPressed, bOk, &QPushButton::click);

    m_dlgM2xx = dlg;
    m_dlgM2xxOk = info ? nullptr : bOk;
    dlg->adjustSize();
    dlg->move(geometry().center() - QPoint(dlg->width() / 2, dlg->height() / 2));
    dlg->show();
    dlg->raise();
    dlg->activateWindow();
    if (edit) edit->setFocus(); else bOk->setFocus();
    QApplication::beep();
}


// ═══════════════════════════════════════════════════════════════
//  Réglages machine : table et palpeur d'outil (les courses et la
//  position du palpeur sont lues dans CNC12)
// ═══════════════════════════════════════════════════════════════
void MainWindow::reglagesMachine()
{
    // Les réglages machine sont maintenant dans Configuration > Machine
    ouvrirConfiguration(ConfigPage::RMachine);
}


// ═══════════════════════════════════════════════════════════════
//  Points de référence machine perdus (CNC12 redémarré, machine non
//  référencée) : cadre d'avertissement + bouton POM qui clignote.
//  Si CNC12 demande d'abord un RESET, le RESET clignote avant.
// ═══════════════════════════════════════════════════════════════
// CNC12 a détecté un PLC modifié (20/12/2026). Il l'affiche dans une fenêtre
// à lui (« appuyer sur F1 pour continuer ») que l'API ne transmet pas : on le
// dit ici, avec son conseil (redémarrer la commande).
void MainWindow::avertirPlcModifie()
{
    static QElapsedTimer dernier;
    if (dernier.isValid() && dernier.elapsed() < 30000) return;   // une fois par démarrage
    dernier.start();
    ajouterMessageCnc(TRF("CNC12 : programme PLC modifié détecté. CNC12 conseille de redémarrer la commande "
                          "(couper puis remettre la carte), sinon résultats imprévisibles. "
                          "Si CNC12 affiche son avertissement, appuyer sur F1 dans CNC12 pour continuer."));
    CrashHandler::journal("Avertissement CNC12 : PLC modifie (msg_log)");
}

// 30/12/2026 : boutons carrés RESET / POM du cadre des points de référence
void MainWindow::majBoutonsCadrePom()
{
    if (!m_cadrePom || !m_cadrePom->isVisible()) return;
    auto *bReset = m_cadrePom->findChild<QPushButton*>("bResetPom");
    auto *bPom   = m_cadrePom->findChild<QPushButton*>("bPom");
    if (!bReset || !bPom) return;
    const bool phase = (QDateTime::currentMSecsSinceEpoch() / 500) % 2 == 0;
    const bool resetDemande = m_cncEnStop || m_demande == "reset";
    auto style = [](const char *fond, const char *texte, const char *bord) {
        return QString("QPushButton{background:%1;color:%2;border:3px solid %3;border-radius:10px;"
                       "font-size:17pt;font-weight:bold;}").arg(fond, texte, bord);
    };
    const QString eteint = style("#E4E2DC", "#8A8880", "#B4B2A9");
    const QString bleu   = style("#378ADD", "#FFFFFF", "#1F5E9E");
    const QString vert   = style("#2E9E3E", "#FFFFFF", "#1E6E2A");
    // RESET : clignote tant que CNC12 attend un reset, vert une fois bon
    const QString sr = resetDemande ? (phase ? bleu : eteint) : vert;
    // POM : éteinte tant que le reset n'est pas bon, puis clignote
    const QString sp = resetDemande ? eteint : (phase ? bleu : eteint);
    if (bReset->styleSheet() != sr) bReset->setStyleSheet(sr);
    if (bPom->styleSheet() != sp) bPom->setStyleSheet(sp);
    bPom->setEnabled(!resetDemande);
}

void MainWindow::majCadrePom(bool pomFaites)
{
    // POM lancées depuis EazyNC : finies quand le cycle s'arrête (ou fin de course X atteinte)
    if (m_pomLancee && bridge && bridge->isLoaded()) {
        if (bridge->programmeEnCours()) m_pomVueEnCours = true;
        else if (m_pomVueEnCours) { m_pomLancee = false; m_pomRequise = false; }
    }
    if (m_pomLancee && m_dernierMsg.contains("(n50001)")) { m_pomLancee = false; m_pomRequise = false; }
    if (!pomFaites) { m_pomRequise = true; m_pomVuNonFaites = true; }   // CNC12 : machine non référencée
    else if (m_pomVuNonFaites) { m_pomRequise = false; m_pomVuNonFaites = false; }   // POM faites (dans CNC12 ou ici)
    pomFaites = pomFaites && !m_pomRequise;
    if (pomFaites) {
        if (m_cadrePom) m_cadrePom->hide();
        m_cadrePomFerme = false;
        if (m_demande == "pom") { m_demande.clear(); majCouleursPupitre(true); }
        return;
    }
    if (m_demande.isEmpty() && !m_cncEnStop) { m_demande = "pom"; majCouleursPupitre(true); }
    if (m_cadrePomFerme) return;
    if (!m_cadrePom) {
        QWidget *hote = centralWidget() ? centralWidget() : this;
        m_cadrePom = new QFrame(hote);
        m_cadrePom->setObjectName("cadrePom");
        m_cadrePom->setStyleSheet("QFrame#cadrePom{background:#FAEEDA;border:3px solid #EF9F27;border-radius:10px;}"
                                  "QLabel{color:#633806;background:transparent;border:none;}");
        auto *v = new QVBoxLayout(m_cadrePom);
        v->setContentsMargins(24, 18, 24, 18);
        v->setSpacing(12);
        auto *titre = new QLabel(QString::fromUtf8("⚠  Points de référence machine perdus"), m_cadrePom);
        titre->setStyleSheet("font-size:16pt;font-weight:bold;");
        auto *txt = new QLabel(m_cadrePom);
        txt->setObjectName("txtPom");
        txt->setWordWrap(true);
        txt->setStyleSheet("font-size:12pt;");
        v->addWidget(titre);
        v->addWidget(txt);
        // 30/12/2026 (Jb) : deux boutons carrés dans le cadre, RESET puis POM.
        // Celui à appuyer clignote (RESET tant que CNC12 n'est pas prêt, même s'il
        // faut appuyer deux fois), RESET passe au vert une fois bon, puis POM clignote.
        auto *h = new QHBoxLayout;
        h->setSpacing(18);
        auto carre = [this](const QString &texte, const char *nom) {
            auto *b = new QPushButton(texte, m_cadrePom);
            b->setObjectName(nom);
            b->setFixedSize(120, 120);
            b->setFocusPolicy(Qt::NoFocus);
            return b;
        };
        auto *bReset = carre(QStringLiteral("RESET"), "bResetPom");
        auto *bPom   = carre(TRF("⌂\nPOM"), "bPom");
        auto *bPlusTard = new QPushButton(TRF("Plus tard"), m_cadrePom);
        bPlusTard->setMinimumHeight(40);
        bPlusTard->setStyleSheet("QPushButton{background:#F1EFE8;color:#444441;font-size:11pt;border:1px solid #B4B2A9;border-radius:6px;padding:6px 18px;}");
        h->addStretch(1);
        h->addWidget(bReset);
        h->addWidget(bPom);
        h->addStretch(1);
        v->addLayout(h);
        auto *hb = new QHBoxLayout;
        hb->addStretch(1);
        hb->addWidget(bPlusTard);
        v->addLayout(hb);
        connect(bReset, &QPushButton::clicked, this, [this]{ ui->btnCycleReset->click(); });
        connect(bPom, &QPushButton::clicked, this, [this]{ if (m_btnPom) m_btnPom->click(); });
        connect(bPlusTard, &QPushButton::clicked, this, [this]{ m_cadrePomFerme = true; if (m_cadrePom) m_cadrePom->hide(); });
    }
    // texte + bouton selon ce que CNC12 attend
    const bool resetDemande = m_cncEnStop || m_demande == "reset";
    if (auto *txt = m_cadrePom->findChild<QLabel*>("txtPom"))
        txt->setText(resetDemande
            ? QString::fromUtf8("Le logiciel CNC12 a été éteint : la machine ne connaît plus sa position.<br><br>"
                                "<b>1.</b> Appuyez sur <b>RESET</b> tant qu'il clignote.<br>"
                                "<b>2.</b> Puis sur <b>POM</b> (points de référence machine), avant tout déplacement.")
            : QString::fromUtf8("Le logiciel CNC12 a été éteint : la machine ne connaît plus sa position.<br><br>"
                                "Veuillez passer sur les <b>points de référence machine (POM)</b> avant tout déplacement."));
    majBoutonsCadrePom();
    QWidget *hote = m_cadrePom->parentWidget();
    // Placé dans la zone sombre sous « Commande manuelle » (20/12/2026) :
    // les messages CNC12 au-dessus restent visibles
    QWidget *zone = (m_zoneImd && m_zoneImd->isVisible()) ? m_zoneImd->zoneHistorique() : nullptr;
    if (zone && zone->isVisible() && zone->width() > 200) {
        const QRect r(zone->mapTo(hote, QPoint(0, 0)), zone->size());
        const int w = qMin(620, r.width() - 16);
        m_cadrePom->setFixedWidth(w);
        m_cadrePom->adjustSize();
        m_cadrePom->move(r.x() + (r.width() - w) / 2, r.y() + 8);
    } else {
        const int w = qMin(620, hote->width() - 40);
        m_cadrePom->setFixedWidth(w);
        m_cadrePom->adjustSize();
        m_cadrePom->move((hote->width() - w) / 2, qMax(20, (hote->height() - m_cadrePom->height()) / 3));
    }
    m_cadrePom->show();
    m_cadrePom->raise();
}

// ─────────────────────────────────────────────────────────────
//  Points d'origine
// ─────────────────────────────────────────────────────────────
void MainWindow::majOrigineActive()
{
    if (!m_lblOrigineActive) return;
    const int no = (bridge && bridge->connecte()) ? bridge->wcsActif() : 0;
    QString t = no >= 1 ? QString::fromUtf8("⊕ %1  %2").arg(no).arg(OriginesStore::instance().libelle(no).toHtmlEscaped())
                        : QString("G54");
    // Témoin de rotation de base (3D ROT), comme l'icône d'angle de CNC12.
    // 28/12/2026 : icône devant l'origine (droite / tournée / tournée + manivelle)
    // et angle en orange.
    double angle = 0.0;
    const bool manuel = Rot3DDialog::manuelActif();
    const bool angleLu = no >= 1 && bridge->lireAngleCsr(no, angle);
    m_cacheWcs = no;
    m_cacheAngle = angleLu ? angle : 0.0;
    const bool mpg = m_mpgTourne && m_mpgTourne->actif();
    const QString orange = QStringLiteral("<span style='color:#E07B00;'>%1</span>");
    QString icone = QStringLiteral("rot_droite");
    if (angleLu && qAbs(angle) > 1e-6) {
        icone = (manuel || mpg) ? QStringLiteral("rot_manivelle") : QStringLiteral("rot_tournee");
        t += QString::fromUtf8("&nbsp;&nbsp;&nbsp;")
             + orange.arg(QString::fromUtf8("ROT %1°").arg(QString::number(angle, 'f', 4).replace('.', ',')))
             + (manuel ? TRF(" · jog tourné").toHtmlEscaped() : QString());
    } else if (no >= 1 && OriginesStore::instance().at(no).rotInactive) {
        if (manuel || mpg) icone = QStringLiteral("rot_manivelle");
        t += QString::fromUtf8("&nbsp;&nbsp;&nbsp;") + TRF("ROT inactif").toHtmlEscaped()
             + (manuel ? TRF(" · jog tourné %1°").arg(QString::number(OriginesStore::instance().at(no).spcSuspendu, 'f', 4).replace('.', ',')).toHtmlEscaped()
                       : QString());
    }
    if (mpg) t += TRF(" · manivelle tournée").toHtmlEscaped();
    // 29/12/2026 (Jb) : même témoin en haut à gauche de la page Exécution
    if (m_executionPage) {
        QTextDocument doc;
        doc.setHtml(t);
        m_executionPage->setOrigineRot(icone, doc.toPlainText().simplified());
    }
    t = QStringLiteral("<img src=':/icons/rot/%1.png' width='26' height='26' align='middle'>&nbsp;").arg(icone) + t;
    if (m_lblOrigineActive->text() != t) m_lblOrigineActive->setText(t);
}

void MainWindow::ouvrirOrigines()
{
    OriginesDialog dlg(bridge, false, this);
    dlg.exec();
    majOrigineActive();
}

// ─────────────────────────────────────────────────────────────
//  Jog qui suit la rotation de base (3D ROT, « Mode Manuel : Actif »)
//  CNC12 fait le jog et la manivelle dans les axes machine : ici, en INCR,
//  un appui sur X/Y envoie un petit déplacement IMD le long de l'axe de la
//  pièce. Fins de course dynamiques : le point d'arrivée (repère machine)
//  est contrôlé contre les courses de CNC12 (marge 0,5 mm) ; un déplacement
//  qui sortirait est raccourci pour s'arrêter à la marge, puis refusé.
// ─────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────
//  Jog tourné par le PLC (19/12/2026) : quand le bloc EazyNC du PLC tient
//  les manivelles en mode PLC (W117 = 1, W119 = 0), CNC12 n'accepte plus
//  ni jog ni IMD. Le jog passe alors par des « crans » envoyés au PLC
//  (skinning FW4 = X pièce, FW5 = Y pièce, FW6 = Z) : le PLC les tourne de
//  l'angle et la carte déplace les axes comme avec la manivelle.
//  1 cran = multiplicateur × 0,001 mm (×1 / ×10 / ×100).
// ─────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────
//  Limite dynamique du mode tourné (20/12/2026). Le PLC compare la position
//  machine (SV_MACHINE_POSITION_AXIS_n, copiée dans FW38..40) aux courses et
//  bloque TOUT le mouvement tourné qui pousse un axe vers sa limite (sinon
//  l'axe en butée s'arrête et l'autre continue). EazyNC lui donne les courses
//  en mm (skinning FW4,5,6,9,10,11) et l'échelle position/mm x1000 (W3..5), mesurée
//  ici en comparant FW38..40 au DRO machine. Le PLC met W126 = axes bloqués.
// ─────────────────────────────────────────────────────────────
void MainWindow::limitesDynamiquesPlc()
{
    // Version H du PLC (20/12/2026) : X et Y seulement, tout dans l'unité de
    // SV_MACHINE_POSITION (le PLC ne fait aucune division). EazyNC mesure
    // l'échelle (unités par mm et sens) en comparant la copie PLC (FW38 / FW39)
    // au DRO machine, puis envoie : FW4/5 = X min/max, FW6/7 = Y min/max,
    // FW8/9 = unités par mm, W3/W4 = sens, W5 = 1 (contrôle actif).
    const MachineGeo &g = MachineGeo::i();
    static double echelle[2] = { 0, 0 };
    static int source = 0;                       // 1 : ABS_POS_0/1, 2 : ABS_POS_1/2, 3 : MACHINE_POSITION_1/2
    static int dernierBloque = 0;
    {   // cadence réelle du PLC (W60, mesurée par le PLC) -> FW_10 = secondes par cycle.
        // Le PLC ne divise jamais par une variable : EazyNC fait la division.
        static QElapsedTimer tHz, tEnvoi;
        const int hz = bridge->motPlc(60, 0);
        // 30/12/2026 (machine d'Arnaud) : un cran du PLC = paramètre 40 de CNC12 (x1
        // du Wizard, 0,01 mm chez Jb, 0,001 mm chez Arnaud). Le PLC compte ses vitesses
        // en crans de 0,01 : FW_10 est multiplié par 0,01 / P40 pour qu'elles restent
        // justes (sinon jog 10 fois trop lent avec x1 = 0,001). Relu toutes les 30 s.
        static double kCran = 1.0;
        static QElapsedTimer tPrm;
        if (!tPrm.isValid() || tPrm.elapsed() > 30000) {
            tPrm.start();
            double k = 1.0, p40 = 0.0;
            QFile f(Cnc12::fichierPrm());
            if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                const QString t = QString::fromUtf8(f.readAll());
                const QRegularExpressionMatch m =
                    QRegularExpression(R"(<value index="40">\s*([-0-9.eE+]+)\s*</value>)").match(t);
                if (m.hasMatch()) p40 = m.captured(1).toDouble();
                if (p40 > 1e-6 && p40 <= 1.0) k = 0.01 / p40;
            }
            if (std::fabs(k - kCran) > 1e-9 || !tHz.isValid())
                CrashHandler::journal(QString("Jog PLC : parametre 40 (x1) = %1, crans x %2").arg(p40, 0, 'g', 6).arg(k, 0, 'g', 6));
            if (std::fabs(k - kCran) > 1e-9) tEnvoi.invalidate();     // renvoyer tout de suite
            kCran = k;
        }
        if (!tEnvoi.isValid() || tEnvoi.elapsed() > 2000) {
            tEnvoi.start();
            bridge->ecrireSkinFlottant(10, (hz >= 20 && hz <= 5000) ? kCran / hz : 0.0);
        }
        if (!tHz.isValid() || tHz.elapsed() > 30000) {
            tHz.start();
            CrashHandler::journal(QString("Cadence PLC : %1 cycles/s").arg(hz));
        }
        // Écart réel du dernier mouvement tourné, mesuré par le PLC (W17, microns) :
        // journalisé quand la valeur ne bouge plus depuis 1,5 s.
        static int ecartVu = -1, ecartNote = 0;
        static QElapsedTimer tEcart;
        const int ecart = bridge->motPlc(17, 0);
        if (ecart != ecartVu) { ecartVu = ecart; tEcart.start(); }
        else if (ecart > 0 && ecart != ecartNote && tEcart.isValid() && tEcart.elapsed() > 1500) {
            ecartNote = ecart;
            CrashHandler::journal(QString("Ecart reel mouvement tourne : %1 mm maxi, %2 mm a l'arret, longueur %3 mm")
                                      .arg(ecart / 1000.0, 0, 'f', 3).arg(bridge->motPlc(24, 0) / 1000.0, 0, 'f', 3)
                                      .arg(bridge->motPlc(25, 0) / 100.0, 0, 'f', 2));
        }
    }
    if (g.prisOrigine && g.coursesOk) {
        const double dx = bridge->getMachineDro(0), dy = bridge->getMachineDro(1);
        // W128 = ABS_POS_0, W44 = ABS_POS_1, W45 = ABS_POS_2, W46/47 = MACHINE_POSITION_1/2 (W1..W128 seulement)
        const int w[5] = { bridge->motPlc(128, 0), bridge->motPlc(44, 0), bridge->motPlc(45, 0),
                           bridge->motPlc(46, 0), bridge->motPlc(47, 0) };
        // Choix de la source : les deux échelles non nulles et de même valeur absolue (±5 %)
        if (std::fabs(dx) > 5.0 && std::fabs(dy) > 5.0) {
            const int pa[3][2] = { { 0, 1 }, { 1, 2 }, { 3, 4 } };
            for (int c = 0; c < 3; ++c) {
                const double sx = w[pa[c][0]] / dx, sy = w[pa[c][1]] / dy;
                const double ax = std::fabs(sx), ay = std::fabs(sy);
                if (ax > 0.1 && ay > 0.1 && std::fabs(ax - ay) < 0.05 * qMax(ax, ay)) {
                    if (source != c + 1) CrashHandler::journal(QString("Limite dynamique : source de position %1 choisie (echelle X %2, Y %3)").arg(c + 1).arg(sx).arg(sy));
                    source = c + 1; echelle[0] = sx; echelle[1] = sy;
                    // Source 3 = position machine en mm : échelle exactement ±1 (les
                    // mots entiers tronquent au mm, d'où 0,85 / 0,92 mesurés le 20/12)
                    if (source == 3) { echelle[0] = sx > 0 ? 1.0 : -1.0; echelle[1] = sy > 0 ? 1.0 : -1.0; }
                    break;
                }
            }
        }
        static QElapsedTimer depuisEnvoi;
        const bool pret = source != 0;
        if (!pret) {
            static QElapsedTimer t;
            if (!t.isValid() || t.elapsed() > 10000) {
                t.start();
                CrashHandler::journal(QString("Limite dynamique : pas de source de position (DRO X %1 Y %2 ; W128 W44 W45 W46 W47 = %3 %4 %5 %6 %7)")
                                          .arg(dx).arg(dy).arg(w[0]).arg(w[1]).arg(w[2]).arg(w[3]).arg(w[4]));
            }
        }
        if (pret && (!depuisEnvoi.isValid() || depuisEnvoi.elapsed() > 2000)) {
            depuisEnvoi.start();
            bool ok = true;
            for (int k = 0; k < 2; ++k) {
                const double a = g.cMin[k] * echelle[k], b = g.cMax[k] * echelle[k];
                ok &= bridge->ecrireSkinFlottant(4 + 2 * k, qMin(a, b));
                ok &= bridge->ecrireSkinFlottant(5 + 2 * k, qMax(a, b));
                ok &= bridge->ecrireSkinFlottant(8 + k, std::fabs(echelle[k]));
                ok &= bridge->ecrireSkinMot(3 + k, echelle[k] > 0 ? 1 : -1);
            }
            ok &= bridge->ecrireSkinMot(6, source);
            ok &= bridge->ecrireSkinMot(5, 1);
            static bool dejaDit = false;
            if (!ok || !dejaDit) {
                CrashHandler::journal(QString("Limite dynamique PLC : courses X %1/%2 Y %3/%4 mm, echelle %5 %6, source %7 -> %8")
                                          .arg(g.cMin[0]).arg(g.cMax[0]).arg(g.cMin[1]).arg(g.cMax[1])
                                          .arg(echelle[0]).arg(echelle[1]).arg(source).arg(ok ? "ok" : "ECHEC"));
                dejaDit = ok;
            }
        }
    }
    const int bloque = bridge->motPlc(127, 0);
    if (bloque > 0 && bloque != dernierBloque) {
        QStringList axes;
        if (bloque & 1) axes << "X";
        if (bloque & 2) axes << "Y";
        if (bloque & 4) axes << "Z";
        ajouterMessageCnc(TRF("EazyNC : limite dynamique axe %1 atteinte, mouvement tourné bloqué").arg(axes.join(", ")));
        CrashHandler::journal(QString("Limite dynamique atteinte : W127 = %1").arg(bloque));
    }
    if (bloque >= 0) dernierBloque = bloque;
}

bool MainWindow::plcRotActif()
{
    if (!bridge || !bridge->connecte() || !m_plcRotDemande) return false;
    // Diagnostic : état vu dans le PLC (W117 = voulu, W119 = coupure en cours)
    CrashHandler::journal(QString("Jog PLC : demande EazyNC oui, W116..W120 = %1 %2 %3 %4 %5")
                              .arg(bridge->motPlc(116)).arg(bridge->motPlc(117)).arg(bridge->motPlc(118))
                              .arg(bridge->motPlc(119)).arg(bridge->motPlc(120)));
    return true;
}

void MainWindow::jogPlc(int axe, int signe, bool presse)
{
    if (!presse) {                                         // relâché : on n'envoie plus rien
        if (axe == m_plcJogAxe && m_plcJogTimer) m_plcJogTimer->stop();
        if (axe == m_plcJogAxe) {
            CrashHandler::journal(QString("Jog PLC %1 relache : %2 mm envoyes").arg(QChar("XYZ"[axe])).arg(m_plcJogEnvoye, 0, 'f', 3));
            m_plcJogAxe = -1;
        }
        return;
    }
    if (modeInc) {                                         // INCR : un cran = un pas
        m_plcJogCrans[axe] += signe;
        bridge->jogPlc(axe, m_plcJogCrans[axe]);
        CrashHandler::journal(QString("Jog PLC %1%2 pas (x%3)").arg(QChar("XYZ"[axe])).arg(signe > 0 ? "+" : "-").arg(jogStep));
        return;
    }
    // CONT : on avance la cible tant que la touche est tenue, sans prendre
    // plus de 0,2 mm d'avance sur la machine, et jusqu'aux courses (marge 0,5 mm)
    const MachineGeo &g = MachineGeo::i();
    if (!g.prisOrigine || !g.coursesOk) {
        ajouterMessageCnc(TRF("EazyNC : jog refusé, courses machine inconnues (faire la POM)"));
        return;
    }
    const int no = bridge->wcsActif();
    double angleCnc = 0.0;
    if (no >= 1) bridge->lireAngleCsr(no, angleCnc);
    const OrigineEazy &o = OriginesStore::instance().at(qMax(1, no));
    const double a = qDegreesToRadians(o.rotInactive ? o.spcSuspendu : angleCnc);
    double u[3] = { 0, 0, 0 };
    if (axe == 0)      { u[0] =  std::cos(a); u[1] = std::sin(a); }
    else if (axe == 1) { u[0] = -std::sin(a); u[1] = std::cos(a); }
    else                 u[2] = 1.0;
    double lMax = 10000.0;
    for (int k = 0; k < 3; ++k) {
        u[k] *= signe;
        m_plcJogU[k] = u[k];
        m_plcJogDep[k] = bridge->getMachineDro(k);
        if (std::fabs(u[k]) < 1e-12) continue;
        const double lo = g.cMin[k] + 0.5, hi = g.cMax[k] - 0.5;
        lMax = qMin(lMax, ((u[k] > 0 ? hi : lo) - m_plcJogDep[k]) / u[k]);
    }
    if (lMax < 0.001) {
        ajouterMessageCnc(TRF("EazyNC : fin de course, jog %1 arrêté à 0,5 mm de la limite").arg(QChar("XYZ"[axe])));
        return;
    }
    m_plcJogAxe = axe; m_plcJogSigne = signe;
    m_plcJogMax = lMax;
    m_plcJogEnvoye = 0.0;
    m_plcJogBase = m_plcJogCrans[axe];
    m_plcJogMmCran = qMax(1, jogStep) * 0.001;
    m_plcJogV = (modeRapid ? 2000.0 : 500.0) / 60.0;      // mm/s
    m_plcJogT.start();
    if (!m_plcJogTimer) {
        m_plcJogTimer = new QTimer(this);
        connect(m_plcJogTimer, &QTimer::timeout, this, &MainWindow::ticJogPlc);
    }
    CrashHandler::journal(QString("Jog PLC %1%2 continu, %3 mm/min, max %4 mm")
                              .arg(QChar("XYZ"[axe])).arg(signe > 0 ? "+" : "-").arg(m_plcJogV * 60.0).arg(lMax, 0, 'f', 1));
    m_plcJogTimer->start(30);
}

void MainWindow::ticJogPlc()
{
    if (m_plcJogAxe < 0 || !bridge || !bridge->connecte()) { if (m_plcJogTimer) m_plcJogTimer->stop(); return; }
    const double dt = m_plcJogT.restart() / 1000.0;
    double fait = 0.0;                                     // chemin parcouru le long de la direction
    for (int k = 0; k < 3; ++k) fait += (bridge->getMachineDro(k) - m_plcJogDep[k]) * m_plcJogU[k];
    const double avanceMax = qMax(0.2, m_plcJogV * 0.1);
    double cible = qMin(m_plcJogEnvoye + m_plcJogV * qMin(dt, 0.1), m_plcJogMax);
    cible = qMin(cible, fait + avanceMax);
    if (cible <= m_plcJogEnvoye) return;
    m_plcJogEnvoye = cible;
    const int axe = m_plcJogAxe;
    m_plcJogCrans[axe] = m_plcJogBase + m_plcJogSigne * std::floor(m_plcJogEnvoye / m_plcJogMmCran);
    bridge->jogPlc(axe, m_plcJogCrans[axe]);
}

void MainWindow::jogAxe(int axe, int signe, bool presse)
{
    // Mode tourné par le PLC (20/12/2026) : jog CNC12 normal (VCP). Le PLC
    // voit la touche, la tourne de l'angle et déplace les axes lui-même,
    // comme pour le VCP, le clavier et les touches de la manivelle.
    const int s = signe > 0 ? 0 : 1;
    if (m_mpgTourne && m_mpgTourne->actif()) {          // la boucle de la manivelle tient CNC12
        if (presse) {
            if (modeInc) m_mpgTourne->pas(axe, signe * jogStep * 0.001);
            else ajouterMessageCnc(TRF("EazyNC : manivelle tournée active, jog continu indisponible (manivelle ou INCR)"));
        }
        return;
    }
    // 25/12/2026 : nos boutons de jog = le jog VCP de Centroid, exactement le
    // même chemin que le bouton Centroid (appui / relâché directs). La pièce
    // tournée est suivie par le PLC (mode rotation par le PLC), comme pour le VCP.
    {
        static const int codes[3][2] = {{VcpEvent::JOG_X_PLUS, VcpEvent::JOG_X_MINUS},
                                        {VcpEvent::JOG_Y_PLUS, VcpEvent::JOG_Y_MINUS},
                                        {VcpEvent::JOG_Z_PLUS, VcpEvent::JOG_Z_MINUS}};
        if (axe >= 0 && axe < 3) vcp->boutonVcp(codes[axe][s], presse, true);
        return;
    }
    if (presse) {
        // Décision sans interroger CNC12 (valeurs relues chaque seconde) : le bouton
        // s'allume tout de suite, le déplacement est préparé juste après.
        bool tourne = false;
        if (axe < 2 && !m_plcRotDemande && !modeMPG && Rot3DDialog::manuelActif() && m_cacheWcs >= 1) {
            const OrigineEazy &o = OriginesStore::instance().at(m_cacheWcs);
            tourne = std::fabs(o.rotInactive ? o.spcSuspendu : m_cacheAngle) > 1e-6;
        }
        m_jogParVcp[axe][s] = !tourne;
        if (tourne) {
            m_jogRelacheAvantEnvoi = false;
            QTimer::singleShot(15, this, [this, axe, signe] { jogTourne(axe, signe); });   // après le dessin du bouton
            return;
        }
    }
    if (!m_jogParVcp[axe][s]) {                           // jog tourné
        if (!presse) {
            if (m_jogContinu) {                           // continu : arrêt au relâché
                m_jogContinu = false;
                arreterJogContinu();
            } else m_jogRelacheAvantEnvoi = true;         // relâché avant l'envoi différé
        }
        return;
    }
    switch (axe * 2 + s) {
    case 0: vcp->jogXPlus(presse);  break;
    case 1: vcp->jogXMinus(presse); break;
    case 2: vcp->jogYPlus(presse);  break;
    case 3: vcp->jogYMinus(presse); break;
    case 4: vcp->jogZPlus(presse);  break;
    case 5: vcp->jogZMinus(presse); break;
    }
}

bool MainWindow::jogTourne(int axe, int signe)
{
    auto trace = [&](const QString &t) {
        CrashHandler::journal(QString("Jog tourne %1%2 : %3").arg(QChar("XY"[axe])).arg(signe > 0 ? "+" : "-").arg(t));
    };
    if (!Rot3DDialog::manuelActif() || !bridge || !bridge->connecte()) return false;
    const int no = bridge->wcsActif();
    if (no < 1) return false;
    double angleCnc = 0.0;
    bridge->lireAngleCsr(no, angleCnc);
    const OrigineEazy &o = OriginesStore::instance().at(no);
    const double angleMan = o.rotInactive ? o.spcSuspendu : angleCnc;   // angle que le jog doit suivre
    if (std::fabs(angleMan) < 1e-6) return false;                       // pièce droite : jog normal
    auto refus = [&](const QString &t) { trace(t); ajouterMessageCnc(QString::fromUtf8("EazyNC : ") + t); return true; };
    if (modeMPG) { trace("MPG actif -> jog CNC12"); return false; }   // manivelle : axes machine
    if (bridge->programmeEnCours()) { trace("CNC12 occupe (deplacement precedent)"); return true; }
    const MachineGeo &g = MachineGeo::i();
    if (!g.prisOrigine || !g.coursesOk)
        return refus(TRF("jog tourné refusé : courses machine inconnues (faire la POM)"));

    // Direction voulue, repère machine : axe de la pièce tourné de l'angle
    const double a = qDegreesToRadians(angleMan);
    const double ux = axe == 0 ? signe * std::cos(a) : -signe * std::sin(a);
    const double uy = axe == 0 ? signe * std::sin(a) :  signe * std::cos(a);
    // Fins de course dynamiques : longueur possible jusqu'à la marge
    const double marge = 0.5;
    const double m[2] = { bridge->getMachineDro(0), bridge->getMachineDro(1) };
    const double u[2] = { ux, uy };
    double lMax = 1000.0;
    for (int k = 0; k < 2; ++k) {
        if (std::fabs(u[k]) < 1e-12) continue;
        const double lo = g.cMin[k] + marge, hi = g.cMax[k] - marge;
        lMax = qMin(lMax, ((u[k] > 0 ? hi : lo) - m[k]) / u[k]);
    }
    // INCR : un pas (×1 = 0,001 mm, ×10 = 0,01 mm, ×100 = 0,1 mm) ; CONT : jusqu'à la limite
    const double voulu = modeInc ? jogStep * 0.001 : lMax;
    const double l = qMin(voulu, lMax);
    if (l < 0.0005) {
        const QString sens = QString("%1%2").arg(QChar("XY"[axe])).arg(signe > 0 ? "+" : QString::fromUtf8("−"));
        return refus(TRF("fin de course : jog tourné %1 arrêté à %2 mm de la limite").arg(sens).arg(QString::number(marge, 'f', 1).replace('.', ',')));
    }
    const double mx = ux * l, my = uy * l;
    // CNC12 tourne lui-même les déplacements programmés de son angle actif :
    // on lui donne le point d'arrivée dans son repère pièce (tourné), en
    // ABSOLU (G90) : si le mouvement est interrompu, aucun G91 ne traîne.
    const double c = qDegreesToRadians(angleCnc);
    const double cx =  mx * std::cos(c) + my * std::sin(c);
    const double cy = -mx * std::sin(c) + my * std::cos(c);
    const double wx = bridge->getWorkDro(0) + cx, wy = bridge->getWorkDro(1) + cy;
    const int f = modeInc ? 300 : (modeRapid ? 2000 : 500);
    // Petite macro G65 (et non une ligne IMD directe : CNC12 n'interrompt pas
    // une ligne IMD directe sur Cycle Cancel, essai du 04/12/2026)
    const QString chemin = QDir::toNativeSeparators(QCoreApplication::applicationDirPath() + "/eazync_jog.cnc");
    QFile fic(chemin);
    if (!fic.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) return true;
    fic.write(QString("IF #50001\nG90 G1 X%1 Y%2 F%3\n").arg(wx, 0, 'f', 5).arg(wy, 0, 'f', 5).arg(f).toLatin1());
    fic.close();
    const QString ligne = QString("G65 \"%1\"").arg(chemin);
    trace(QString("%1 angle %2 (CNC12 %3), machine %4 %5 -> dX %6 dY %7 (longueur %8, max %9) F%10")
              .arg(modeInc ? "pas" : "continu").arg(angleMan, 0, 'f', 4).arg(angleCnc, 0, 'f', 4)
              .arg(m[0], 0, 'f', 4).arg(m[1], 0, 'f', 4).arg(mx, 0, 'f', 5).arg(my, 0, 'f', 5)
              .arg(l, 0, 'f', 3).arg(lMax, 0, 'f', 3).arg(f));
    m_jogDemarre = false;
    const int rc = bridge->sendMdiCommand(ligne);
    Diagnostic::instance().commandeEnvoyee("jog tourne " + ligne, rc);
    if (rc != 0) return refus(TRF("jog tourné refusé par CNC12 (code %1) : CNC12 doit être sur son écran principal").arg(rc));
    if (!modeInc) {                                    // arrêt au relâché
        m_jogEnvoi.start();
        if (m_jogRelacheAvantEnvoi) arreterJogContinu();   // déjà relâché pendant la préparation
        else m_jogContinu = true;
    }
    else if (l < voulu) refus(TRF("fin de course : déplacement raccourci"));
    return true;
}

// Arrêt du jog tourné continu au relâché. CNC12 met ~1 s entre la
// commande IMD et le début du mouvement : un Cycle Cancel envoyé avant le
// départ est ignoré et le mouvement partirait jusqu'à la limite. On attend
// donc que le mouvement ait vraiment commencé (contrôle toutes les 50 ms,
// 3 s au plus) pour envoyer l'arrêt.
void MainWindow::arreterJogContinu()
{
    if (m_jogDemarre || (bridge && bridge->programmeEnCours())) {   // déjà parti : arrêt tout de suite
        vcp->cycleStop();
        CrashHandler::journal(QString("Jog tourne continu : arret immediat (%1 ms apres l'envoi)").arg(m_jogEnvoi.elapsed()));
        return;
    }
    auto *t = new QTimer(this);
    auto *depuis = new QElapsedTimer;
    depuis->start();
    connect(t, &QTimer::timeout, this, [this, t, depuis] {
        const bool enCours = m_jogDemarre || (bridge && bridge->programmeEnCours());
        // Pas en cours et envoyé il y a plus de 2,5 s : déjà parti et fini (limite atteinte)
        if (!enCours && m_jogEnvoi.isValid() && m_jogEnvoi.elapsed() > 2500) {
            CrashHandler::journal("Jog tourne continu : deja termine, pas d'arret");
            t->stop(); t->deleteLater(); delete depuis;
            return;
        }
        if (enCours || depuis->elapsed() > 3000) {
            vcp->cycleStop();                             // Cycle Cancel : freine et annule le reste
            CrashHandler::journal(QString("Jog tourne continu : arret (relache, %1 ms apres, %2)")
                                      .arg(depuis->elapsed()).arg(enCours ? "mouvement en cours" : "delai depasse"));
            t->stop(); t->deleteLater(); delete depuis;
        }
    });
    t->start(50);
}
