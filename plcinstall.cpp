#include "cnc12dossier.h"
#include "plcinstall.h"
#include "mpgtourne.h"
#include "translator.h"
#include "crashhandler.h"
#ifdef WITH_CENTROID_API
#include "modules/centroid_api/centroidbridgewrapper.h"
#endif
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSettings>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QMessageBox>
#include <QUrl>
#include <QProcess>
#include <QDateTime>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDirIterator>
#include <QStackedWidget>
#include <QPlainTextEdit>
#include <QCryptographicHash>
#include <QTimer>

namespace {
const char *CLE_FEU = "plc/feuVert";
const char *CLE_STOP = "plc/stopManivelle";
const char *CLE_BROCHE = "plc/brocheMdi";

QSettings reglages() { return QSettings("EazyNC", "EazyNC"); }

// Valeurs gardées en mémoire (lues toutes les 200 ms par le feu vert)
int s_feu = -1, s_stop = -1, s_broche = -1;
bool lire(int &cache, const char *cle)
{
    if (cache < 0) cache = reglages().value(cle, true).toBool() ? 1 : 0;
    return cache == 1;
}
void ecrire(int &cache, const char *cle, bool on)
{
    cache = on ? 1 : 0;
    reglages().setValue(cle, on);
}
} // namespace

bool PlcInstall::jogPlc()        { return MpgTourne::reglageAuto(); }
// 28/12/2026 : toujours en marche (sécurité) ; la case est grisée
bool PlcInstall::feuVert()       { return true; }
bool PlcInstall::stopManivelle() { return lire(s_stop, CLE_STOP); }
bool PlcInstall::brocheMdi()     { return lire(s_broche, CLE_BROCHE); }

QString PlcInstall::dossierPlc()
{
    // Version distribuée : <EazyNC>\plc ; en développement : D:\EazyNC\plc,
    // quelques dossiers au-dessus de l'exe (build\...\debug)
    QDir d(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 5; ++i) {
        if (QFile::exists(d.filePath("plc/INSTALLER_PLC_EAZYNC.bat"))) return d.filePath("plc");
        if (!d.cdUp()) break;
    }
    return QString();
}

bool PlcInstall::cnc12Present()
{
    // 28/12/2026 : le PLC EazySmartNC est fait sur le PLC Acorn fraisage. Celui de
    // CNC12 Router (acorn_router_plc.src) est le même hors zones du Wizard
    // (même empreinte v5.42.10) : il est proposé aussi. Pas sur le tour.
    if (!QFile::exists(Cnc12::chemin("mpucomp.exe"))) return false;
    if (Cnc12::estFraisage()) return QFile::exists(Cnc12::chemin("acorn_mill_plc.src"));
    if (Cnc12::estRouter())   return QFile::exists(Cnc12::chemin("acorn_router_plc.src"));
    return false;
}

namespace {
// plc.map de CNC12, relu seulement s'il a changé (lu souvent : jog)
const QByteArray &planPlc()
{
    static QDateTime vu;
    static QByteArray t;
    const QFileInfo fi(Cnc12::chemin("plc.map"));
    const QDateTime m = fi.exists() ? fi.lastModified() : QDateTime();
    if (m == vu && vu.isValid()) return t;
    vu = m;
    t.clear();
    QFile f(fi.filePath());
    if (f.open(QIODevice::ReadOnly)) t = f.readAll();
    return t;
}
} // namespace

bool PlcInstall::plcEazyInstalle()
{
    // 28/12/2026 : il faut le bloc du Départ protégé (battement + refus), présent
    // dans les deux PLC (sécurité et complet) ; un ancien PLC EazyNC sans lui
    // (jog seul) est à réinstaller
    const QByteArray &t = planPlc();
    return t.contains("EzVieLu_FW") && t.contains("EzDepartRefuse_M");
}

bool PlcInstall::plcRotInstalle()
{
    // PLC complet : jog par le PLC et manivelle en 3D ROT
    return plcEazyInstalle() && planPlc().contains("EzRotWant_W");
}

bool PlcInstall::plcCompletAncien()
{
    // 01/01/2027 : le PLC complet du 30/12/2026 lit le pas x1 du Wizard
    // (paramètre 40) ; l'ancien supposait 0,01 mm et refuse un pas plus fin
    return plcRotInstalle() && !planPlc().contains("EzResMax_FW");
}

bool PlcInstall::obligatoire()
{
    // Tour ou autre CNC12 : pas de PLC EazySmartNC, rien à imposer
    if (!cnc12Present()) return false;
    if (!plcEazyInstalle()) return true;
    // Déjà là (installé à la main, ou repris d'un report CNC12) : ses fonctions
    // sont allumées comme après une installation par la fenêtre (27/12/2026 :
    // sinon le jog par le PLC restait éteint)
    QSettings s = reglages();
    if (!s.value("plc/propose", false).toBool()) {
        MpgTourne::setReglageAuto(plcRotInstalle());
        s.setValue("plc/propose", true);
    }
    return false;
}

PlcInstall::PlcInstall(bool premier, QWidget *parent) : QDialog(parent), m_obligatoire(premier)
{
    setWindowTitle(TRF("PLC EazySmartNC"));
    setMinimumWidth(640);
    auto *v = new QVBoxLayout(this);
    v->setSpacing(10);

    auto *titre = new QLabel(premier ? TRF("Le PLC EazySmartNC est nécessaire pour piloter la machine")
                                     : TRF("PLC EazySmartNC : fonctions et installation"), this);
    QFont f = titre->font(); f.setPointSize(f.pointSize() + 4); f.setBold(true); titre->setFont(f);
    v->addWidget(titre);

    auto *intro = new QLabel(TRF(
        "Le PLC EazySmartNC est le PLC d'origine de votre Acorn (fraisage ou Router) avec un bloc EazySmartNC en plus. "
        "Votre câblage (Wizard : arrêt d'urgence, fins de course, broche…) est gardé, et votre PLC actuel "
        "est sauvegardé avant. Cochez les fonctions que vous voulez : une fonction décochée reste éteinte, "
        "CNC12 garde alors son fonctionnement d'origine. Les cases se changent plus tard dans "
        "Configuration > CNC12."), this);
    intro->setWordWrap(true);
    v->addWidget(intro);
    if (premier) {
        auto *pq = new QLabel(TRF(
            "Pourquoi : avec le PLC d'origine, un Départ cycle de la manivelle, du pupitre ou du VCP de CNC12 "
            "lance le programme chargé dans CNC12, même quand EazySmartNC est sur la page MDI ou Manuel. "
            "Le PLC EazySmartNC le bloque. Sans lui, EazySmartNC ne pilote pas la machine : "
            "il reste possible de travailler hors ligne (programmation, simulation, G-code)."), this);
        pq->setWordWrap(true);
        pq->setStyleSheet("color:#b3261e;font-weight:bold;");
        v->addWidget(pq);
    }

    QLabel *derniereAide = nullptr;
    auto ajout = [&](const QString &texte, const QString &aide, bool on) {
        auto *cb = new QCheckBox(texte, this);
        QFont fb = cb->font(); fb.setBold(true); cb->setFont(fb);
        cb->setChecked(on);
        v->addWidget(cb);
        auto *l = new QLabel(aide, this);
        l->setWordWrap(true);
        l->setContentsMargins(26, 0, 0, 4);
        l->setStyleSheet("color:#555;");
        v->addWidget(l);
        derniereAide = l;
        return cb;
    };
    m_cbJog = ajout(TRF("Jog par le PLC (×1 / ×10 / ×100)"),
                    TRF("Trois avances ×1 / ×10 / ×100 prises dans la config CNC12 (tortue = ×1, lièvre = ×100). "
                        "Le jog et la manivelle restent en axes machine, même avec une rotation de pièce (3D ROT)."),
                    // 29/12/2026 : cochée seulement si le PLC complet est VRAIMENT installé
                    // (avant : le réglage enregistré, cochée alors que le PLC sécurité était en place)
                    !premier && jogPlc() && plcRotInstalle());
    // 28/12/2026 : au démarrage, seulement le PLC « sécurité » ; le jog 3D ROT
    // (PLC complet) se choisit plus tard dans Configuration > CNC12
    if (premier) { m_cbJog->hide(); derniereAide->hide(); }
    else derniereAide->setText(derniereAide->text() + " " +
        TRF("Coché : « Installer » met le PLC complet ; décoché : le PLC sécurité seul (Départ protégé, broche MDI, Stop)."));
    m_cbFeu = ajout(TRF("Départ cycle protégé"),
                    TRF("Le Départ cycle (manivelle, clavier, VCP de CNC12) ne lance le programme que depuis la page "
                        "Exécution. Ailleurs, il fait ce que ferait le Départ de la page (ligne MDI, message de "
                        "changement d'outil…). EazySmartNC fermé : CNC12 redevient normal. Toujours en marche."),
                    true);
    m_cbFeu->setEnabled(false);
    m_cbStop = ajout(TRF("Stop de la manivelle pendant un programme : pause et choix"),
                     TRF("Le Stop de la manivelle, du clavier ou du pupitre fait d'abord une pause ; EazySmartNC "
                         "propose Stop interne (reprise possible) ou Dégagement manuel. Un 2e Stop = arrêt."),
                     stopManivelle());
    m_cbBroche = ajout(TRF("Broche gardée en route après une ligne MDI"),
                       TRF("Un M3 / M4 en MDI garde la broche en route après la ligne (CNC12 la couperait). "
                           "Coupée par M5, Arrêt broche, Stop ou arrêt d'urgence."),
                       brocheMdi());

    m_etat = new QLabel(this);
    m_etat->setWordWrap(true);
    m_etat->setTextFormat(Qt::RichText);
    QString etat;
    if (Cnc12::present() && !Cnc12::estFraisage() && !Cnc12::estRouter())
        etat = TRF("%1 détecté (%2) : le PLC EazySmartNC est fait pour le PLC Acorn fraisage ou Router, "
                   "il n'est pas proposé ici. Le jog et la manivelle restent ceux de CNC12.")
                   .arg(Cnc12::nomVersion(), Cnc12::dossierNatif());
    else if (!cnc12Present())
        etat = TRF("CNC12 (Acorn fraisage ou Router) n'est pas trouvé dans %1 : installation impossible ici.").arg(Cnc12::dossierNatif());
    else if (dossierPlc().isEmpty())
        etat = TRF("Dossier « plc » introuvable à côté d'EazySmartNC : installation impossible.");
    else if (plcRotInstalle())
        etat = TRF("Le PLC EazySmartNC complet (avec le jog par le PLC) est installé. Réinstaller seulement après un "
                   "nouveau Wizard, une nouvelle version d'EazySmartNC, ou pour changer de PLC.");
    else if (plcEazyInstalle())
        etat = TRF("Le PLC EazySmartNC sécurité est installé (sans le jog par le PLC). Pour le jog par le PLC : cocher la case, "
                   "puis Réinstaller.");
    else
        etat = TRF("Le PLC d'origine est en place. Pour installer : CNC12 fermé, puis coupure de la carte "
                   "Acorn 30 s quand l'installeur le demande.");
    m_etat->setText("<i>" + etat.toHtmlEscaped() + "</i>");
    v->addWidget(m_etat);

    auto *h = new QHBoxLayout;
    h->addStretch(1);
    auto *bInstaller = new QPushButton(plcEazyInstalle() ? TRF("Réinstaller le PLC") : TRF("Installer le PLC"), this);
    bInstaller->setMinimumSize(170, 44);
    bInstaller->setEnabled(cnc12Present() && !dossierPlc().isEmpty());
    bInstaller->setDefault(true);
    if (premier) {
        // 28/12/2026 : pas de « Plus tard » : Quitter, Hors ligne ou Installer
        auto *bQuitter = new QPushButton(TRF("Quitter"), this);
        auto *bHors = new QPushButton(TRF("Hors ligne"), this);
        for (QPushButton *b : { bQuitter, bHors }) b->setMinimumSize(170, 44);
        h->addWidget(bQuitter);
        h->addWidget(bHors);
        connect(bQuitter, &QPushButton::clicked, this, [this] { m_choix = Quitter; reject(); });
        connect(bHors, &QPushButton::clicked, this, [this] { enregistrer(); m_choix = HorsLigne; accept(); });
    } else {
        auto *bGarder = new QPushButton(TRF("Enregistrer"), this);
        bGarder->setMinimumSize(170, 44);
        h->addWidget(bGarder);
        connect(bGarder, &QPushButton::clicked, this, [this] { enregistrer(); m_choix = Garde; accept(); });
    }
    h->addWidget(bInstaller);
    v->addLayout(h);

    connect(bInstaller, &QPushButton::clicked, this, [this] { enregistrer(); installer(); });
}

void PlcInstall::enregistrer()
{
    if (!m_obligatoire) MpgTourne::setReglageAuto(m_cbJog->isChecked());
    ecrire(s_feu, CLE_FEU, true);
    ecrire(s_stop, CLE_STOP, m_cbStop->isChecked());
    ecrire(s_broche, CLE_BROCHE, m_cbBroche->isChecked());
    CrashHandler::journal(QString("PLC EazySmartNC : jog %1, feu vert %2, stop manivelle %3, broche MDI %4")
                              .arg(m_cbJog->isChecked()).arg(m_cbFeu->isChecked())
                              .arg(m_cbStop->isChecked()).arg(m_cbBroche->isChecked()));
}

void PlcInstall::installer()
{
    // 28/12/2026 : assistant pas à pas dans EazySmartNC (plus de fenêtre noire) :
    // préparation, fermer CNC12, installation, couper la carte 30 s, la rallumer
    const bool complet = !m_obligatoire && m_cbJog->isChecked();
    CrashHandler::journal(QString("PLC EazySmartNC : assistant, variante %1, dossier %2")
                              .arg(complet ? "complet" : "securite", Cnc12::dossierNatif()));
    PlcAssistant as(complet, m_obligatoire, this);
    if (as.exec() != QDialog::Accepted || !as.reussi()) return;   // rien n'a changé : on reste ici
    m_lance = true;
    m_choix = Installe;
    accept();
}

// ─────────────────────────────────────────────────────────────
//  28/12/2026 : report d'origine de la machine (idée de Jb). Avant le PLC
//  EazySmartNC, chaque machine garde sa sauvegarde : le report CNC12 donné par
//  l'utilisateur + une copie des fichiers de CNC12 de ce jour-là.
// ─────────────────────────────────────────────────────────────
QString PlcInstall::dossierSauvegarde()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/Sauvegarde machine");
}

bool PlcInstall::reportFourni()
{
    const QString r = reglages().value("machine/report").toString();
    return !r.isEmpty() && QFile::exists(r);
}

bool PlcInstall::sauvegarderReport(const QString &zip, QString *erreur)
{
    QFile f(zip);
    if (!f.open(QIODevice::ReadOnly)) { *erreur = TRF("Le fichier ne s'ouvre pas."); return false; }
    // Un report CNC12 est un zip qui contient la config et le PLC de la machine
    // (noms de fichiers en clair dans le zip)
    const QByteArray t = f.readAll();
    f.close();
    if (!t.startsWith("PK") || !t.contains("cncmcfg.xml") || !t.contains("mpu.plc")) {
        *erreur = TRF("Ce fichier n'est pas un report CNC12 (zip fait par CNC12 : Utility > Create Report).");
        return false;
    }
    // 28/12/2026 : le report doit venir du même CNC12 (fraisage ou Router)
    const bool repRouter = t.contains("acorn_router_plc.src");
    const bool repMill = t.contains("acorn_mill_plc.src");
    if ((Cnc12::estRouter() && !repRouter && repMill) || (Cnc12::estFraisage() && !repMill && repRouter)) {
        *erreur = TRF("Ce report vient de %1, mais EazySmartNC est réglé sur %2 (%3). Donnez le report de %2.")
                      .arg(repRouter ? QStringLiteral("CNC12 Router") : TRF("CNC12 fraisage"),
                           Cnc12::nomVersion(), Cnc12::dossierNatif());
        return false;
    }
    const QString date = QDateTime::currentDateTime().toString("yyyy-MM-dd_HH-mm-ss");
    QDir d(dossierSauvegarde());
    const QString sous = QStringLiteral("avant EazySmartNC ") + date;
    if (!d.mkpath(sous)) { *erreur = TRF("Impossible de créer le dossier %1.").arg(QDir::toNativeSeparators(d.filePath(sous))); return false; }
    QDir ds(d.filePath(sous));
    const QString copie = ds.filePath(QFileInfo(zip).fileName());
    if (!QFile::copy(zip, copie)) { *erreur = TRF("Impossible de copier le report dans %1.").arg(QDir::toNativeSeparators(ds.path())); return false; }
    // Fichiers de CNC12 tels qu'ils sont aujourd'hui (config, paramètres, PLC,
    // outils, origines, macros) : une deuxième sauvegarde, sans rien demander
    int n = 0;
    if (Cnc12::present()) {
        ds.mkpath("fichiers CNC12/system");
        const QStringList filtres = {"*.xml", "*.src", "*.plc", "*.map", "*.sym", "*.txt", "*.dat", "*.mac", "*.tbl", "*.ini", "*.job"};
        const QStringList dossiers = {Cnc12::dossier(), Cnc12::chemin("system")};
        for (int k = 0; k < dossiers.size(); ++k) {
            QDir src(dossiers[k]);
            for (const QFileInfo &fi : src.entryInfoList(filtres, QDir::Files)) {
                if (fi.size() > 20 * 1024 * 1024) continue;
                const QString dest = ds.filePath(QStringLiteral("fichiers CNC12/") + (k ? "system/" : "") + fi.fileName());
                if (QFile::copy(fi.filePath(), dest)) ++n;
            }
        }
    }
    QFile lis(ds.filePath(QStringLiteral("LISEZMOI.txt")));
    if (lis.open(QIODevice::WriteOnly | QIODevice::Text)) {
        lis.write(QString::fromUtf8(
            "Sauvegarde de la machine avant EazySmartNC (%1)\n"
            "- %2 : le report CNC12 donné au premier lancement. Pour revenir en arrière :\n"
            "  CNC12 > Utility > Restore Report (ou le Wizard), puis choisir ce fichier.\n"
            "- fichiers CNC12 : copie des fichiers de %3 ce jour-là (%4 fichiers).\n\n"
            "Machine backup before EazySmartNC (%1)\n"
            "- %2: the CNC12 report given on first start. To go back: CNC12 > Utility >\n"
            "  Restore Report (or the Wizard), then choose this file.\n"
            "- fichiers CNC12: copy of the %3 files on that day (%4 files).\n")
            .arg(date, QFileInfo(zip).fileName(), Cnc12::dossierNatif()).arg(n).toUtf8());
        lis.close();
    }
    reglages().setValue("machine/report", copie);
    CrashHandler::journal(QString("Report d'origine sauvegarde : %1 (+ %2 fichiers CNC12)").arg(copie).arg(n));
    return true;
}

bool PlcInstall::demanderReport(bool *horsLigne)
{
    for (;;) {
        QMessageBox q(QMessageBox::Warning, QStringLiteral("EazySmartNC"),
                      TRF("Veuillez fournir le report d'origine de votre machine pour pouvoir utiliser les fonctions "
                          "machine du logiciel."), QMessageBox::NoButton);
        q.setInformativeText(TRF(
            "Avant de toucher à votre machine (PLC EazySmartNC), EazySmartNC garde une sauvegarde de départ : votre "
            "report CNC12 et une copie des fichiers de CNC12, dans le dossier « Sauvegarde machine ».\n\n"
            "Pour faire le report : CNC12 > Utility > Create Report. CNC12 en garde aussi un par semaine dans "
            "son dossier « reportbackup ».\n\n"
            "Sans report, EazySmartNC marche seulement hors ligne (programmation, simulation, G-code)."));
        QPushButton *bChoisir = q.addButton(TRF("Choisir le report…"), QMessageBox::AcceptRole);
        QPushButton *bHors = q.addButton(TRF("Hors ligne"), QMessageBox::NoRole);
        QPushButton *bQuitter = q.addButton(TRF("Quitter"), QMessageBox::RejectRole);
        q.setDefaultButton(bChoisir);
        q.setEscapeButton(bQuitter);
        q.setStyleSheet("QPushButton{min-width:170px;min-height:44px;font-size:12pt;}");
        q.exec();
        if (q.clickedButton() == bHors) { *horsLigne = true; return false; }
        if (q.clickedButton() != bChoisir) { *horsLigne = false; return false; }
        QString depart = Cnc12::chemin("reportbackup");
        if (!QDir(depart).exists()) depart = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
        const QString zip = QFileDialog::getOpenFileName(nullptr, TRF("Report d'origine de la machine"), depart,
                                                         TRF("Report CNC12 (*.zip)"));
        if (zip.isEmpty()) continue;
        QString err;
        if (sauvegarderReport(zip, &err)) {
            QMessageBox::information(nullptr, QStringLiteral("EazySmartNC"),
                TRF("Report sauvegardé dans :\n%1").arg(QDir::toNativeSeparators(dossierSauvegarde())));
            return true;
        }
        QMessageBox::warning(nullptr, QStringLiteral("EazySmartNC"), err);
    }
}


// ═════════════════════════════════════════════════════════════
//  Assistant d'installation du PLC (28/12/2026, demandé par Jb : guider
//  l'utilisateur pour CNC12 et la carte, comme on l'a fait ensemble)
// ═════════════════════════════════════════════════════════════
namespace {
const char *EMPREINTE_V54210 = "696ae487457fb83f3ac31f794daa1f22b48ff4797eb29198fbf1e874fc990d15";

QString fichierSrcMachine()
{
    return Cnc12::chemin(Cnc12::estRouter() ? "acorn_router_plc.src" : "acorn_mill_plc.src");
}

// Même calcul que fusion_plc_eazync.ps1 : SHA-256 du PLC sans les zones du Wizard
bool plcDOrigine(const QString &src)
{
    QFile f(src);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QString t = QString::fromLatin1(f.readAll()).remove('\r');
    QStringList res;
    bool dedans = false;
    for (const QString &l : t.split('\n')) {
        if (l.contains("#wizardregion")) { dedans = true; res << l; continue; }
        if (dedans && l.contains("#endregion")) dedans = false;
        if (!dedans) res << l;
    }
    const QByteArray h = QCryptographicHash::hash(res.join('\n').toLatin1(), QCryptographicHash::Sha256).toHex();
    return h == EMPREINTE_V54210;
}

bool fichierContient(const QString &chemin, const char *texte)
{
    QFile f(chemin);
    return f.open(QIODevice::ReadOnly) && f.read(4096).contains(texte);
}

bool cnc12Ouvert()
{
#ifdef WITH_CENTROID_API
    return CentroidBridgeWrapper::cnc12Lance();
#else
    return false;
#endif
}

QLabel *texte(const QString &t, QWidget *parent, bool gros = false)
{
    auto *l = new QLabel(t, parent);
    l->setWordWrap(true);
    l->setTextFormat(Qt::RichText);
    if (gros) l->setStyleSheet("font-size:13pt;font-weight:bold;");
    return l;
}
} // namespace

PlcAssistant::PlcAssistant(bool complet, bool demarrage, QWidget *parent) : QDialog(parent), m_complet(complet)
{
    setWindowTitle(TRF("Installation du PLC EazySmartNC"));
    setMinimumSize(720, 480);
    auto *v = new QVBoxLayout(this);
    m_titre = new QLabel(this);
    QFont f = m_titre->font(); f.setPointSize(f.pointSize() + 5); f.setBold(true); m_titre->setFont(f);
    v->addWidget(m_titre);
    m_pages = new QStackedWidget(this);
    v->addWidget(m_pages, 1);

    // ── 1. Préparation ──────────────────────────────────────
    {
        auto *w = new QWidget; auto *l = new QVBoxLayout(w);
        l->addWidget(texte(TRF("<b>Machine à l'arrêt, arrêt d'urgence enfoncé.</b> La carte Acorn reste allumée "
                               "pour l'instant. Rien ne bougera pendant l'installation."), w, true));
        l->addWidget(texte(TRF("Ce que l'installation va faire : garder une copie de votre PLC actuel, fabriquer le "
                               "PLC EazySmartNC avec le câblage de VOTRE Wizard (arrêt d'urgence, fins de course, "
                               "broche…), le vérifier, puis le mettre en place. Si quelque chose ne va pas, rien "
                               "n'est changé."), w));
        // État de la machine (ce qu'on a vérifié ensemble sur le report de Jb)
        QStringList etat;
        etat << TRF("✔ CNC12 : %1 (%2).").arg(Cnc12::nomVersion(), Cnc12::dossierNatif());
        const QString src = fichierSrcMachine();
        const bool origine = plcDOrigine(src);
        etat << (origine ? TRF("✔ PLC d'origine de CNC12 v5.42.10.")
                         : TRF("⚠ Votre PLC n'est pas celui de CNC12 v5.42.10 d'origine (autre version de CNC12, ou "
                               "PLC déjà modifié). Votre câblage du Wizard est gardé, mais des modifications faites à "
                               "la main en dehors du Wizard seraient perdues."));
        if (PlcInstall::plcEazyInstalle())
            etat << TRF("ℹ Un PLC EazySmartNC est déjà en place : il sera remplacé.");
        // Marques exactes écrites par Configuration > Programmes (une macro de
        // l'utilisateur peut parler d'EazySmartNC dans ses commentaires : vu chez Jb)
        if (fichierContient(Cnc12::chemin("mfunc6.mac"), "; Ecrit par EazySmartNC"))
            etat << TRF("ℹ Pour information : la macro M6 d'EazySmartNC est en place (installée avant, dans "
                        "Configuration > Programmes). L'installation du PLC n'y touche pas.");
        if (fichierContient(Cnc12::chemin("system/park.mac"), "ecrite par EazyNC"))
            etat << TRF("ℹ Pour information : la Position repos d'EazySmartNC (park.mac) est en place. "
                        "L'installation du PLC n'y touche pas.");
        if (!PlcInstall::reportFourni())
            etat << TRF("⚠ Pas de report d'origine sauvegardé.");
        auto *le = texte(etat.join("<br>"), w);
        le->setStyleSheet(origine ? "color:#2f6b4f;" : "color:#b3261e;");
        l->addWidget(le);
        if (!origine) {
            m_cbForcer = new QCheckBox(TRF("J'ai compris, je continue quand même"), w);
            l->addWidget(m_cbForcer);
            connect(m_cbForcer, &QCheckBox::toggled, this, [this] { majBoutons(); });
        }
        l->addStretch(1);
        m_pages->addWidget(w);
    }
    // ── 2. Fermer CNC12 ─────────────────────────────────────
    {
        auto *w = new QWidget; auto *l = new QVBoxLayout(w);
        l->addWidget(texte(TRF("<b>Fermez CNC12.</b> La carte Acorn reste allumée."), w, true));
        l->addWidget(texte(TRF("Le PLC ne peut pas être changé pendant que CNC12 tourne. EazySmartNC peut rester "
                               "ouvert."), w));
        m_etatCnc = texte(QString(), w, true);
        l->addWidget(m_etatCnc);
        auto *b = new QPushButton(TRF("Fermer CNC12"), w);
        b->setMinimumSize(200, 44);
        connect(b, &QPushButton::clicked, this, [] {
#ifdef WITH_CENTROID_API
            CentroidBridgeWrapper::fermerCnc12();
#endif
        });
        auto *h = new QHBoxLayout; h->addWidget(b); h->addStretch(1); l->addLayout(h);
        l->addStretch(1);
        m_pages->addWidget(w);
    }
    // ── 3. Installation ─────────────────────────────────────
    {
        auto *w = new QWidget; auto *l = new QVBoxLayout(w);
        m_etatInst = texte(TRF("<b>Installation en cours…</b> Ne touchez pas à la carte."), w, true);
        l->addWidget(m_etatInst);
        m_journal = new QPlainTextEdit(w);
        m_journal->setReadOnly(true);
        l->addWidget(m_journal, 1);
        m_pages->addWidget(w);
    }
    // ── 4. Couper la carte 30 s ─────────────────────────────
    {
        auto *w = new QWidget; auto *l = new QVBoxLayout(w);
        l->addWidget(texte(TRF("<b>Coupez l'alimentation de la carte Acorn.</b>"), w, true));
        l->addWidget(texte(TRF("La carte charge son PLC à la mise sous tension : il faut la couper complètement "
                               "(pas seulement l'arrêt d'urgence), puis attendre 30 secondes. Appuyez sur le bouton "
                               "quand la carte est coupée."), w));
        m_compte = texte(QString(), w, true);
        l->addWidget(m_compte);
        m_bCoupee = new QPushButton(TRF("La carte est coupée : démarrer les 30 s"), w);
        m_bCoupee->setMinimumSize(320, 44);
        connect(m_bCoupee, &QPushButton::clicked, this, [this] {
            m_bCoupee->setEnabled(false);
            m_reste = 30;
            m_compte->setText(TRF("Attendez : %1 s").arg(m_reste));
            m_minuteur.start(1000);
        });
        connect(&m_minuteur, &QTimer::timeout, this, [this] {
            if (--m_reste > 0) { m_compte->setText(TRF("Attendez : %1 s").arg(m_reste)); return; }
            m_minuteur.stop();
            m_compte->setText(TRF("C'est bon : passez à l'étape suivante."));
            majBoutons();
        });
        auto *h = new QHBoxLayout; h->addWidget(m_bCoupee); h->addStretch(1); l->addLayout(h);
        l->addStretch(1);
        m_pages->addWidget(w);
    }
    // ── 5. Rallumer la carte ────────────────────────────────
    {
        auto *w = new QWidget; auto *l = new QVBoxLayout(w);
        l->addWidget(texte(TRF("<b>Rallumez la carte Acorn.</b>"), w, true));
        l->addWidget(texte(TRF("Attendez une dizaine de secondes que ses voyants soient fixes, puis appuyez sur "
                               "Suivant. Ne lancez pas CNC12 vous-même : c'est EazySmartNC qui le lance."), w));
        l->addStretch(1);
        m_pages->addWidget(w);
    }
    // ── 6. Terminé ──────────────────────────────────────────
    {
        auto *w = new QWidget; auto *l = new QVBoxLayout(w);
        l->addWidget(texte(complet ? TRF("<b>Le PLC EazySmartNC complet est installé.</b>")
                                   : TRF("<b>Le PLC EazySmartNC sécurité est installé.</b>"), w, true));
        // 28/12/2026 (Jb) : on lance EazySmartNC, pas CNC12 : c'est EazySmartNC qui lance CNC12
        l->addWidget(texte((demarrage
                ? TRF("Appuyez sur Terminer : EazySmartNC continue son démarrage et lance CNC12 (ne lancez pas "
                      "CNC12 vous-même).")
                : TRF("Appuyez sur Terminer : EazySmartNC se ferme. Relancez ensuite EazySmartNC : c'est lui qui "
                      "lance CNC12 (ne lancez pas CNC12 vous-même).")) + "<br><br>" +
            TRF("Au premier essai, gardez la main sur l'arrêt d'urgence.<br><br>Pour revenir au PLC d'avant : "
                               "REMETTRE_PLC_ORIGINE.bat dans le dossier plc d'EazySmartNC (CNC12 fermé), puis couper la carte 30 s."), w));
        l->addStretch(1);
        m_pages->addWidget(w);
    }

    auto *h = new QHBoxLayout;
    m_bAnnuler = new QPushButton(TRF("Annuler"), this);
    m_bSuivant = new QPushButton(TRF("Suivant"), this);
    for (QPushButton *b : { m_bAnnuler, m_bSuivant }) b->setMinimumSize(170, 44);
    m_bSuivant->setDefault(true);
    h->addWidget(m_bAnnuler); h->addStretch(1); h->addWidget(m_bSuivant);
    v->addLayout(h);
    connect(m_bAnnuler, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_bSuivant, &QPushButton::clicked, this, [this] {
        const int i = m_pages->currentIndex();
        if (i == m_pages->count() - 1) { accept(); return; }
        allerA(i + 1);
    });
    connect(&m_veille, &QTimer::timeout, this, [this] { majBoutons(); });
    m_veille.start(500);
    allerA(0);
}

void PlcAssistant::allerA(int i)
{
    m_pages->setCurrentIndex(i);
    static const char *titres[] = {"1/6  Préparation", "2/6  Fermer CNC12", "3/6  Installation",
                                   "4/6  Couper la carte", "5/6  Rallumer la carte", "6/6  Terminé"};
    m_titre->setText(trf(QString::fromUtf8(titres[i])));
    if (i == 2) QTimer::singleShot(100, this, [this] { installerPlc(); });
    majBoutons();
}

void PlcAssistant::majBoutons()
{
    const int i = m_pages->currentIndex();
    bool ok = true;
    if (i == 0) ok = !m_cbForcer || m_cbForcer->isChecked();
    if (i == 1) {
        const bool ouvert = cnc12Ouvert();
        m_etatCnc->setText(ouvert ? TRF("<span style='color:#b3261e'>CNC12 est encore ouvert.</span>")
                                  : TRF("<span style='color:#2f6b4f'>✔ CNC12 est fermé.</span>"));
        ok = !ouvert;
    }
    if (i == 2) ok = m_reussi;
    if (i == 3) ok = !m_minuteur.isActive() && !m_bCoupee->isEnabled();
    m_bSuivant->setEnabled(ok);
    m_bSuivant->setText(i == m_pages->count() - 1 ? TRF("Terminer") : TRF("Suivant"));
    // Après l'installation, on ne revient plus en arrière : le PLC est en place
    m_bAnnuler->setEnabled(i < 2 || (i == 2 && !m_enCours && !m_reussi));
}

void PlcAssistant::journal(const QString &t)
{
    m_journal->appendPlainText(t);
    CrashHandler::journal("PLC assistant : " + t);
    QCoreApplication::processEvents();
}

void PlcAssistant::installerPlc()
{
    m_enCours = true;
    majBoutons();
    auto echec = [this](const QString &pourquoi) {
        m_enCours = false;
        m_etatInst->setText(TRF("<span style='color:#b3261e'><b>Échec : rien n'a été changé.</b></span> %1")
                                .arg(pourquoi.toHtmlEscaped()));
        journal(pourquoi);
        majBoutons();
    };
    const QString C = Cnc12::dossier();
    const QString src = QFileInfo(fichierSrcMachine()).fileName();
    const QString ez = QFileInfo(src).completeBaseName() + "_eazync.src";
    const QString modele = QDir(PlcInstall::dossierPlc()).filePath(m_complet ? "acorn_mill_plc_eazync.src"
                                                                 : "acorn_mill_plc_eazync_securite.src");
    if (!QFile::exists(Cnc12::chemin(src))) return echec(TRF("%1 introuvable dans %2.").arg(src, Cnc12::dossierNatif()));
    if (!QFile::exists(modele)) return echec(TRF("Modèle du PLC introuvable : %1").arg(QDir::toNativeSeparators(modele)));
    if (cnc12Ouvert()) return echec(TRF("CNC12 est ouvert."));

    // 1. Sauvegarde du PLC en place (la première fois seulement : la vraie origine)
    QDir sauve(C + "/sauvegarde_plc_eazync");
    if (!QFile::exists(sauve.filePath("mpu.plc"))) {
        sauve.mkpath(".");
        for (const QString &n : {src, QStringLiteral("mpu.plc"), QStringLiteral("mpu.sym"), QStringLiteral("mpu.dbg"),
                                 QStringLiteral("plc.map"), QStringLiteral("xplc.sym"), QStringLiteral("plcmsg.txt")})
            if (QFile::exists(Cnc12::chemin(n))) QFile::copy(Cnc12::chemin(n), sauve.filePath(n));
        journal(TRF("PLC en place sauvegardé dans %1").arg(QDir::toNativeSeparators(sauve.path())));
    } else {
        journal(TRF("Sauvegarde déjà faite : %1").arg(QDir::toNativeSeparators(sauve.path())));
    }
    // 2. Câblage du Wizard repris dans le PLC EazySmartNC
    QProcess ps;
    ps.start("powershell", {"-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                            QDir::toNativeSeparators(QDir(PlcInstall::dossierPlc()).filePath("fusion_plc_eazync.ps1")),
                            QDir::toNativeSeparators(Cnc12::chemin(src)), QDir::toNativeSeparators(modele),
                            QDir::toNativeSeparators(Cnc12::chemin(ez))});
    while (!ps.waitForFinished(100)) QCoreApplication::processEvents();
    journal(QString::fromLocal8Bit(ps.readAll()).trimmed());
    if (ps.exitStatus() != QProcess::NormalExit || ps.exitCode() == 1)
        return echec(TRF("Le câblage de votre Wizard n'a pas pu être repris."));
    // 3. Compilation (le PLC en place n'est remplacé que si elle réussit)
    QFile::remove(Cnc12::chemin("mpu_eazync.plc"));
    QProcess mc;
    mc.setWorkingDirectory(C);
    mc.start(Cnc12::chemin("mpucomp.exe"), {ez, "mpu_eazync.plc"});
    while (!mc.waitForFinished(100)) QCoreApplication::processEvents();
    const QString log = QString::fromLocal8Bit(mc.readAll());
    QFile lf(sauve.filePath("compile_log.txt"));
    if (lf.open(QIODevice::WriteOnly)) { lf.write(log.toLocal8Bit()); lf.close(); }
    if (!log.contains("Compilation successful") || !QFile::exists(Cnc12::chemin("mpu_eazync.plc"))) {
        journal(log.right(2000));
        return echec(TRF("La compilation du PLC a échoué (journal : %1).")
                         .arg(QDir::toNativeSeparators(sauve.filePath("compile_log.txt"))));
    }
    journal(TRF("Compilation réussie."));
    // 4. Mise en place
    QFile::remove(Cnc12::chemin("mpu.plc"));
    if (!QFile::copy(Cnc12::chemin("mpu_eazync.plc"), Cnc12::chemin("mpu.plc"))) {
        // ne doit pas arriver : on remet l'ancien
        QFile::copy(sauve.filePath("mpu.plc"), Cnc12::chemin("mpu.plc"));
        return echec(TRF("mpu.plc n'a pas pu être remplacé (ancien PLC remis)."));
    }
    m_enCours = false;
    m_reussi = PlcInstall::plcEazyInstalle();
    if (!m_reussi) return echec(TRF("Le PLC EazySmartNC n'est pas reconnu après la compilation."));
    m_etatInst->setText(TRF("<span style='color:#2f6b4f'><b>✔ PLC installé.</b></span> Passez à l'étape suivante."));
    majBoutons();
}

// 28/12/2026 (Jb) : fraisage ou Router ? Détecté tout seul ; si les deux sont
// installés sur le PC (et aucun lancé ni choisi), on demande.
bool PlcInstall::choisirCnc12(bool *horsLigne)
{
    *horsLigne = false;
    if (!Cnc12::dossierChoisi().isEmpty() || cnc12Ouvert()) return true;
    QStringList ds = Cnc12::dossiersInstalles();
    ds.removeAll(QStringLiteral("C:/cnct"));
    if (ds.size() < 2) return true;
    QMessageBox q(QMessageBox::Question, QStringLiteral("EazySmartNC"),
                  TRF("Deux CNC12 sont installés sur ce PC. Lequel pilote votre machine ?"), QMessageBox::NoButton);
    q.setInformativeText(TRF("Le choix se change plus tard dans Configuration > Liaison CNC12 > Dossier de CNC12."));
    QPushButton *bMill = q.addButton(TRF("Fraisage (Mill)") + QStringLiteral("\nC:\\cncm"), QMessageBox::AcceptRole);
    QPushButton *bRouter = q.addButton(QStringLiteral("Router\nC:\\cncr"), QMessageBox::AcceptRole);
    QPushButton *bHors = q.addButton(TRF("Hors ligne"), QMessageBox::NoRole);
    QPushButton *bQuitter = q.addButton(TRF("Quitter"), QMessageBox::RejectRole);
    q.setEscapeButton(bQuitter);
    q.setStyleSheet("QPushButton{min-width:200px;min-height:60px;font-size:12pt;padding:4px 10px;}");
    q.exec();
    if (q.clickedButton() == bHors) { *horsLigne = true; return false; }
    if (q.clickedButton() != bMill && q.clickedButton() != bRouter) return false;
    Cnc12::definirDossier(q.clickedButton() == bRouter ? QStringLiteral("C:/cncr") : QStringLiteral("C:/cncm"));
    Cnc12::recalculer();
    CrashHandler::journal("Demarrage : CNC12 choisi " + Cnc12::dossierNatif());
    return true;
}

// ── Vitesses du jog continu voulues par l'utilisateur (30/12/2026) ─────────
static int s_versionJog = 0;
double PlcInstall::jogContinu(int i)
{
    if (i < 0 || i > 2) return 0.0;
    static const char *cles[3] = { "jog/continuX1", "jog/continuX10", "jog/continuX100" };
    return QSettings("EazyNC", "EazyNC").value(cles[i], 0.0).toDouble();
}
void PlcInstall::setJogContinu(int i, double mmMin)
{
    if (i < 0 || i > 2) return;
    static const char *cles[3] = { "jog/continuX1", "jog/continuX10", "jog/continuX100" };
    QSettings("EazyNC", "EazyNC").setValue(cles[i], qMax(0.0, mmMin));
    ++s_versionJog;
}
int PlcInstall::versionJog() { return s_versionJog; }
