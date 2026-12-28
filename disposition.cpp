#pragma execution_character_set("utf-8")
#include "disposition.h"
#include <tuple>
#include <QRegularExpression>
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
#include "vcpskin.h"

// ═══════════════════════════════════════════════════════════════
//  Éléments de la page Exécution.
//  Pour ajouter un élément : une ligne ici, puis
//  m_grille->ajouter("<id>", widget) dans ExecutionPage::construire().
// ═══════════════════════════════════════════════════════════════
static QVector<DefElement> &tousElements()
{
    auto d = [](const char *id, const char *nom, int mw, int mh, bool obl = false, const char *opt = "", const char *pages = "execution") {
        DefElement e; e.id = id; e.nom = QString::fromUtf8(nom); e.minW = mw; e.minH = mh;
        e.obligatoire = obl; e.optionsDefaut = opt; e.pages = pages; return e;
    };
    static QVector<DefElement> l;
    if (l.isEmpty()) {
        // ── Exécution ──
        l << d("dro_x", "Cote X", 4, 2) << d("dro_y", "Cote Y", 4, 2) << d("dro_z", "Cote Z", 4, 2)
          << d("titre_pos", "Titre position (machine / pièce / reste)", 4, 1)
          << d("bascule_pos", "Bascule Machine / Pièce / Reste", 6, 2)
          << d("outil_nom", "Outil (numéro et nom)", 4, 1)
          << d("avance", "Avance F + override", 4, 1, false, "", "execution,manuel,mdi")
          << d("barre_f", "Barre override avance", 2, 1, false, "", "execution,manuel,mdi")
          << d("vitesse", "Vitesse broche S + override", 4, 1, false, "", "execution,manuel,mdi")
          << d("barre_s", "Barre override broche", 2, 1, false, "", "execution,manuel,mdi")
          << d("btn_depart", "Bouton Départ cycle", 2, 2)
          << d("btn_arret", "Bouton Feed hold (pause des axes)", 2, 2, true, "", "execution,manuel,mdi")
          << d("btn_stop", "Bouton Stop (Cycle Cancel)", 2, 2, true, "", "execution,manuel,mdi")
          << d("btn_reset", "Bouton Reset", 2, 1, false, "", "execution,manuel,mdi")
          << d("onglets_prog", "Onglets Blocs / G-code", 6, 2)
          << d("nom_prog", "Nom du programme", 4, 1)
          << d("liste_prog", "Liste du programme", 8, 6)
          << d("sommaire", "Sommaire", 5, 4)
          << d("message", "Message CNC12 (dernier)", 6, 1, true, "", "execution,manuel,mdi")
          << d("alerte", "Alerte « programme pas dans CNC12 »", 6, 2)
          << d("pourcent", "Avancement en %", 2, 1)
          << d("barre_prog", "Barre d'avancement", 3, 1)
          << d("temps", "Temps écoulé / restant", 6, 1)
          << d("vue3d", "Vue 3D", 8, 8, false, "", "execution,manuel");
        // ── Mode manuel et MDI ──
        l << d("dro_origine_x", "Cote X + bouton origine", 6, 2, false, "", "manuel,mdi")
          << d("dro_origine_y", "Cote Y + bouton origine", 6, 2, false, "", "manuel,mdi")
          << d("dro_origine_z", "Cote Z + bouton origine", 6, 2, false, "", "manuel,mdi")
          << d("origine_active", "Origine active (G54…)", 2, 1, false, "", "manuel")
          << d("titre_manuel", "Titre « Position pièce »", 4, 1, false, "", "manuel,mdi")
          << d("info_prog", "Programme chargé", 6, 1, false, "", "manuel")
          << d("info_outil", "Outil", 6, 1, false, "", "manuel,mdi")
          << d("codes_g", "Codes G actifs", 6, 1, false, "", "manuel")
          << d("messages", "Historique des messages", 6, 3, false, "", "manuel,mdi")
          << d("reste", "Reste à parcourir (X Y Z)", 6, 4, false, "", "manuel")
          << d("machine", "Cotes machine (X Y Z)", 6, 4, false, "", "manuel")
          << d("zone_imd", "Origines / palpage / IMD", 14, 12, false, "", "manuel")
          << d("journal_mdi", "Journal MDI (lignes envoyées)", 6, 4, false, "", "mdi")
          << d("editeur_mdi", "Programme MDI", 16, 10, true, "", "mdi")
          // pupitre (les mêmes boutons sur Manuel et MDI)
          << d("jauge_s", "Broche : jauge override", 4, 1, false, "", "manuel,mdi")
          << d("br_m3", "Broche M3", 2, 2, false, "", "manuel,mdi")
          << d("br_m4", "Broche M4", 2, 2, false, "", "manuel,mdi")
          << d("br_auto", "Broche AUTO / MAN", 2, 2, false, "", "manuel,mdi")
          << d("br_moins", "Broche −", 2, 2, false, "", "manuel,mdi")
          << d("br_pct", "Broche %", 2, 2, false, "", "manuel,mdi")
          << d("br_plus", "Broche +", 2, 2, false, "", "manuel,mdi")
          << d("br_marche", "Broche marche", 2, 2, false, "", "manuel,mdi")
          << d("br_arret", "Broche arrêt", 2, 2, false, "", "manuel,mdi")
          << d("jog_xp", "Jog X+", 2, 2, false, "", "manuel,mdi")
          << d("jog_xm", "Jog X−", 2, 2, false, "", "manuel,mdi")
          << d("jog_yp", "Jog Y+", 2, 2, false, "", "manuel,mdi")
          << d("jog_ym", "Jog Y−", 2, 2, false, "", "manuel,mdi")
          << d("jog_zp", "Jog Z+", 2, 2, false, "", "manuel,mdi")
          << d("jog_zm", "Jog Z−", 2, 2, false, "", "manuel,mdi")
          << d("jog_lent", "Jog lent / rapide (tortue / lièvre)", 2, 2, false, "", "manuel,mdi")
          << d("jog_x1", "Jog ×1", 2, 2, false, "", "manuel,mdi")
          << d("jog_x10", "Jog ×10", 2, 2, false, "", "manuel,mdi")
          << d("jog_x100", "Jog ×100", 2, 2, false, "", "manuel,mdi")
          << d("jog_inc", "Jog INC | CONT", 4, 2, false, "", "manuel,mdi")
          << d("jog_mpg", "Manivelle (MPG)", 2, 2, false, "", "manuel,mdi")
          << d("jauge_f", "Avance : jauge override", 4, 1, false, "", "manuel,mdi")
          << d("av_moins", "Avance −", 2, 2, false, "", "manuel,mdi")
          << d("av_pct", "Avance %", 2, 2, false, "", "manuel,mdi")
          << d("av_plus", "Avance +", 2, 2, false, "", "manuel,mdi")
          << d("btn_pom", "POM (points de référence)", 4, 2, false, "", "manuel,mdi");
        DefElement et = d("etiquette", "Étiquette (texte libre)", 2, 1, false, "texte=TITRE", "");
        et.multiple = true;
        DefElement ca = d("cadre", "Cadre (fond)", 2, 2, false, "", "");
        ca.multiple = true; ca.fond = true; ca.superpose = true;
        // 26/12/2026 (Mon VCP) : image (logo, icône) et mot PLC affiché (avance %)
        DefElement im = d("image", "Image (logo, icône du VCP)", 1, 1, false, "", "");
        im.multiple = true; im.superpose = true;
        DefElement mo = d("mot", "Valeur PLC (réglage d'avance %)", 2, 1, false, "mot=31;pct=1", "");
        mo.multiple = true; mo.superpose = true;
        // le bloc Mon VCP (réglé dans l'atelier de Configuration) : un seul élément
        DefElement mv = d("monvcp", "Mon VCP (bloc entier)", 4, 6, false, "", "");
        l << et << ca << im << mo << mv;
        // l'alerte se pose sur la liste ; on pose librement des boutons sur la vue 3D
        for (DefElement &x : l) if (x.id == "alerte" || x.id == "vue3d") x.superpose = true;
    }
    return l;
}

const QVector<DefElement> &Disposition::elements(const QString &page)
{
    static QHash<QString, QVector<DefElement>> parPage;
    auto it = parPage.find(page);
    if (it != parPage.end()) return *it;
    QVector<DefElement> r;
    for (const DefElement &e : tousElements()) {
        if (estPageVcp(page)) {
            // Mon VCP : boutons du pupitre (Manuel / MDI / Exécution), cadres,
            // étiquettes, images, valeurs PLC ; rien d'obligatoire ici
            static const QSet<QString> pupitre = { "jauge_s", "br_m3", "br_m4", "br_auto", "br_moins", "br_pct", "br_plus",
                "br_marche", "br_arret", "jog_xp", "jog_xm", "jog_yp", "jog_ym", "jog_zp", "jog_zm", "jog_lent",
                "jog_x1", "jog_x10", "jog_x100", "jog_inc", "jog_mpg", "jauge_f", "av_moins", "av_pct", "av_plus",
                "btn_arret", "btn_stop", "btn_reset", "btn_pom", "btn_depart", "avance", "vitesse", "barre_f", "barre_s" };
            if (!e.pages.isEmpty() && !pupitre.contains(e.id)) continue;
            if (e.id == "monvcp") continue;                 // pas de bloc dans le bloc
            DefElement c = e;
            c.obligatoire = false;
            r << c;
            continue;
        }
        if (e.pages.isEmpty() || e.pages.split(',').contains(page)) r << e;
    }
    return *parPage.insert(page, r);
}

QString Disposition::nomPage(const QString &page)
{
    if (page == "manuel") return QString::fromUtf8("Mode manuel");
    if (page == "mdi") return QString::fromUtf8("MDI");
    if (estPageVcp(page)) return nomVcpBiblio(page);
    return QString::fromUtf8("Exécution");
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
    for (const DefElement &d : tousElements()) if (d.id == b) return &d;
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
static QVector<PlacementElt> defautManuelMdi(bool mdi);

static QVector<PlacementElt> lireElements(const QJsonObject &o, const QString &page);
static QJsonObject pageLivree(const QString &page);

QVector<PlacementElt> Disposition::defaut(const QString &page)
{
    if (!estVcpOrigine(page)) {                  // disposition livrée (celle de Jb) d'abord
        const QVector<PlacementElt> l = lireElements(pageLivree(page), page);
        if (!l.isEmpty()) return l;
    }
    if (page == "manuel") return defautManuelMdi(false);
    if (page == "mdi") return defautManuelMdi(true);
    if (page == "monvcp") return vcpCnc12Complet(QRect(0, 0, COLS, ROWS));
    if (estVcpOrigine(page)) return vcpCnc12Complet(QRect(0, 0, COLS, ROWS));   // VCP d'origine de CNC12
    if (page.startsWith("monvcp@")) return charger("monvcp");          // copie du VCP commun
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

// Disposition d'origine des pages Mode manuel et MDI : celle d'avant (25/12/2026),
// faite d'éléments séparés. Le pupitre (broche, déplacement, avance, cycle) est
// à droite sur les deux pages : ce sont les mêmes boutons.
static QVector<PlacementElt> defautManuelMdi(bool mdi)
{
    auto p = [](const char *id, int x, int y, int w, int h, const char *opt = "") {
        PlacementElt e; e.id = QString::fromLatin1(id); e.x = x; e.y = y; e.w = w; e.h = h;
        e.options = QString::fromUtf8(opt); return e;
    };
    // cadres et titres aux couleurs du thème (comme l'ancienne page), clair / sombre
    auto cadre = [&](const char *id, int x, int y, int w, int h) {
        PlacementElt e = p(id, x, y, w, h);
        e.cadre[0] = "#B7C2CC"; e.fond[0] = "#F4F6F8";
        e.cadre[1] = "#3A4651"; e.fond[1] = "#232B32";
        return e;
    };
    auto titre = [&](const char *id, int x, int y, int w, int h, const char *texte) {
        PlacementElt e = p(id, x, y, w, h, texte); e.texte[0] = "#5B6B7A"; e.texte[1] = "#8C9AA7"; return e;
    };
    QVector<PlacementElt> r;
    // ── Pupitre (x 74 à 95) ──
    r << cadre("cadre:11", 74, 0, 22, 16) << cadre("cadre:12", 74, 16, 22, 25)
      << cadre("cadre:13", 74, 41, 22, 9) << cadre("cadre:14", 74, 50, 22, 14);
    r << titre("etiquette:11", 75, 0, 12, 2, "texte=Broche")
      << p("jauge_s", 75, 2, 20, 2)
      << p("br_m3", 75, 4, 6, 3) << p("br_m4", 82, 4, 6, 3) << p("br_auto", 89, 4, 6, 3)
      << p("br_moins", 75, 8, 6, 3) << p("br_pct", 82, 8, 6, 3) << p("br_plus", 89, 8, 6, 3)
      << p("br_marche", 75, 12, 13, 3) << p("br_arret", 89, 12, 6, 3);
    r << titre("etiquette:12", 75, 16, 12, 2, "texte=Déplacement")
      << p("jog_yp", 80, 18, 5, 5) << p("jog_zp", 90, 18, 5, 5)
      << p("jog_xm", 75, 23, 5, 5) << p("jog_lent", 80, 23, 5, 5) << p("jog_xp", 85, 23, 5, 5)
      << p("jog_ym", 80, 28, 5, 5) << p("jog_zm", 90, 28, 5, 5)
      << p("jog_x1", 75, 34, 5, 3) << p("jog_x10", 80, 34, 5, 3) << p("jog_x100", 85, 34, 10, 3)
      << p("jog_inc", 75, 38, 10, 3) << p("jog_mpg", 85, 38, 10, 3);
    r << titre("etiquette:13", 75, 41, 12, 2, "texte=Avance")
      << p("jauge_f", 75, 43, 20, 2)
      << p("av_moins", 75, 46, 6, 3) << p("av_pct", 82, 46, 6, 3) << p("av_plus", 89, 46, 6, 3);
    r << titre("etiquette:14", 75, 50, 12, 2, "texte=Cycle")
      << p("btn_arret", 75, 52, 20, 4)
      << p("btn_stop", 75, 56, 10, 3) << p("btn_reset", 85, 56, 10, 3)
      << p("btn_pom", 75, 60, 20, 3);
    if (!mdi) {
        // ── Position pièce, gros chiffres (x 0 à 37) ──
        r << p("origine_active", 1, 0, 18, 2) << p("titre_manuel", 19, 0, 18, 2, "align=d")
          << p("dro_origine_x", 0, 2, 38, 8) << p("dro_origine_y", 0, 10, 38, 8) << p("dro_origine_z", 0, 18, 38, 8);
        // reste + machine, vue 3D
        r << cadre("cadre:1", 0, 27, 38, 9)
          << p("reste", 1, 28, 18, 7) << p("machine", 19, 28, 18, 7)
          << cadre("cadre:2", 0, 36, 38, 28) << p("vue3d", 1, 37, 36, 26);
        // infos (x 38 à 73)
        r << cadre("cadre:3", 38, 0, 36, 17)
          << p("info_prog", 39, 1, 34, 2) << p("info_outil", 39, 3, 34, 2)
          << p("vitesse", 39, 5, 34, 3) << p("barre_s", 39, 8, 34, 1)
          << p("avance", 39, 10, 34, 3) << p("barre_f", 39, 13, 34, 1)
          << p("codes_g", 39, 14, 34, 2);
        r << cadre("cadre:4", 38, 17, 36, 13)
          << titre("etiquette:1", 39, 17, 20, 2, "texte=Messages CNC12")
          << p("messages", 39, 19, 34, 7) << p("message", 39, 26, 34, 3);
        r << p("zone_imd", 38, 30, 36, 34);
    } else {
        // ── colonne gauche (x 0 à 16) ──
        r << p("titre_manuel", 0, 0, 17, 2)
          << p("dro_origine_x", 0, 2, 17, 5) << p("dro_origine_y", 0, 7, 17, 5) << p("dro_origine_z", 0, 12, 17, 5);
        r << cadre("cadre:1", 0, 17, 17, 13)
          << p("info_outil", 1, 18, 15, 2)
          << p("vitesse", 1, 20, 15, 3) << p("barre_s", 1, 23, 15, 1)
          << p("avance", 1, 25, 15, 3) << p("barre_f", 1, 28, 15, 1);
        r << cadre("cadre:2", 0, 30, 17, 34)
          << titre("etiquette:1", 1, 30, 15, 2, "texte=Journal (lignes envoyées)")
          << p("journal_mdi", 1, 32, 15, 31);
        // ── programme MDI au centre ──
        // 28/12/2026 : messages CNC12 comme sur le Mode manuel (historique + dernier)
        r << p("editeur_mdi", 17, 0, 57, 49)
          << cadre("cadre:3", 17, 49, 57, 15)
          << titre("etiquette:2", 18, 49, 20, 2, "texte=Messages CNC12")
          << p("messages", 18, 51, 55, 7) << p("message", 18, 58, 55, 5);
    }
    // cadres d'abord (derrière)
    std::stable_sort(r.begin(), r.end(), [](const PlacementElt &a, const PlacementElt &b) {
        return a.id.startsWith("cadre:") && !b.id.startsWith("cadre:");
    });
    return r;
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
    if (!f.open(QIODevice::ReadOnly)) {
        // 27/12/2026 : machine sans disposition à elle : celle livrée avec EazySmartNC
        // (pages et VCP de Jb). Le premier « Enregistrer » la recopie dans la machine.
        QFile d(QStringLiteral(":/defaut/disposition.json"));
        if (!d.open(QIODevice::ReadOnly)) return {};
        return QJsonDocument::fromJson(d.readAll()).object();
    }
    return QJsonDocument::fromJson(f.readAll()).object();
}

bool Disposition::existe(const QString &page)
{
    const QJsonObject o = lireTout().value(page).toObject();
    return o.value("version").toInt() == VERSION && !o.value("elements").toArray().isEmpty();
}

QString Disposition::cleVcp(const QString &page)
{
    const QString c = "monvcp@" + page;
    return existe(c) ? c : QStringLiteral("monvcp");
}

void Disposition::supprimer(const QString &page)
{
    QJsonObject tout = lireTout();
    if (!tout.contains(page)) return;
    tout.remove(page);
    QJsonObject noms = tout.value("_noms_vcp").toObject();
    if (noms.contains(page)) { noms.remove(page); tout.insert("_noms_vcp", noms); }
    QFile f(fichier());
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) f.write(QJsonDocument(tout).toJson());
}

static bool ecrireTout(const QJsonObject &tout)
{
    QDir().mkpath(QFileInfo(Disposition::fichier()).absolutePath());
    QFile f(Disposition::fichier());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    f.write(QJsonDocument(tout).toJson(QJsonDocument::Indented));
    return true;
}

QString Disposition::nomVcpBiblio(const QString &cle)
{
    const QString n = lireTout().value("_noms_vcp").toObject().value(cle).toString();
    if (!n.isEmpty()) return n;
    if (cle == QLatin1String("monvcp")) return QString::fromUtf8("Mon VCP");
    if (estVcpOrigine(cle)) return QString::fromUtf8("VCP d'origine CNC12");
    const QString s = cle.mid(7);
    if (s == "manuel" || s == "execution" || s == "mdi") return QString::fromUtf8("VCP ") + nomPage(s);
    return QString::fromUtf8("VCP ") + s;
}

QStringList Disposition::bibliothequeVcp()
{
    const QJsonObject tout = lireTout();
    QStringList l;
    for (auto it = tout.begin(); it != tout.end(); ++it)
        if (it.key().startsWith("monvcp@") && !estVcpOrigine(it.key()) && existe(it.key())) l << it.key();
    std::sort(l.begin(), l.end(), [](const QString &a, const QString &b) {
        return nomVcpBiblio(a).localeAwareCompare(nomVcpBiblio(b)) < 0; });
    l.prepend(QStringLiteral("monvcp"));
    // le VCP d'origine de CNC12 en dernier, s'il y a une peau VCP sur ce PC
    if (!vcpCnc12Complet(QRect(0, 0, COLS, ROWS)).isEmpty()) l << QStringLiteral("monvcp@cnc12");
    return l;
}

void Disposition::renommerVcp(const QString &cle, const QString &nom)
{
    QJsonObject tout = lireTout();
    QJsonObject noms = tout.value("_noms_vcp").toObject();
    noms.insert(cle, nom.trimmed());
    tout.insert("_noms_vcp", noms);
    ecrireTout(tout);
}

QString Disposition::nouvelleCleVcp()
{
    const QJsonObject tout = lireTout();
    for (int n = 1;; ++n) {
        const QString c = QString("monvcp@v%1").arg(n);   // jamais « monvcp@cnc12 »
        if (!tout.contains(c)) return c;
    }
}

QStringList Disposition::pagesAvecVcp(const QString &cle)
{
    QStringList r;
    for (const char *pg : {"manuel", "execution", "mdi"}) {
        const QString page = QString::fromLatin1(pg);
        if (!existe(page)) continue;
        for (const PlacementElt &e : charger(page))
            if (estBlocVcp(e.id) && cleBloc(e.id) == cle) { r << page; break; }
    }
    return r;
}

QRectF Disposition::boiteVcp(const QString &cle)
{
    QRectF b;
    for (const PlacementElt &e : charger(cle)) {
        const QRectF r(e.x, e.y, e.w, e.h);
        b = b.isNull() ? r : b.united(r);
    }
    return b;
}

// éléments d'une page lus dans un objet JSON de disposition.json
static QVector<PlacementElt> lireElements(const QJsonObject &o, const QString &page)
{
    using namespace Disposition;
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
        // 27/12/2026 : ancien bloc « monvcp » d'une page qui avait son VCP propre
        // (« monvcp@page ») : c'est maintenant un VCP de la bibliothèque
        if (p.id == "monvcp" && !estPageVcp(page) && existe("monvcp@" + page)) p.id = "monvcp:monvcp@" + page;
        for (int m = 0; m < 2; ++m) {
            const QString suf = m ? "_sombre" : "";
            p.cadre[m] = e.value("cadre" + suf).toString();
            p.fond[m]  = e.value("fond" + suf).toString();
            p.texte[m] = e.value("texte" + suf).toString();
        }
        r << p;
    }
    return r;
}

// 27/12/2026 : disposition livrée avec EazySmartNC (celle de Jb), page par page
static QJsonObject pageLivree(const QString &page)
{
    static QJsonObject tout = [] {
        QFile d(QStringLiteral(":/defaut/disposition.json"));
        return d.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(d.readAll()).object() : QJsonObject();
    }();
    const QJsonObject o = tout.value(page).toObject();
    return o.value("version").toInt() == Disposition::VERSION ? o : QJsonObject();
}

QVector<PlacementElt> Disposition::charger(const QString &page, bool *verrou)
{
    QJsonObject o = lireTout().value(page).toObject();
    if (o.value("version").toInt() != VERSION) o = QJsonObject();   // ancienne grille : disposition d'origine
    if (verrou) *verrou = o.value("verrou").toBool(true);
    QVector<PlacementElt> r = lireElements(o, page);
    if (r.isEmpty()) {
        if (verrou) *verrou = true;
        return defaut(page);
    }
    // Les éléments obligatoires sont toujours là
    {
        const QVector<PlacementElt> def = defaut(page);
        for (const DefElement &d : elements(page)) {
            if (!d.obligatoire || obligatoireRempli(r, d, page)) continue;
            for (const PlacementElt &e : def) if (e.id == d.id) r << e;
        }
    }
    return r;
}


// ═══════════════════════════════════════════════════════════════
//  Pupitre VCP de CNC12 <-> pupitre EazySmartNC (25/12/2026)
// ═══════════════════════════════════════════════════════════════
QString Disposition::equivalentVcp(const QString &id)
{
    if (id == "btn_arret") return "vcp:feed_hold";      // arrêt avance = Feed Hold
    if (id == "btn_stop") return "vcp:cycle_cancel";    // arrêt interne = Cycle Cancel
    return QString();
}

bool Disposition::obligatoireRempli(const QVector<PlacementElt> &p, const DefElement &d, const QString &page)
{
    const QString eq = equivalentVcp(d.id);
    static int profondeur = 0;                            // garde-fou (bloc dans le bloc)
    for (const PlacementElt &e : p) {
        if (e.id == d.id || (!eq.isEmpty() && e.id == eq)) return true;
        // 26/12/2026 : le bloc « Mon VCP » posé sur la page compte aussi : s'il
        // contient le Feed Hold / Cycle Cancel de CNC12 (ou les nôtres), nos
        // boutons obligatoires ne sont plus ajoutés de force par-dessus
        if (estBlocVcp(e.id) && profondeur == 0) {
            ++profondeur;
            const QVector<PlacementElt> bloc = charger(cleBloc(e.id));
            --profondeur;
            for (const PlacementElt &b : bloc)
                if (b.id == d.id || (!eq.isEmpty() && b.id == eq)) return true;
        }
    }
    return false;
}

static bool estPupitreEazy(const QString &id)
{
    static const QSet<QString> s = { "jauge_s", "br_m3", "br_m4", "br_auto", "br_moins", "br_pct", "br_plus",
        "br_marche", "br_arret", "jog_xp", "jog_xm", "jog_yp", "jog_ym", "jog_zp", "jog_zm", "jog_lent",
        "jog_x1", "jog_x10", "jog_x100", "jog_inc", "jog_mpg", "jauge_f", "av_moins", "av_pct", "av_plus",
        "btn_arret", "btn_stop", "btn_reset", "btn_pom", "btn_depart" };
    return s.contains(id);
}

static bool importVcp(const PlacementElt &e) { return e.id == "monvcp" || lireOptions(e.options).value("vcp_import") == "1"; }
static QRect rectDe(const PlacementElt &e) { return QRect(e.x, e.y, e.w, e.h); }

// Zone du pupitre sur une page : Exécution = le cadre qui contient l'arrêt avance
// (sinon les boutons) ; Manuel / MDI = tous les éléments du pupitre
static QRect zonePupitre(const QString &page, const QVector<PlacementElt> &p)
{
    QRect z;
    if (page == "execution") {
        const PlacementElt *arret = nullptr;
        for (const PlacementElt &e : p) if (e.id == "btn_arret") arret = &e;
        if (arret)
            for (const PlacementElt &e : p)
                if (e.id.startsWith("cadre:") && rectDe(e).contains(rectDe(*arret)))
                    if (z.isNull() || rectDe(e).width() * rectDe(e).height() < z.width() * z.height()) z = rectDe(e);
        if (!z.isNull()) return z;
        for (const PlacementElt &e : p)
            if (e.id.startsWith("btn_")) z = z.isNull() ? rectDe(e) : z.united(rectDe(e));
        return z;
    }
    for (const PlacementElt &e : p)
        if (estPupitreEazy(e.id)) z = z.isNull() ? rectDe(e) : z.united(rectDe(e));
    // les cadres du pupitre qui débordent un peu (titres) sont pris aussi
    for (const PlacementElt &e : p)
        if (e.id.startsWith("cadre:") && !z.isNull() && z.intersects(rectDe(e))) {
            const QRect i = z.intersected(rectDe(e));
            if (i.width() * i.height() * 2 > rectDe(e).width() * rectDe(e).height()) z = z.united(rectDe(e));
        }
    return z;
}

static int prochainNumero(const QVector<PlacementElt> &p, const QString &base)
{
    int n = 0;
    for (const PlacementElt &e : p)
        if (e.id.startsWith(base + ":")) n = qMax(n, e.id.mid(base.size() + 1).toInt());
    return n + 1;
}

// Boutons Centroid posés à la main (pas par l'import) et la zone qu'ils occupent,
// avec les cadres qui les entourent
static QRect zoneVcpMain(const QVector<PlacementElt> &p, int *nb = nullptr)
{
    QRect z; int n = 0;
    for (const PlacementElt &e : p)
        if (e.id.startsWith("vcp:") && !importVcp(e)) { z = z.isNull() ? rectDe(e) : z.united(rectDe(e)); ++n; }
    if (nb) *nb = n;
    if (z.isNull()) return z;
    for (const PlacementElt &e : p)
        if (e.id.startsWith("cadre:") && !importVcp(e) && z.intersects(rectDe(e))) {
            const QRect i = z.intersected(rectDe(e));
            if (i.width() * i.height() * 2 > rectDe(e).width() * rectDe(e).height()) z = z.united(rectDe(e));
        }
    return z;
}

QString Disposition::questionVcpCnc12(const QString &page, const QVector<PlacementElt> &p)
{
    int nVcp = 0;
    zoneVcpMain(p, &nVcp);
    bool eazy = false, imp = false;
    for (const PlacementElt &e : p) { if (estPupitreEazy(e.id) || e.id == "btn_arret") eazy = true; if (importVcp(e)) imp = true; }
    QStringList retire;
    if (eazy) retire << QString::fromUtf8("notre pupitre EazySmartNC");
    if (nVcp) retire << QString::fromUtf8("les %1 boutons Centroid déjà posés sur la page").arg(nVcp);
    if (imp) retire << QString::fromUtf8("le VCP déjà importé");
    QString q = QString::fromUtf8("Remplacer le pupitre de la page %1 par le VCP de CNC12 ?").arg(nomPage(page));
    if (!retire.isEmpty())
        q += QString::fromUtf8("\n\nÇa retire %1, puis pose le VCP complet de CNC12 à la place (une seule fois).")
                 .arg(retire.join(QString::fromUtf8(" et ")));
    return q;
}

// ── Zone du pupitre à remplacer sur une page (et ce qui y est retiré) ──
static QRect zoneRemplacement(const QString &page, QVector<PlacementElt> &p, QString *raison)
{
    // 25/12/2026 : un seul VCP sur la page. Les boutons Centroid déjà posés à la
    // main sont retirés aussi (sinon on se retrouvait avec deux VCP)
    QRect z = zonePupitre(page, p);
    const QRect zv = zoneVcpMain(p);
    QRect zImp;
    for (const PlacementElt &e : p) if (importVcp(e)) zImp = zImp.isNull() ? rectDe(e) : zImp.united(rectDe(e));
    if (z.isNull() || z.width() < 6 || z.height() < 8) z = zImp;
    if (z.isNull() || z.width() < 6 || z.height() < 8) z = zv;
    // boutons Centroid collés au pupitre : le VCP prend les deux places (pas de trou)
    else if (!zv.isNull() && zv.adjusted(-2, -2, 2, 2).intersects(z)) z = z.united(zv);
    if (z.isNull() || z.width() < 6 || z.height() < 8) {
        if (raison) *raison = QString::fromUtf8("Pas de pupitre sur cette page à remplacer.");
        return QRect();
    }
    // on retire tout ce qui est dans la zone (pupitre, ses cadres, ses titres),
    // l'ancien import et tous les boutons Centroid de la page
    p.erase(std::remove_if(p.begin(), p.end(), [&](const PlacementElt &e) {
                return z.contains(rectDe(e)) || importVcp(e) || e.id.startsWith("vcp:")
                    || (!zv.isNull() && zv.contains(rectDe(e))); }), p.end());
    return z;
}

// ── Tout le bloc du VCP de CNC12 dans un rectangle de la grille (26/12/2026) ──
//  fond, zones de couleur, images (logo…), réglage d'avance %, boutons sans
//  petit cadre, RESET compris (il est dans la peau avec son étendue)
QVector<PlacementElt> Disposition::vcpCnc12Complet(const QRect &z, QString *raison, int *nbBoutons)
{
    QVector<PlacementElt> r;
    PeauVcp peau;
    if (!lirePeauVcp(peau, raison)) return r;
    auto place = [&](PlacementElt &e, const PeauVcp::Place &pl) {
        const int x0 = z.x() + qRound(double(pl.c - 1) * z.width() / peau.cols);
        const int x1 = z.x() + qRound(double(pl.c - 1 + pl.cs) * z.width() / peau.cols);
        const int y0 = z.y() + qRound(double(pl.r - 1) * z.height() / peau.rows);
        const int y1 = z.y() + qRound(double(pl.r - 1 + pl.rs) * z.height() / peau.rows);
        e.x = x0; e.y = y0; e.w = qMax(1, x1 - x0); e.h = qMax(1, y1 - y0);
    };
    int nc = 0, ne = 0, ni = 0, nm = 0;
    auto num = [&](const QString &b, int &n) { return QString("%1:%2").arg(b).arg(++n); };
    // fond du VCP
    PlacementElt f; f.id = num("cadre", nc); f.x = z.x(); f.y = z.y(); f.w = z.width(); f.h = z.height();
    f.options = "vcp_import=1;monvcp=1";
    const QString fond = peau.fond.isEmpty() ? QStringLiteral("#A6A5A5") : peau.fond;
    f.fond[0] = f.fond[1] = fond; f.cadre[0] = f.cadre[1] = fond;
    r << f;
    for (const PeauVcp::Zone &zz : std::as_const(peau.zones)) {
        if (!peau.visible(zz)) continue;
        if (!zz.fond.isEmpty() || !zz.contour.isEmpty()) {
            PlacementElt c; c.id = num("cadre", nc); place(c, zz); c.options = "vcp_import=1;monvcp=1";
            c.fond[0] = c.fond[1] = zz.fond.isEmpty() ? QStringLiteral("transparent") : zz.fond;
            c.cadre[0] = c.cadre[1] = zz.contour.isEmpty() ? QStringLiteral("transparent") : zz.contour;
            r << c;
        }
        if (zz.mot >= 0) {
            PlacementElt m; m.id = num("mot", nm); place(m, zz);
            m.options = QString("mot=%1;pct=%2;align=%3;vcp_import=1;monvcp=1").arg(zz.mot).arg(zz.pct ? 1 : 0)
                            .arg(zz.motAlignH == "left" ? "" : zz.motAlignH == "right" ? "d" : "c");
            if (!zz.motCouleur.isEmpty()) m.texte[0] = m.texte[1] = zz.motCouleur;
            // le % s'affiche en bas de la zone (comme dans CNC12) : moitié basse
            if (zz.motAlignV == "bottom" && m.h >= 2) { m.y += m.h / 2; m.h -= m.h / 2; }
            r << m;
        }
    }
    for (const PeauVcp::Image &im : std::as_const(peau.images)) {
        if (!peau.visible(im)) continue;
        PlacementElt e; e.id = num("image", ni); place(e, im);
        e.options = "chemin=" + im.chemin + ";vcp_import=1;monvcp=1";
        r << e;
    }
    QSet<QString> deja;
    int nb = 0;
    for (const PeauVcp::Bouton &b : std::as_const(peau.boutons)) {
        if (!peau.visible(b)) continue;
        const QString id = "vcp:" + b.nom;
        if (deja.contains(id) || !CatalogueVcp::instance().bouton(b.nom)) continue;
        deja.insert(id);
        PlacementElt e; e.id = id; place(e, b);
        e.options = "nu=1;vcp_import=1;monvcp=1";
        r << e; ++nb;
    }
    if (nbBoutons) *nbBoutons = nb;
    Q_UNUSED(ne);
    return r;
}

bool Disposition::pupitreVcpCnc12(const QString &page, QVector<PlacementElt> &p, QString *raison)
{
    PeauVcp test;
    if (!lirePeauVcp(test, raison)) return false;
    const QRect z = zoneRemplacement(page, p, raison);
    if (z.isNull()) return false;
    int nb = 0;
    const QVector<PlacementElt> bloc = vcpCnc12Complet(z, raison, &nb);
    QVector<PlacementElt> m = bloc;
    for (PlacementElt &e : m) e.options.replace(";monvcp=1", "");
    const int n = ajouterBloc(p, m);
    if (raison) *raison = QString::fromUtf8("VCP de CNC12 posé : %1 boutons.").arg(n);
    return true;
}

// Ajoute un bloc (VCP importé ou Mon VCP) à une page : numéros libres pour les
// cadres / étiquettes / images / valeurs, boutons déjà posés ailleurs sautés.
// Rend le nombre de boutons posés.
int Disposition::ajouterBloc(QVector<PlacementElt> &p, const QVector<PlacementElt> &bloc, const QString &page)
{
    QSet<QString> deja;
    for (const PlacementElt &e : p) deja.insert(e.id);
    QSet<QString> permis;
    if (!page.isEmpty()) for (const DefElement &d : elements(page)) permis.insert(d.id);
    int boutons = 0;
    QVector<PlacementElt> fonds, autres;
    for (PlacementElt e : bloc) {
        const QString b = base(e.id);
        if (b == "cadre" || b == "etiquette" || b == "image" || b == "mot") {
            e.id = QString("%1:%2").arg(b).arg(prochainNumero(p + fonds + autres, b));
        } else if (deja.contains(e.id)) continue;               // déjà sur la page
        else if (!estVcp(e.id) && !page.isEmpty() && !permis.contains(e.id)) continue;   // pas pour cette page
        if (!e.options.contains("vcp_import=1")) e.options += (e.options.isEmpty() ? "" : ";") + QString("vcp_import=1");
        deja.insert(e.id);
        if (b == "cadre") fonds << e; else { autres << e; if (!b.isEmpty() && b != "etiquette" && b != "image" && b != "mot") ++boutons; }
    }
    for (int i = fonds.size() - 1; i >= 0; --i) p.prepend(fonds[i]);   // cadres derrière, dans l'ordre
    p += autres;
    return boutons;
}

QString Disposition::questionMonVcp(const QString &page, const QVector<PlacementElt> &p)
{
    return questionVcpCnc12(page, p).replace(QString::fromUtf8("par le VCP de CNC12"), QString::fromUtf8("par Mon VCP"))
                                    .replace(QString::fromUtf8("le VCP complet de CNC12"), QString::fromUtf8("Mon VCP"));
}

bool Disposition::injecterMonVcp(const QString &page, QVector<PlacementElt> &p, QString *raison, const QString &cle)
{
    // 26/12/2026 : Mon VCP est posé en un seul bloc (proportions gardées) à la
    // place du pupitre ; l'utilisateur le place ensuite sur la page
    const QVector<PlacementElt> mon = charger(cle);
    if (mon.isEmpty()) { if (raison) *raison = QString::fromUtf8("%1 est vide.").arg(nomVcpBiblio(cle)); return false; }
    const QString id = idBloc(cle);
    p.erase(std::remove_if(p.begin(), p.end(), [&](const PlacementElt &e) { return e.id == id; }), p.end());
    QRect z = zoneRemplacement(page, p, nullptr);
    if (z.isNull()) z = QRect(COLS - 24, 2, 22, ROWS - 4);   // pas de pupitre : à droite
    PlacementElt b;
    b.id = id;
    b.x = z.x(); b.y = z.y(); b.w = z.width(); b.h = z.height();
    p << b;
    if (raison) *raison = QString::fromUtf8("%1 posé sur la page %2 — place-le et donne-lui sa taille, puis Enregistrer.")
                              .arg(nomVcpBiblio(cle), nomPage(page));
    return true;
}

bool Disposition::pupitreEazy(const QString &page, QVector<PlacementElt> &p, QString *raison)
{
    // zone occupée par le VCP importé
    QRect z;
    for (const PlacementElt &e : p) if (importVcp(e)) z = z.isNull() ? rectDe(e) : z.united(rectDe(e));
    const QRect zv = zoneVcpMain(p);                 // boutons Centroid posés à la main
    if (z.isNull()) z = zv;
    if (z.isNull()) { if (raison) *raison = QString::fromUtf8("Pas de VCP de CNC12 sur cette page."); return false; }
    p.erase(std::remove_if(p.begin(), p.end(), [&](const PlacementElt &e) {
                return importVcp(e) || e.id.startsWith("vcp:") || z.contains(rectDe(e))
                    || (!zv.isNull() && zv.contains(rectDe(e))); }), p.end());
    // notre pupitre d'origine, ramené dans cette zone
    const QVector<PlacementElt> def = defaut(page);
    const QRect zd = zonePupitre(page, def);
    if (zd.isNull()) { if (raison) *raison = QString::fromUtf8("Pas de pupitre d'origine pour cette page."); return false; }
    QSet<QString> deja;
    for (const PlacementElt &e : p) deja.insert(e.id);
    const double sx = double(z.width()) / zd.width(), sy = double(z.height()) / zd.height();
    QHash<QString, QString> renomme;
    QVector<PlacementElt> ajout;
    for (const PlacementElt &e0 : def) {
        if (!zd.contains(rectDe(e0))) continue;
        PlacementElt e = e0;
        // cadres / étiquettes : numéros libres sur cette page
        const QString b = base(e.id);
        if ((b == "cadre" || b == "etiquette") && deja.contains(e.id)) {
            e.id = QString("%1:%2").arg(b).arg(prochainNumero(p + ajout, b));
        }
        if (deja.contains(e.id)) continue;
        const int x0 = z.x() + qRound((e0.x - zd.x()) * sx), x1 = z.x() + qRound((e0.x + e0.w - zd.x()) * sx);
        const int y0 = z.y() + qRound((e0.y - zd.y()) * sy), y1 = z.y() + qRound((e0.y + e0.h - zd.y()) * sy);
        e.x = x0; e.y = y0; e.w = qMax(1, x1 - x0); e.h = qMax(1, y1 - y0);
        deja.insert(e.id);
        ajout << e;
    }
    // cadres derrière
    for (const PlacementElt &e : ajout) if (e.id.startsWith("cadre:")) p.prepend(e);
    for (const PlacementElt &e : ajout) if (!e.id.startsWith("cadre:")) p << e;
    if (raison) *raison = QString::fromUtf8("Pupitre EazySmartNC remis.");
    return true;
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
