#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Éléments posables sur une page (éditeur de disposition)
//  Chaque élément sait appliquer ses couleurs (cadre / fond / texte)
//  et ses options (« cle=valeur;cle=valeur ») venues de la disposition.
//  Les textes s'adaptent à la taille du cadre (police auto), sauf si
//  une taille est donnée (option « police=NN », en pixels).
// ═══════════════════════════════════════════════════════════════
#include <QWidget>
#include <QPushButton>
#include <QProgressBar>
#include <QString>
#include <QHash>
#include <QPixmap>
#include "translator.h"

QHash<QString, QString> lireOptions(const QString &s);
QString ecrireOptions(const QHash<QString, QString> &o);

// Interface commune
class ElementPage
{
public:
    virtual ~ElementPage() = default;
    virtual void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) = 0;
    virtual void setOptionsElt(const QHash<QString, QString> &o) { Q_UNUSED(o); }
};

// ── Texte (gauche + droite facultative), police auto ───────────
class TexteElt : public QWidget, public ElementPage
{
public:
    enum Genre { Valeur, Titre, Message };
    explicit TexteElt(Genre g = Valeur, QWidget *parent = nullptr);
    // 29/12/2026 : textes traduits ici (titres, temps, S tr/min… de la page Exécution)
    void setText(const QString &t) { const QString x = trf(t); if (x != m_g) { m_g = x; update(); } }
    void setDroite(const QString &t) { const QString x = trf(t); if (x != m_d) { m_d = x; update(); } }
    // 29/12/2026 : petite image devant le texte (icône 3D ROT de l'origine)
    // 29/12/2026 : couleurs imposées (messages aux couleurs de CNC12) : la
    // disposition de la page ne les écrase plus
    void setCouleursForcees(const QString &fond, const QString &texte) { m_fondF = fond; m_texteF = texte; update(); }
    void setIcone(const QString &res) { if (res != m_iconeRes) { m_iconeRes = res; m_icone = res.isEmpty() ? QPixmap() : QPixmap(res); update(); } }
    QString text() const { return m_g; }
    void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) override;
    void setOptionsElt(const QHash<QString, QString> &o) override;
protected:
    void paintEvent(QPaintEvent *) override;
private:
    Genre m_genre;
    QString m_g, m_d, m_cadre, m_fond, m_texte, m_iconeRes, m_fondF, m_texteF;
    QPixmap m_icone;
    int m_police = 0;                     // 0 = auto
    Qt::Alignment m_align = Qt::AlignLeft;
    bool m_gras = false;
};

// ── Une cote (X, Y ou Z) ───────────────────────────────────────
class DroAxeElt : public QWidget, public ElementPage
{
public:
    explicit DroAxeElt(int axe, QWidget *parent = nullptr);
    void setValeurs(const double v[3][3], int modeBascule);   // [machine, pièce, reste][axe]
    void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) override;
    void setOptionsElt(const QHash<QString, QString> &o) override;
protected:
    void paintEvent(QPaintEvent *) override;
private:
    int m_axe;
    double m_val = 0;
    QString m_mode = "bascule";           // bascule, piece, machine, reste
    bool m_manuel = false;                // style « DRO manuel » (cadre bleu)
    int m_police = 0;
    QString m_cadre, m_fond, m_texte;
};

// ── Bouton du pupitre d'EazySmartNC (Départ, Arrêt av., Stop, Reset) ──
class BoutonPupitreElt : public QPushButton, public ElementPage
{
public:
    BoutonPupitreElt(const QString &icone, const QString &texte, const QString &couleur, const QString &bord, QWidget *parent = nullptr);
    void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) override;
    void setOptionsElt(const QHash<QString, QString> &o) override;
protected:
    void resizeEvent(QResizeEvent *e) override;
private:
    void majStyle();
    QString m_couleur, m_bord, m_cadre, m_fond, m_texte;
    int m_police = 0;
};

// ── Cadre vide (regroupe visuellement des éléments) ────────────
class CadreElt : public QWidget, public ElementPage
{
public:
    explicit CadreElt(QWidget *parent = nullptr) : QWidget(parent) { setAutoFillBackground(false); setStyleSheet("background:transparent;"); }
    void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) override
    { Q_UNUSED(texte); m_cadre = cadre; m_fond = fond; update(); }
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QString m_cadre, m_fond;
};

// ── Barre (override F / S, avancement) ─────────────────────────
class BarreElt : public QProgressBar, public ElementPage
{
public:
    explicit BarreElt(QWidget *parent = nullptr);
    void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) override;
private:
    void majStyle();
    QString m_fond, m_texte;
};

// ── Image (logo, icône d'une zone du VCP de CNC12) ─────────────
//    option « chemin=C:/cncm/... » : lue sur le PC, jamais copiée
class ImageElt : public QWidget, public ElementPage
{
public:
    explicit ImageElt(QWidget *parent = nullptr);
    void setCouleursElt(const QString &cadre, const QString &fond, const QString &texte) override;
    void setOptionsElt(const QHash<QString, QString> &o) override;
protected:
    void paintEvent(QPaintEvent *) override;
private:
    QString m_chemin, m_cadre, m_fond;
};

// ── Mot PLC affiché (réglage d'avance % du VCP de CNC12) ───────
//    options « mot=31;pct=1 » ; la valeur est lue par MotPlcElt::lecteur
#include <functional>
class MotPlcElt : public TexteElt
{
public:
    explicit MotPlcElt(QWidget *parent = nullptr);
    ~MotPlcElt() override;
    void setOptionsElt(const QHash<QString, QString> &o) override;
    static std::function<int(int)> lecteur;      // posé par la fenêtre principale (CNC12)
    void maj();
private:
    int m_mot = -1;
    bool m_pct = false;
};

// Éléments communs à toutes les pages : étiquette, cadre, image, mot PLC
// (nullptr pour les autres)
QWidget *creerElementCommun(const QString &id);
