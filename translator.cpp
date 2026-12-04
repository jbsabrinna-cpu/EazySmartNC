// translator.cpp
// ─────────────────────────────────────────────────────────────────
//  Implementation du systeme de traduction style Centroid .msg
// ─────────────────────────────────────────────────────────────────
#include "translator.h"

#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDir>
#include <QRegularExpression>
#include <QDebug>
#include <functional>
#include <QMutex>

// ── Utilitaire : basename d'un chemin de fichier ────────────────
//  __FILE__ contient le chemin complet du source (ex sous MSVC :
//  "C:\Users\...\programmepage.cpp"). On ne garde que le nom du
//  fichier pour servir de contexte.
QString tr_file_ctx_(const char *file)
{
    if (!file) return QString();
    QString f = QString::fromLocal8Bit(file);
    // Garde uniquement le nom de fichier (sans repertoire)
    int slash = f.lastIndexOf(QChar('/'));
    int bslash = f.lastIndexOf(QChar('\\'));
    int cut = qMax(slash, bslash);
    return (cut >= 0) ? f.mid(cut + 1) : f;
}

// ── Singleton ──────────────────────────────────────────────────
Translator& Translator::instance()
{
    static Translator inst;
    return inst;
}

// ── Initialisation ──────────────────────────────────────────────
bool Translator::init(const QString &lang)
{
    m_lang = lang;
    m_dict.clear();
    m_parFr.clear();
    m_cibles.clear();
    m_availableLangs.clear();
    m_langsSeen.clear();
    m_auto = 0;

    // 1) fichier embarqué dans l'exécutable (toujours à jour)
    // 2) fichier à côté de l'exe / du projet : complète ou corrige
    QStringList candidates;
    candidates << ":/lang/eazync.msg"
               << QCoreApplication::applicationDirPath() + "/lang/eazync.msg"
               << QDir::currentPath() + "/lang/eazync.msg";
    bool ok = false;
    for (const QString &path : std::as_const(candidates)) {
        if (QFile::exists(path) && loadFile(path)) {
            ok = true;
            if (!path.startsWith(':') || m_filePath.isEmpty()) m_filePath = path;
            qDebug() << "[Translator] charge :" << path << " entrees:" << m_dict.size();
        }
    }
    m_availableLangs = QStringList(m_langsSeen.begin(), m_langsSeen.end());
    if (!m_availableLangs.contains("fr")) m_availableLangs << "fr";
    m_availableLangs.sort();
    if (!ok) qWarning() << "[Translator] fichier eazync.msg introuvable !";
    return ok;
}

// ── Traduction à partir du texte français ───────────────────────
//  1) texte exact   2) texte sans espaces / ':' autour   3) gabarit
//  où les nombres sont remplacés par %1, %2… (« Passe 3 Z=-5.8 »
//  trouve « Passe %1 Z=%2 »). Sans traduction : le français.
bool Translator::trfSimple(const QString &fr, QString &res) const
{
    auto cherche = [&](const QString &k, QString &out) -> bool {
        auto it = m_parFr.constFind(k);
        if (it == m_parFr.constEnd()) return false;
        auto lit = it->constFind(m_lang);
        if (lit == it->constEnd() || lit->isEmpty()) return false;
        out = *lit; return true;
    };
    QString r;
    if (cherche(fr, r)) { res = r; return true; }
    // espaces / deux-points autour
    static const QRegularExpression reBords(R"(^(\s*)(.*?)(\s*:?\s*)$)",
                                            QRegularExpression::DotMatchesEverythingOption);
    const auto mb = reBords.match(fr);
    if (mb.hasMatch() && (mb.capturedLength(1) || mb.capturedLength(3))) {
        const QString coeur = mb.captured(2);
        if (!coeur.isEmpty() && cherche(coeur, r)) { res = mb.captured(1) + r + mb.captured(3); return true; }
    }
    // gabarit numérique : d'abord les nombres isolés (« CNC12 », « T1 » restent
    // du texte), puis tous les nombres (« Z-2.0 » -> « Z%1 »). Une heure
    // « 0:50:41 » compte pour un seul nombre.
    static const QRegularExpression reNbStrict(R"(\d+(?::\d\d)+|(?<![A-Za-z%\d.])[-+]?\d+(?:[.,]\d+)?)");
    static const QRegularExpression reNbLarge(R"(\d+(?::\d\d)+|(?<![%\d])[-+]?\d+(?:[.,]\d+)?)");
    static const QRegularExpression reLettre(R"([A-Za-zÀ-ÿ]{2,})");
    auto essai = [&](const QRegularExpression &reNb) -> bool {
        QStringList nbs;
        QString gab;
        int pos = 0;
        auto it = reNb.globalMatch(fr);
        while (it.hasNext()) {
            const auto m = it.next();
            gab += fr.mid(pos, m.capturedStart() - pos);
            nbs << m.captured();
            gab += QString("%%1").arg(nbs.size());
            pos = m.capturedEnd();
        }
        if (nbs.isEmpty()) return false;
        gab += fr.mid(pos);
        QString t;
        bool trouve = cherche(gab, t);
        QString pre, post;
        if (!trouve) {
            const auto mg = reBords.match(gab);
            if (mg.hasMatch() && cherche(mg.captured(2), t)) { trouve = true; pre = mg.captured(1); post = mg.captured(3); }
        }
        if (trouve) {
            for (int i = nbs.size(); i >= 1; --i) t.replace(QString("%%1").arg(i), nbs[i - 1]);
            res = pre + t + post; return true;
        }
        // morceaux de texte entre les nombres (« Passe Z » + nombre…)
        QString acc; int p = 0; bool ok = true, change = false;
        auto itn = reNb.globalMatch(fr);
        auto morceau = [&](const QString &m) {
            if (!reLettre.match(m).hasMatch()) { acc += m; return; }
            QString tt;
            const auto mb2 = reBords.match(m);
            if (cherche(m, tt)) { acc += tt; change = true; }
            else if (mb2.hasMatch() && cherche(mb2.captured(2), tt)) { acc += mb2.captured(1) + tt + mb2.captured(3); change = true; }
            else ok = false;
        };
        while (itn.hasNext() && ok) {
            const auto m = itn.next();
            morceau(fr.mid(p, m.capturedStart() - p));
            acc += m.captured();
            p = m.capturedEnd();
        }
        if (ok) morceau(fr.mid(p));
        if (ok && change) { res = acc; return true; }
        return false;
    };
    if (essai(reNbStrict) || essai(reNbLarge)) return true;
    return false;
}

// Traduction : texte entier, sinon morceau par morceau (balises HTML,
// lignes, puis morceaux séparés par « — », « · », « | » ou plusieurs espaces)
QString Translator::trf(const QString &fr) const
{
    if (m_lang == QLatin1String("fr") || fr.isEmpty()) return fr;
    if (m_cibles.contains(fr)) return fr;                       // déjà traduit
    QString r;
    if (trfSimple(fr, r)) return r;
    bool change = false;
    auto parMorceaux = [&](const QString &s, const QRegularExpression &sep) -> QString {
        QString out; int p = 0;
        auto it = sep.globalMatch(s);
        auto morceau = [&](const QString &m) {
            QString t;
            if (!m.trimmed().isEmpty() && trfSimple(m, t)) { out += t; change = true; }
            else out += m;
        };
        while (it.hasNext()) {
            const auto mm = it.next();
            morceau(s.mid(p, mm.capturedStart() - p));
            out += mm.captured();
            p = mm.capturedEnd();
        }
        morceau(s.mid(p));
        return out;
    };
    static const QRegularExpression reBalise(R"(<[^>]*>|&nbsp;|&#\d+;)");
    static const QRegularExpression reLigne(R"(\n)");
    static const QRegularExpression reSep(R"(\s+[—·|→]\s+|\s{2,}|\s*:\s+|,\s+)");
    QString s = fr;
    if (s.contains('<') && s.contains('>')) {
        // texte entre les balises : chaque nœud, puis ses morceaux
        QString out; int p = 0;
        auto it = reBalise.globalMatch(s);
        auto noeud = [&](const QString &n) {
            QString t;
            if (n.trimmed().isEmpty()) { out += n; return; }
            if (trfSimple(n, t)) { out += t; change = true; return; }
            out += parMorceaux(n, reSep);
        };
        while (it.hasNext()) {
            const auto mm = it.next();
            noeud(s.mid(p, mm.capturedStart() - p));
            out += mm.captured();
            p = mm.capturedEnd();
        }
        noeud(s.mid(p));
        s = out;
    } else if (s.contains('\n')) {
        QStringList lignes = s.split('\n');
        for (QString &l : lignes) {
            QString t;
            if (l.trimmed().isEmpty()) continue;
            if (trfSimple(l, t)) { l = t; change = true; }
            else l = parMorceaux(l, reSep);
        }
        s = lignes.join('\n');
    } else {
        // « préfixe : message connu » (ex. « CNC12 : <message> »)
        static const QRegularExpression rePrefixe(R"(^(.{1,40}?)(\s*:\s+)(.+)$)",
                                                  QRegularExpression::DotMatchesEverythingOption);
        const auto mp = rePrefixe.match(s);
        QString droite, gauche;
        if (mp.hasMatch() && trfSimple(mp.captured(3), droite)) {
            if (!trfSimple(mp.captured(1), gauche)) gauche = mp.captured(1);
            s = gauche + mp.captured(2) + droite; change = true;
        } else {
            s = parMorceaux(s, reSep);
        }
    }
    if (!change) noterManquant(fr);
    return s;
}


// Textes sans traduction : notés dans lang/manquants_<langue>.txt
// (aide à compléter eazync.msg)
void Translator::noterManquant(const QString &fr0) const
{
    // une seule ligne par gabarit (les nombres deviennent %1, %2…)
    static const QRegularExpression reNbM(R"((?<![%\d])[-+]?\d+(?:[.,]\d+)?)");
    QString fr; int pos = 0, n = 0;
    auto it = reNbM.globalMatch(fr0);
    while (it.hasNext()) { const auto m = it.next(); fr += fr0.mid(pos, m.capturedStart() - pos) + QString("%%1").arg(++n); pos = m.capturedEnd(); }
    fr += fr0.mid(pos);
    static QMutex verrou;                       // appelé aussi depuis le calcul du G-code (autre fil)
    QMutexLocker garde(&verrou);
    if (fr.trimmed().isEmpty() || m_manquants.contains(fr) || m_manquants.size() > 5000) return;
    static const QRegularExpression reLettre(R"([A-Za-zÀ-ÿ]{2,})");
    if (!reLettre.match(fr).hasMatch()) return;
    m_manquants.insert(fr);
    const QString dir = QCoreApplication::applicationDirPath() + "/lang";
    QDir().mkpath(dir);
    QFile f(dir + "/manquants_" + m_lang + ".txt");
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream ts(&f);
        ts.setEncoding(QStringConverter::Utf8);
        QString e = fr; e.replace("\\", "\\\\").replace("\"", "\\\"").replace("\n", "\\n");
        ts << "[*]\n fr: \"" << e << "\"\n " << m_lang << ": \"\"\n\n";
    }
}

bool Translator::reload()
{
    return init(m_lang);
}

void Translator::setLanguage(const QString &lang)
{
    m_lang = lang;
}

QStringList Translator::availableLanguages() const
{
    return m_availableLangs;
}

// ── Recherche d'une traduction ─────────────────────────────────
QString Translator::t(const QString &context, const QString &key) const
{
    // Cle composee "context.key" si contexte fourni, sinon juste "key"
    QString fullKey = context.isEmpty() ? key
                                        : QString("%1.%2").arg(context, key);

    auto it = m_dict.constFind(fullKey);
    if (it != m_dict.constEnd()) {
        // Trouve. On essaye la langue courante en priorite.
        auto lit = it->constFind(m_lang);
        if (lit != it->constEnd() && !lit->isEmpty())
            return *lit;
        // Fallback : francais
        lit = it->constFind(QStringLiteral("fr"));
        if (lit != it->constEnd() && !lit->isEmpty())
            return *lit;
        // Fallback : anglais
        lit = it->constFind(QStringLiteral("en"));
        if (lit != it->constEnd() && !lit->isEmpty())
            return *lit;
    }

    // Pas de traduction : retourner la cle, suffixee d'un marqueur
    // pour reperer les chaines non traduites. Commente en production.
    return key;
    // return QString("?%1?").arg(key); // version debug
}

// ── Chargement d'un fichier .msg ────────────────────────────────
bool Translator::loadFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "[Translator] ouverture echouee :" << path
                   << f.errorString();
        return false;
    }
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Utf8);
    QString content = ts.readAll();
    f.close();

    parseContent(content);
    return !m_dict.isEmpty();
}

// ── Parser du format .msg ──────────────────────────────────────
//  Format reconnu :
//     [contexte.cle]
//      fr: "texte"
//      en: "english"
//      ...
//
//  Le texte peut s'etendre sur plusieurs lignes avec l'operateur '+':
//      fr: "Premiere ligne\n" +
//          "Deuxieme ligne"
//
//  On collecte chaque "code: \"...\"" et on concatene les '+'.
//  Le BOM UTF-8 et les CRLF sont geres par QTextStream.
void Translator::parseContent(const QString &content)
{
    QSet<QString> &langsSeen = m_langsSeen;

    QString currentKey;
    QString currentLang;
    QString currentText;
    bool inMultiLine = false;

    // Helper : flush du texte courant dans le dict
    auto flushCurrent = [&]() {
        if (!currentKey.isEmpty() && !currentLang.isEmpty()) {
            m_dict[currentKey][currentLang] = currentText;
            langsSeen.insert(currentLang);
            // index par le texte français (TRF / traduction automatique)
            const auto &e = m_dict[currentKey];
            const QString fr = e.value(QStringLiteral("fr"));
            if (!fr.isEmpty())
                for (auto it = e.constBegin(); it != e.constEnd(); ++it)
                    if (it.key() != QLatin1String("fr") && !it.value().isEmpty()) {
                        m_parFr[fr][it.key()] = it.value();
                        m_cibles.insert(it.value());
                        const QString frT = fr.trimmed();         // aussi sans les espaces autour
                        if (frT != fr && !frT.isEmpty() && !m_parFr[frT].contains(it.key())) {
                            m_parFr[frT][it.key()] = it.value().trimmed();
                            m_cibles.insert(it.value().trimmed());
                        }
                    }
        }
        currentText.clear();
        // Vider currentLang : evite qu'un flush final en fin de
        // fichier re-flush la derniere entree avec un texte vide
        // (ce qui ecrasait la derniere traduction du .msg).
        currentLang.clear();
        inMultiLine = false;
    };

    // Regex
    static const QRegularExpression reSection(
        R"(^\s*\[\s*([^\]]+?)\s*\]\s*$)");
    static const QRegularExpression reEntry(
        R"(^\s*([a-zA-Z]{2,4})\s*:\s*\"(.*?)\"(\s*\+\s*)?\s*$)");
    static const QRegularExpression reContinuation(
        R"(^\s*\"(.*?)\"(\s*\+\s*)?\s*$)");

    const QStringList lines = content.split(
        QRegularExpression("\\r?\\n"), Qt::KeepEmptyParts);

    for (const QString &raw : lines) {
        QString line = raw;
        // Retirer le BOM UTF-8 si present au tout debut
        if (!line.isEmpty() && line.front() == QChar(0xFEFF))
            line.remove(0, 1);

        // Lignes commentees ou directives
        QString trim = line.trimmed();
        if (trim.isEmpty()) continue;
        if (trim.startsWith('#')) continue;
        if (trim.startsWith('{') && trim.endsWith('}')) continue; // ex {CURRENT}

        // Cas multi-ligne en cours (continuation avec "+")
        if (inMultiLine) {
            auto m = reContinuation.match(line);
            if (m.hasMatch()) {
                QString chunk = m.captured(1);
                // Decoder les escapes basiques
                chunk.replace("\\n", "\n").replace("\\t", "\t")
                    .replace("\\\"", "\"").replace("\\\\", "\\");
                currentText += chunk;
                bool hasPlus = !m.captured(2).isEmpty();
                if (!hasPlus) flushCurrent();
                continue;
            }
            // Ligne ne correspond pas a une continuation : flush et continue
            flushCurrent();
        }

        // Nouvelle section [contexte.cle]
        auto mSec = reSection.match(line);
        if (mSec.hasMatch()) {
            // Flush l'ancien si en cours
            if (!currentKey.isEmpty()) flushCurrent();
            currentKey = mSec.captured(1).trimmed();
            if (currentKey == QLatin1String("*"))            // section anonyme (clé = texte français)
                currentKey = QString("*%1").arg(++m_auto);
            currentLang.clear();
            continue;
        }

        // Nouvelle entree de langue dans la section courante
        auto mEntry = reEntry.match(line);
        if (mEntry.hasMatch() && !currentKey.isEmpty()) {
            currentLang = mEntry.captured(1).toLower();
            QString chunk = mEntry.captured(2);
            chunk.replace("\\n", "\n").replace("\\t", "\t")
                .replace("\\\"", "\"").replace("\\\\", "\\");
            currentText = chunk;
            bool hasPlus = !mEntry.captured(3).isEmpty();
            inMultiLine = hasPlus;
            if (!hasPlus) flushCurrent();
        }
    }

    // Flush du dernier si en cours
    if (!currentKey.isEmpty() && !currentLang.isEmpty())
        flushCurrent();


}
// ═════════════════════════════════════════════════════════════════
//  Traduction automatique des widgets
//  Un filtre d'événements sur toute l'application traduit chaque
//  widget quand il s'affiche et avant chaque dessin : les textes
//  posés plus tard par setText() sont donc traduits aussi.
//  Le texte saisi par l'utilisateur (QLineEdit, éditeurs) n'est
//  jamais touché, seulement les libellés, bulles et placeholders.
// ═════════════════════════════════════════════════════════════════
#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QAbstractButton>
#include <QLineEdit>
#include <QGroupBox>
#include <QTabBar>
#include <QTabWidget>
#include <QComboBox>
#include <QTableWidget>
#include <QTreeWidget>
#include <QListWidget>
#include <QHeaderView>
#include <QMenu>
#include <QAction>
#include <QDockWidget>
#include <QEvent>

static inline void majTexte(const QString &avant, const std::function<void(const QString &)> &poser)
{
    if (avant.isEmpty()) return;
    const QString t = ::Translator::instance().trf(avant);
    if (t != avant) poser(t);
}

void traduireWidget(QWidget *w)
{
    if (!w || ::Translator::instance().estFrancais()) return;
    if (w->property("pasDeTraduction").toBool()) return;
    if (auto *l = qobject_cast<QLabel*>(w)) {
        if (l->textFormat() != Qt::RichText || !l->text().contains('<'))
            majTexte(l->text(), [l](const QString &t){ l->setText(t); });
        else {                                              // texte riche : traduire tel quel
            const QString t = ::Translator::instance().trf(l->text());
            if (t != l->text()) l->setText(t);
        }
    } else if (auto *b = qobject_cast<QAbstractButton*>(w)) {
        majTexte(b->text(), [b](const QString &t){ b->setText(t); });
    } else if (auto *e = qobject_cast<QLineEdit*>(w)) {
        majTexte(e->placeholderText(), [e](const QString &t){ e->setPlaceholderText(t); });
    } else if (auto *g = qobject_cast<QGroupBox*>(w)) {
        majTexte(g->title(), [g](const QString &t){ g->setTitle(t); });
    } else if (auto *tb = qobject_cast<QTabBar*>(w)) {
        for (int i = 0; i < tb->count(); ++i) {
            majTexte(tb->tabText(i), [tb, i](const QString &t){ tb->setTabText(i, t); });
            majTexte(tb->tabToolTip(i), [tb, i](const QString &t){ tb->setTabToolTip(i, t); });
        }
    } else if (auto *cb = qobject_cast<QComboBox*>(w)) {
        if (!cb->isEditable())
            for (int i = 0; i < cb->count(); ++i)
                majTexte(cb->itemText(i), [cb, i](const QString &t){ cb->setItemText(i, t); });
    } else if (auto *tw = qobject_cast<QTableWidget*>(w)) {
        for (int c = 0; c < tw->columnCount(); ++c)
            if (auto *it = tw->horizontalHeaderItem(c)) majTexte(it->text(), [it](const QString &t){ it->setText(t); });
        for (int r = 0; r < tw->rowCount(); ++r)
            if (auto *it = tw->verticalHeaderItem(r)) majTexte(it->text(), [it](const QString &t){ it->setText(t); });
    } else if (auto *tr = qobject_cast<QTreeWidget*>(w)) {
        if (auto *h = tr->headerItem())
            for (int c = 0; c < h->columnCount(); ++c) majTexte(h->text(c), [h, c](const QString &t){ h->setText(c, t); });
        for (int i = 0; i < tr->topLevelItemCount(); ++i)           // dossiers spéciaux (BUREAU…) : texte exact
            if (auto *it = tr->topLevelItem(i)) {
                QString t;
                if (::Translator::instance().trfSimple(it->text(0), t) && t != it->text(0)) it->setText(0, t);
            }
    } else if (auto *m = qobject_cast<QMenu*>(w)) {
        majTexte(m->title(), [m](const QString &t){ m->setTitle(t); });
        for (QAction *a : m->actions()) majTexte(a->text(), [a](const QString &t){ a->setText(t); });
    }
    majTexte(w->toolTip(), [w](const QString &t){ w->setToolTip(t); });
    if (w->isWindow()) majTexte(w->windowTitle(), [w](const QString &t){ w->setWindowTitle(t); });
}

namespace {
class FiltreTraduction : public QObject {
public:
    using QObject::QObject;
    bool eventFilter(QObject *o, QEvent *ev) override {
        const auto t = ev->type();
        if (t == QEvent::Show || t == QEvent::Paint || t == QEvent::Polish
            || t == QEvent::ToolTip || t == QEvent::WindowTitleChange) {
            if (o->isWidgetType() && !m_enCours) {
                m_enCours = true;
                traduireWidget(static_cast<QWidget*>(o));
                m_enCours = false;
            }
        }
        return false;
    }
private:
    bool m_enCours = false;
};
}

void installerTraductionAuto()
{
    if (::Translator::instance().estFrancais() || !qApp) return;
    static FiltreTraduction *f = nullptr;
    if (f) return;
    f = new FiltreTraduction(qApp);
    qApp->installEventFilter(f);
}
