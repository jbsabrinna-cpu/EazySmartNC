#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  Bloc « Mon VCP » posé sur une page (26/12/2026)
//  Un seul élément sur la page : on le déplace et on l'agrandit en
//  entier, les boutons gardent leurs proportions et grandissent
//  ensemble (rien d'écrasé, rien de caché). Son contenu se règle dans
//  l'atelier Mon VCP de Configuration ; à l'enregistrement, toutes les
//  pages qui ont le bloc se mettent à jour.
// ═══════════════════════════════════════════════════════════════
#include <QWidget>
#include <QPointer>
#include <QList>
#include <QRectF>
#include <QEvent>
#include <QPixmap>
#include <functional>
#include <QHash>
#include "disposition.h"
#include "elementspage.h"

class BoutonVcp;

class BlocVcpElt : public QWidget, public ElementPage
{
    Q_OBJECT
public:
    // cle : « monvcp » (VCP commun) ou « monvcp@page » (VCP propre à la page)
    explicit BlocVcpElt(const QString &cle = QStringLiteral("monvcp"), QWidget *parent = nullptr);
    QString cle() const { return m_cle; }
    QList<BoutonVcp *> boutons() const { return m_boutons; }
    bool perime() const { return m_version != s_version; }     // Mon VCP réenregistré depuis
    void setUsinageEnCours(bool enCours);
    void setCouleursElt(const QString &, const QString &, const QString &) override {}
    void setOptionsElt(const QHash<QString, QString> &) override {}

    static void nouvelleVersion() { ++s_version; }
    // proportions de la toile de l'atelier (largeur / hauteur) : la grille de
    // Mon VCP y est dessinée, le bloc garde ces proportions sur les pages
    static constexpr double RAPPORT_TOILE = 0.47;
    // vrais boutons EazySmartNC (posé par la fenêtre principale)
    static std::function<QWidget *(const QString &)> sourceFixe;
    // image d'un vrai bouton à la taille voulue, dessinée par le bouton lui-même
    // (net, et sans grab() qui prenait 0,6 s par bouton dans la fenêtre 3D)
    static QPixmap apercu(QWidget *source, const QSize &taille);
    static QSize tailleNaturelle(QWidget *source);      // taille du bouton quand il était affiché
    static QSize tailleCompacte(QWidget *source);       // forme « bouton de VCP » (pas une barre étirée)
    // retient la taille de nos boutons quand ils sont affichés (pour les aperçus)
    static void suivreTailles(const QStringList &ids);
    // empreinte de l'état d'un bouton (textes, coché, actif, couleurs) : on ne
    // redessine l'aperçu que quand elle change (un dessin coûte jusqu'à 0,5 s)
    static QString empreinte(QWidget *source);
    static QHash<QString, QPixmap> &cacheListe();       // dessins de la liste (toute la session)
    // 27/12/2026 : vignette d'un VCP de la bibliothèque (gardée tant qu'il ne change pas)
    static QPixmap vignette(const QString &cle, const QSize &maxi);

signals:
    void evenement(int code, bool appui, bool jogAxe);
    void macro(const QString &chemin);

protected:
    void resizeEvent(QResizeEvent *) override;

private:
    void placer();
    struct Piece { QWidget *w; QRectF r; bool fond; };   // r : place dans la grille de Mon VCP
    QList<Piece> m_pieces;
    QList<BoutonVcp *> m_boutons;
    QRectF m_boite;                                      // boîte de Mon VCP (cases)
    int m_version = 0;
    QString m_cle;
    static int s_version;
};

// Aperçu d'un bouton EazySmartNC dans le bloc ou l'atelier : l'image du vrai
// bouton ; un appui est transmis au vrai bouton (marche aussi pour les jogs
// maintenus)
class ProxyFixe : public QWidget
{
public:
    ProxyFixe(const QString &id, const QString &nom, bool actif, QWidget *parent = nullptr);
    void rafraichir();                  // image du vrai bouton (une fois par seconde, pas à chaque dessin)
protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
private:
    void transmettre(QEvent::Type t, const QPointF &rel);
    QPointer<QWidget> m_cible;          // vrai bouton qui a reçu l'appui (le relâché va au même)
    QPointF m_ptCible;
    QPointer<QWidget> m_source;         // redimensionné pour l'appui : remis à sa taille après
    QSize m_tailleAvant;
    QString m_id, m_nom;
    bool m_actif;
    QPixmap m_image;
    QString m_empreinte;
    qint64 m_prochain = 0;              // pas de nouveau dessin avant (dessin lent : on espace)
    QSize m_tailleImage;
};
