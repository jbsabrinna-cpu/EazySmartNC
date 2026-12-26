#pragma once
#pragma execution_character_set("utf-8")
// ═════════════════════════════════════════════════════════════
//  MdiEditor — programme MDI façon $MDI de la TNC, en G-code
//   • Plusieurs lignes, gardées d'une session à l'autre (mdi.nc à
//     côté de l'exe), qu'on corrige et qu'on relance
//   • Choix de la ligne : clic ou flèches ↑/↓ (clavier ou softkeys)
//   • Exécution pas à pas : « Exécuter ligne » envoie la ligne du
//     curseur tout de suite (ou ▶ départ de la page), puis passe à la suivante
//   • Softkeys de saisie (G0, G1, G2/G3, S/M, T M6, G54…) : le bloc
//     se construit champ par champ DIRECTEMENT dans le programme,
//     comme sur la TNC : la question (« Y ? ») s'affiche à la place
//     de la cote, la valeur tapée s'écrit dans le bloc (signe écrit,
//     cotes alignées). Touches X/Y/Z = changer d'axe, ENT = suivant,
//     NO ENT = ignorer, FIN = END, « ; » = commentaire en fin de bloc
//   • BEGIN PGM / END PGM, blocs numérotés à partir de 0
//   • Couleurs façon TNC (cotes en bleu, F / FMAX en orange…)
// ═════════════════════════════════════════════════════════════
#include <QWidget>
#include <QVector>
#include <QString>
#include <QStringList>

class EditeurGCode;
class QKeyEvent;
class QLabel;
class QToolButton;
class QStackedWidget;
class QTimer;

class MdiEditor : public QWidget
{
    Q_OBJECT
public:
    explicit MdiEditor(QWidget *parent = nullptr);
    ~MdiEditor() override;

    // Barre de softkeys à mettre dans la pile des softkeys (page MDI)
    QWidget *barreSoftkeys() const;

    // Réponse de MainWindow après l'envoi d'une ligne
    void ligneEnvoyee(bool ok);
    // Exécute la ligne du curseur (softkey ou ▶ départ de la page MDI)
    void executerLigne();
    static QString commandeDe(const QString &texte);   // commande CNC12 d'une ligne (vide si aucune)
    // Reprise d'une ligne MDI arrêtée : ligne en cours d'envoi (0 = première) et tout le texte
    int ligneEnAttente() const { return m_ligneEnvoyee; }
    QStringList lignesTexte() const;

signals:
    // Ligne à exécuter tout de suite par CNC12
    void commande(const QString &cmd);

protected:
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    // ── Saisie guidée ──────────────────────────────────────
    enum class Cmd { G0, G1, Arc, Broche, Outil, Origine };
    enum class TypeChamp { Axe, Correcteur, Avance, Rayon, Sens, Vitesse, FonctionM, Numero };
    struct Champ {
        TypeChamp type;
        QChar     lettre;     // X/Y/Z pour un axe, R, F, S, M, T…
        QString   valeur;     // vide = ignoré
    };

    void construireBarres();
    void demarrer(Cmd c);
    void afficherChamp();
    void memoriserChamp();
    void suivant();
    void precedent();
    void ignorer();
    void terminer();
    void annuler();
    void choisirAxe(QChar a);
    void contexte(int n);            // softkeys contextuelles 1..3
    QString construireLigne(QStringList *lignesEnPlus = nullptr, bool enCours = false) const;
    QString invite(const Champ &ch) const;
    QString valeurAffichee(const Champ &ch) const;
    bool    toucheSaisie(QKeyEvent *k);
    void    assurerEnTete();
    static bool estLignePgm(const QString &texte);
    void insererLignes(const QStringList &lignes);
    void majApercu();

    // ── Programme MDI ──────────────────────────────────────
    void deplacerLigne(int delta);
    void supprimerLigne();
    void majSurlignage();
    void charger();
    void enregistrer();
    QString cheminFichier() const;

    EditeurGCode    *m_edit = nullptr;
    QLabel          *m_lblEtat = nullptr;
    QLabel          *m_lblAide = nullptr;
    QStackedWidget  *m_sk = nullptr;        // 0 = commandes, 1 = saisie
    QToolButton     *m_skAxe[3] = {};
    QToolButton     *m_skCtx[3] = {};
    QToolButton     *m_skPrec = nullptr;
    QTimer          *m_timerSave = nullptr;

    bool            m_saisie = false;
    Cmd             m_cmd = Cmd::G1;
    QVector<Champ>  m_champs;
    int             m_idx = 0;
    bool            m_fmax = false;
    QString         m_frappe;               // valeur en cours de frappe (champ courant)
    QString         m_commentaire;          // commentaire « ; » du bloc en saisie
    bool            m_enCommentaire = false;
    int             m_ligneEnvoyee = -1;    // bloc envoyé, en attente de réponse
    int             m_ligneOk = -1;         // dernière ligne acceptée (fond vert)
    int             m_ligneErreur = -1;     // dernière ligne refusée (fond rouge)
    int             m_insDebut = -1;        // dernier groupe inséré (T… M6 + G43 H…)
    int             m_insFin = -1;
    int             m_ligneSaisie = -1;     // ligne du programme écrite pendant la saisie
    bool            m_ligneCreee = false;   // créée pour la saisie (sinon : ligne vide réutilisée)
    void ouvrirLigneSaisie();
    void ecrireLigneSaisie(const QString &texte);
    void fermerLigneSaisie(bool garder, const QStringList &enPlus = {});
};
