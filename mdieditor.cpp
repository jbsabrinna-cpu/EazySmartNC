#pragma execution_character_set("utf-8")
#include "mdieditor.h"
#include "editeurgcode.h"
#include <QPlainTextEdit>
#include <QLineEdit>
#include <QLabel>
#include <QToolButton>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFrame>
#include <QTimer>
#include <QFile>
#include <QTextStream>
#include <QTextBlock>
#include <QTextCursor>
#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QKeyEvent>
#include <QCoreApplication>
#include <QFont>
#include <QTextEdit>
#include <QTextCharFormat>
#include <functional>

// ═════════════════════════════════════════════════════════════
MdiEditor::MdiEditor(QWidget *parent) : QWidget(parent)
{
    auto *v = new QVBoxLayout(this);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(4);

    auto *titre = new QLabel(QString::fromUtf8("Programme MDI"), this);
    titre->setStyleSheet("QLabel{font-size:11pt;font-weight:bold;color:#202020;background:transparent;border:none;}");
    titre->setTextFormat(Qt::RichText);
    titre->setText(QString::fromUtf8("Programme MDI  <span style='color:#808080;font-weight:normal;font-size:9pt;'>mdi.nc · gardé à la fermeture</span>"));
    v->addWidget(titre);

    // Éditeur façon Notepad++ : numéros de ligne, ligne courante, couleurs
    m_edit = new EditeurGCode(this);
    m_edit->setPlaceholderText(QString::fromUtf8("Tape tes lignes G-code ici, ou utilise les softkeys G0, G1…"));
    auto *ve = new QVBoxLayout;            // éditeur + barre d'état collés
    ve->setSpacing(0);
    ve->addWidget(m_edit, 1);
    v->addLayout(ve, 1);

    // Barre d'état (Ln / Col / nombre de lignes / état)
    m_lblEtat = new QLabel(this);
    m_lblEtat->setStyleSheet("QLabel{font-family:'Consolas',monospace;font-size:9pt;color:#404040;background:#E8E8E8;"
                             "border:1px solid #C8C8C8;border-top:none;padding:2px 8px;}");
    ve->addWidget(m_lblEtat);

    // ── Ligne de dialogue (comme en bas de l'écran TNC) ─────
    m_ligneDialogue = new QFrame(this);
    m_ligneDialogue->setObjectName("ligneDialogueMdi");
    m_ligneDialogue->setStyleSheet("QFrame#ligneDialogueMdi{background:#F4F4F4;border:2px solid #3a8f34;border-radius:6px;}");
    auto *vd = new QVBoxLayout(m_ligneDialogue);
    vd->setContentsMargins(8, 6, 8, 6);
    vd->setSpacing(4);
    auto *hd = new QHBoxLayout;
    hd->setSpacing(8);
    m_lblInvite = new QLabel(m_ligneDialogue);
    m_lblInvite->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:14pt;font-weight:bold;"
                               "color:#0C447C;background:transparent;border:none;}");
    m_editValeur = new QLineEdit(m_ligneDialogue);
    m_editValeur->setStyleSheet("QLineEdit{font-family:'IBM Plex Mono','Consolas',monospace;font-size:14pt;"
                                "background:#FFFFFF;color:#000000;border:2px solid #378ADD;border-radius:4px;padding:2px 6px;}");
    m_editValeur->setMinimumWidth(160);
    m_editValeur->installEventFilter(this);
    hd->addWidget(m_lblInvite);
    hd->addWidget(m_editValeur, 1);
    vd->addLayout(hd);
    m_lblApercu = new QLabel(m_ligneDialogue);
    m_lblApercu->setTextFormat(Qt::RichText);
    m_lblApercu->setStyleSheet("QLabel{font-family:'IBM Plex Mono','Consolas',monospace;font-size:12pt;"
                               "background:#FFFFFF;border:1px solid #B0B0B0;border-radius:4px;padding:3px 6px;}");
    vd->addWidget(m_lblApercu);
    m_ligneDialogue->hide();
    v->addWidget(m_ligneDialogue);

    m_lblAide = new QLabel(this);
    m_lblAide->setWordWrap(true);
    m_lblAide->setStyleSheet("QLabel{background:#FAEEDA;color:#633806;border-radius:4px;padding:3px 6px;font-size:9pt;}");
    m_lblAide->setText(QString::fromUtf8(
        "Clic ou flèches ↑/↓ pour choisir la ligne · « Exécuter ligne » (ou ▶ départ) l'exécute, "
        "puis le curseur passe à la suivante"));
    v->addWidget(m_lblAide);

    construireBarres();

    m_timerSave = new QTimer(this);
    m_timerSave->setSingleShot(true);
    m_timerSave->setInterval(800);
    connect(m_timerSave, &QTimer::timeout, this, &MdiEditor::enregistrer);
    charger();
    connect(m_edit, &QPlainTextEdit::textChanged, m_timerSave, qOverload<>(&QTimer::start));
    connect(m_edit, &QPlainTextEdit::cursorPositionChanged, this, &MdiEditor::majSurlignage);
    majSurlignage();
}

MdiEditor::~MdiEditor()
{
    enregistrer();
}

QWidget *MdiEditor::barreSoftkeys() const { return m_sk; }

// ── Softkeys ─────────────────────────────────────────────────
void MdiEditor::construireBarres()
{
    m_sk = new QStackedWidget;
    auto barre = [&]() {
        auto *w = new QWidget;
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(4, 0, 4, 0);
        h->setSpacing(2);
        m_sk->addWidget(w);
        return h;
    };
    auto sk = [&](QHBoxLayout *h, const QString &texte, std::function<void()> fn) {
        auto *b = new QToolButton;
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        b->setFocusPolicy(Qt::NoFocus);           // la saisie garde le clavier
        b->setToolButtonStyle(Qt::ToolButtonTextOnly);
        b->setText(texte);
        if (fn) connect(b, &QToolButton::clicked, this, fn);
        h->addWidget(b);
        return b;
    };

    // Barre 0 : commandes et programme
    QHBoxLayout *h0 = barre();
    sk(h0, QString::fromUtf8("G0\nrapide"),        [this]{ demarrer(Cmd::G0); });
    sk(h0, QString::fromUtf8("G1\ndroite"),        [this]{ demarrer(Cmd::G1); });
    sk(h0, QString::fromUtf8("G2 / G3\narc R"),    [this]{ demarrer(Cmd::Arc); });
    sk(h0, QString::fromUtf8("S  M\nbroche"),      [this]{ demarrer(Cmd::Broche); });
    sk(h0, QString::fromUtf8("T  M6\noutil"),      [this]{ demarrer(Cmd::Outil); });
    sk(h0, QString::fromUtf8("G54…\norigine"),     [this]{ demarrer(Cmd::Origine); });
    sk(h0, QString::fromUtf8("▲\nligne"),          [this]{ deplacerLigne(-1); });
    sk(h0, QString::fromUtf8("▼\nligne"),          [this]{ deplacerLigne(+1); });
    sk(h0, QString::fromUtf8("Supprimer\nligne"),  [this]{ supprimerLigne(); });
    sk(h0, QString::fromUtf8("Exécuter\nligne ▶"), [this]{ executerLigne(); });

    // Barre 1 : saisie d'une ligne
    QHBoxLayout *h1 = barre();
    m_skAxe[0] = sk(h1, "X", [this]{ choisirAxe('X'); });
    m_skAxe[1] = sk(h1, "Y", [this]{ choisirAxe('Y'); });
    m_skAxe[2] = sk(h1, "Z", [this]{ choisirAxe('Z'); });
    m_skPrec   = sk(h1, QString::fromUtf8("◄\nprécédent"), [this]{ precedent(); });
    sk(h1, QString::fromUtf8("►\nsuivant"),                [this]{ suivant(); });
    sk(h1, QString::fromUtf8("Ignorer\n(NO ENT)"),         [this]{ ignorer(); });
    m_skCtx[0] = sk(h1, QString(), [this]{ contexte(0); });
    m_skCtx[1] = sk(h1, QString(), [this]{ contexte(1); });
    m_skCtx[2] = sk(h1, QString(), [this]{ contexte(2); });
    sk(h1, QString::fromUtf8("FIN\n(END)"), [this]{ terminer(); });

    m_sk->setCurrentIndex(0);
}

// ── Saisie guidée ────────────────────────────────────────────
void MdiEditor::demarrer(Cmd c)
{
    m_cmd = c;
    m_fmax = false;
    m_idx = 0;
    m_champs.clear();
    auto axe = [&](QChar l) { m_champs.append({TypeChamp::Axe, l, QString()}); };
    switch (c) {
    case Cmd::G0:
        axe('X'); axe('Y'); axe('Z');
        break;
    case Cmd::G1:
        axe('X'); axe('Y'); axe('Z');
        m_champs.append({TypeChamp::Correcteur, 'R', QString()});
        m_champs.append({TypeChamp::Avance, 'F', QString()});
        break;
    case Cmd::Arc:
        axe('X'); axe('Y'); axe('Z');
        m_champs.append({TypeChamp::Rayon, 'R', QString()});
        m_champs.append({TypeChamp::Sens, 'D', QStringLiteral("2")});    // DR- = G2 par défaut
        m_champs.append({TypeChamp::Avance, 'F', QString()});
        break;
    case Cmd::Broche:
        m_champs.append({TypeChamp::Vitesse, 'S', QString()});
        m_champs.append({TypeChamp::FonctionM, 'M', QString()});
        break;
    case Cmd::Outil:
        m_champs.append({TypeChamp::Numero, 'T', QString()});
        break;
    case Cmd::Origine:
        m_champs.append({TypeChamp::Numero, 'G', QStringLiteral("54")});
        break;
    }
    m_saisie = true;
    ouvrirLigneSaisie();
    m_ligneDialogue->show();
    m_sk->setCurrentIndex(1);
    afficherChamp();
}

// ── Ligne écrite directement dans le programme pendant la saisie ──
//  Sous la ligne du curseur (ou à sa place si elle est vide) : on peut
//  donc insérer entre deux lignes, comme sur la TNC.
void MdiEditor::ouvrirLigneSaisie()
{
    QTextCursor c = m_edit->textCursor();
    if (m_insDebut >= 0 && m_insFin > m_insDebut && c.blockNumber() == m_insDebut) {
        const QTextBlock bf = m_edit->document()->findBlockByNumber(m_insFin);
        if (bf.isValid()) c = QTextCursor(bf);
    }
    if (c.block().text().trimmed().isEmpty()) {
        m_ligneCreee = false;
        m_ligneSaisie = c.blockNumber();
    } else {
        c.movePosition(QTextCursor::EndOfBlock);
        c.insertText("\n");
        m_ligneCreee = true;
        m_ligneSaisie = c.blockNumber();
    }
    m_edit->setTextCursor(QTextCursor(m_edit->document()->findBlockByNumber(m_ligneSaisie)));
    m_edit->setReadOnly(true);           // on remplit par la ligne de dialogue
    majSurlignage();
}

void MdiEditor::ecrireLigneSaisie(const QString &texte)
{
    const QTextBlock b = m_edit->document()->findBlockByNumber(m_ligneSaisie);
    if (!b.isValid()) return;
    if (b.text() == texte) return;
    QTextCursor c(b);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    c.insertText(texte);
}

void MdiEditor::fermerLigneSaisie(bool garder, const QStringList &enPlus)
{
    m_edit->setReadOnly(false);
    const QTextBlock b = m_edit->document()->findBlockByNumber(m_ligneSaisie);
    if (!b.isValid()) { m_ligneSaisie = -1; return; }
    if (!garder) {
        QTextCursor c(b);
        if (m_ligneCreee && b.previous().isValid()) {          // on enlève la ligne ajoutée
            c.setPosition(b.position() - 1);
            c.setPosition(b.position() + b.length() - 1, QTextCursor::KeepAnchor);
            c.removeSelectedText();
        } else {
            c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
            c.removeSelectedText();
        }
        m_edit->setTextCursor(c);
        m_insDebut = m_insFin = -1;
    } else {
        QTextCursor c(b);
        c.movePosition(QTextCursor::EndOfBlock);
        if (!enPlus.isEmpty()) c.insertText("\n" + enPlus.join('\n'));
        m_insDebut = b.blockNumber();
        m_insFin = c.blockNumber();
        m_edit->setTextCursor(QTextCursor(b));      // prête à être exécutée
    }
    m_ligneSaisie = -1;
    m_edit->ensureCursorVisible();
    majSurlignage();
}

void MdiEditor::afficherChamp()
{
    if (m_idx < 0) m_idx = 0;
    if (m_idx >= m_champs.size()) { terminer(); return; }
    const Champ &ch = m_champs[m_idx];
    QString invite, aide;
    QString ctx[3];
    switch (ch.type) {
    case TypeChamp::Axe:
        invite = QString("%1 ?").arg(ch.lettre);
        aide = QString::fromUtf8("Cote %1 · softkeys X/Y/Z pour changer d'axe · Ignorer si pas de %1").arg(ch.lettre);
        break;
    case TypeChamp::Correcteur:
        invite = QString::fromUtf8("Correction de rayon ?");
        aide = QString::fromUtf8("R0 = G40 (sans) · RL = G41 (à gauche) · RR = G42 (à droite) · Ignorer = inchangé");
        ctx[0] = "R0\nG40"; ctx[1] = "RL\nG41"; ctx[2] = "RR\nG42";
        break;
    case TypeChamp::Avance:
        invite = "F ?";
        aide = (m_cmd == Cmd::G1)
                   ? QString::fromUtf8("Avance en mm/min · FMAX = rapide (la ligne devient G0)")
                   : QString::fromUtf8("Avance en mm/min");
        if (m_cmd == Cmd::G1) ctx[2] = "FMAX\nrapide";
        break;
    case TypeChamp::Rayon:
        invite = "R ?";
        aide = QString::fromUtf8("Rayon de l'arc (CR) · négatif = arc de plus de 180°");
        break;
    case TypeChamp::Sens:
        invite = QString::fromUtf8("Sens de rotation ?");
        aide = QString::fromUtf8("DR− = G2 (sens horaire) · DR+ = G3 (sens trigo)");
        ctx[0] = QString::fromUtf8("DR−\nG2"); ctx[1] = "DR+\nG3";
        break;
    case TypeChamp::Vitesse:
        invite = "S ?";
        aide = QString::fromUtf8("Vitesse de broche en tr/min · Ignorer si pas de S");
        break;
    case TypeChamp::FonctionM:
        invite = "M ?";
        aide = QString::fromUtf8("M3 = broche à droite · M4 = à gauche · M5 = arrêt · ou tape un autre M");
        ctx[0] = "M3\ndroite"; ctx[1] = "M4\ngauche"; ctx[2] = QString::fromUtf8("M5\narrêt");
        break;
    case TypeChamp::Numero:
        if (ch.lettre == 'T') {
            invite = QString::fromUtf8("Outil T ?");
            aide = QString::fromUtf8("Numéro d'outil : la ligne T… M6 puis G43 H… (longueur) est créée");
        } else {
            invite = QString::fromUtf8("Origine G ?");
            aide = QString::fromUtf8("54 à 59 (G54 = origine 1)");
        }
        break;
    }
    for (int i = 0; i < 3; ++i) {
        m_skAxe[i]->setEnabled(ch.type == TypeChamp::Axe);
        m_skCtx[i]->setText(ctx[i]);
        m_skCtx[i]->setEnabled(!ctx[i].isEmpty());
    }
    m_skPrec->setEnabled(m_idx > 0);
    m_lblInvite->setText(invite);
    m_lblAide->setText(aide);
    // Sens : la valeur s'affiche en clair, elle se choisit aux softkeys
    QString val = ch.valeur;
    if (ch.type == TypeChamp::Sens) val = (ch.valeur == "3") ? "DR+" : QString::fromUtf8("DR−");
    if (ch.type == TypeChamp::Correcteur && !ch.valeur.isEmpty())
        val = ch.valeur == "40" ? "R0" : ch.valeur == "41" ? "RL" : "RR";
    m_editValeur->setText(val);
    m_editValeur->setReadOnly(ch.type == TypeChamp::Sens);
    m_editValeur->selectAll();
    m_editValeur->setFocus();
    majApercu();
}

// Valeur tapée -> champ (nombre, ou code pour correcteur / sens)
void MdiEditor::memoriserChamp()
{
    if (m_idx < 0 || m_idx >= m_champs.size()) return;
    Champ &ch = m_champs[m_idx];
    QString t = m_editValeur->text().trimmed().toUpper().replace(',', '.');
    if (ch.type == TypeChamp::Sens) return;                 // choisi aux softkeys
    if (ch.type == TypeChamp::Correcteur) {
        if (t.isEmpty()) ch.valeur.clear();
        else if (t == "R0" || t == "40" || t == "G40") ch.valeur = "40";
        else if (t == "RL" || t == "41" || t == "G41") ch.valeur = "41";
        else if (t == "RR" || t == "42" || t == "G42") ch.valeur = "42";
        return;
    }
    if (ch.type == TypeChamp::Avance && (t == "FMAX" || t == "MAX")) {
        m_fmax = true; ch.valeur.clear(); return;
    }
    if (ch.type == TypeChamp::Avance) m_fmax = false;
    if (ch.type == TypeChamp::FonctionM && t.startsWith('M')) t.remove(0, 1);
    if (ch.type == TypeChamp::Numero && (t.startsWith('T') || t.startsWith('G'))) t.remove(0, 1);
    if (ch.type == TypeChamp::Axe && !t.isEmpty() && t.at(0).isLetter()) t.remove(0, 1);
    bool ok = false;
    t.toDouble(&ok);
    ch.valeur = ok ? t : QString();
}

void MdiEditor::suivant()
{
    if (!m_saisie) return;
    memoriserChamp();
    ++m_idx;
    afficherChamp();
}

void MdiEditor::precedent()
{
    if (!m_saisie || m_idx == 0) return;
    memoriserChamp();
    --m_idx;
    afficherChamp();
}

void MdiEditor::ignorer()
{
    if (!m_saisie) return;
    if (m_idx >= 0 && m_idx < m_champs.size()) {
        Champ &ch = m_champs[m_idx];
        if (ch.type == TypeChamp::Avance) m_fmax = false;
        if (ch.type != TypeChamp::Sens) ch.valeur.clear();
    }
    ++m_idx;
    afficherChamp();
}

void MdiEditor::choisirAxe(QChar a)
{
    if (!m_saisie || m_idx >= m_champs.size() || m_champs[m_idx].type != TypeChamp::Axe) return;
    // Un autre champ d'axe a déjà cette lettre : on échange les deux
    const QChar ancienne = m_champs[m_idx].lettre;
    for (int i = 0; i < m_champs.size(); ++i)
        if (i != m_idx && m_champs[i].type == TypeChamp::Axe && m_champs[i].lettre == a)
            m_champs[i].lettre = ancienne;
    m_champs[m_idx].lettre = a;
    const QString garde = m_editValeur->text();
    afficherChamp();
    m_editValeur->setText(garde);
    m_editValeur->selectAll();
}

void MdiEditor::contexte(int n)
{
    if (!m_saisie || m_idx >= m_champs.size()) return;
    Champ &ch = m_champs[m_idx];
    switch (ch.type) {
    case TypeChamp::Correcteur:
        ch.valeur = QString::number(40 + n);
        break;
    case TypeChamp::Sens:
        ch.valeur = (n == 1) ? "3" : "2";
        break;
    case TypeChamp::FonctionM:
        ch.valeur = QString::number(3 + n);
        break;
    case TypeChamp::Avance:
        if (n == 2 && m_cmd == Cmd::G1) { m_fmax = true; ch.valeur.clear(); }
        break;
    default:
        return;
    }
    // Choix fait : champ suivant
    ++m_idx;
    afficherChamp();
}

QString MdiEditor::construireLigne(QStringList *lignesEnPlus) const
{
    auto val = [&](TypeChamp t) -> QString {
        for (const Champ &c : m_champs) if (c.type == t) return c.valeur;
        return QString();
    };
    QStringList mots;
    switch (m_cmd) {
    case Cmd::G0:
    case Cmd::G1:
    case Cmd::Arc: {
        QString code;
        if (m_cmd == Cmd::Arc) code = (val(TypeChamp::Sens) == "3") ? "G3" : "G2";
        else code = (m_cmd == Cmd::G0 || m_fmax) ? "G0" : "G1";
        mots << code;
        const QString corr = val(TypeChamp::Correcteur);
        if (!corr.isEmpty()) mots << "G" + corr;
        for (const Champ &c : m_champs)
            if (c.type == TypeChamp::Axe && !c.valeur.isEmpty()) mots << QString(c.lettre) + c.valeur;
        const QString r = val(TypeChamp::Rayon);
        if (m_cmd == Cmd::Arc && !r.isEmpty()) mots << "R" + r;
        const QString f = val(TypeChamp::Avance);
        if (code != "G0" && !f.isEmpty()) mots << "F" + f;
        break;
    }
    case Cmd::Broche: {
        const QString s = val(TypeChamp::Vitesse), m = val(TypeChamp::FonctionM);
        if (!s.isEmpty()) mots << "S" + s;
        if (!m.isEmpty()) mots << "M" + m;
        break;
    }
    case Cmd::Outil: {
        const QString t = val(TypeChamp::Numero);
        if (!t.isEmpty()) {
            mots << "T" + t << "M6";
            if (lignesEnPlus) *lignesEnPlus << "G43 H" + t;
        }
        break;
    }
    case Cmd::Origine: {
        const QString g = val(TypeChamp::Numero);
        if (!g.isEmpty()) mots << "G" + g;
        break;
    }
    }
    return mots.join(' ');
}

void MdiEditor::majApercu()
{
    // Copie de travail : la valeur en cours de frappe compte déjà
    const QVector<Champ> sauve = m_champs;
    const bool fmaxSauve = m_fmax;
    memoriserChamp();
    QStringList enPlus;
    const QString l = construireLigne(&enPlus);
    m_champs = sauve;
    m_fmax = fmaxSauve;
    if (m_ligneSaisie >= 0) ecrireLigneSaisie(l);
    QString html = l.isEmpty() ? QString("<span style='color:#9E9E9E;'>…</span>") : GCodeCouleurs::ligneHtml(l);
    for (const QString &e : enPlus) html += "<br>" + GCodeCouleurs::ligneHtml(e);
    m_lblApercu->setText(html);
}

void MdiEditor::terminer()
{
    if (!m_saisie) return;
    if (m_idx < m_champs.size()) memoriserChamp();
    QStringList enPlus;
    const QString l = construireLigne(&enPlus);
    m_saisie = false;
    m_ligneDialogue->hide();
    m_sk->setCurrentIndex(0);
    m_lblAide->setText(QString::fromUtf8(
        "Clic ou flèches ↑/↓ pour choisir la ligne · « Exécuter ligne » (ou ▶ départ) l'exécute, "
        "puis le curseur passe à la suivante"));
    // Une ligne G0/G1 sans aucun axe ni correcteur ne fait rien : on ne l'écrit pas
    const bool vide = l.isEmpty() || l == "G0" || l == "G1" || l == "G2" || l == "G3";
    if (!vide) ecrireLigneSaisie(l);
    fermerLigneSaisie(!vide, enPlus);
    m_edit->setFocus();
}

void MdiEditor::annuler()
{
    m_lblAide->setText(QString::fromUtf8(
        "Clic ou flèches ↑/↓ pour choisir la ligne · « Exécuter ligne » (ou ▶ départ) l'exécute, "
        "puis le curseur passe à la suivante"));
    m_saisie = false;
    fermerLigneSaisie(false);
    m_ligneDialogue->hide();
    m_sk->setCurrentIndex(0);
    m_edit->setFocus();
}

// Insère sous la ligne du curseur (ou à sa place si elle est vide)
void MdiEditor::insererLignes(const QStringList &lignes)
{
    QTextCursor c = m_edit->textCursor();
    // Curseur resté sur le début du dernier groupe inséré : on écrit après
    // tout le groupe (sinon « S… M3 » tombait entre « T5 M6 » et « G43 H5 »)
    if (m_insDebut >= 0 && m_insFin > m_insDebut && c.blockNumber() == m_insDebut) {
        const QTextBlock bf = m_edit->document()->findBlockByNumber(m_insFin);
        if (bf.isValid()) c = QTextCursor(bf);
    }
    c.beginEditBlock();
    const bool vide = c.block().text().trimmed().isEmpty();
    if (vide) {
        c.movePosition(QTextCursor::StartOfBlock);
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.insertText(lignes.join('\n'));
    } else {
        c.movePosition(QTextCursor::EndOfBlock);
        c.insertText("\n" + lignes.join('\n'));
    }
    c.endEditBlock();
    // Curseur sur la 1re ligne insérée, prête à être exécutée
    QTextBlock b = c.block();
    m_insFin = b.blockNumber();
    for (int i = 1; i < lignes.size() && b.previous().isValid(); ++i) b = b.previous();
    m_insDebut = b.blockNumber();
    QTextCursor dest(b);
    m_edit->setTextCursor(dest);
    m_edit->ensureCursorVisible();
}

// ── Programme MDI ────────────────────────────────────────────
void MdiEditor::deplacerLigne(int delta)
{
    QTextCursor c = m_edit->textCursor();
    c.movePosition(delta < 0 ? QTextCursor::PreviousBlock : QTextCursor::NextBlock);
    c.movePosition(QTextCursor::StartOfBlock);
    m_edit->setTextCursor(c);
    m_edit->ensureCursorVisible();
    m_edit->setFocus();
}

void MdiEditor::supprimerLigne()
{
    QTextCursor c = m_edit->textCursor();
    const QTextBlock b = c.block();
    c.beginEditBlock();
    if (b.next().isValid()) {                 // la ligne et son retour à la ligne
        c.setPosition(b.position());
        c.setPosition(b.next().position(), QTextCursor::KeepAnchor);
    } else if (b.previous().isValid()) {      // dernière ligne : avec le retour d'avant
        c.setPosition(b.position() - 1);
        c.setPosition(b.position() + b.length() - 1, QTextCursor::KeepAnchor);
    } else {
        c.setPosition(b.position());
        c.setPosition(b.position() + b.length() - 1, QTextCursor::KeepAnchor);
    }
    c.removeSelectedText();
    c.endEditBlock();
    m_ligneOk = m_ligneErreur = -1;
    m_insDebut = m_insFin = -1;
    m_edit->setTextCursor(c);
    m_edit->setFocus();
    majSurlignage();
}

void MdiEditor::executerLigne()
{
    if (m_saisie) terminer();
    QTextBlock b = m_edit->textCursor().block();
    // Ligne vide ou commentaire seul : on passe à la suivante
    static const QRegularExpression comm("\\([^)]*\\)|;.*$");
    QString cmd = b.text();
    cmd.remove(comm);
    cmd = cmd.simplified();
    if (cmd.isEmpty()) { deplacerLigne(+1); return; }
    m_ligneEnvoyee = b.blockNumber();
    majSurlignage();
    emit commande(cmd);
}

void MdiEditor::ligneEnvoyee(bool ok)
{
    if (m_ligneEnvoyee < 0) return;
    const int n = m_ligneEnvoyee;
    m_ligneEnvoyee = -1;
    if (ok) {
        m_ligneOk = n; m_ligneErreur = -1;
        // pas à pas : le curseur passe à la ligne suivante
        QTextBlock b = m_edit->document()->findBlockByNumber(n);
        if (b.next().isValid()) {
            QTextCursor c(b.next());
            m_edit->setTextCursor(c);
            m_edit->ensureCursorVisible();
        }
    } else {
        m_ligneErreur = n;
    }
    majSurlignage();
}

void MdiEditor::majSurlignage()
{
    m_edit->setMarqueurs(m_ligneOk, m_ligneErreur);
    m_edit->setLigneMiseEnAvant(m_ligneSaisie);
    // Barre d'état façon Notepad++
    const QTextCursor c = m_edit->textCursor();
    QString etat;
    if (m_saisie) {
        const char *noms[] = {"G0", "G1", "G2/G3", "S M", "T M6", "G54…"};
        etat = QString::fromUtf8("Saisie %1").arg(QString::fromUtf8(noms[int(m_cmd)]));
    } else if (m_ligneEnvoyee >= 0) {
        etat = QString::fromUtf8("Envoyée à CNC12");
    } else {
        etat = QString::fromUtf8("Prêt");
    }
    m_lblEtat->setText(QString::fromUtf8("Ln %1, Col %2    ·    %3 ligne(s)    ·    %4")
                           .arg(c.blockNumber() + 1).arg(c.positionInBlock() + 1)
                           .arg(m_edit->document()->blockCount()).arg(etat));
}

QString MdiEditor::cheminFichier() const
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/mdi.nc");
}

void MdiEditor::charger()
{
    QFile f(cheminFichier());
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    QTextStream in(&f);
    m_edit->setPlainText(in.readAll());
    QTextCursor c(m_edit->document()->lastBlock());
    m_edit->setTextCursor(c);
}

void MdiEditor::enregistrer()
{
    if (!m_edit) return;
    QFile f(cheminFichier());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) return;
    QTextStream out(&f);
    out << m_edit->toPlainText();
}

// ── Clavier de la ligne de dialogue ─────────────────────────
bool MdiEditor::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == m_editValeur && ev->type() == QEvent::KeyPress && m_saisie) {
        auto *k = static_cast<QKeyEvent *>(ev);
        switch (k->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (k->modifiers() & Qt::ControlModifier) terminer();   // Ctrl+Entrée = FIN
            else suivant();                                          // vide = ignoré
            return true;
        case Qt::Key_Down:   suivant();   return true;
        case Qt::Key_Up:     precedent(); return true;
        case Qt::Key_Escape: annuler();   return true;
        default: break;
        }
    }
    if (obj == m_editValeur && ev->type() == QEvent::KeyRelease && m_saisie)
        majApercu();
    return QWidget::eventFilter(obj, ev);
}
