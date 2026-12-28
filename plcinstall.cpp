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
    m_cbJog = ajout(TRF("Jog par le PLC et manivelle en 3D ROT"),
                    TRF("Trois avances ×1 / ×10 / ×100 prises dans la config CNC12 (tortue = ×1, lièvre = ×100). "
                        "Avec une rotation de pièce (3D ROT), le jog et la manivelle suivent les axes de la pièce."),
                    !premier && jogPlc());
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
        etat = TRF("Le PLC EazySmartNC complet (avec le jog 3D ROT) est installé. Réinstaller seulement après un "
                   "nouveau Wizard, une nouvelle version d'EazySmartNC, ou pour changer de PLC.");
    else if (plcEazyInstalle())
        etat = TRF("Le PLC EazySmartNC sécurité est installé (sans le jog 3D ROT). Pour le jog 3D ROT : cocher la case, "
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
    bool lance = false;
#ifdef WITH_CENTROID_API
    lance = CentroidBridgeWrapper::cnc12Lance();
#endif
    if (lance) {
        QMessageBox::information(this, windowTitle(),
            m_obligatoire
                ? TRF("CNC12 est ouvert. Fermez CNC12, puis cliquez à nouveau sur « Installer le PLC ».")
                : TRF("CNC12 est ouvert. Fermez CNC12 (EazySmartNC peut rester ouvert), puis revenez ici : "
                      "Configuration > CNC12 > PLC EazySmartNC. Vos choix sont enregistrés."));
        if (!m_obligatoire) { m_choix = Garde; accept(); }
        return;
    }
    const QString bat = QDir(dossierPlc()).filePath("INSTALLER_PLC_EAZYNC.bat");
    CrashHandler::journal("PLC EazySmartNC : installeur lance " + bat);
    // 28/12/2026 : le dossier de CNC12 est passé à l'installeur (C:\cncm, C:\cncr…)
    QProcess p;
    p.setProgram(QStringLiteral("cmd.exe"));
    // 28/12/2026 : PLC « securite » (démarrage, ou case jog 3D ROT décochée) ou « complet »
    const QString variante = (!m_obligatoire && m_cbJog->isChecked()) ? QStringLiteral("complet")
                                                                       : QStringLiteral("securite");
    p.setNativeArguments(QStringLiteral("/c start \"PLC EazySmartNC\" \"%1\" \"%2\" %3")
                             .arg(QDir::toNativeSeparators(bat), Cnc12::dossierNatif(), variante));
    CrashHandler::journal("PLC EazySmartNC : variante " + variante);
    CrashHandler::journal("PLC EazySmartNC : dossier CNC12 " + Cnc12::dossierNatif());
    if (!p.startDetached()) {
        QMessageBox::warning(this, windowTitle(),
            TRF("L'installeur n'a pas pu être lancé :\n%1\nLancez-le à la main (double-clic).")
                .arg(QDir::toNativeSeparators(bat)));
        if (!m_obligatoire) { m_choix = Garde; accept(); }
        return;
    }
    m_lance = true;
    m_choix = Installe;
    QMessageBox::information(this, windowTitle(),
        TRF("L'installeur est lancé dans une fenêtre noire. Suivez-la : quand elle devient verte, coupez "
            "la carte Acorn, attendez la fin du compteur (30 s) et remettez la carte.\n\n"
            "EazySmartNC va se fermer. Relancez-le ensuite : il lancera CNC12."));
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
