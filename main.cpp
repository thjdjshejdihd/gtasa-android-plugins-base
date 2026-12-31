// No Dismemberment: headshots still kill, but heads stay on
#include <mod/amlmod.h>
#include <mod/logger.h>

MYMOD(cheeseburger.nodismember, NoDismemberment, 1.0, cheeseburger)

// The game calls this to take a head or limb off. We simply do nothing.
void (*RemoveBodyPart)(void *ped, int bone, signed char direction);
void HookOf_RemoveBodyPart(void *ped, int bone, signed char direction) {}

ON_MOD_LOAD() {
    logger->SetTag("NoDismember");
    void *game = aml->GetLibHandle("libGTASA.so");
    void *target = game ? (void *)aml->GetSym(game, "_ZN4CPed14RemoveBodyPartEia") : nullptr;
    if (!target) {
        logger->Error("RemoveBodyPart was not found");
        return;
    }
    aml->Hook(target, (void *)HookOf_RemoveBodyPart, (void **)&RemoveBodyPart);
    logger->Info("Dismemberment disabled");
}
