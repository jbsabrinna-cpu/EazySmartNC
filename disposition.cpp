#pragma execution_character_set("utf-8")
#include "disposition.h"
#include "cataloguevcp.h"
#include "machinemodel.h"
#include "theme.h"
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QResizeEvent>
#include <QFileInfo>
#include <QSet>

// ═══════════════════════════════════════════════════════════════
//  Éléments de la page Exécution.
//  Pour ajouter un élément : une ligne ici, puis
//  m_grille->ajouter("<id>", widget) dans ExecutionPage::construire().
// ═══════════════════════════════════════════════════════════════
const QVector<DefElement> &Disposition::elementsExecution()
{
    static const QVector<DefElement> l = {
        {"position",    QString::fromUtf8("Position"),            6, 6, false},
        {"outil",       QString::fromUtf8("Outil (F / S)"),       6, 4, false},
        {"pupitre",     QString::fromUtf8("Pupitre"),             6, 4, true },
        {"sommaire",    QString::fromUtf8("Sommaire"),            5, 4, false},
        {"programme",   QString::fromUtf8("Programme"),           8, 8, false},
        {"messages",    QString::fromUtf8("Messages CNC12"),      6, 2, true },
        {"avancement",  QString::fromUtf8("Avancement"),          6, 3, false},
        {"vue3d",       QString::fromUtf8("Vue 3D"),              8, 8, false},
        {"dromanuel",   QString::fromUtf8("DRO manuel (gros)"),   6, 6, false},
    };
    return l;
}

const DefElement *Disposition::definition(const QString &id)
{
    for (const DefElement &d : elementsExecution()) if (d.id == id) return &d;
    if (estVcp(id)) {
        static QHash<QString, DefElement> vcp;
        if (!vcp.contains(id)) {
            const BoutonVcpDef *b = CatalogueVcp::instance().bouton(nomVcp(id));
            DefElement d;
            d.id = id;
            d.nom = b ? b->libelle : nomVcp(id);
            d.minW = 1; d.minH = 1;       // Départ / Arrêt av. / Stop restent dans le Pupitre (obligatoire)
            vcp.insert(id, d);
        }
        return &vcp[id];
    }
    return nullptr;
}

// Disposition d'origine : celle de Jb (trois colonnes)
QVector<PlacementElt> Disposition::defautExecution()
{
    auto p = [](const char *id, int x, int y, int w, int h) {
        PlacementElt e; e.id = QString::fromLatin1(id); e.x = x; e.y = y; e.w = w; e.h = h; return e;
    };
    return {
        p("position",    0,  0,  8,  8),
        p("outil",       0,  8,  8,  5),
        p("pupitre",     0, 13,  8,  5),
        p("sommaire",    0, 18,  8, 14),
        p("messages",    8,  0, 11,  2),
        p("programme",   8,  2, 11, 26),
        p("avancement",  8, 28, 11,  4),
        p("vue3d",      19,  0, 29, 32),
    };
}

bool Disposition::estVcp(const QString &id) { return id.startsWith(QLatin1String("vcp:")); }
QString Disposition::nomVcp(const QString &id) { return id.mid(4); }

QString Disposition::fichier()
{
    const QString d = MachineModel::dossier();
    return (d.isEmpty() ? MachineModel::racine() : d) + "/disposition.json";
}

static QJsonObject lireTout()
{
    QFile f(Disposition::fichier());
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

QVector<PlacementElt> Disposition::charger(const QString &page, bool *verrou)
{
    const QJsonObject o = lireTout().value(page).toObject();
    if (verrou) *verrou = o.value("verrou").toBool(true);
    const QJsonArray a = o.value("elements").toArray();
    QVector<PlacementElt> r;
    for (const QJsonValue &v : a) {
        const QJsonObject e = v.toObject();
        PlacementElt p;
        p.id = e.value("id").toString();
        if (p.id.isEmpty() || !definition(p.id)) continue;      // élément inconnu (version plus récente…)
        p.x = qBound(0, e.value("x").toInt(), COLS - 1);
        p.y = qBound(0, e.value("y").toInt(), ROWS - 1);
        p.w = qBound(1, e.value("w").toInt(1), COLS - p.x);
        p.h = qBound(1, e.value("h").toInt(1), ROWS - p.y);
        for (int m = 0; m < 2; ++m) {
            const QString suf = m ? "_sombre" : "";
            p.cadre[m] = e.value("cadre" + suf).toString();
            p.fond[m]  = e.value("fond" + suf).toString();
            p.texte[m] = e.value("texte" + suf).toString();
        }
        r << p;
    }
    if (r.isEmpty()) {
        if (verrou) *verrou = true;
        return page == "execution" ? defautExecution() : r;
    }
    // Les éléments obligatoires sont toujours là
    if (page == "execution") {
        const QVector<PlacementElt> def = defautExecution();
        for (const DefElement &d : elementsExecution()) {
            if (!d.obligatoire) continue;
            bool la = false;
            for (const PlacementElt &e : r) la |= e.id == d.id;
            if (!la) for (const PlacementElt &e : def) if (e.id == d.id) r << e;
        }
    }
    return r;
}

bool Disposition::enregistrer(const QString &page, const QVector<PlacementElt> &p, bool verrou)
{
    QJsonObject tout = lireTout();
    QJsonArray a;
    for (const PlacementElt &e : p) {
        QJsonObject o{{"id", e.id}, {"x", e.x}, {"y", e.y}, {"w", e.w}, {"h", e.h}};
        for (int m = 0; m < 2; ++m) {
            const QString suf = m ? "_sombre" : "";
            if (!e.cadre[m].isEmpty()) o.insert("cadre" + suf, e.cadre[m]);
            if (!e.fond[m].isEmpty())  o.insert("fond" + suf,  e.fond[m]);
            if (!e.texte[m].isEmpty()) o.insert("texte" + suf, e.texte[m]);
        }
        a << o;
    }
    tout.insert(page, QJsonObject{{"verrou", verrou}, {"elements", a}});
    QDir().mkpath(QFileInfo(fichier()).absolutePath());
    QFile f(fichier());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(QJsonDocument(tout).toJson(QJsonDocument::Indented));
    return true;
}

void Disposition::effacer(const QString &page)
{
    QJsonObject tout = lireTout();
    tout.remove(page);
    QFile f(fichier());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(tout).toJson(QJsonDocument::Indented));
}

// ═══════════════════════════════════════════════════════════════
GrilleElements::GrilleElements(QWidget *parent) : QWidget(parent) {}

void GrilleElements::ajouter(const QString &id, QWidget *w)
{
    w->setParent(this);
    w->setObjectName("elt_" + QString(id).replace(':', '_'));
    m_w.insert(id, w);
    m_styleOrigine.insert(id, w->styleSheet());
    w->hide();
}

void GrilleElements::appliquer(const QVector<PlacementElt> &p)
{
    m_p = p;
    const int m = Theme::sombre() ? 1 : 0;
    for (auto it = m_w.begin(); it != m_w.end(); ++it) {
        QString st = m_styleOrigine.value(it.key());
        for (const PlacementElt &e : m_p) {
            if (e.id != it.key()) continue;
            if (Disposition::estVcp(e.id)) break;            // le bouton VCP gère ses couleurs lui-même
            const QString on = "#" + it.value()->objectName();
            if (!e.fond[m].isEmpty() || !e.cadre[m].isEmpty())
                st += QString("%1{%2%3border-radius:6px;}").arg(on,
                        e.fond[m].isEmpty()  ? QString() : "background:" + e.fond[m] + ";",
                        e.cadre[m].isEmpty() ? QString() : "border:1px solid " + e.cadre[m] + ";");
            if (!e.texte[m].isEmpty())
                st += QString("%1 QLabel{color:%2;}").arg(on, e.texte[m]);
        }
        it.value()->setStyleSheet(st);
    }
    placer();
}

void GrilleElements::setSeul(const QString &id) { m_seul = id; placer(); }

void GrilleElements::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    placer();
}

void GrilleElements::placer()
{
    const double cw = double(width()  - 2 * m_marge + m_esp) / Disposition::COLS;
    const double ch = double(height() - 2 * m_marge + m_esp) / Disposition::ROWS;
    QSet<QString> places;
    for (const PlacementElt &e : m_p) {
        QWidget *w = m_w.value(e.id);
        if (!w) continue;
        if (!m_seul.isEmpty() && e.id != m_seul) continue;
        QRect r;
        if (!m_seul.isEmpty()) r = rect().adjusted(m_marge, m_marge, -m_marge, -m_marge);
        else r = QRect(qRound(m_marge + e.x * cw), qRound(m_marge + e.y * ch),
                       qMax(10, qRound(e.w * cw) - m_esp), qMax(10, qRound(e.h * ch) - m_esp));
        w->setGeometry(r);
        w->show();
        places.insert(e.id);
    }
    for (auto it = m_w.begin(); it != m_w.end(); ++it)
        if (!places.contains(it.key())) it.value()->hide();
}
