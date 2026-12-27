#pragma execution_character_set("utf-8")
#include "mdieditor.h"
#include "unites.h"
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
#include <QTextDocument>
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
    titre->setStyleSheet("QLabel{font-size:16pt;font-weight:bold;color:#202020;background:transparent;border:none;}");
    titre->setTextFormat(Qt::RichText);
    titre->setText(QString::fromUtf8("Programme MDI  <span style='color:#808080;font-weight:normal;font-size:12pt;'>mdi.nc · gardé à la fermeture</span>"));
    v->addWidget(titre);

    // Éditeur façon Notepad++ : numéros de ligne, ligne courante, couleurs
    m_edit = new EditeurGCode(this);
    m_edit->setProperty("themeFixe", true);        // fond blanc même en mode sombre (couleurs du G-code)
    m_edit->setPremierNumero(1);           // 26/12/2026 : plus de BEGIN PGM, lignes à partir de 1
    {   // 27/12/2026 : texte du MDI doublé (14 → 28 pt), lisible de loin à la machine
        QFont f = m_edit->font();
        f.setPointSize(28);
        m_edit->setFont(f);
        // la feuille de style du thème impose sa taille : on la redonne ici
        m_edit->setStyleSheet(m_edit->styleSheet() + "QPlainTextEdit{font-family:'Consolas';font-size:28pt;}");
    }
    m_edit->installEventFilter(this);      // saisie guidée : le clavier écrit dans le bloc
    auto *ve = new QVBoxLayout;            // éditeur + barre d'état collés
    ve->setSpacing(0);
    ve->addWidget(m_edit, 1);
    v->addLayout(ve, 1);

    // Barre d'état (Ln / Col / nombre de lignes / état)
    m_lblEtat = new QLabel(this);
    m_lblEtat->setStyleSheet("QLabel{font-family:'Consolas',monospace;font-size:14pt;color:#404040;background:#E8E8E8;"
                             "border:1px solid #C8C8C8;border-top:none;padding:2px 8px;}");
    ve->addWidget(m_lblEtat);

    m_lblAide = new QLabel(this);
    m_lblAide->setWordWrap(true);
    m_lblAide->setStyleSheet("QLabel{background:#FAEEDA;color:#633806;border-radius:4px;padding:4px 8px;font-size:14pt;}");
    m_lblAide->setText(QString::fromUtf8(
        "Clic ou flèches ↑/↓ pour choisir la ligne · Départ cycle l'exécute, "
        "puis le curseur passe à la commande suivante"));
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
    if (m_saisie) annuler();
    enregistrer();
}

// ── BEGIN PGM / END PGM (comme le $MDI de la TNC) ───────────
//  Ce sont des commentaires pour CNC12 : jamais envoyés.
bool MdiEditor::estLignePgm(const QString &texte)
{
    static const QRegularExpression re("^\\s*;\\s*(BEGIN|END) PGM\\b");
    return re.match(texte).hasMatch();
}

void MdiEditor::assurerEnTete()
{
    // 26/12/2026 : plus de lignes BEGIN PGM / END PGM. On enlève celles
    // d'un ancien mdi.nc (le reste du programme ne bouge pas).
    QTextDocument *d = m_edit->document();
    for (QTextBlock b = d->lastBlock(); b.isValid();) {
        const QTextBlock prec = b.previous();
        if (estLignePgm(b.text())) {
            QTextCursor c(b);
            if (prec.isValid()) {                 // avec le retour à la ligne d'avant
                c.setPosition(prec.position() + prec.length() - 1);
                c.setPosition(b.position() + b.length() - 1, QTextCursor::KeepAnchor);
            } else if (b.next().isValid()) {      // première ligne : avec son retour à la ligne
                c.setPosition(b.position());
                c.setPosition(b.next().position(), QTextCursor::KeepAnchor);
            } else {
                c.setPosition(b.position());
                c.setPosition(b.position() + b.length() - 1, QTextCursor::KeepAnchor);
            }
            c.removeSelectedText();
        }
        b = prec;
    }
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
    // 26/12/2026 : plus de softkey « Exécuter ligne » : Départ cycle (bouton
    // Centroid, manivelle, clavier) exécute la ligne choisie, comme dans CNC12
    sk(h0, QString(), nullptr)->setEnabled(false);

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
    m_commentaire.clear();
    m_enCommentaire = false;
    ouvrirLigneSaisie();
    m_sk->setCurrentIndex(1);
    m_edit->setFocus();
    afficherChamp();
}

// ── Ligne écrite directement dans le programme pendant la saisie ──
//  Sous la ligne du curseur (ou à sa place si elle est vide) : on peut
//  donc insérer entre deux lignes, comme sur la TNC.
void MdiEditor::ouvrirLigneSaisie()
{
    assurerEnTete();
    QTextCursor c = m_edit->textCursor();
    // Sur END PGM : le nouveau bloc va juste avant
    static const QRegularExpression fin("^\\s*;\\s*END PGM\\b");
    if (fin.match(c.block().text()).hasMatch() && c.block().previous().isValid())
        c = QTextCursor(c.block().previous());
    if (m_insDebut >= 0 && m_insFin > m_insDebut && c.blockNumber() == m_insDebut) {
        const QTextBlock bf = m_edit->document()->findBlockByNumber(m_insFin);
        if (bf.isValid()) c = QTextCursor(bf);
    }
    if (c.block().text().trimmed().isEmpty() && c.blockNumber() > 0) {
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
    QString aide;
    QString ctx[3];
    switch (ch.type) {
    case TypeChamp::Axe:
        aide = QString::fromUtf8("Cote %1 ? · tape la valeur (− pour changer le signe) · touches ou softkeys X/Y/Z pour changer d'axe · "
                                 "ENT = suivant · Ignorer (NO ENT) si pas de %1 · « ; » = commentaire · FIN = bloc terminé").arg(ch.lettre);
        break;
    case TypeChamp::Correcteur:
        aide = QString::fromUtf8("Correction de rayon ? R0 = G40 (sans) · RL = G41 (à gauche) · RR = G42 (à droite) · Ignorer = inchangé");
        ctx[0] = "R0\nG40"; ctx[1] = "RL\nG41"; ctx[2] = "RR\nG42";
        break;
    case TypeChamp::Avance:
        // Pas de « rapide » ici : pour un déplacement rapide, c'est la touche G0
        aide = Unites::texteCnc(QString::fromUtf8("Avance F ? en mm/min"));   // unité de CNC12
        break;
    case TypeChamp::Rayon:
        aide = QString::fromUtf8("Rayon de l'arc R ? (CR) · négatif = arc de plus de 180°");
        break;
    case TypeChamp::Sens:
        aide = QString::fromUtf8("Sens de rotation ? DR− = G2 (sens horaire) · DR+ = G3 (sens trigo)");
        ctx[0] = QString::fromUtf8("DR−\nG2"); ctx[1] = "DR+\nG3";
        break;
    case TypeChamp::Vitesse:
        aide = QString::fromUtf8("Vitesse de broche S ? en tr/min · Ignorer si pas de S");
        break;
    case TypeChamp::FonctionM:
        aide = QString::fromUtf8("Fonction M ? M3 = broche à droite · M4 = à gauche · M5 = arrêt · ou tape un autre M");
        ctx[0] = "M3\ndroite"; ctx[1] = "M4\ngauche"; ctx[2] = QString::fromUtf8("M5\narrêt");
        break;
    case TypeChamp::Numero:
        aide = (ch.lettre == 'T')
                   ? QString::fromUtf8("Numéro d'outil T ? : le bloc T… M6 puis G43 H… (longueur) est créé")
                   : QString::fromUtf8("Origine G ? : 54 à 59 (G54 = origine 1)");
        break;
    }
    for (int i = 0; i < 3; ++i) {
        m_skAxe[i]->setEnabled(ch.type == TypeChamp::Axe);
        m_skCtx[i]->setText(ctx[i]);
        m_skCtx[i]->setEnabled(!ctx[i].isEmpty());
    }
    m_skPrec->setEnabled(m_idx > 0);
    m_lblAide->setText(aide);
    m_frappe = valeurAffichee(ch);
    majApercu();
}

// Valeur d'un champ telle qu'on la tape / la relit (R0, RL, DR+, FMAX…)
QString MdiEditor::valeurAffichee(const Champ &ch) const
{
    if (ch.type == TypeChamp::Sens) return (ch.valeur == "3") ? "DR+" : QString::fromUtf8("DR−");
    if (ch.type == TypeChamp::Correcteur && !ch.valeur.isEmpty())
        return ch.valeur == "40" ? "R0" : ch.valeur == "41" ? "RL" : "RR";
    if (ch.type == TypeChamp::Avance && m_fmax) return "FMAX";
    return ch.valeur;
}

// Question affichée dans le bloc à la place du champ courant
QString MdiEditor::invite(const Champ &ch) const
{
    switch (ch.type) {
    case TypeChamp::Axe:        return QString("%1 ?").arg(ch.lettre);
    case TypeChamp::Correcteur: return QStringLiteral("R0/RL/RR ?");
    case TypeChamp::Avance:     return QStringLiteral("F ?");
    case TypeChamp::Rayon:      return QStringLiteral("R ?");
    case TypeChamp::Sens:       return QStringLiteral("DR ?");
    case TypeChamp::Vitesse:    return QStringLiteral("S ?");
    case TypeChamp::FonctionM:  return QStringLiteral("M ?");
    case TypeChamp::Numero:     return ch.lettre == 'T' ? QStringLiteral("T ?") : QStringLiteral("G ?");
    }
    return QStringLiteral("?");
}

// Valeur tapée -> champ (nombre, ou code pour correcteur / sens)
void MdiEditor::memoriserChamp()
{
    if (m_idx < 0 || m_idx >= m_champs.size()) return;
    Champ &ch = m_champs[m_idx];
    QString t = m_frappe.trimmed().toUpper().replace(',', '.').replace(QString::fromUtf8("−"), "-");
    if (ch.type == TypeChamp::Sens) return;                 // choisi aux softkeys
    if (ch.type == TypeChamp::Correcteur) {
        if (t.isEmpty()) ch.valeur.clear();
        else if (t == "R0" || t == "40" || t == "G40") ch.valeur = "40";
        else if (t == "RL" || t == "41" || t == "G41") ch.valeur = "41";
        else if (t == "RR" || t == "42" || t == "G42") ch.valeur = "42";
        return;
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
    const QString garde = m_frappe;
    afficherChamp();
    m_frappe = garde;
    majApercu();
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
        break;
    default:
        return;
    }
    // Choix fait : champ suivant
    ++m_idx;
    afficherChamp();
}

// Bloc façon TNC : signe toujours écrit sur les cotes, colonnes alignées.
//  enCours = bloc en saisie : le champ courant montre la question
//  (« Y ? ») ou ce qui est en train d'être tapé.
QString MdiEditor::construireLigne(QStringList *lignesEnPlus, bool enCours) const
{
    auto signe = [](const QString &v) -> QString {
        if (v.isEmpty()) return v;
        if (v.startsWith('-') || v.startsWith('+')) return v;
        return "+" + v;
    };
    auto colonne = [](const QString &mot, int largeur) {
        return mot.leftJustified(largeur, ' ');
    };
    // Valeur d'un champ, ou ce qui s'affiche pour le champ en saisie
    auto courant = [&](int i) -> bool { return enCours && i == m_idx && i < m_champs.size(); };
    // Mot en cours de frappe : « F3000▌ », mais « FMAX▌ » / « M3▌ » tels quels
    auto motFrappe = [&](const QString &lettre) -> QString {
        if (m_frappe.isEmpty()) return lettre + " ?";
        const QString f = m_frappe.at(0).isLetter() ? m_frappe : lettre + m_frappe;
        return f + QString::fromUtf8("▌");
    };
    auto frappe = [&]() -> QString {
        return m_frappe.isEmpty() ? invite(m_champs[m_idx]) : m_frappe + QString::fromUtf8("▌");
    };
    auto val = [&](TypeChamp t, int *indice = nullptr) -> QString {
        for (int i = 0; i < m_champs.size(); ++i)
            if (m_champs[i].type == t) { if (indice) *indice = i; return m_champs[i].valeur; }
        if (indice) *indice = -1;
        return QString();
    };
    QStringList mots;
    QString ligne;
    switch (m_cmd) {
    case Cmd::G0:
    case Cmd::G1:
    case Cmd::Arc: {
        int iS = -1, iC = -1, iR = -1, iF = -1;
        const QString sens = val(TypeChamp::Sens, &iS);
        QString code;
        if (m_cmd == Cmd::Arc) code = (sens == "3") ? "G3" : "G2";
        else code = (m_cmd == Cmd::G0 || m_fmax) ? "G0" : "G1";
        ligne = colonne(code, 4);
        const QString corr = val(TypeChamp::Correcteur, &iC);
        if (courant(iC)) { const QString q = frappe(); ligne += colonne(q, qMax(6, q.size() + 2)); }
        else if (!corr.isEmpty()) ligne += colonne("G" + corr, 6);
        for (int i = 0; i < m_champs.size(); ++i) {
            const Champ &c = m_champs[i];
            if (c.type != TypeChamp::Axe) continue;
            if (courant(i)) ligne += colonne(QString(c.lettre) + (m_frappe.isEmpty() ? QString(" ?") : signe(m_frappe) + QString::fromUtf8("▌")), 12);
            else if (!c.valeur.isEmpty()) ligne += colonne(QString(c.lettre) + signe(c.valeur), 12);
        }
        const QString r = val(TypeChamp::Rayon, &iR);
        if (m_cmd == Cmd::Arc) {
            if (courant(iR)) ligne += colonne(m_frappe.isEmpty() ? QStringLiteral("R ?") : "R" + signe(m_frappe) + QString::fromUtf8("▌"), 12);
            else if (!r.isEmpty()) ligne += colonne("R" + signe(r), 12);
            if (courant(iS)) ligne += colonne(QString::fromUtf8("DR ? ") + valeurAffichee(m_champs[iS]), 10);
        }
        const QString f = val(TypeChamp::Avance, &iF);
        if (courant(iF)) ligne += motFrappe("F");
        else if (code != "G0" && !f.isEmpty()) ligne += "F" + f;
        break;
    }
    case Cmd::Broche: {
        int iS = -1, iM = -1;
        const QString sv = val(TypeChamp::Vitesse, &iS), m = val(TypeChamp::FonctionM, &iM);
        if (courant(iS)) mots << motFrappe("S");
        else if (!sv.isEmpty()) mots << "S" + sv;
        if (courant(iM)) mots << motFrappe("M");
        else if (!m.isEmpty()) mots << "M" + m;
        ligne = mots.join("  ");
        break;
    }
    case Cmd::Outil: {
        int iT = -1;
        const QString t = val(TypeChamp::Numero, &iT);
        if (courant(iT)) ligne = motFrappe("T");
        else if (!t.isEmpty()) {
            ligne = "T" + t + " M6";
            if (lignesEnPlus) *lignesEnPlus << "G43 H" + t;
        }
        break;
    }
    case Cmd::Origine: {
        int iG = -1;
        const QString g = val(TypeChamp::Numero, &iG);
        if (courant(iG)) ligne = motFrappe("G");
        else if (!g.isEmpty()) ligne = "G" + g;
        break;
    }
    }
    ligne = ligne.trimmed();
    // Commentaire « ; » en fin de bloc
    if ((enCours && m_enCommentaire) || !m_commentaire.isEmpty()) {
        const QString base = ligne.isEmpty() ? QString() : ligne.leftJustified(qMax(ligne.size() + 2, 40), ' ');
        ligne = base + "; " + m_commentaire + ((enCours && m_enCommentaire) ? QString::fromUtf8("▌") : QString());
    }
    return enCours ? ligne : ligne.trimmed();
}

void MdiEditor::majApercu()
{
    if (m_ligneSaisie >= 0) ecrireLigneSaisie(construireLigne(nullptr, true));
    majSurlignage();
}

void MdiEditor::terminer()
{
    if (!m_saisie) return;
    if (m_idx < m_champs.size()) memoriserChamp();
    QStringList enPlus;
    QString l = construireLigne(&enPlus);
    m_saisie = false;
    m_enCommentaire = false;
    m_sk->setCurrentIndex(0);
    m_lblAide->setText(QString::fromUtf8(
        "Clic ou flèches ↑/↓ pour choisir la ligne · Départ cycle l'exécute, "
        "puis le curseur passe à la commande suivante"));
    // Un bloc G0/G1 sans aucun axe ni correcteur ne fait rien : on ne l'écrit pas
    // (sauf s'il porte un commentaire : il devient une ligne de commentaire)
    QString code = l;
    const int pc = code.indexOf(';');
    if (pc >= 0) code = code.left(pc);
    code = code.simplified();
    const bool sansCode = code.isEmpty() || code == "G0" || code == "G1" || code == "G2" || code == "G3";
    const bool vide = sansCode && m_commentaire.trimmed().isEmpty();
    if (sansCode && !vide) l = "; " + m_commentaire.trimmed();
    m_commentaire.clear();
    if (!vide) ecrireLigneSaisie(l);
    fermerLigneSaisie(!vide, enPlus);
    m_edit->setFocus();
}

void MdiEditor::annuler()
{
    m_lblAide->setText(QString::fromUtf8(
        "Clic ou flèches ↑/↓ pour choisir la ligne · Départ cycle l'exécute, "
        "puis le curseur passe à la commande suivante"));
    m_saisie = false;
    m_enCommentaire = false;
    m_commentaire.clear();
    fermerLigneSaisie(false);
    m_sk->setCurrentIndex(0);
    m_edit->setFocus();
}

// Insère sous la ligne du curseur (ou à sa place si elle est vide)
void MdiEditor::insererLignes(const QStringList &lignes)
{
    assurerEnTete();
    QTextCursor c = m_edit->textCursor();
    if (estLignePgm(c.block().text()) && c.blockNumber() > 0 && c.block().previous().isValid())
        c = QTextCursor(c.block().previous());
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
    if (estLignePgm(b.text())) return;        // BEGIN PGM / END PGM restent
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

QString MdiEditor::commandeDe(const QString &texte)
{
    static const QRegularExpression comm("\\([^)]*\\)|;.*$");
    QString cmd = texte;
    cmd.remove(comm);
    cmd = cmd.simplified();
    static const QRegularExpression plus("([A-Za-z])\\s*\\+");
    cmd.replace(plus, "\\1");                 // X+150 -> X150 pour CNC12
    // Tapé au clavier comme dans CNC12 : minuscules et mots collés acceptés.
    // « g1x100y-5f200 » part en « G1 X100 Y-5 F200 ». Le texte entre
    // guillemets (chemin de macro G65 "...") et entre crochets [expression]
    // n'est pas touché.
    QString out;
    out.reserve(cmd.size() + 8);
    bool guil = false;
    int crochet = 0;
    for (int i = 0; i < cmd.size(); ++i) {
        const QChar c = cmd.at(i);
        if (c == '"') guil = !guil;
        else if (!guil && c == '[') ++crochet;
        else if (!guil && c == ']' && crochet > 0) --crochet;
        if (guil || crochet > 0 || c == '"' || c == ']') { out += c; continue; }
        if (c.isLetter() && !out.isEmpty()) {
            const QChar p = out.at(out.size() - 1);
            if (p.isDigit() || p == '.' || p == ']') out += ' ';
        }
        out += c.toUpper();
    }
    return out.simplified();
}

void MdiEditor::executerLigne()
{
    if (m_saisie) terminer();
    QTextBlock b = m_edit->textCursor().block();
    // Ligne vide, commentaire ou END PGM : on prend la commande suivante ;
    // s'il n'y en a pas, rien ne part et on le dit (avant : rien ne se passait)
    QString cmd = commandeDe(b.text());
    while (cmd.isEmpty() && b.next().isValid()) { b = b.next(); cmd = commandeDe(b.text()); }
    if (cmd.isEmpty()) {
        m_lblEtat->setText(QString::fromUtf8("Pas de commande sur cette ligne ni après — "
                                             "choisis la ligne à exécuter (clic ou ↑/↓)"));
        return;
    }
    if (b.blockNumber() != m_edit->textCursor().blockNumber()) {
        m_edit->setTextCursor(QTextCursor(b));
        m_edit->ensureCursorVisible();
    }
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
        // pas à pas : le curseur passe à la commande suivante. S'il n'y en a
        // plus (END PGM derrière), il reste sur la ligne exécutée : un nouveau
        // Départ la refait au lieu de tomber sur END PGM et de ne rien faire
        QTextBlock b = m_edit->document()->findBlockByNumber(n);
        QTextBlock s = b.next();
        while (s.isValid() && commandeDe(s.text()).isEmpty()) s = s.next();
        if (s.isValid()) {
            m_edit->setTextCursor(QTextCursor(s));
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
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&f);
        m_edit->setPlainText(in.readAll());
    }
    assurerEnTete();
    // Curseur sur la dernière ligne
    m_edit->setTextCursor(QTextCursor(m_edit->document()->lastBlock()));
}

void MdiEditor::enregistrer()
{
    if (!m_edit) return;
    if (m_saisie) { m_timerSave->start(); return; }   // bloc en saisie : plus tard
    QFile f(cheminFichier());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) return;
    QTextStream out(&f);
    out << m_edit->toPlainText();
}

// ── Clavier pendant la saisie guidée : il écrit dans le bloc ──
bool MdiEditor::toucheSaisie(QKeyEvent *k)
{
    const int key = k->key();
    const QString txt = k->text();
    if (m_idx < 0 || m_idx >= m_champs.size()) return true;
    const Champ &ch = m_champs[m_idx];

    // Commentaire en cours : tout le texte va dans le commentaire
    if (m_enCommentaire) {
        if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_End) { terminer(); return true; }
        if (key == Qt::Key_Escape) { m_enCommentaire = false; m_commentaire.clear(); majApercu(); return true; }
        if (key == Qt::Key_Backspace) {
            if (m_commentaire.isEmpty()) m_enCommentaire = false;
            else m_commentaire.chop(1);
            majApercu();
            return true;
        }
        if (!txt.isEmpty() && txt.at(0).isPrint()) { m_commentaire += txt; majApercu(); }
        return true;
    }

    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (k->modifiers() & Qt::ControlModifier) terminer();   // Ctrl+Entrée = FIN
        else suivant();                                          // vide = ignoré
        return true;
    case Qt::Key_End:      terminer();  return true;              // END
    case Qt::Key_Down:
    case Qt::Key_Tab:      suivant();   return true;
    case Qt::Key_Up:
    case Qt::Key_Backtab:  precedent(); return true;
    case Qt::Key_Escape:   annuler();   return true;
    case Qt::Key_Delete:   m_frappe.clear(); majApercu(); return true;   // CE
    case Qt::Key_Backspace:
        if (!m_frappe.isEmpty()) m_frappe.chop(1);
        majApercu();
        return true;
    default: break;
    }
    if (txt.isEmpty()) return true;
    const QChar c = txt.at(0).toUpper();
    if (c == ';') {                                   // commentaire en fin de bloc
        memoriserChamp();
        m_enCommentaire = true;
        majApercu();
        return true;
    }
    if (ch.type == TypeChamp::Axe && (c == 'X' || c == 'Y' || c == 'Z')) {
        choisirAxe(c);                                // touches orange de la TNC
        return true;
    }
    if (ch.type == TypeChamp::Sens) {                 // + / − au clavier
        if (c == '+') contexte(1);
        else if (c == '-') contexte(0);
        return true;
    }
    if (c == '-' || c == QChar(0x2212)) {             // −/+ : change le signe
        if (m_frappe.startsWith('-')) m_frappe.remove(0, 1);
        else if (m_frappe.startsWith('+')) m_frappe[0] = '-';
        else m_frappe.prepend('-');
        majApercu();
        return true;
    }
    if (c == '+') {
        if (m_frappe.startsWith('-')) m_frappe.remove(0, 1);
        majApercu();
        return true;
    }
    const bool numerique = c.isDigit() || c == '.' || c == ',';
    const bool lettresOk = ch.type == TypeChamp::Correcteur || ch.type == TypeChamp::Avance
                           || ch.type == TypeChamp::FonctionM || ch.type == TypeChamp::Numero;
    if (numerique || (lettresOk && c.isLetter())) {
        m_frappe += (c == ',') ? QChar('.') : c;
        majApercu();
    }
    return true;
}

bool MdiEditor::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == m_edit && m_saisie && ev->type() == QEvent::KeyPress)
        return toucheSaisie(static_cast<QKeyEvent *>(ev));
    if (obj == m_edit && m_saisie && ev->type() == QEvent::ShortcutOverride) {
        ev->accept();                       // les touches restent à la saisie
        return true;
    }
    return QWidget::eventFilter(obj, ev);
}
