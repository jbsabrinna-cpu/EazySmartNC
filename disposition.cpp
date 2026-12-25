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
#include <cmath>
#include <algorithm>
#include "elementspage.h"

// ═══════════════════════════════════════════════════════════════
//  Éléments de la page Exécution.
//  Pour ajouter un élément : une ligne ici, puis
//  m_grille->ajouter("<id>", widget) dans ExecutionPage::construire().
// ═══════════════════════════════════════════════════════════════
const QVector<DefElement> &Disposition::elementsExecution()
{
    auto d = [](const char *id, const char *nom, int mw, int mh, bool obl = false, const char *opt = "") {
        DefElement e; e.id = id; e.nom = QString::fromUtf8(nom); e.minW = mw; e.minH = mh;
        e.obligatoire = obl; e.optionsDefaut = opt; return e;
    };
    static QVector<DefElement> l;
    if (l.isEmpty()) {
        l << d("dro_x", "Cote X", 4, 2) << d("dro_y", "Cote Y", 4, 2) << d("dro_z", "Cote Z", 4, 2)
          << d("titre_pos", "Titre position (machine / pièce / reste)", 4, 1)
          << d("bascule_pos", "Bascule Machine / Pièce / Reste", 6, 2)
          << d("outil_nom", "Outil (numéro et nom)", 4, 1)
          << d("avance", "Avance F + override", 4, 1)
          << d("barre_f", "Barre override avance", 2, 1)
          << d("vitesse", "Vitesse broche S + override", 4, 1)
          << d("barre_s", "Barre override broche", 2, 1)
          << d("btn_depart", "Bouton Départ cycle", 2, 2)
          << d("btn_arret", "Bouton Arrêt avance", 2, 2, true)
          << d("btn_stop", "Bouton Stop", 2, 2, true)
          << d("btn_reset", "Bouton Reset", 2, 1)
          << d("onglets_prog", "Onglets Blocs / G-code", 6, 2)
          << d("nom_prog", "Nom du programme", 4, 1)
          << d("liste_prog", "Liste du programme", 8, 6)
          << d("sommaire", "Sommaire", 5, 4)
          << d("message", "Message CNC12", 6, 1, true)
          << d("alerte", "Alerte « programme pas dans CNC12 »", 6, 2)
          << d("pourcent", "Avancement en %", 2, 1)
          << d("barre_prog", "Barre d'avancement", 3, 1)
          << d("temps", "Temps écoulé / restant", 6, 1)
          << d("vue3d", "Vue 3D", 8, 8);
        DefElement et = d("etiquette", "Étiquette (texte libre)", 2, 1, false, "texte=TITRE");
        et.multiple = true;
        DefElement ca = d("cadre", "Cadre (fond)", 2, 2);
        ca.multiple = true; ca.fond = true; ca.superpose = true;
        l << et << ca;
        // l'alerte se pose sur la liste ; on pose librement des boutons sur la vue 3D
        for (DefElement &x : l) if (x.id == "alerte" || x.id == "vue3d") x.superpose = true;
    }
    return l;
}

QString Disposition::base(const QString &id)
{
    if (estVcp(id)) return id;
    const int i = id.indexOf(':');
    return i < 0 ? id : id.left(i);
}

QString Disposition::nouvelId(const QString &b, const QVector<PlacementElt> &p)
{
    for (int n = 1;; ++n) {
        const QString id = b + ":" + QString::number(n);
        bool pris = false;
        for (const PlacementElt &e : p) pris |= e.id == id;
        if (!pris) return id;
    }
}

const DefElement *Disposition::definition(const QString &id)
{
    const QString b = base(id);
    for (const DefElement &d : elementsExecution()) if (d.id == b) return &d;
    if (estVcp(id)) {
        static QHash<QString, DefElement> vcp;
        if (!vcp.contains(id)) {
            const BoutonVcpDef *bv = CatalogueVcp::instance().bouton(nomVcp(id));
            if (!bv) return nullptr;
            DefElement d;
            d.id = id;
            d.nom = bv->libelle;
            d.minW = 2; d.minH = 2;
            vcp.insert(id, d);
        }
        return &vcp[id];
    }
    return nullptr;
}

// Disposition d'origine : celle de Jb (trois colonnes), faite d'éléments séparés.
// Grille 96 × 64 ; les cadres sont posés d'abord (derrière).
QVector<PlacementElt> Disposition::defautExecution()
{
    auto p = [](const char *id, int x, int y, int w, int h, const char *opt = "") {
        PlacementElt e; e.id = QString::fromLatin1(id); e.x = x; e.y = y; e.w = w; e.h = h;
        e.options = QString::fromUtf8(opt); return e;
    };
    return {
        // cadres (fond des groupes)
        p("cadre:1",      0,  0, 16, 16), p("cadre:2", 0, 16, 16, 12), p("cadre:3", 0, 28, 16, 10),
        p("cadre:4",      0, 38, 16, 26), p("cadre:5", 16, 54, 22, 10),
        // position
        p("titre_pos",    1,  1, 14,  2),
        p("dro_x",        1,  3, 14,  3), p("dro_y", 1, 6, 14, 3), p("dro_z", 1, 9, 14, 3),
        p("bascule_pos",  1, 13, 14,  2),
        // outil
        p("etiquette:1",  1, 17, 14,  2, "texte=OUTIL"),
        p("outil_nom",    1, 19, 14,  2),
        p("avance",       1, 21, 14,  2), p("barre_f", 1, 23, 14, 1),
        p("vitesse",      1, 24, 14,  2), p("barre_s", 1, 26, 14, 1),
        // pupitre
        p("etiquette:2",  1, 29, 14,  2, "texte=PUPITRE"),
        p("btn_depart",   1, 31,  5,  4), p("btn_arret", 6, 31, 5, 4), p("btn_stop", 11, 31, 4, 4),
        p("btn_reset",    1, 35, 14,  2),
        // sommaire
        p("etiquette:3",  1, 39, 14,  2, "texte=SOMMAIRE"),
        p("sommaire",     1, 41, 14, 22),
        // programme
        p("onglets_prog",16,  0, 22,  3),
        p("nom_prog",    16,  3, 22,  2),
        p("message",     16,  5, 22,  2),
        p("liste_prog",  16,  7, 22, 47),
        p("alerte",      16,  7, 22,  4),
        // avancement
        p("etiquette:4", 17, 55, 15,  2, "texte=PROGRAMME"),
        p("pourcent",    32, 55,  5,  2, "align=d"),
        p("barre_prog",  17, 58, 20,  1),
        p("temps",       17, 60, 20,  2),
        // vue 3D
        p("vue3d",       38,  0, 58, 64),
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
    QJsonObject o = lireTout().value(page).toObject();
    if (o.value("version").toInt() != VERSION) o = QJsonObject();   // ancienne grille : disposition d'origine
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
        p.options = e.value("options").toString();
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
        if (!e.options.isEmpty()) o.insert("options", e.options);
        for (int m = 0; m < 2; ++m) {
            const QString suf = m ? "_sombre" : "";
            if (!e.cadre[m].isEmpty()) o.insert("cadre" + suf, e.cadre[m]);
            if (!e.fond[m].isEmpty())  o.insert("fond" + suf,  e.fond[m]);
            if (!e.texte[m].isEmpty()) o.insert("texte" + suf, e.texte[m]);
        }
        a << o;
    }
    tout.insert(page, QJsonObject{{"version", VERSION}, {"verrou", verrou}, {"elements", a}});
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
        QWidget *w = it.value();
        const PlacementElt *pe = nullptr;
        for (const PlacementElt &e : m_p) if (e.id == it.key()) { pe = &e; break; }
        if (auto *el = dynamic_cast<ElementPage *>(w)) {
            if (pe) {
                el->setCouleursElt(pe->cadre[m], pe->fond[m], pe->texte[m]);
                QHash<QString, QString> o;
                if (const DefElement *d = Disposition::definition(pe->id)) o = lireOptions(d->optionsDefaut);
                const QHash<QString, QString> o2 = lireOptions(pe->options);
                for (auto i = o2.begin(); i != o2.end(); ++i) o.insert(i.key(), i.value());
                el->setOptionsElt(o);
            }
            continue;
        }
        if (Disposition::estVcp(it.key())) continue;          // le bouton VCP gère ses couleurs lui-même
        // autres widgets (listes, onglets) : feuille de style
        QString st = m_styleOrigine.value(it.key());
        if (pe) {
            const QString on = "#" + w->objectName();
            if (!pe->fond[m].isEmpty() || !pe->cadre[m].isEmpty())
                st += QString("%1{%2%3border-radius:6px;}").arg(on,
                        pe->fond[m].isEmpty()  ? QString() : "background:" + pe->fond[m] + ";",
                        pe->cadre[m].isEmpty() ? QString() : "border:1px solid " + pe->cadre[m] + ";");
            if (!pe->texte[m].isEmpty())
                st += QString("%1, %1 QLabel, %1 QListView, %1 QListWidget{color:%2;}").arg(on, pe->texte[m]);
        }
        w->setStyleSheet(st);
    }
    placer();
    // empilement : cadres derrière, puis du plus grand au plus petit
    // (un bouton posé sur la vue 3D reste toujours visible)
    QVector<const PlacementElt *> ordre;
    for (const PlacementElt &e : m_p) ordre << &e;
    std::stable_sort(ordre.begin(), ordre.end(), [](const PlacementElt *a, const PlacementElt *b) {
        const DefElement *da = Disposition::definition(a->id), *db = Disposition::definition(b->id);
        const bool fa = da && da->fond, fb = db && db->fond;
        if (fa != fb) return fa;
        return a->w * a->h > b->w * b->h;
    });
    for (const PlacementElt *e : ordre) if (QWidget *w = m_w.value(e->id)) w->raise();
    emit placementsAppliques();
}

QSizeF GrilleElements::tailleCase() const
{
    return QSizeF(double(width()  - 2 * m_marge + m_esp) / Disposition::COLS,
                  double(height() - 2 * m_marge + m_esp) / Disposition::ROWS);
}

QRect GrilleElements::rectCase(const PlacementElt &e) const
{
    const QSizeF c = tailleCase();
    return QRect(qRound(m_marge + e.x * c.width()), qRound(m_marge + e.y * c.height()),
                 qMax(6, qRound(e.w * c.width()) - m_esp), qMax(6, qRound(e.h * c.height()) - m_esp));
}

QPoint GrilleElements::caseSous(const QPoint &p) const
{
    const QSizeF c = tailleCase();
    return QPoint(int(std::floor((p.x() - m_marge) / c.width())), int(std::floor((p.y() - m_marge) / c.height())));
}

void GrilleElements::setSeul(const QString &id) { m_seul = id; placer(); }

void GrilleElements::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    placer();
}

void GrilleElements::placer()
{
    QSet<QString> places;
    for (const PlacementElt &e : m_p) {
        QWidget *w = m_w.value(e.id);
        if (!w) continue;
        if (!m_seul.isEmpty() && e.id != m_seul) continue;
        const QRect r = !m_seul.isEmpty() ? rect().adjusted(m_marge, m_marge, -m_marge, -m_marge) : rectCase(e);
        w->setGeometry(r);
        w->show();
        places.insert(e.id);
    }
    for (auto it = m_w.begin(); it != m_w.end(); ++it)
        if (!places.contains(it.key())) it.value()->hide();
}
