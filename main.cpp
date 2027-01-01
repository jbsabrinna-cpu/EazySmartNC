#include <QDebug>
#include <QDateTime>
#include <QStandardPaths>
#include <QKeyEvent>
#include "plcinstall.h"
#include "majversion.h"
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
#include <QComboBox>
#include <QAbstractItemView>
#include <QScrollArea>
#include <QCheckBox>
#include <QRadioButton>
#include <QTabWidget>
#include <algorithm>
#include <QDoubleSpinBox>
#include <QSpinBox>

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
// Molette (01/01/2027) : faire défiler une page ou un tableau ne doit
// jamais changer une valeur. Les listes déroulantes ignorent la molette
// (on les ouvre d'un clic) ; les champs à flèches ne la prennent que
// quand on a cliqué dedans. Sinon la molette part au parent (défilement).
class MoletteSansChangement : public QObject
{
public:
    using QObject::QObject;
protected:
    // Champ à flèches ou liste déroulante visé par l'événement (ou son texte)
    static QWidget *champ(QWidget *w)
    {
        if (!w) return nullptr;
        if (qobject_cast<QComboBox *>(w) || qobject_cast<QAbstractSpinBox *>(w)) return w;
        if (qobject_cast<QLineEdit *>(w)) {
            QWidget *p = w->parentWidget();
            if (qobject_cast<QAbstractSpinBox *>(p) || qobject_cast<QComboBox *>(p)) return p;
            // texte ouvert dans une case de tableau
            for (QWidget *a = p; a; a = a->parentWidget())
                if (qobject_cast<QAbstractItemView *>(a)) return w;
        }
        return nullptr;
    }
    // Gauche / droite : onglet précédent / suivant, ou sortir du bloc, selon
    // le premier parent qui sait le faire (navGauche / navDroite)
    static bool naviguer(QWidget *c, bool gauche)
    {
        for (QWidget *a = c->parentWidget(); a; a = a->parentWidget()) {
            const int idx = a->metaObject()->indexOfMethod(gauche ? "navGauche()" : "navDroite()");
            if (idx < 0) continue;
            bool fait = false;
            QMetaObject::invokeMethod(a, gauche ? "navGauche" : "navDroite", Qt::DirectConnection,
                                      Q_RETURN_ARG(bool, fait));
            if (fait) return true;
        }
        return false;
    }
    // ── Champ suivant / précédent dans l'ordre de l'écran (01/01/2027) ──
    //  Ligne par ligne de haut en bas, puis de gauche à droite, dans la page
    //  visible du formulaire (onglet, page qui défile, fenêtre). L'ordre de
    //  tabulation de Qt suivait l'ordre de création des champs : dans le bloc
    //  filetage il sautait des cases et partait direct dans « fichier ».
    static bool estChampSaisie(QWidget *w)
    {
        if (!w || !w->isVisible() || !w->isEnabled() || !(w->focusPolicy() & Qt::TabFocus)) return false;
        if (qobject_cast<QAbstractSpinBox *>(w) || qobject_cast<QComboBox *>(w)
            || qobject_cast<QCheckBox *>(w) || qobject_cast<QRadioButton *>(w)) return true;
        if (auto *le = qobject_cast<QLineEdit *>(w)) {
            QWidget *p = le->parentWidget();
            return !(qobject_cast<QAbstractSpinBox *>(p) || qobject_cast<QComboBox *>(p));
        }
        return false;
    }
    static QWidget *racineFormulaire(QWidget *w)
    {
        for (QWidget *a = w->parentWidget(); a; a = a->parentWidget()) {
            QWidget *p = a->parentWidget();
            if (p && p->parentWidget() && qobject_cast<QTabWidget *>(p->parentWidget())) return a;   // page d'onglet
            if (p && p->parentWidget() && qobject_cast<QScrollArea *>(p->parentWidget())) return a;  // page qui défile
            if (a->isWindow()) return a;
        }
        return w->window();
    }
    static bool allerChamp(QWidget *w, bool suivant)
    {
        QWidget *racine = racineFormulaire(w);
        QList<QWidget *> champs;
        for (QWidget *c : racine->findChildren<QWidget *>())
            if (estChampSaisie(c)) champs << c;
        if (!champs.contains(w)) champs << w;
        auto pos = [racine](QWidget *c){ return c->mapTo(racine, QPoint(0, 0)); };
        std::sort(champs.begin(), champs.end(), [&](QWidget *a, QWidget *b) {
            const QPoint pa = pos(a), pb = pos(b);
            const int tol = qMax(6, qMin(a->height(), b->height()) / 2);
            if (std::abs((pa.y() + a->height() / 2) - (pb.y() + b->height() / 2)) > tol) return pa.y() < pb.y();
            return pa.x() < pb.x();
        });
        const int i = champs.indexOf(w);
        const int j = suivant ? i + 1 : i - 1;
        if (i < 0 || j < 0 || j >= champs.size()) return true;          // bout du formulaire : on reste
        QWidget *cible = champs[j];
        cible->setFocus(suivant ? Qt::TabFocusReason : Qt::BacktabFocusReason);
        for (QWidget *a = cible->parentWidget(); a; a = a->parentWidget())
            if (auto *sa = qobject_cast<QScrollArea *>(a)) { sa->ensureWidgetVisible(cible, 20, 30); break; }
        return true;
    }

    static QAbstractItemView *vueParent(QWidget *c)
    {
        for (QWidget *a = c ? c->parentWidget() : nullptr; a; a = a->parentWidget())
            if (auto *v = qobject_cast<QAbstractItemView *>(a)) return v;
        return nullptr;
    }
    bool eventFilter(QObject *o, QEvent *e) override
    {
        // Pages qui défilent : la zone de défilement ne prend jamais le clavier,
        // les flèches restent pour passer d'un champ à l'autre (01/01/2027)
        if (e->type() == QEvent::Polish) {
            if (auto *sa = qobject_cast<QScrollArea *>(o)) sa->setFocusPolicy(Qt::NoFocus);
            return false;
        }
        if (e->type() != QEvent::Wheel && e->type() != QEvent::KeyPress) return false;
        QWidget *w = qobject_cast<QWidget *>(o);
        if (e->type() == QEvent::KeyPress && w && w == QApplication::focusWidget() && !vueParent(w)) {
            auto *ke = static_cast<QKeyEvent *>(e);
            const int k = ke->key();
            const bool tab = (k == Qt::Key_Tab && ke->modifiers() == Qt::NoModifier)
                          || k == Qt::Key_Backtab;
            bool formulaire = false;
            for (QWidget *a = w->parentWidget(); a; a = a->parentWidget())
                if (a->inherits("UnitEditor") || a->inherits("BlkFormWidget") || a->inherits("ConfigPage")) { formulaire = true; break; }
            if (formulaire && estChampSaisie(w)) {
                if (tab) return allerChamp(w, k == Qt::Key_Tab);
                // texte simple d'un bloc : haut / bas comme les champs à cote
                if (qobject_cast<QLineEdit *>(w) && (ke->modifiers() == Qt::NoModifier || ke->modifiers() == Qt::KeypadModifier)
                    && (k == Qt::Key_Up || k == Qt::Key_Down))
                    return allerChamp(w, k == Qt::Key_Down);
            }
        }
        QWidget *c = champ(w);
        // cases à cocher / boutons radio d'un formulaire : haut / bas = champ suivant
        if (!c && e->type() == QEvent::KeyPress
            && (qobject_cast<QCheckBox *>(w) || qobject_cast<QRadioButton *>(w)) && !vueParent(w)) {
            auto *ke = static_cast<QKeyEvent *>(e);
            if (ke->modifiers() == Qt::NoModifier && (ke->key() == Qt::Key_Up || ke->key() == Qt::Key_Down)) {
                return allerChamp(w, ke->key() == Qt::Key_Down);
            }
            return false;
        }
        if (!c) return false;
        if (e->type() == QEvent::Wheel) {
            // 01/01/2027 (Jb) : la molette ne change JAMAIS une cote, même
            // dans un champ où l'on a cliqué : elle fait défiler la page.
            if (QWidget *p = c->parentWidget()) QCoreApplication::sendEvent(p, e);
            return true;
        }
        // Flèches (01/01/2027, Jb) : haut / bas = champ précédent / suivant
        // du formulaire (plus de +1 / -1 sur la cote) ; gauche / droite au
        // bord du texte = onglet précédent / suivant ou sortir du bloc.
        auto *ke = static_cast<QKeyEvent *>(e);
        if (ke->modifiers() != Qt::NoModifier && ke->modifiers() != Qt::KeypadModifier) return false;
        if (auto *cb = qobject_cast<QComboBox *>(c)) if (cb->view() && cb->view()->isVisible()) return false;
        const int k = ke->key();
        // Champ ouvert dans un tableau (table d'outils…) : les flèches valident
        // et passent à la case voisine, comme dans le tableau lui-même
        if (QAbstractItemView *vue = vueParent(c)) {
            if (o != c && qobject_cast<QLineEdit *>(o) == nullptr) return false;
            bool partir = (k == Qt::Key_Up || k == Qt::Key_Down);
            if (k == Qt::Key_Left || k == Qt::Key_Right) {
                QLineEdit *le = qobject_cast<QLineEdit *>(w);
                if (!le) le = c->findChild<QLineEdit *>();
                if (!le) partir = true;
                else {
                    const int n = le->text().size();
                    const bool tout = le->hasSelectedText() && le->selectedText().size() >= n;
                    partir = tout || (!le->hasSelectedText() &&
                             (k == Qt::Key_Left ? le->cursorPosition() == 0 : le->cursorPosition() == n));
                }
            }
            if (!partir) return false;
            vue->setFocus(Qt::OtherFocusReason);           // valide la case (l'éditeur se ferme)
            QKeyEvent fl(QEvent::KeyPress, k, Qt::NoModifier);
            QCoreApplication::sendEvent(vue, &fl);
            return true;
        }
        if (k == Qt::Key_Up || k == Qt::Key_Down) {
            if (o != c) return false;                        // une seule fois (champ, pas son texte)
            return allerChamp(c, k == Qt::Key_Down);
        }
        if (k == Qt::Key_Left || k == Qt::Key_Right) {
            QLineEdit *le = qobject_cast<QLineEdit *>(w);
            if (!le) le = c->findChild<QLineEdit *>();
            bool auBord = true;
            if (le && !le->isReadOnly()) {
                // préfixe (« + ») et suffixe (« mm ») d'un champ à cote : hors saisie
                int pre = 0, suf = 0;
                if (auto *d = qobject_cast<QDoubleSpinBox *>(c)) { pre = d->prefix().size(); suf = d->suffix().size(); }
                else if (auto *i = qobject_cast<QSpinBox *>(c))  { pre = i->prefix().size(); suf = i->suffix().size(); }
                const int n = le->text().size();
                const bool tout = le->hasSelectedText() && le->selectionStart() <= pre
                               && le->selectionStart() + le->selectedText().size() >= n - suf;
                auBord = tout || (!le->hasSelectedText() &&
                         (k == Qt::Key_Left ? le->cursorPosition() <= pre
                                            : le->cursorPosition() >= n - suf));
            }
            if (!auBord) return false;
            if (o != c && qobject_cast<QLineEdit *>(o) && c != o) {
                // événement vu sur le texte : on navigue une fois ici
                return naviguer(c, k == Qt::Key_Left);
            }
            return naviguer(c, k == Qt::Key_Left);
        }
        return false;
    }
};
} // namespace


// ── Chronomètre des événements (25/12/2026) ─────────────────────────────
// Trouve ce qui tient le programme : chaque événement traité (minuterie,
// dessin, souris…) est chronométré ; toutes les 5 s le journal donne les
// plus gros consommateurs. Seul le niveau le plus haut est compté.
#include <QElapsedTimer>
#include <QHash>
#include <QPointer>
#include <QTimer>
#include <QWidget>
#include <algorithm>
class AppChrono : public QApplication
{
public:
    using QApplication::QApplication;
    bool notify(QObject *o, QEvent *e) override
    {
        if (m_prof++ > 0) { const bool r = QApplication::notify(o, e); --m_prof; return r; }
        // l'objet peut être détruit pendant l'événement (deleteLater…) : garde
        const QPointer<QObject> garde(o);
        const int type = int(e->type());
        QElapsedTimer c; c.start();
        const bool r = QApplication::notify(o, e);
        --m_prof;
        const qint64 us = c.nsecsElapsed() / 1000;
        if (us > 2000 && garde) {                         // on ne garde que ce qui dépasse 2 ms
            QString cle = QString::fromLatin1(o->metaObject()->className());
            if (!o->objectName().isEmpty()) cle += "#" + o->objectName();
            if (auto *tm = qobject_cast<QTimer *>(o)) cle += QString(" %1ms").arg(tm->interval());
            if (o->parent()) cle += QString(" dans ") + o->parent()->metaObject()->className();
            for (QObject *p = o->parent(); p; p = p->parent())
                if (!p->objectName().isEmpty()) { cle += "#" + p->objectName(); break; }
            cle += QString(" (evt %1)").arg(type);
            Cumul &x = m_cumul[cle]; x.us += us; ++x.n; x.maxi = qMax(x.maxi, us);
        }
        if (!m_bilan.isValid()) m_bilan.start();
        if (m_bilan.elapsed() > 5000 && !m_cumul.isEmpty()) {
            m_bilan.restart();
            QList<QPair<qint64, QString>> l;
            for (auto it = m_cumul.cbegin(); it != m_cumul.cend(); ++it)
                l.append({it->us, QString("%1 ms en %2 fois (maxi %3 ms) : %4")
                                     .arg(it->us / 1000).arg(it->n).arg(it->maxi / 1000).arg(it.key())});
            std::sort(l.begin(), l.end(), [](auto &a, auto &b) { return a.first > b.first; });
            QString s = "Chrono 5 s, plus gros :";
            for (int i = 0; i < qMin(6, int(l.size())); ++i) s += "\n      " + l[i].second;
            CrashHandler::log(s);
            m_cumul.clear();
        }
        return r;
    }
private:
    struct Cumul { qint64 us = 0, n = 0, maxi = 0; };
    QHash<QString, Cumul> m_cumul;
    QElapsedTimer m_bilan;
    int m_prof = 0;
};

// 27/12/2026 : Ctrl+Maj+F12 = capture de la fenêtre active (guides, captures du forum)
// dans D:/EazyNC/captures si ce dossier de dev existe, sinon Images/EazySmartNC
class CaptureEcran : public QObject
{
public:
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() == QEvent::KeyPress) {
            auto *k = static_cast<QKeyEvent *>(e);
            if (k->key() == Qt::Key_F12 && (k->modifiers() & Qt::ControlModifier) && (k->modifiers() & Qt::ShiftModifier)
                && !k->isAutoRepeat()) {
                QWidget *w = QApplication::activeWindow();
                if (w) {
                    QString dir = QDir(QStringLiteral("D:/EazyNC")).exists()
                        ? QStringLiteral("D:/EazyNC/captures")
                        : QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + QStringLiteral("/EazySmartNC");
                    QDir().mkpath(dir);
                    const QString f = dir + QDateTime::currentDateTime().toString("/'capture_'yyyy-MM-dd_HH-mm-ss-zzz'.png'");
                    w->grab().save(f, "PNG");
                    qInfo().noquote() << "[CAPTURE]" << f;
                }
                return true;
            }
        }
        return QObject::eventFilter(o, e);
    }
};

// 29/12/2026 : au démarrage, les questions (CNC12, report, PLC, « Avec la
// machine / Hors ligne ») s'ouvraient parfois DERRIÈRE Qt Creator ou CNC12 :
// EazySmartNC semblait bloqué. Tant que la fenêtre principale n'est pas
// affichée, chaque fenêtre modale qui apparaît est mise au premier plan
// (posée au-dessus de tout un instant, puis rendue normale) et clignote dans
// la barre des tâches. Pas d'AttachThreadInput (gel si CNC12 ne répond pas).
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
static void questionsDevant(QApplication &a, QTimer *&t)
{
    t = new QTimer(&a);
    t->setInterval(300);
    QObject::connect(t, &QTimer::timeout, &a, [] {
        QWidget *m = QApplication::activeModalWidget();
        if (!m || !m->isVisible()) return;
        if (m->property("eazyDevant").toBool()) return;
        m->setProperty("eazyDevant", true);
        CrashHandler::log(QStringLiteral("Demarrage : question au premier plan : %1").arg(m->windowTitle()));
        m->raise();
        m->activateWindow();
#ifdef Q_OS_WIN
        HWND h = reinterpret_cast<HWND>(m->winId());
        SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
        SetForegroundWindow(h);
        BringWindowToTop(h);
        FLASHWINFO fi{ sizeof(FLASHWINFO), h, FLASHW_ALL | FLASHW_TIMERNOFG, 3, 0 };
        FlashWindowEx(&fi);
        // rendue normale 1,5 s plus tard : elle reste devant sans gêner ensuite
        QTimer::singleShot(1500, m, [h] {
            SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        });
#endif
    });
    t->start();
}

// 30/12/2026 : une seule instance d'EazySmartNC. Un double clic sur l'icône
// de la barre des tâches en ouvrait parfois deux : deux EazySmartNC qui lancent
// et pilotent le même CNC12. La deuxième ramène la première devant et s'arrête.
#ifdef Q_OS_WIN
static HANDLE s_mutexInstance = nullptr;
struct ChercheFenetre { DWORD pidMoi; wchar_t exe[MAX_PATH]; HWND trouvee; };
static BOOL CALLBACK chercherAutreInstance(HWND h, LPARAM lp)
{
    auto *c = reinterpret_cast<ChercheFenetre*>(lp);
    if (!IsWindowVisible(h) || GetWindow(h, GW_OWNER)) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(h, &pid);
    if (!pid || pid == c->pidMoi) return TRUE;
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return TRUE;
    wchar_t chemin[MAX_PATH] = {0}; DWORD n = MAX_PATH;
    const bool ok = QueryFullProcessImageNameW(p, 0, chemin, &n);
    CloseHandle(p);
    if (!ok) return TRUE;
    const wchar_t *a = wcsrchr(chemin, L'\\'), *b = wcsrchr(c->exe, L'\\');
    if (_wcsicmp(a ? a + 1 : chemin, b ? b + 1 : c->exe) != 0) return TRUE;
    c->trouvee = h;
    return FALSE;
}
// vrai : une autre instance tourne déjà (elle a été ramenée devant)
static bool autreInstanceDejaLancee()
{
    s_mutexInstance = CreateMutexW(nullptr, TRUE, L"Local\\EazySmartNC_une_seule_instance");
    if (!s_mutexInstance || GetLastError() != ERROR_ALREADY_EXISTS) return false;
    ChercheFenetre c{ GetCurrentProcessId(), {0}, nullptr };
    GetModuleFileNameW(nullptr, c.exe, MAX_PATH);
    EnumWindows(chercherAutreInstance, reinterpret_cast<LPARAM>(&c));
    if (c.trouvee) {
        if (IsIconic(c.trouvee)) ShowWindow(c.trouvee, SW_RESTORE);
        SetForegroundWindow(c.trouvee);   // lancé par l'utilisateur : Windows nous laisse faire
    }
    return true;
}
#endif

int main(int argc, char *argv[])
{
    CrashHandler::install();
#ifdef Q_OS_WIN
    if (autreInstanceDejaLancee()) {
        CrashHandler::log("Une autre instance d'EazySmartNC tourne deja : elle est ramenee devant, celle-ci s'arrete");
        return 0;
    }
#endif

    QSurfaceFormat fmt;
    // MSAA 8x : anti-aliasing matériel — lisse les arêtes (lignes
    // noires des contours, axes, trajectoires) sans coût CPU
    fmt.setSamples(8);
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(fmt);

    CrashHandler::log("QApplication creation...");
    AppChrono a(argc, argv);
    installerIconesFleches(a);   // icônes des softkeys « < » / « > »
    a.installEventFilter(new SelectionChampsNum(&a));
    a.installEventFilter(new MoletteSansChangement(&a));
    a.installEventFilter(new CaptureEcran(&a));   // champs à flèches : valeur sélectionnée à l'entrée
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
    QTimer *tDevant = nullptr;
    questionsDevant(a, tDevant);          // questions du démarrage au premier plan

#ifdef WITH_CENTROID_API
    // 28/12/2026 : PLC EazySmartNC OBLIGATOIRE pour piloter la machine (CNC12
    // fraisage ou Router). Avec le PLC d'origine, un Départ cycle de la
    // manivelle ou du VCP de CNC12 lance le programme chargé, même sur la page
    // MDI. Sans le PLC à jour : Installer (EazySmartNC se ferme), Hors ligne
    // ou Quitter. Aussi quand CNC12 tourne déjà, et après un « Write
    // Settings » du Wizard (qui remet le PLC d'origine).
    // 28/12/2026 : fraisage ou Router ? (demandé seulement si les deux sont installés)
    if (!QSettings("EazyNC", "EazyNC").value("liaison/horsLigne", false).toBool()) {
        bool hors = false;
        if (!PlcInstall::choisirCnc12(&hors)) {
            if (!hors) { CrashHandler::fin(); return 0; }
            a.setProperty("horsLigneSession", true);
        }
    }
    // 28/12/2026 : d'abord le report d'origine de la machine (sauvegarde de départ
    // avant le PLC EazySmartNC). Sans report : hors ligne seulement.
    if (!QSettings("EazyNC", "EazyNC").value("liaison/horsLigne", false).toBool()
        && !a.property("horsLigneSession").toBool()
        && PlcInstall::cnc12Present() && !PlcInstall::reportFourni()) {
        CrashHandler::journal("Demarrage : report d'origine demande");
        bool hors = false;
        if (!PlcInstall::demanderReport(&hors)) {
            if (!hors) { CrashHandler::fin(); return 0; }
            a.setProperty("horsLigneSession", true);
            CrashHandler::journal("Demarrage : hors ligne (pas de report d'origine)");
        }
    }
    if (!QSettings("EazyNC", "EazyNC").value("liaison/horsLigne", false).toBool()
        && !a.property("horsLigneSession").toBool()
        && PlcInstall::obligatoire()) {
        CrashHandler::journal("Demarrage : PLC EazySmartNC absent ou ancien -> installation demandee");
        PlcInstall d(true);
        d.exec();
        // 28/12/2026 : l'assistant a installé le PLC (carte coupée puis rallumée) :
        // on continue le démarrage normalement (question « Lancer CNC12 »)
        if (d.choix() == PlcInstall::Installe) {
            CrashHandler::journal("Demarrage : PLC EazySmartNC installe par l'assistant");
        } else if (d.choix() == PlcInstall::HorsLigne) {
            a.setProperty("horsLigneSession", true);
            CrashHandler::journal("Demarrage : hors ligne (PLC EazySmartNC pas installe)");
        } else { CrashHandler::fin(); return 0; }
    }
    // CNC12 pas encore lancé : on demande avant de le lancer (programmer sans machine)
    if (!QSettings("EazyNC", "EazyNC").value("liaison/horsLigne", false).toBool()
        && !a.property("horsLigneSession").toBool()
        && !CentroidBridgeWrapper::cnc12Lance()) {
        QMessageBox q(QMessageBox::Question, QStringLiteral("EazySmartNC"),
                      TRF("Travailler avec la machine (EazySmartNC lance CNC12 lui-même), ou hors ligne "
                          "(programmation, simulation et G-code seulement) ?"), QMessageBox::NoButton);
        QPushButton *bLancer  = q.addButton(TRF("Avec la machine"), QMessageBox::AcceptRole);
        QPushButton *bHors    = q.addButton(TRF("Hors ligne"), QMessageBox::NoRole);
        QPushButton *bQuitter = q.addButton(TRF("Quitter"), QMessageBox::RejectRole);
        q.setDefaultButton(bLancer);
        // 28/12/2026 : la croix et Échap quittaient en « Lancer CNC12 » : ils
        // ferment maintenant EazySmartNC sans rien lancer.
        q.setEscapeButton(bQuitter);
        q.setStyleSheet("QPushButton{min-width:160px;min-height:44px;font-size:12pt;}");
        q.exec();
        if (q.clickedButton() == bHors) a.setProperty("horsLigneSession", true);
        else if (q.clickedButton() != bLancer) { CrashHandler::fin(); return 0; }
    }
#endif

    CrashHandler::log("MainWindow creation...");
    MainWindow w;
    CrashHandler::log("MainWindow OK");

    if (tDevant) tDevant->stop();         // la fenêtre principale est là
    w.show();
    CrashHandler::log("show() OK - entree boucle evenements");
    // 01/01/2027 : nouvelle version sur GitHub ? (rien sans Internet)
    QTimer::singleShot(6000, &w, [&w] { MajVersion::verifier(&w); });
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