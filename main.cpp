// Shot Blur: a short burst of the game's speed blur when you shoot
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <plugin-sdk/game_sa/Events.h>
#include <plugin-sdk/game_sa/base/Timer.h>
#include <plugin-sdk/game_sa/engine/PostEffects.h>
#include <plugin-sdk/game_sa/utils/OpcodeCaller.h>

MYMOD(sa.shotblur, ShotBlur, 1.0, Anonymous)

namespace {
constexpr float STRENGTH = 0.5f;    // raise for more blur
constexpr unsigned LENGTH_MS = 150; // how long it fades out

unsigned lastShot;
bool hasShot;

void Tick() {
    if (!Command<0x0256>(0)) return;  // player not available
    int ped = 0;
    Command<0x01F5>(0, &ped);
    if (Command<0x02E0>(ped)) {  // is the player shooting?
        lastShot = CTimer::GetTimeInMS();
        hasShot = true;
    }
}

void Draw() {
    if (!hasShot) return;
    const unsigned age = CTimer::GetTimeInMS() - lastShot;
    if (age >= LENGTH_MS) {
        hasShot = false;
        return;
    }
    CPostEffects::SpeedFX(STRENGTH * (1.0f - static_cast<float>(age) / LENGTH_MS));
}
}  // namespace

ON_MOD_LOAD() {
    logger->SetTag("ShotBlur");
    Events::gameProcessEvent += Tick;
    Events::drawHudEvent += Draw;
    logger->Info("Shot Blur loaded");
}
