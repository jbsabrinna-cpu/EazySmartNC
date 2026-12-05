#pragma once
// ─────────────────────────────────────────────────────────────
//  Manivelle tournée (3D ROT) — essais du 05/12/2026
//
//  CNC12 fait la manivelle dans les axes machine, sans la rotation.
//  Quand le réglage « Manivelle en 3D ROT : Automatique » est choisi et
//  qu'une rotation est active en mode manuel, EazyNC prend la main :
//   1. ferme MpgClient.exe (le relais de la manivelle sans fil vers CNC12)
//      -> CNC12 ne reçoit plus la roue, la machine ne bouge plus avec elle ;
//   2. lance dans CNC12 une petite boucle (eazync_mpg.cnc, par G65) qui suit
//      une cible machine X / Y / Z écrite par l'API (#29001 #29007 #29008) ;
//   3. lit lui-même la clé USB de la manivelle (XHC 10CE:EB91, lecture
//      seule) et déplace la cible le long des axes de la PIÈCE.
//  Pour rendre la main : arrêt de la boucle, relance de MpgClient.
//
//  Variables CNC12 réservées : #29001 X  #29007 Y  #29008 Z (machine)
//  #29006 avance  #29011-#29013 (copie dans la boucle)  #29003 fin  #29002 état
// ─────────────────────────────────────────────────────────────
#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <QString>
#include <atomic>
#include <deque>
#include <mutex>
#include <thread>

class CentroidBridgeWrapper;

class MpgTourne : public QObject
{
    Q_OBJECT
public:
    explicit MpgTourne(CentroidBridgeWrapper *bridge, QObject *parent = nullptr);
    ~MpgTourne() override;

    static bool reglageAuto();               // Configuration : « Automatique »
    static void setReglageAuto(bool on);

    bool actif() const { return m_actif; }
    // Appelé régulièrement : voulu = toutes les conditions remplies,
    // angle = rotation que la manivelle doit suivre (degrés)
    void piloter(bool voulu, double angleDeg);
    // Rend la manivelle à CNC12. suspendre = ne pas reprendre tant que les
    // conditions ne sont pas retombées (ex. Cycle Stop de l'opérateur).
    void rendre(const QString &raison, bool suspendre = false);
    // Un pas de jog (INCR) pendant que la boucle tourne : axe 0..2, distance en mm
    void pas(int axe, double distance);

    static bool mpgClientTourne();
    static bool fermerMpgClient();           // true si plus aucun MpgClient.exe
    static bool lancerMpgClient();           // comme CNC12 : C:\cncm\MpgClient.exe, sans fenêtre

signals:
    void message(const QString &texte);
    void etatChange(bool actif);

private:
    struct Evt { unsigned char axe, pas, b1, b2; int delta; };
    bool prendre(double angleDeg);
    int  demarrerBoucle();                   // 0 = boucle en marche
    bool arreterJogLong();
    void lireManivelle();                    // thread de lecture USB
    void tic();                              // 20 ms : crans -> cible -> CNC12
    void bornerEtEnvoyer(bool forcer = false);

    CentroidBridgeWrapper *m_bridge;
    bool m_actif = false;
    bool m_suspendu = false;                 // attendre que « voulu » retombe
    QElapsedTimer m_attente;                 // après un échec : pas de nouvel essai tout de suite
    double m_angle = 0.0;
    double m_cible[3] = { 0, 0, 0 };
    bool m_aEnvoyer = false, m_butee = false;
    int m_seq = 0;
    unsigned char m_bouton = 0;              // dernier bouton vu (front montant)
    int m_jogSens = 0, m_jogAxe = 0;         // Jog + / − de la manivelle maintenu
    double m_jogVitesse = 0.0;               // mm/min
    QElapsedTimer m_jogDepuis, m_jogDernier;
    bool m_jogLong = false;                  // jog maintenu : un seul long déplacement en cours
    double m_avance = 2000.0, m_avanceEcrite = 0.0;
    double m_ecrit[3] = { 0, 0, 0 };         // dernières valeurs écrites dans CNC12
    QElapsedTimer m_envoi, m_etat;
    QTimer m_tic;

    std::thread m_th;
    std::atomic<bool> m_stop { false };
    std::atomic<bool> m_manivelleVue { false };
    std::mutex m_mx;
    std::deque<Evt> m_file;
};
