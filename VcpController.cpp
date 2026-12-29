#include "crashhandler.h"
#include "VcpController.h"
#include "diagnostic.h"
#include "VcpEvents.h"
#include <QThread>
#include <QTimer>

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

    // Le PLC ne tourne qu'à ~51 cycles/s (un cycle = 20 ms, mesuré le 20/12/2026) :
    // un appui de 20 ms passait souvent entre deux cycles (RAPIDE / LENT à cliquer
    // plusieurs fois). 80 ms = au moins 3 cycles PLC.
    // relâché 80 ms plus tard sans figer le programme (avant : pause de 80 ms)
    api->handleVcpButtonRaw(code);
    QTimer::singleShot(80, this, [this, code] { if (api) api->handleVcpButtonRaw(-code); });
    Diagnostic::instance().evenementVcp(code, true);
}

//────────────────────────────────────────────
// Jog logic (CONT réactif + continu doux + nudge dynamique)
//────────────────────────────────────────────
void VcpController::handleJog(bool pressed, int eventCode)
{
    if (!api) return;

    // Comme un bouton VCP de Centroid : appui envoyé tout de suite, relâché
    // envoyé tout de suite. Plus de pause du programme ni de petit coup en plus
    // (ils retardaient l'appui et le relâché, 25/12/2026).
    // Seule précaution : un appui doit durer au moins 3 cycles PLC (60 ms,
    // le PLC tourne à ~51 cycles/s) pour ne pas passer entre deux cycles ;
    // le relâché d'un appui plus court est simplement décalé, sans bloquer.
    if (pressed) {
        jogTimer.restart();
        api->handleVcpButtonRaw(eventCode);              // d'abord la machine…
        Diagnostic::instance().evenementVcp(eventCode, true);   // …ensuite le journal
        return;
    }
    Diagnostic::instance().evenementVcp(eventCode, false);
    const qint64 duree = jogTimer.isValid() ? jogTimer.elapsed() : 1000;
    if (duree >= 60) {
        api->handleVcpButtonRaw(-eventCode);
        return;
    }
    QTimer::singleShot(int(60 - duree), this, [this, eventCode] {
        if (api) api->handleVcpButtonRaw(-eventCode);
    });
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
    if (avantDepart) avantDepart();
    CrashHandler::journal(QStringLiteral("Depart cycle envoye par EazyNC"));
    momentary(VcpEvent::CYCLE_START);
}
// 29/12/2026 : TOOL CHECK de CNC12 (programme en route ou en pause) : CNC12
// arrête le programme, monte Z, ouvre « Reprendre le cycle » et autorise le jog
void VcpController::toolCheck()
{
    CrashHandler::journal(QStringLiteral("TOOL CHECK envoye par EazyNC"));
    momentary(VcpEvent::TOOL_CHECK);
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
        api->handleVcpButtonRaw(pressed ? code : -code);
        Diagnostic::instance().evenementVcp(code, pressed);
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
