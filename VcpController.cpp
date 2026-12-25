#include "crashhandler.h"
#include "VcpController.h"
#include "diagnostic.h"
#include "VcpEvents.h"
#include <QThread>

VcpController::VcpController(QObject *parent)
    : QObject(parent)
{
}

void VcpController::setApi(CentroidBridgeWrapper *a)
{
    api = a;
}

void VcpController::momentary(int code)
{
    if (!api) return;
    Diagnostic::instance().evenementVcp(code, true);

    // Le PLC ne tourne qu'à ~51 cycles/s (un cycle = 20 ms, mesuré le 20/12/2026) :
    // un appui de 20 ms passait souvent entre deux cycles (RAPIDE / LENT à cliquer
    // plusieurs fois). 80 ms = au moins 3 cycles PLC.
    api->handleVcpButtonRaw(code);
    QThread::msleep(80);
    api->handleVcpButtonRaw(-code);
}

//────────────────────────────────────────────
// Jog logic (CONT réactif + continu doux + nudge dynamique)
//────────────────────────────────────────────
void VcpController::handleJog(bool pressed, int eventCode)
{
    if (!api) return;
    Diagnostic::instance().evenementVcp(eventCode, pressed);

    // INCR : CNC12 fait un pas par appui -> appui / relâche simples,
    // sans attente ni « nudge » (qui faisait un 2e pas)
    if (m_incremental)
    {
        api->handleVcpButtonRaw(pressed ? eventCode : -eventCode);
        return;
    }

    if (pressed)
    {
        jogTimer.restart();

        // Jog continu immédiat
        api->handleVcpButtonRaw(eventCode);

        //────────────────────────────────────────────
        // 🔵 RAMPING CONTINU (douceur du départ)
        //────────────────────────────────────────────
        // Valeur recommandée : 20–100 ms
        // 20 ms = très réactif
        // 50 ms = doux
        // 100 ms = très doux
        QThread::msleep(100);   // ← AJUSTE ICI pour la douceur du continu
    }
    else
    {
        qint64 duration = jogTimer.elapsed();

        // STOP immédiat
        api->handleVcpButtonRaw(-eventCode);

        //────────────────────────────────────────────
        // 🔵 CLIC COURT = NUDGE DYNAMIQUE
        //────────────────────────────────────────────
        // duration < seuil → clic court
        // seuil recommandé : 100–150 ms
        if (duration < 120)   // ← AJUSTE ICI : seuil entre clic court et continu
        {
            //────────────────────────────────────────
            // 🔵 CALCUL DU NUDGE DYNAMIQUE
            //────────────────────────────────────────
            // nudge = durée du clic * facteur
            // facteur recommandé : 0.3 à 0.6
            int nudge = duration * 0.5;   // ← AJUSTE ICI : proportion du nudge

            //────────────────────────────────────────
            // 🔵 LIMITE HAUTE (distance max du clic court)
            //────────────────────────────────────────
            // 40 ms = ~0.7 mm
            // 60 ms = ~1 mm (CNC12)
            // 80 ms = ~1.3 mm
            if (nudge > 60)
                nudge = 60;   // ← AJUSTE ICI : nudge maximum

            //────────────────────────────────────────
            // 🔵 LIMITE BASSE (évite les micro-mouvements)
            //────────────────────────────────────────
            // 5 ms = très petit
            // 10 ms = recommandé
            if (nudge < 40)
                nudge = 40;   // ← AJUSTE ICI : nudge minimum (2 cycles PLC de 20 ms)

            //────────────────────────────────────────
            // 🔵 APPLICATION DU NUDGE
            //────────────────────────────────────────
            api->handleVcpButtonRaw(eventCode);
            QThread::msleep(nudge);
            api->handleVcpButtonRaw(-eventCode);
        }
    }
}

//────────────────────────────────────────────
// Jog axes
//────────────────────────────────────────────
void VcpController::jogXPlus(bool pressed)  { handleJog(pressed, VcpEvent::JOG_X_PLUS); }
void VcpController::jogXMinus(bool pressed) { handleJog(pressed, VcpEvent::JOG_X_MINUS); }
void VcpController::jogYPlus(bool pressed)  { handleJog(pressed, VcpEvent::JOG_Y_PLUS); }
void VcpController::jogYMinus(bool pressed) { handleJog(pressed, VcpEvent::JOG_Y_MINUS); }
void VcpController::jogZPlus(bool pressed)  { handleJog(pressed, VcpEvent::JOG_Z_PLUS); }
void VcpController::jogZMinus(bool pressed) { handleJog(pressed, VcpEvent::JOG_Z_MINUS); }

//────────────────────────────────────────────
// Modes JOG
//────────────────────────────────────────────
void VcpController::toggleIncCont()
{
    momentary(VcpEvent::JOG_MODE_TOGGLE);
}

void VcpController::setX1()
{
    momentary(VcpEvent::JOG_INC_1);
}

void VcpController::setX10()
{
    momentary(VcpEvent::JOG_INC_10);
}

void VcpController::setX100()
{
    momentary(VcpEvent::JOG_INC_100);
}

void VcpController::toggleRapid()
{
    momentary(VcpEvent::JOG_RAPID);
}

void VcpController::toggleMPG()
{
    momentary(VcpEvent::JOG_MPG);
}

void VcpController::toggleManAuto()
{
    momentary(VcpEvent::SPINDLE_AUTO);
}

//────────────────────────────────────────────
// Feed override
//────────────────────────────────────────────
void VcpController::feedPlus(bool pressed)
{
    if (!api) return;
    api->handleVcpButtonRaw( pressed ? VcpEvent::FEED_PLUS : -VcpEvent::FEED_PLUS );
}

void VcpController::feedMinus(bool pressed)
{
    if (!api) return;
    api->handleVcpButtonRaw( pressed ? VcpEvent::FEED_MINUS : -VcpEvent::FEED_MINUS );
}

void VcpController::feedPreset100() { momentary(VcpEvent::FEED_100); }
void VcpController::feedPreset75()  { momentary(VcpEvent::FEED_75); }
void VcpController::feedPreset50()  { momentary(VcpEvent::FEED_50); }
void VcpController::feedPreset25()  { momentary(VcpEvent::FEED_25); }
void VcpController::feedHold()      { momentary(VcpEvent::FEED_HOLD); }

//────────────────────────────────────────────
// Spindle override
//────────────────────────────────────────────
void VcpController::spindlePlus(bool pressed)
{
    if (!api) return;
    api->handleVcpButtonRaw( pressed ? VcpEvent::SPINDLE_PLUS : -VcpEvent::SPINDLE_PLUS );
}

void VcpController::spindleMinus(bool pressed)
{
    if (!api) return;
    api->handleVcpButtonRaw( pressed ? VcpEvent::SPINDLE_MINUS : -VcpEvent::SPINDLE_MINUS );
}

void VcpController::spindlePreset100()
{
    momentary(VcpEvent::SPINDLE_100);
}

//────────────────────────────────────────────
// Cycle
//────────────────────────────────────────────
void VcpController::cycleStart()
{
    CrashHandler::journal(QStringLiteral("Depart cycle envoye par EazyNC"));
    momentary(VcpEvent::CYCLE_START);
}
// Bouton VCP de Centroid posé sur une page : jogs X/Y/Z avec la logique de
// jog d'EazyNC, autres jogs (axes rotatifs…) appui / relâche tels quels,
// le reste en appui court (au moins 3 cycles PLC).
void VcpController::boutonVcp(int code, bool pressed, bool jogAxe)
{
    if (!api) return;
    static const int jogs[] = {VcpEvent::JOG_X_MINUS, VcpEvent::JOG_X_PLUS, VcpEvent::JOG_Y_MINUS,
                               VcpEvent::JOG_Y_PLUS, VcpEvent::JOG_Z_MINUS, VcpEvent::JOG_Z_PLUS};
    for (int j : jogs) if (j == code) { handleJog(pressed, code); return; }
    if (jogAxe) {
        Diagnostic::instance().evenementVcp(code, pressed);
        api->handleVcpButtonRaw(pressed ? code : -code);
        return;
    }
    if (pressed) momentary(code);
}

void VcpController::cycleStop()  { momentary(VcpEvent::CYCLE_STOP); }
void VcpController::reset()      { momentary(VcpEvent::RESET); }

//────────────────────────────────────────────
// Spindle
//────────────────────────────────────────────
void VcpController::spindleCW()    { momentary(VcpEvent::SPINDLE_CW); }
void VcpController::spindleCCW()   { momentary(VcpEvent::SPINDLE_CCW); }
void VcpController::spindleStop()  { momentary(VcpEvent::SPINDLE_STOP); }
void VcpController::spindleStart() { momentary(VcpEvent::SPINDLE_START); }
