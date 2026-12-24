#include "MainWindow.h"
#include "crashhandler.h"
#include "tnc620theme.h"
#include "translator.h"
#include <QApplication>
#include "softkeyfleches.h"
#include <QSurfaceFormat>
#include <QSettings>
#include <QLocale>
#include <QTranslator>
#include <QLibraryInfo>
#include <QTimer>
#include <QIcon>
#include <QMessageBox>
#include <QPushButton>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QAbstractSpinBox>
#include <QLineEdit>

// Champs numériques façon TNC : quand on entre dans un champ à flèches
// (QSpinBox / QDoubleSpinBox), toute la valeur est sélectionnée, donc la
// première touche tapée la remplace (plus besoin d'effacer).
namespace {
class SelectionChampsNum : public QObject
{
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() == QEvent::FocusIn) {
            QAbstractSpinBox *sb = qobject_cast<QAbstractSpinBox *>(o);
            if (!sb) if (auto *le = qobject_cast<QLineEdit *>(o)) sb = qobject_cast<QAbstractSpinBox *>(le->parent());
            if (sb && !sb->isReadOnly())
                QTimer::singleShot(0, sb, [sb] { sb->selectAll(); });
        }
        return false;
    }
};
} // namespace

int main(int argc, char *argv[])
{
    CrashHandler::install();

    QSurfaceFormat fmt;
    // MSAA 8x : anti-aliasing matériel — lisse les arêtes (lignes
    // noires des contours, axes, trajectoires) sans coût CPU
    fmt.setSamples(8);
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(fmt);

    CrashHandler::log("QApplication creation...");
    QApplication a(argc, argv);
    installerIconesFleches(a);   // icônes des softkeys « < » / « > »
    a.installEventFilter(new SelectionChampsNum(&a));   // champs à flèches : valeur sélectionnée à l'entrée
    CrashHandler::log("QApplication OK");

    // ── Identite de l'application (pour QSettings) ──────────
    QApplication::setOrganizationName("EazyNC");
    QApplication::setApplicationName("EazyNC");

    // ── Systeme de traduction (.msg style Centroid CNC12) ───
    // Charge la langue sauvegardee ; au premier lancement : la langue de
    // Windows (français si Windows est en français, sinon anglais).
    {
        QSettings settings;
        const QString sys = QLocale::system().name().left(2).toLower();
        QString lang = settings.value("language",
                                      sys == QLatin1String("fr") ? QStringLiteral("fr") : QStringLiteral("en")).toString();
        // Variable d'environnement EAZYNC_LANG (ex. « en ») : langue forcée pour
        // cette session, sans toucher au réglage enregistré (essais, démonstration)
        const QByteArray envLang = qgetenv("EAZYNC_LANG");
        if (!envLang.isEmpty()) lang = QString::fromLatin1(envLang).trimmed().toLower();
        if (!Translator::instance().init(lang)) {
            CrashHandler::log("Translator: eazync.msg introuvable - "
                              "interface en francais sans traduction.");
        } else {
            CrashHandler::log("Translator OK");
        }
        installerTraductionAuto();        // écrans traduits automatiquement (hors français)

        // Boutons standard de Qt (Oui / Non / Annuler, Ouvrir, Enregistrer…)
        // dans la langue choisie : traductions de Qt livrées à côté de
        // l'exe (dossier translations), sinon celles de l'installation Qt
        if (lang != QLatin1String("en")) {
            auto *qtTr = new QTranslator(&a);
            const QString ici = QCoreApplication::applicationDirPath() + QStringLiteral("/translations");
            const QString qtDir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
            if (qtTr->load(QStringLiteral("qt_") + lang, ici)            // fichier fait par windeployqt
                || qtTr->load(QStringLiteral("qtbase_") + lang, ici)
                || qtTr->load(QStringLiteral("qtbase_") + lang, qtDir))
                a.installTranslator(qtTr);
            else
                delete qtTr;
        }
    }

    // Theme TNC 620 — palette officielle Heidenhain
    // Couleurs extraites de heidenhain640_theme RPM + startup_1024x768.bmp
    // Fond: #D6D6D6  Bordure: #737373  Selection: #0000FF
    // Police: TNC640Global (placer TNC640Global.ttf a cote de EazyNC.exe)
    applyTnc620Theme(a);
    a.setWindowIcon(QIcon(QStringLiteral(":/icons/eazysmartnc.png")));   // fenetre + barre des taches

#ifdef WITH_CENTROID_API
    // CNC12 pas encore lancé : on demande avant de le lancer (programmer sans machine)
    if (!QSettings("EazyNC", "EazyNC").value("liaison/horsLigne", false).toBool()
        && !CentroidBridgeWrapper::cnc12Lance()) {
        QMessageBox q(QMessageBox::Question, QStringLiteral("EazySmartNC"),
                      TRF("CNC12 n'est pas lancé.\n\nLancer CNC12 pour piloter la machine, ou travailler hors ligne "
                          "(programmation, simulation et G-code seulement) ?"), QMessageBox::NoButton);
        QPushButton *bLancer = q.addButton(TRF("Lancer CNC12"), QMessageBox::AcceptRole);
        QPushButton *bHors   = q.addButton(TRF("Hors ligne"), QMessageBox::RejectRole);
        q.setDefaultButton(bLancer);
        q.setEscapeButton(bLancer);
        q.setStyleSheet("QPushButton{min-width:160px;min-height:44px;font-size:12pt;}");
        q.exec();
        if (q.clickedButton() == bHors) a.setProperty("horsLigneSession", true);
    }
#endif

    CrashHandler::log("MainWindow creation...");
    MainWindow w;
    CrashHandler::log("MainWindow OK");

    w.show();
    CrashHandler::log("show() OK - entree boucle evenements");
#ifndef QT_DEBUG
    // Session précédente terminée anormalement : on le dit, et on montre le journal
    if (CrashHandler::plantagePrecedent()) {
        QTimer::singleShot(1500, &w, [&w]{
            QMessageBox mb(&w);
            mb.setIcon(QMessageBox::Warning);
            mb.setWindowTitle("EazyNC");
            mb.setText(QString::fromUtf8("EazyNC s'est fermé anormalement la dernière fois."));
            mb.setInformativeText(QString::fromUtf8(
                "Le journal de cette session est gardé dans le dossier « journaux » d'EazyNC :\n%1\n\n"
                "Envoyez-le avec une description de ce que vous faisiez : il aide à trouver la cause.")
                .arg(QDir::toNativeSeparators(CrashHandler::journalPrecedent())));
            QPushButton *ouvrir = mb.addButton(QString::fromUtf8("Ouvrir le dossier"), QMessageBox::ActionRole);
            mb.addButton(QMessageBox::Ok);
            mb.exec();
            if (mb.clickedButton() == ouvrir)
                QDesktopServices::openUrl(QUrl::fromLocalFile(CrashHandler::dossierJournaux()));
        });
    }
#endif
    const int r = a.exec();
    CrashHandler::fin();
    return r;
}