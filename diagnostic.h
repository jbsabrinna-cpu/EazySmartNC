#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  diagnostic.h — journal de diagnostic détaillé (24/12/2026)
//
//  Pour comprendre chez un testeur ce qui se passe sans être devant
//  sa machine. Tout va dans le journal de session (journaux/crash_*.txt),
//  lignes « [DIAG] ».
//   • Fenêtres : quelle application passe au premier plan, et si la
//     fenêtre du VCP de CNC12 passe par-dessus EazySmartNC (au-dessus,
//     « toujours au premier plan », chevauchement).
//   • Jog : chaque bouton VCP envoyé par EazySmartNC ; à chaque
//     mouvement d'axe : voyants (INC/CONT, x1/x10/x100, MPG, lièvre),
//     avance %, entrées PLC qui ont changé, puis vitesse MESURÉE
//     (moyenne et maxi, mm/min) à partir des positions reçues.
//   • Au démarrage : version CNC12, type de pupitre, vitesses de jog,
//     accélérations, toutes les entrées PLC.
//  Réglage : Configuration > Liaison CNC12 > Journal de diagnostic.
//  Aucun ordre n'est envoyé à CNC12 : lecture seule.
// ═══════════════════════════════════════════════════════════════
#include <QObject>
#include <QElapsedTimer>
#include <QPointer>
#include <QVector>
#include <QString>
#include <QHash>
#include <QStringList>

class CentroidBridgeWrapper;
class QWidget;
class QTimer;

class Diagnostic : public QObject
{
public:
    static Diagnostic &instance();
    static bool actif();                       // réglage (vrai par défaut)
    static void setActif(bool on);

    void demarrer(CentroidBridgeWrapper *bridge, QWidget *fenetre);
    void evenementVcp(int code, bool appui);   // bouton VCP envoyé par EazySmartNC
    void note(const QString &txt);             // ligne libre [DIAG]

    // appelé par le crochet Windows (premier plan)
    void premierPlan(void *hwnd);

private:
    Diagnostic() = default;
    void tic();                                // 100 ms
    void verifierFenetres();                   // 1 s
    void instantaneCnc(const QString &pourquoi, bool toutesEntrees);
    void finirMouvement(const QString &pourquoi);
public:
    // commande envoyée par EazySmartNC à CNC12 (MDI, position repos, broche…)
    void commandeEnvoyee(const QString &cmd, int rc);
private:
    QString etatVoyants();
    // ── PLC : bits et mots qui brident le jog (lus par leur nom dans plc.map) ──
    void chargerSymbolesPlc();
    int  memPlc(const QString &nom);           // -1 si inconnu
    int  motPlc(const QString &nom, bool *ok = nullptr);
    QString etatJogPlc(QString *cle = nullptr);
    void surveillerPlc();                      // 500 ms : écrit si ça change
    void infosFichiers();                      // fichiers PLC / config + copie
    void listerUsb(bool tout);                 // appareils USB : branché / débranché
    QHash<QString, int> m_symMem, m_symMot;    // numéros (MEM n / W n), base 1
    bool m_plcEazync = false, m_symOk = false;
    int m_decMem = 0, m_decMot = 0;            // calage base 0 / base 1 de l'API
    QString m_dernierePlc;
    QStringList m_usb;
    qint64 m_tAppuiJog = -1;
    bool m_jogTenu = false;                 // un bouton de jog est tenu : pas de lecture CNC12 lourde
    int m_compteur = 0;

    CentroidBridgeWrapper *m_bridge = nullptr;
    QPointer<QWidget> m_fenetre;
    QTimer *m_tic = nullptr, *m_fen = nullptr;
    bool m_snapshotFait = false;
    QString m_dernierPlan, m_dernierEtatVcp;
    QVector<int> m_entrees;                    // dernier état connu INP1..64 (-1 inconnu)
    qint64 m_dernierPollEntrees = 0;
    QElapsedTimer m_horloge;

    // mesure de mouvement
    bool m_bouge = false;
    double m_pos[3] = {0, 0, 0}, m_pos0[3] = {0, 0, 0};
    qint64 m_tPos = 0, m_t0 = 0;
    int m_immobile = 0;
    bool m_posOk = false;
    struct Echantillon { qint64 t; double p[3]; };
    QVector<Echantillon> m_ech;               // positions pendant le mouvement
};
