#pragma once
// ═════════════════════════════════════════════════════════════
//  Thème EazyNC : mode clair / mode sombre
//  Vert  #A6CE39 : actif, sélectionné
//  Orange #FF9A2E : action à faire, attention (comme « Générer G-code »)
//  Bleu-gris / gris : neutre ; DRO en bleu
//
//  Les styles écrits dans le code restent en « clair d'origine ».
//  Theme::qss() les convertit : anciennes couleurs -> nouveau thème clair,
//  puis, en mode sombre, clair -> sombre. La conversion regarde la
//  propriété (fond, texte, bord) : un texte blanc sur bouton bleu reste
//  blanc, un fond blanc devient sombre.
//  Theme::poser(w, qss) : pose un style qui suivra les changements de mode.
//  Theme::appliquer(racine) : (re)convertit tous les widgets d'une zone.
// ═════════════════════════════════════════════════════════════
#include <QString>
#include <QHash>
#include <QWidget>
#include <QSettings>
#include <QRegularExpression>
#include <QVariant>

namespace Theme {

inline bool &etatSombre()
{
    static bool s = QSettings("EazyNC", "EazyNC").value("theme/sombre", false).toBool();
    return s;
}
inline bool sombre() { return etatSombre(); }
inline void setSombre(bool on)
{
    etatSombre() = on;
    QSettings("EazyNC", "EazyNC").setValue("theme/sombre", on);
}

// Couleurs du thème courant (pour les styles écrits directement)
struct Pal {
    const char *fond, *panneau, *bord, *titre, *texte, *texteSec;
    const char *btn, *btnTexte, *btnBord, *btnSurvol;
    const char *actif, *actifTexte, *orange, *orangeTexte;
    const char *droFond, *droBord, *axe, *axeTexte, *axeSurvol, *axeAppui, *num;
    const char *onglet, *ongletTexte, *ongletSurvol, *champ, *champTexte;
};
inline const Pal &pal()
{
    static const Pal clair = {
        "#E4E8EC", "#F4F6F8", "#B7C2CC", "#5B6B7A", "#1C232A", "#5B6B7A",
        "#C9D1D8", "#2C3742", "#AAB5BF", "#D5DCE2",
        "#A6CE39", "#1E2A0A", "#FF9A2E", "#2A1500",
        "#E3EEFA", "#3E6E9E", "#2F5C8A", "#FFFFFF", "#3A6C9E", "#24496E", "#13263A",
        "#5B6B7A", "#E9EEF2", "#6C7D8D", "#FFFFFF", "#1C232A" };
    static const Pal noir = {
        "#1B2127", "#232B32", "#3A4651", "#8C9AA7", "#E6EBE6", "#8C9AA7",
        "#2E3943", "#C9D3DC", "#4A5763", "#3A4651",
        "#A6CE39", "#1E2A0A", "#FF9A2E", "#2A1500",
        "#0E1620", "#3E6E9E", "#2F5C8A", "#FFFFFF", "#3A6C9E", "#24496E", "#E6EEF6",
        "#2E3943", "#B9C4CE", "#3A4651", "#141A20", "#E6EBE6" };
    return sombre() ? noir : clair;
}

// ── Conversion des couleurs d'un style ──────────────────────
enum Role { Fond, Texte, Bord };

inline QString normHex(QString h)
{
    h = h.toUpper();
    if (h.size() == 4) h = QString("#%1%1%2%2%3%3").arg(h[1]).arg(h[2]).arg(h[3]);
    return h;
}

// Anciennes couleurs (gris CNC12, vert #3a8f34) -> nouveau thème clair
inline const QHash<QString, QString> &mapClair(Role r)
{
    static const QHash<QString, QString> fond = {
        {"#F4F4F4", "#F4F6F8"}, {"#EBEBEB", "#C9D1D8"}, {"#E8E8E8", "#E4E8EC"},
        {"#D6D6D6", "#C9D1D8"}, {"#DBDBDB", "#D5DCE2"}, {"#C0C0C0", "#B7C2CC"},
        {"#3A8F34", "#8FB52E"} };
    static const QHash<QString, QString> texte = {
        {"#3A8F34", "#5B6B7A"}, {"#6A6A7A", "#5B6B7A"}, {"#606060", "#5B6B7A"},
        {"#555555", "#5B6B7A"}, {"#404040", "#3E4C59"}, {"#303030", "#2C3742"},
        {"#202020", "#2C3742"}, {"#000000", "#1C232A"} };
    static const QHash<QString, QString> bord = {
        {"#3A8F34", "#B7C2CC"}, {"#808080", "#AAB5BF"}, {"#8A8A8A", "#AAB5BF"},
        {"#B0B0B0", "#B7C2CC"}, {"#606060", "#8C9AA7"} };
    return r == Fond ? fond : r == Texte ? texte : bord;
}
// Thème clair -> sombre
inline const QHash<QString, QString> &mapSombre(Role r)
{
    static const QHash<QString, QString> fond = {
        {"#F4F6F8", "#232B32"}, {"#FFFFFF", "#141A20"}, {"#C9D1D8", "#2E3943"},
        {"#E4E8EC", "#1B2127"}, {"#D5DCE2", "#3A4651"}, {"#B7C2CC", "#4A5763"},
        {"#E3EEFA", "#0E1620"}, {"#E6F1FB", "#14263A"}, {"#D6E8FF", "#14263A"},
        {"#EAF3DE", "#1F2A14"}, {"#FAEEDA", "#3A2A18"}, {"#FFE6CC", "#3A2A18"},
        {"#FBE3E3", "#3A1C1C"}, {"#F1F7E3", "#141C10"}, {"#F1EFE8", "#2E3943"} };
    static const QHash<QString, QString> texte = {
        {"#1C232A", "#E6EBE6"}, {"#2C3742", "#C9D3DC"}, {"#3E4C59", "#B9C4CE"},
        {"#5B6B7A", "#8C9AA7"}, {"#13263A", "#E6EEF6"}, {"#0C447C", "#9CC6F0"},
        {"#27500A", "#C0DD97"}, {"#633806", "#FFB86B"}, {"#444441", "#C9D3DC"},
        {"#A32D2D", "#F09595"}, {"#B7C2CC", "#3A4651"} };
    static const QHash<QString, QString> bord = {
        {"#B7C2CC", "#3A4651"}, {"#AAB5BF", "#4A5763"}, {"#8C9AA7", "#5B6B7A"},
        {"#FFFFFF", "#3A4651"}, {"#B4B2A9", "#4A5763"} };
    return r == Fond ? fond : r == Texte ? texte : bord;
}

inline QString convertir(const QString &qss)
{
    if (qss.isEmpty()) return qss;
    static const QRegularExpression reDecl(R"(((?:background(?:-color)?|color|border(?:-[a-z]+)*)\s*:\s*)([^;}]*))",
                                           QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression reHex(R"(#[0-9A-Fa-f]{6}\b|#[0-9A-Fa-f]{3}\b)");
    QString out; out.reserve(qss.size());
    int pos = 0;
    auto it = reDecl.globalMatch(qss);
    while (it.hasNext()) {
        const auto m = it.next();
        out += qss.mid(pos, m.capturedStart(2) - pos);
        const QString prop = m.captured(1).trimmed().toLower();
        const Role r = prop.startsWith("background") ? Fond : prop.startsWith("color") ? Texte : Bord;
        QString val = m.captured(2), res; int p = 0;
        auto ih = reHex.globalMatch(val);
        while (ih.hasNext()) {
            const auto h = ih.next();
            res += val.mid(p, h.capturedStart() - p);
            QString c = normHex(h.captured());
            c = mapClair(r).value(c, c);
            if (sombre()) c = mapSombre(r).value(c, c);
            res += c;
            p = h.capturedEnd();
        }
        res += val.mid(p);
        out += res;
        pos = m.capturedEnd(2);
    }
    out += qss.mid(pos);
    return out;
}

inline QString qss(const QString &clairOrigine) { return convertir(clairOrigine); }

// Pose un style (écrit en clair d'origine) qui suivra le mode
inline void poser(QWidget *w, const QString &clairOrigine)
{
    if (!w) return;
    w->setProperty("qssClair", clairOrigine);
    w->setStyleSheet(convertir(clairOrigine));
}

// Reconvertit tous les styles d'une zone (après changement de mode)
inline void appliquer(QWidget *racine)
{
    if (!racine) return;
    QList<QWidget*> ws = racine->findChildren<QWidget*>();
    ws.prepend(racine);
    for (QWidget *w : ws) {
        if (w->property("themeFixe").toBool()) continue;   // ex. éditeur G-code : reste clair (couleurs du code)
        QVariant v = w->property("qssClair");
        if (!v.isValid()) {
            if (w->styleSheet().isEmpty()) continue;
            w->setProperty("qssClair", w->styleSheet());
            v = w->styleSheet();
        }
        const QString s = convertir(v.toString());
        if (s != w->styleSheet()) w->setStyleSheet(s);
    }
}

} // namespace Theme
