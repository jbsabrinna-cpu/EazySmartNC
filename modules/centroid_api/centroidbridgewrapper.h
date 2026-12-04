#pragma once
#include <QObject>
#include <QString>
#include <QWidget>

// Valeurs passées à CNCPipe::Dro::DroCoordinates (conseil d'Andrew :
// des noms plutôt que des chiffres, pour ne jamais envoyer n'importe quoi)
enum DroType { DRO_TRAVAIL = 0, DRO_RESTE_A_PARCOURIR = 2 };
enum AxeCnc  { AXE_X = 0, AXE_Y = 1, AXE_Z = 2 };

class CentroidBridgeWrapper : public QObject
{
    Q_OBJECT
public:
    explicit CentroidBridgeWrapper(QObject *parent = nullptr);
    ~CentroidBridgeWrapper() override;
    void init();                          // connexion immédiate (bloquante, courte)
    bool isLoaded() const;

    // Démarrage auto de CNC12 : connexion en deux temps pour pouvoir
    // réessayer en arrière-plan pendant que CNC12 démarre.
    static bool essayerPipe();            // CNC_Connect seul — appelable depuis un thread
    void finaliserConnexion();            // thread principal, après essayerPipe() == true
    static bool cnc12Lance();             // cncm.exe tourne ?
    static bool lancerCnc12();            // lance C:\cncm\cncm.exe (comme start.bat)
    // Si la fenêtre active est à CNC12, remet la fenêtre donnée au premier plan
    static void ramenerDevant(WId fenetre);

    // DRO
    double getWorkDro(int axis);
    double getMachineDro(int axis);
    double getDroDTG(int axis);
    bool   droPousse(double *pos);     // dernier DRO envoyé par CNC12 (8 valeurs), sans appel

    // Origine pièce (WCS)
    // Définit la coordonnée pièce de l'axe à la valeur donnée
    // (utilise CNC_Wcs_SetWorkpieceLocation)
    // Met l'origine pièce pour que le DRO pièce de l'axe affiche « value ».
    // Retour : 0 = OK, 7 = refusé (CNC12 en IMD / programme en cours), autre = code API ou -99 (écart)
    int setWorkOffset(int axis, double value);

    // ── Tableau des origines (WCS 1 à 18, numérotés comme dans CNC12) ──
    //  Les valeurs sont celles du tableau des origines de CNC12 :
    //  position machine du zéro pièce, axe par axe.
    int  wcsActif();                                   // 1..18, 0 si inconnu
    bool lireOrigine(int wcs, double xyz[3]);           // false si CNC12 absent / refus
    bool lireAngleCsr(int wcs, double &angle);          // rotation SPC (degrés)
    int  ecrireOrigine(int wcs, int axe, double valeur); // 0 = OK (relu et vérifié)
    int  memoriserOrigine(int wcs, int axe);            // zéro pièce = position actuelle
    int  ecrireAngleCsr(int wcs, double angle);         // 0 = OK (relu et vérifié)
    int  activerWcs(int wcs);                           // G54..G59 / E7..E18 en IMD

    // MDI — envoie une commande G-code immédiatement
    // (utilise CNC_Job_RunCommand)
    // Renvoie le code CNC12 (0 = accepté). Refus -> RIEN n'est exécuté.
    int  sendMdiCommand(const QString &cmd, bool attendreDepart = false);
    // Voyant du panneau CNC12 (sortie PLC OUT1057…OUT1312, voir acorn_mill_plc.src)
    bool voyant(int sortie);
    bool memoire(int bit);          // bit mémoire PLC (MEMxxx)
    double variableSysteme(int numero, double defaut = 0.0);   // ex. 25016 = override broche

    // Charger un fichier programme dans CNC12 (brut, sans contrôle)
    bool loadFile(const QString &path);

    // Envoi sûr : fichier présent, aucun programme en cours, pas de renvoi
    // inutile. Renvoie false + message si refusé. Le chargement est confirmé
    // ensuite par programmeCharge() == chemin (voir MainWindow).
    bool envoyerProgramme(const QString &path, QString *erreur = nullptr);
    bool programmeEnCours();              // CNC12 exécute un programme
    QString programmeCharge();            // chemin complet du programme chargé dans CNC12
    static QString cheminCnc(const QString &path);   // forme comparée / envoyée

    // Messages de CNC12 non marqués « traités » : la DLL Centroid les garde
    // (~1000 max, conseil d'Andrew Peters) -> sécurité, vidé de temps en temps.
    // Depuis la DLL v2 chaque message est marqué traité dès réception.
    void viderMessages();

    // Événements CNC12 (file de la DLL) : à appeler par le minuteur
    // d'affichage ; émet les signaux ci-dessous dans le thread de l'appelant.
    void traiterEvenements();
    bool connecte();                      // pipe ouvert et pas coupé
    // Réponse à un M0/M1/M200/M201/M222/M224/M225 en attente.
    // continuer = true équivaut à Cycle Start : à n'appeler que sur action
    // explicite de l'opérateur.
    bool repondreM2xx(bool continuer, double valeur = 0.0);
    int  revisionCnc12() const { return m_revCnc12; }
    int  revisionApi() const   { return m_revApi; }
    int  derniereLigneJob() const { return m_ligneJob; }

signals:
    void messageCnc(const QString &texte);
    void ligneJob(int ligne, int niveau, const QString &programme);
    void programmeTermine(const QString &programme);
    void questionM2xx(int codeM, int variable, const QString &texte, bool reponseAttendue);
    void questionM2xxEffacee();
    void cnc12Arret();
    void connexionPerdue();

public:
    int  dernierCodeLoad() const { return m_codeLoad; }

    // VCP — code > 0 = press, code < 0 = release
    void handleVcpButtonRaw(int code);

private:
    bool loaded = false;
    bool m_perteSignalee = false;
    int  m_codeLoad = 0;
    int  m_revCnc12 = -1, m_revApi = -1, m_ligneJob = -1;
    QString m_jobTexte; int m_jobNiveau = -1;     // dernier programme / niveau journalisé
    // DRO lus une fois par rafraîchissement (au lieu d'un appel par axe)
    bool lireDro(int type, double *pos, int &n);
    double m_dro[3][8] = {};
    int    m_nDro[3] = {};
    qint64 m_tDro[3] = {-1000, -1000, -1000};
};
