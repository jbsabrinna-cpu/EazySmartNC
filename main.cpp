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

    CrashHandler::log("MainWindow creation...");
    MainWindow w;
    CrashHandler::log("MainWindow OK");

    w.show();
    CrashHandler::log("show() OK - entree boucle evenements");
    return a.exec();
}