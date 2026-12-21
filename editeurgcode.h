#pragma once
#pragma execution_character_set("utf-8")
// ═════════════════════════════════════════════════════════════
//  EditeurGCode — zone de texte G-code façon Notepad++
//   • marge de numéros de ligne (numéro courant en gras)
//   • ligne courante surlignée, police à chasse fixe
//   • code couleur des mots G-code (GCodeSurligneur)
//   • marqueurs dans la marge : ligne exécutée (vert) / refusée (rouge)
//  Réutilisable : MDI, et plus tard l'édition du G-code.
// ═════════════════════════════════════════════════════════════
#include <QPlainTextEdit>
#include <QSyntaxHighlighter>
#include <QColor>

namespace GCodeCouleurs {
QColor couleurMot(QChar lettre, double nombre);
QColor commentaire();
QString ligneHtml(const QString &ligne);   // ligne colorée en HTML (aperçus)
}

class GCodeSurligneur : public QSyntaxHighlighter
{
public:
    using QSyntaxHighlighter::QSyntaxHighlighter;
protected:
    void highlightBlock(const QString &texte) override;
};

class EditeurGCode : public QPlainTextEdit
{
public:
    explicit EditeurGCode(QWidget *parent = nullptr);

    int  largeurMarge() const;
    void peindreMarge(QPaintEvent *ev);

    // Marqueurs de la marge (numéro de bloc, -1 = aucun)
    void setMarqueurs(int ligneOk, int ligneErreur);
    // Ligne mise en avant (saisie en cours) ; -1 = ligne du curseur
    void setLigneMiseEnAvant(int bloc);
    // Numéro affiché pour la 1re ligne (MDI façon TNC : 0 = BEGIN PGM)
    void setPremierNumero(int n);

private:
    void majLargeurMarge();
    void majSurlignage();
    void resizeEvent(QResizeEvent *ev) override;

    QWidget *m_marge = nullptr;
    int m_ok = -1, m_err = -1, m_avant = -1;
    int m_premier = 1;
};
