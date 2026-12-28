#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Catalogue des boutons VCP de Centroid, lu sur le PC de
//  l'utilisateur : C:\cncm\resources\vcp\Buttons\<nom>\<nom>.xml (+ .svg)
//    <skin_event_num>  code envoyé à CNC12 (comme nos boutons)
//    <plc_output>      voyant du PLC qui allume le bouton + couleurs
//    <run><macro>      ou macro lancée (ex. park -> perform_park.cnc)
//  Rien n'est recopié dans EazySmartNC : sans CNC12, la liste est vide.
// ═══════════════════════════════════════════════════════════════
#include "cnc12dossier.h"
#include <QString>
#include <QStringList>
#include <QVector>
#include <QHash>
#include <QDir>
#include <QFile>
#include <QXmlStreamReader>
#include <QRegularExpression>

struct BoutonVcpDef
{
    QString nom;              // nom du dossier (cycle_start, x_positive…)
    QString libelle;          // nom affiché
    int evenement = -1;       // skin_event_num (-1 : macro seulement)
    int voyant = -1;          // sortie PLC du voyant (-1 : aucun)
    QString couleurOn, couleurOff;
    QString macro;            // macro à lancer (G65 "…")
    QString svg;              // icône
    QString svgOn, svgOff;    // images allumé / éteint (RESET : reset_tripped.svg) au lieu du triangle
    // <switch> de CNC12 : selon une mémoire du PLC, CNC12 montre un autre bouton
    // (MPG : manivelle filaire, ou sans fil si MEM690). On change juste l'image.
    int memBascule = -1;
    QString svgBasculeOn, svgBasculeOff;
    bool estJog() const;      // bouton de jog (grisé pendant l'usinage)
};

class CatalogueVcp
{
public:
    static CatalogueVcp &instance() { static CatalogueVcp c; return c; }
    static QString dossier() { return Cnc12::chemin(QStringLiteral("resources/vcp/Buttons")); }

    const QVector<BoutonVcpDef> &boutons() { charger(); return m_liste; }
    const BoutonVcpDef *bouton(const QString &nom)
    {
        charger();
        const int i = m_index.value(nom, -1);
        return i < 0 ? nullptr : &m_liste[i];
    }

private:
    bool m_charge = false;
    QVector<BoutonVcpDef> m_liste;
    QHash<QString, int> m_index;

    static QString libelleFr(const QString &nom)
    {
        static const QHash<QString, QString> fr = {
            {"cycle_start", "Départ cycle"}, {"cycle_cancel", "Stop cycle"}, {"feed_hold", "Arrêt avance"},
            {"reset", "Reset"}, {"single_block", "Bloc à bloc"}, {"dry_run", "Marche à vide"},
            {"x_positive", "X+"}, {"x_negative", "X−"}, {"y_positive", "Y+"}, {"y_negative", "Y−"},
            {"z_positive", "Z+"}, {"z_negative", "Z−"}, {"4th_positive", "4e axe +"}, {"4th_negative", "4e axe −"},
            {"a_positive", "A+"}, {"a_negative", "A−"}, {"b_positive", "B+"}, {"b_negative", "B−"},
            {"c_positive", "C+"}, {"c_negative", "C−"},
            {"x1", "x1"}, {"x10", "x10"}, {"x100", "x100"}, {"incr_cont", "INC / CONT"},
            {"tortoise_hare", "Lièvre / tortue"}, {"mpg", "MPG"}, {"wmpg", "Manivelle sans fil"},
            {"spindle_cw", "Broche horaire (M3)"}, {"spindle_ccw", "Broche anti-horaire (M4)"},
            {"spindle_start", "Broche marche"}, {"spindle_cancel", "Broche arrêt"},
            {"spindle_plus", "Broche +"}, {"spindle_minus", "Broche −"}, {"spindle_100", "Broche 100 %"},
            {"spindle_auto_man", "Broche auto / man"},
            {"feedrate_positive", "Avance +"}, {"feedrate_negative", "Avance −"}, {"feedrate_100", "Avance 100 %"},
            {"feedrate_75", "Avance 75 %"}, {"feedrate_50", "Avance 50 %"}, {"feedrate_25", "Avance 25 %"},
            {"rapidrate_positive", "Rapide +"}, {"rapidrate_negative", "Rapide −"}, {"rapidrate_100", "Rapide 100 %"},
            {"rapidrate_75", "Rapide 75 %"}, {"rapidrate_50", "Rapide 50 %"}, {"rapidrate_25", "Rapide 25 %"},
            {"flood_coolant", "Arrosage"}, {"mist_coolant", "Brouillard"}, {"coolant_auto_man", "Arrosage auto / man"},
            {"park", "Position repos (park)"}, {"go_home_xyz", "Retour origine machine"},
            {"goto_xy0", "Aller en X0 Y0"}, {"goto_safe_height", "Hauteur de sécurité"},
            {"work_light", "Éclairage"}, {"air_blow", "Soufflette"}, {"dust_collector", "Aspiration"},
            {"probe_indicator", "Voyant palpeur"}, {"change_tool", "Changement d'outil"},
            {"tool_check", "Contrôle outil"}, {"limit_switch_defeat", "Shunt fins de course"},
        };
        if (fr.contains(nom)) return fr.value(nom);
        QString s = nom;
        s.replace('_', ' ');
        if (!s.isEmpty()) s[0] = s[0].toUpper();
        return s;
    }

    void charger()
    {
        if (m_charge) return;
        m_charge = true;
        const QDir d(dossier());
        for (const QString &nom : d.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            QFile f(d.filePath(nom + "/" + nom + ".xml"));
            if (!f.open(QIODevice::ReadOnly)) continue;
            BoutonVcpDef b;
            b.nom = nom;
            b.libelle = libelleFr(nom);
            QXmlStreamReader x(&f);
            // 26/12/2026 : seul le <number> DANS <plc_output> est le voyant (avant, le
            // <plc_memory><number>690 du bouton MPG l'écrasait : voyant manivelle mort)
            bool dansSortie = false, dansDeclencheur = false;
            int bascule = 0;                                 // 1 = dans <switch_on>, 2 = dans <switch_off>
            QString imgOn, imgOff;
            auto svgDuGroupe = [&](const QString &g) {
                QString n2 = g; n2.remove(QRegularExpression("_group$"));
                const QString s = d.filePath(n2 + "/" + n2 + ".svg");
                return QFile::exists(s) ? s : QString();
            };
            while (!x.atEnd()) {
                x.readNext();
                if (x.isEndElement()) {
                    const QString e = x.name().toString();
                    if (e == "plc_output") dansSortie = false;
                    else if (e == "trigger") dansDeclencheur = false;
                    else if (e == "switch_on" || e == "switch_off") bascule = 0;
                    continue;
                }
                if (!x.isStartElement()) continue;
                const QString n = x.name().toString();
                if (n == "plc_output") { dansSortie = true; continue; }
                if (n == "trigger") { dansDeclencheur = true; continue; }
                if (n == "switch_on")  { bascule = 1; continue; }
                if (n == "switch_off") { bascule = 2; continue; }
                if (n == "number" && dansDeclencheur) { b.memBascule = x.readElementText().trimmed().toInt(); continue; }
                if (n == "add" && bascule) {
                    const QString s = svgDuGroupe(x.readElementText().trimmed());
                    if (bascule == 1) b.svgBasculeOn = s; else b.svgBasculeOff = s;
                    continue;
                }
                if (n == "skin_event_num") b.evenement = x.readElementText().trimmed().section(' ', 0, 0).toInt();
                else if (n == "number" && dansSortie && b.voyant < 0) b.voyant = x.readElementText().trimmed().toInt();
                else if (n == "color_on"  && dansSortie) b.couleurOn  = x.readElementText().trimmed();
                else if (n == "color_off" && dansSortie) b.couleurOff = x.readElementText().trimmed();
                else if (n == "image_on"  && dansSortie) imgOn  = x.readElementText().trimmed();
                else if (n == "image_off" && dansSortie) imgOff = x.readElementText().trimmed();
                else if (n == "macro")     b.macro      = x.readElementText().trimmed();
            }
            if (!imgOn.isEmpty() && QFile::exists(d.filePath(nom + "/" + imgOn)))  b.svgOn  = d.filePath(nom + "/" + imgOn);
            if (!imgOff.isEmpty() && QFile::exists(d.filePath(nom + "/" + imgOff))) b.svgOff = d.filePath(nom + "/" + imgOff);
            // 27/12/2026 : « Manivelle sans fil » garde toujours son image. Dans CNC12 son
            // <switch> remet la manivelle filaire tant que MEM690 (UsbMpgOn_M) est à 0, c.-à-d.
            // MPG sans fil éteinte ou sélecteur d'axe sur OFF : Jb l'a choisie exprès dans la liste.
            if (nom == "wmpg") { b.memBascule = -1; b.svgBasculeOn.clear(); b.svgBasculeOff.clear(); }
            if (b.evenement < 0 && b.macro.isEmpty()) continue;      // bouton décoratif (blank…)
            const QString svg = d.filePath(nom + "/" + nom + ".svg");
            if (QFile::exists(svg)) b.svg = svg;
            m_index.insert(nom, m_liste.size());
            m_liste << b;
        }
    }
};

inline bool BoutonVcpDef::estJog() const
{
    // Boutons de jog d'axe (X/Y/Z, axes rotatifs, tour) : déplacements manuels
    static const char *axes[] = {"x_", "y_", "z_", "4th_", "a_", "b_", "c_", "u_", "v_", "w_", "lathe_z_"};
    for (const char *a : axes)
        if (nom.startsWith(QLatin1String(a)) && (nom.contains("positive") || nom.contains("negative"))) return true;
    return false;
}
