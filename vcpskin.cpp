#pragma execution_character_set("utf-8")
#include "cnc12dossier.h"
#include "vcpskin.h"
#include <QFile>
#include <QRegularExpression>
#include <QXmlStreamReader>

static QString couleur(const QString &s)
{
    const QString t = s.trimmed();
    if (t.isEmpty() || t.compare("Transparent", Qt::CaseInsensitive) == 0) return QString();
    return t;
}

bool lirePeauVcp(PeauVcp &peau, QString *raison)
{
    const QString base = Cnc12::dossier() + "/";
    QFile fo(base + "resources/vcp/options.xml");
    if (!fo.open(QIODevice::ReadOnly)) {
        if (raison) *raison = QString::fromUtf8("CNC12 introuvable (%1\\resources\\vcp\\options.xml).").arg(Cnc12::dossierNatif());
        return false;
    }
    const QString opt = QString::fromUtf8(fo.readAll());
    const QRegularExpressionMatch m = QRegularExpression("<Name>\\s*Skin\\s*</Name>\\s*<Value>\\s*([^<]+?)\\s*</Value>").match(opt);
    peau.nom = m.hasMatch() ? m.captured(1) : QString();
    QFile fs(base + "resources/vcp/skins/" + peau.nom + ".vcp");
    if (peau.nom.isEmpty() || !fs.open(QIODevice::ReadOnly)) {
        if (raison) *raison = QString::fromUtf8("Peau VCP de CNC12 introuvable (%1).").arg(peau.nom.isEmpty() ? "options.xml" : peau.nom + ".vcp");
        return false;
    }
    // boutons propres à la fenêtre du VCP : pas de sens dans EazySmartNC
    static const QSet<QString> fenetre = { "utils", "vcp_options", "push_free" };
    QXmlStreamReader x(&fs);
    QString bloc;                          // border / image / hide_group en cours
    PeauVcp::Zone z; PeauVcp::Image im;
    bool dansMot = false;
    while (!x.atEnd()) {
        x.readNext();
        if (x.isStartElement()) {
            const QString n = x.name().toString();
            if (n == "background" && bloc.isEmpty()) peau.fond = couleur(x.readElementText());
            else if (n == "border" && bloc.isEmpty()) { bloc = n; z = PeauVcp::Zone(); }
            else if (n == "image" && bloc.isEmpty()) { bloc = n; im = PeauVcp::Image(); }
            else if (n == "hide_group") bloc = n;
            else if (n == "plc_word" && bloc == "border") dansMot = true;
            else if (n == "button") {
                PeauVcp::Bouton b;
                const auto a = x.attributes();
                b.r = a.value("row").toInt(); b.c = a.value("column").toInt();
                b.rs = qMax(1, a.value("row_span").toInt()); b.cs = qMax(1, a.value("column_span").toInt());
                b.groupe = a.value("group").toString();
                b.nom = x.readElementText().trimmed();
                if (b.r > 0 && b.c > 0 && !b.nom.isEmpty() && !fenetre.contains(b.nom)) peau.boutons << b;
            } else if (bloc == "hide_group" && n == "group") peau.caches.insert(x.readElementText().trimmed());
            else if (bloc == "border" || bloc == "image") {
                PeauVcp::Place &p = bloc == "border" ? static_cast<PeauVcp::Place &>(z) : static_cast<PeauVcp::Place &>(im);
                const QString t = x.readElementText().trimmed();
                if (n == "column_start") p.c = t.toInt();
                else if (n == "row_start") p.r = t.toInt();
                else if (n == "column_span") p.cs = qMax(1, t.toInt());
                else if (n == "row_span") p.rs = qMax(1, t.toInt());
                else if (n == "group") p.groupe = t;
                else if (bloc == "image" && n == "path") im.chemin = base + QString(t).replace('\\', '/');
                else if (bloc == "border" && !dansMot && n == "fill") z.fond = couleur(t);
                else if (bloc == "border" && !dansMot && n == "outline_color") z.contour = couleur(t);
                else if (dansMot && n == "number") z.mot = t.toInt();
                else if (dansMot && n == "color") z.motCouleur = couleur(t);
                else if (dansMot && n == "fontsize") z.motTaille = t.toInt();
                else if (dansMot && n == "horizontalalignment") z.motAlignH = t;
                else if (dansMot && n == "verticalalignment") z.motAlignV = t;
                else if (dansMot && n == "percentage") z.pct = (t.compare("true", Qt::CaseInsensitive) == 0);
            }
        } else if (x.isEndElement()) {
            const QString n = x.name().toString();
            if (n == "plc_word") dansMot = false;
            else if (n == "border" && bloc == "border") { peau.zones << z; bloc.clear(); }
            else if (n == "image" && bloc == "image") { if (!im.chemin.isEmpty()) peau.images << im; bloc.clear(); }
            else if (n == "hide_group" && bloc == "hide_group") bloc.clear();
        }
    }
    auto etendre = [&](const PeauVcp::Place &p) {
        peau.cols = qMax(peau.cols, p.c + p.cs - 1);
        peau.rows = qMax(peau.rows, p.r + p.rs - 1);
    };
    for (const auto &b : std::as_const(peau.boutons)) etendre(b);
    for (const auto &zz : std::as_const(peau.zones)) etendre(zz);
    for (const auto &i : std::as_const(peau.images)) etendre(i);
    if (peau.boutons.isEmpty() || peau.cols <= 0 || peau.rows <= 0) {
        if (raison) *raison = QString::fromUtf8("Aucun bouton dans la peau %1.").arg(peau.nom);
        return false;
    }
    return true;
}
