#pragma execution_character_set("utf-8")
#include "insertnceditor.h"
#include "eazyfiledialog.h"
#include "gcodeg1g0.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QRegularExpression>
#include <QSet>

namespace {
QLabel *titre(const QString &t)
{
    auto *l = new QLabel(t);
    l->setStyleSheet("color:#2a7a2a;font-size:12pt;font-weight:bold;letter-spacing:2px;padding-top:10px;");
    return l;
}
QLabel *aide(const QString &t)
{
    auto *l = new QLabel(t); l->setWordWrap(true);
    l->setStyleSheet("color:#505050;font-size:10pt;");
    return l;
}
}

InsertNcEditor::InsertNcEditor(QWidget *parent) : QWidget(parent)
{
    setStyleSheet("InsertNcEditor{background:#D6D6D6;} QLabel{font-size:12pt;} QCheckBox{font-size:12pt;}"
                  "QPushButton{font-size:12pt;padding:6px 14px;}");
    auto *vl = new QVBoxLayout(this);
    vl->setContentsMargins(30, 20, 30, 20);
    vl->setSpacing(6);
    auto *t = new QLabel(QString::fromUtf8("INSERTION D'UN PROGRAMME .NC"));
    t->setStyleSheet("color:#303030;font-size:12pt;font-weight:bold;letter-spacing:2px;");
    vl->addWidget(t);
    vl->addWidget(aide(QString::fromUtf8(
        "Le programme choisi (Fusion, autre FAO, fait main…) est inséré tel quel à cet endroit de la gamme. "
        "Il doit être dans la même origine que ce programme. Les blocs placés après en tiennent compte "
        "(matière restante, reprise, poches)."))) ;

    vl->addWidget(titre("FICHIER"));
    {
        auto *h = new QHBoxLayout;
        m_fichier = new QLineEdit; m_fichier->setReadOnly(true);
        m_fichier->setPlaceholderText(QString::fromUtf8("aucun fichier"));
        m_fichier->setStyleSheet("font-size:12pt;background:#FFFFFF;color:#0000CC;padding:3px;");
        auto *b = new QPushButton(QString::fromUtf8("Choisir…"));
        h->addWidget(m_fichier, 1); h->addWidget(b);
        vl->addLayout(h);
        connect(b, &QPushButton::clicked, this, &InsertNcEditor::choisir);
    }
    m_info = new QLabel; m_info->setWordWrap(true);
    m_info->setStyleSheet("color:#205080;font-size:11pt;padding-top:4px;");
    vl->addWidget(m_info);

    vl->addWidget(titre("RAPIDES FUSION (LICENCE PERSO)"));
    vl->addWidget(aide(QString::fromUtf8(
        "Fusion perso sort les rapides en G1 à l'avance de coupe. Cochez pour les repasser en G0 : "
        "les mouvements qui restent au-dessus du Z donné passent en G0, les descentes se font en G0 "
        "jusqu'à ce Z puis en G1.")));
    {
        auto *h = new QHBoxLayout;
        m_g1g0 = new QCheckBox(QString::fromUtf8("Convertir G1 → G0 au-dessus de Z"));
        m_zAir = new QDoubleSpinBox; m_zAir->setRange(-1000, 1000); m_zAir->setDecimals(2);
        m_zAir->setValue(0.5); m_zAir->setSuffix(" mm"); m_zAir->setStyleSheet("font-size:12pt;");
        h->addWidget(m_g1g0); h->addWidget(m_zAir); h->addStretch();
        vl->addLayout(h);
        connect(m_g1g0, &QCheckBox::toggled, this, [this](bool on){
            m_zAir->setEnabled(on); majInfo(); if (!m_chargement) emit dataChanged(); });
        connect(m_zAir, &QDoubleSpinBox::valueChanged, this, [this]{
            majInfo(); if (!m_chargement) emit dataChanged(); });
    }
    vl->addStretch();
    charger(QJsonObject());
}

void InsertNcEditor::choisir()
{
    const QString dep = m_fichier->text().isEmpty()
        ? (EazyFileDialog::dossierProgramme().isEmpty() ? EazyFileDialog::racine() : EazyFileDialog::dossierProgramme())
        : QFileInfo(m_fichier->text()).absolutePath();
    const QString f = EazyFileDialog::ouvrir(this, QString::fromUtf8("Programme à insérer"), dep,
                                             {"nc", "tap", "cnc", "ngc", "txt"}, "NC");
    if (f.isEmpty()) return;
    m_fichier->setText(f);
    // Fusion perso reconnu : conversion cochée d'office
    QFile fi(f);
    if (fi.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString debut = QString::fromUtf8(fi.read(4000));
        if (debut.contains("Fusion for Personal Use", Qt::CaseInsensitive)) m_g1g0->setChecked(true);
    }
    majInfo();
    if (!m_chargement) emit dataChanged();
}

void InsertNcEditor::charger(const QJsonObject &d)
{
    m_chargement = true;
    m_fichier->setText(d["fichier"].toString());
    m_g1g0->setChecked(d["g1g0"].toBool(false));
    m_zAir->setValue(d["zAir"].toDouble(0.5));
    m_zAir->setEnabled(m_g1g0->isChecked());
    m_chargement = false;
    majInfo();
}

QJsonObject InsertNcEditor::donnees() const
{
    QJsonObject d;
    d["fichier"] = m_fichier->text();
    d["g1g0"] = m_g1g0->isChecked();
    d["zAir"] = m_zAir->value();
    return d;
}

void InsertNcEditor::majInfo()
{
    if (m_fichier->text().isEmpty()) { m_info->setText(QString::fromUtf8("Choisissez le programme .nc à insérer.")); return; }
    QString resume, err;
    lignes(donnees(), &resume, &err);
    m_info->setText(err.isEmpty() ? resume : "<span style='color:#B00000;'>" + err + "</span>");
}

QStringList InsertNcEditor::lignes(const QJsonObject &d, QString *resume, QString *erreur)
{
    QStringList out;
    const QString chemin = d["fichier"].toString();
    QFile f(chemin);
    if (chemin.isEmpty() || !f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (erreur) *erreur = QString::fromUtf8("Fichier introuvable : ") + chemin;
        return out;
    }
    std::vector<std::string> brut;
    {
        QTextStream ts(&f);
        while (!ts.atEnd()) brut.push_back(ts.readLine().toStdString());
    }
    int convertis = 0;
    if (d["g1g0"].toBool(false)) {
        const auto R = g1g0::convertir(brut, 0, d["zAir"].toDouble(0.5));
        convertis = R.convertis;
        if (R.convertis > 0) brut = R.lignes;
    }
    static const QRegularExpression reO("^\\s*(N\\d+\\s*)?O\\d+\\s*(\\(.*)?$", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression reFin("^\\s*(N\\d+\\s*)?(M30|M0?2)\\s*(\\(.*)?$", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression reT("T\\s*(\\d+)\\s*M0?6", QRegularExpression::CaseInsensitiveOption);
    QStringList outils; int nMouv = 0;
    for (const std::string &s : brut) {
        const QString l = QString::fromStdString(s);
        const QString t = l.trimmed();
        if (t == "%" || reO.match(t).hasMatch() || reFin.match(t).hasMatch()) continue;
        const auto m = reT.match(t.section('(', 0, 0));
        if (m.hasMatch()) outils << "T" + m.captured(1);
        if (!t.startsWith('(') && !t.isEmpty()) ++nMouv;
        out << l;
    }
    // Fin du programme inséré : le retour XY machine (G28 X Y, G53 X Y) est retiré.
    // Sinon l'outil finit au-dessus du point de référence (palpeur d'outil, poste
    // de changement) et le bloc suivant redescend en Z avant de bouger en XY.
    static const QRegularExpression reRetourXY("^\\s*(N\\d+\\s*)?[^(]*\\bG(28|53|30)\\b[^(]*[XY]", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression reMouv("^\\s*(N\\d+\\s*)?[^(]*[XYZ]\\s*-?\\d", QRegularExpression::CaseInsensitiveOption);
    int nRetire = 0;
    for (int k = out.size() - 1; k >= 0; --k) {
        const QString t = out[k].trimmed();
        if (t.isEmpty() || t.startsWith('(')) continue;
        if (reRetourXY.match(t).hasMatch()) {
            out[k] = QString::fromUtf8("( retour XY machine retire : l'outil reste au-dessus de la piece )");
            ++nRetire; continue;
        }
        if (t.contains(QRegularExpression("\\bG(28|53|30)\\b", QRegularExpression::CaseInsensitiveOption))) continue;   // G28 Z0 : garde
        if (reMouv.match(t).hasMatch()) break;          // dernier mouvement de travail atteint
    }
    if (resume) {
        QStringList u; for (const QString &o : outils) if (u.isEmpty() || u.last() != o) u << o;
        *resume = QString::fromUtf8("%1 — %2 lignes, outils : %3%4")
                      .arg(QFileInfo(chemin).fileName()).arg(nMouv)
                      .arg(u.isEmpty() ? QString::fromUtf8("aucun changement d'outil") : u.join(" → "))
                      .arg((d["g1g0"].toBool(false) ? QString::fromUtf8("<br>%1 rapides repassés en G0").arg(convertis) : QString())
                           + (nRetire ? QString::fromUtf8("<br>retour XY machine de fin retiré (l'outil reste au-dessus de la pièce)") : QString()));
    }
    return out;
}
