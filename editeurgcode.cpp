#pragma execution_character_set("utf-8")
#include "editeurgcode.h"
#include <QPainter>
#include <QTextBlock>
#include <QRegularExpression>
#include <QTextEdit>
#include <QTextCharFormat>
#include <QFont>
#include <QFontMetrics>
#include <QPaintEvent>
#include <QResizeEvent>

// ═════════════════════════════════════════════════════════════
//  Code couleur (mêmes teintes que la vue G-code de la Simulation)
// ═════════════════════════════════════════════════════════════
namespace GCodeCouleurs {

QColor commentaire() { return QColor("#2E7D32"); }

QColor couleurMot(QChar lettre, double nombre)
{
    switch (lettre.toUpper().unicode()) {
    case 'G': {
        const int g = qRound(nombre);
        if (qAbs(nombre - g) < 1e-9) {
            if (g == 0) return QColor("#C62828");              // rapide : rouge
            if (g == 1) return QColor("#000000");              // droite : noir
            if (g == 2 || g == 3) return QColor("#1565C0");    // arcs : bleu
        }
        return QColor("#00838F");                              // G40, G54, G90… : bleu-vert
    }
    case 'M': return QColor("#8E24AA");                        // fonctions M : violet
    case 'T': return QColor("#E65100");                        // outil : orange
    case 'H': case 'D': return QColor("#2E7D32");              // correcteurs : vert
    case 'S': return QColor("#6A1B9A");                        // broche
    case 'F': return QColor("#795548");                        // avance : brun
    case 'X': case 'Y': case 'Z': case 'A': case 'B': case 'C': case 'U': case 'V': case 'W':
        return QColor("#283593");                              // axes : bleu nuit
    case 'I': case 'J': case 'K': case 'R': return QColor("#5D4037");
    case 'N': return QColor("#9E9E9E");
    default:  return QColor("#424242");
    }
}

QString ligneHtml(const QString &ligne)
{
    static const QRegularExpression re("([A-Za-z])\\s*([-+]?[0-9]*\\.?[0-9]+)");
    QString html;
    int pos = 0;
    auto it = re.globalMatch(ligne);
    while (it.hasNext()) {
        const auto m = it.next();
        html += ligne.mid(pos, m.capturedStart() - pos).toHtmlEscaped();
        const QColor c = couleurMot(m.captured(1).at(0), m.captured(2).toDouble());
        html += QString("<span style='color:%1;font-weight:bold;'>%2</span>")
                    .arg(c.name(), m.captured(0).toHtmlEscaped());
        pos = m.capturedEnd();
    }
    html += ligne.mid(pos).toHtmlEscaped();
    return html;
}
} // namespace GCodeCouleurs

// Couleurs façon TNC (écran de programmation Heidenhain) :
//  lettres en noir, valeurs des cotes en bleu, F / G0 (FMAX) en orange,
//  commentaires « ; » en vert, BEGIN PGM / END PGM en noir,
//  question de la saisie guidée (« Y ? ») sur fond jaune.
void GCodeSurligneur::highlightBlock(const QString &texte)
{
    static const QRegularExpression mot("([A-Za-z])\\s*([-+]?[0-9]*\\.?[0-9]+)");
    static const QRegularExpression comm("\\([^)]*\\)?|;.*$");
    static const QRegularExpression pgm("^\\s*;\\s*(BEGIN|END) PGM\\b.*$");
    static const QRegularExpression invite("[A-Z0-9/]+ \\?");
    const QColor noir("#202020"), bleu("#1E5BB8"), orange("#E07000"), vert("#2E7D32");

    if (pgm.match(texte).hasMatch()) {                 // en-tête / fin du programme
        QTextCharFormat f;
        f.setForeground(noir);
        f.setFontWeight(QFont::Bold);
        setFormat(0, texte.size(), f);
        return;
    }
    auto it = mot.globalMatch(texte);
    while (it.hasNext()) {
        const auto m = it.next();
        const QChar l = m.captured(1).at(0).toUpper();
        const double v = m.captured(2).toDouble();
        QTextCharFormat fl, fv;
        fl.setFontWeight(QFont::Bold);
        fv.setFontWeight(QFont::Bold);
        QColor cl = noir, cv = noir;
        if (l == 'F') { cl = cv = orange; }
        else if (l == 'G' && qAbs(v) < 1e-9) { cl = cv = orange; }          // G0 = FMAX
        else if (QStringLiteral("XYZABCUVWIJKR").contains(l)) { cv = bleu; }    // cotes
        fl.setForeground(cl);
        fv.setForeground(cv);
        setFormat(m.capturedStart(1), 1, fl);
        setFormat(m.capturedStart(1) + 1, m.capturedEnd() - m.capturedStart(1) - 1, fv);
    }
    // Commentaires par-dessus (un X dans un commentaire n'est pas un axe)
    auto ic = comm.globalMatch(texte);
    while (ic.hasNext()) {
        const auto m = ic.next();
        QTextCharFormat fmt;
        fmt.setForeground(vert);
        fmt.setFontWeight(QFont::Bold);
        setFormat(m.capturedStart(), m.capturedLength(), fmt);
    }
    // Question de la saisie guidée
    auto ii = invite.globalMatch(texte);
    while (ii.hasNext()) {
        const auto m = ii.next();
        if (texte.lastIndexOf(';', m.capturedStart()) >= 0) continue;   // dans un commentaire
        QTextCharFormat fmt;
        fmt.setForeground(QColor("#000000"));
        fmt.setBackground(QColor("#FFD54F"));
        fmt.setFontWeight(QFont::Bold);
        setFormat(m.capturedStart(), m.capturedLength(), fmt);
    }
}

// ═════════════════════════════════════════════════════════════
//  Marge des numéros de ligne
// ═════════════════════════════════════════════════════════════
namespace {
class MargeNumeros : public QWidget
{
public:
    explicit MargeNumeros(EditeurGCode *e) : QWidget(e), m_e(e) {}
    QSize sizeHint() const override { return QSize(m_e->largeurMarge(), 0); }
protected:
    void paintEvent(QPaintEvent *ev) override { m_e->peindreMarge(ev); }
private:
    EditeurGCode *m_e;
};
} // namespace

EditeurGCode::EditeurGCode(QWidget *parent) : QPlainTextEdit(parent)
{
    QFont police("Consolas");
    police.setStyleHint(QFont::Monospace);
    police.setPointSize(14);
    setFont(police);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabChangesFocus(true);
    setStyleSheet("QPlainTextEdit{background:#FFFFFF;color:#000000;border:1px solid #A0A0A0;"
                  "selection-background-color:#BBDEFB;selection-color:#000000;}");
    new GCodeSurligneur(document());

    m_marge = new MargeNumeros(this);
    connect(this, &QPlainTextEdit::blockCountChanged, this, [this](int) { majLargeurMarge(); });
    connect(this, &QPlainTextEdit::updateRequest, this, [this](const QRect &r, int dy) {
        if (dy) m_marge->scroll(0, dy);
        else m_marge->update(0, r.y(), m_marge->width(), r.height());
        if (r.contains(viewport()->rect())) majLargeurMarge();
    });
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, [this] { majSurlignage(); m_marge->update(); });
    majLargeurMarge();
    majSurlignage();
}

int EditeurGCode::largeurMarge() const
{
    int chiffres = 2;
    for (int n = qMax(1, blockCount()); n >= 10; n /= 10) ++chiffres;
    return 22 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * chiffres;
}

void EditeurGCode::majLargeurMarge()
{
    setViewportMargins(largeurMarge(), 0, 0, 0);
}

void EditeurGCode::resizeEvent(QResizeEvent *ev)
{
    QPlainTextEdit::resizeEvent(ev);
    const QRect cr = contentsRect();
    m_marge->setGeometry(QRect(cr.left(), cr.top(), largeurMarge(), cr.height()));
}

void EditeurGCode::setMarqueurs(int ligneOk, int ligneErreur)
{
    m_ok = ligneOk;
    m_err = ligneErreur;
    majSurlignage();
    m_marge->update();
}

void EditeurGCode::setPremierNumero(int n)
{
    m_premier = n;
    m_marge->update();
}

void EditeurGCode::setLigneMiseEnAvant(int bloc)
{
    m_avant = bloc;
    majSurlignage();
    m_marge->update();
}

void EditeurGCode::majSurlignage()
{
    QList<QTextEdit::ExtraSelection> sel;
    auto fond = [&](int bloc, const QColor &c) {
        if (bloc < 0) return;
        const QTextBlock b = document()->findBlockByNumber(bloc);
        if (!b.isValid()) return;
        QTextEdit::ExtraSelection s;
        s.format.setBackground(c);
        s.format.setProperty(QTextFormat::FullWidthSelection, true);
        s.cursor = QTextCursor(b);
        sel << s;
    };
    fond(m_ok, QColor("#E8F5E0"));                              // dernière exécutée
    fond(m_err, QColor("#FCE4E4"));                             // refusée
    if (m_avant >= 0) fond(m_avant, QColor("#D6EAFB"));         // ligne en saisie
    else fond(textCursor().blockNumber(), QColor("#FFF6CF"));   // ligne courante
    setExtraSelections(sel);
}

void EditeurGCode::peindreMarge(QPaintEvent *ev)
{
    QPainter p(m_marge);
    p.fillRect(ev->rect(), QColor("#F0F0F0"));
    p.setPen(QColor("#D0D0D0"));
    p.drawLine(m_marge->width() - 1, ev->rect().top(), m_marge->width() - 1, ev->rect().bottom());

    const int courant = (m_avant >= 0) ? m_avant : textCursor().blockNumber();
    QTextBlock b = firstVisibleBlock();
    int n = b.blockNumber();
    int haut = qRound(blockBoundingGeometry(b).translated(contentOffset()).top());
    int bas = haut + qRound(blockBoundingRect(b).height());
    const int hLigne = fontMetrics().height();
    QFont f = font();
    while (b.isValid() && haut <= ev->rect().bottom()) {
        if (b.isVisible() && bas >= ev->rect().top()) {
            // marqueur à gauche : ● vert = exécutée, ● rouge = refusée
            if (n == m_ok || n == m_err) {
                p.setPen(Qt::NoPen);
                p.setBrush(n == m_err ? QColor("#C62828") : QColor("#43A047"));
                const int d = qMax(6, hLigne / 3);
                p.drawEllipse(QRect(4, haut + (hLigne - d) / 2, d, d));
            }
            f.setBold(n == courant);
            p.setFont(f);
            p.setPen(n == courant ? QColor("#202020") : QColor("#9E9E9E"));
            p.drawText(0, haut, m_marge->width() - 6, hLigne, Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(n + m_premier));
        }
        b = b.next();
        haut = bas;
        bas = haut + qRound(blockBoundingRect(b).height());
        ++n;
    }
}
