// No Dismemberment - AML plugin for GTA San Andreas (classic mobile)
#include <mod/amlmod.h>

MYMOD(net.yourname.nodismember, NoDismember, 1.0, YourName)

// CPed::RemoveBodyPart(int boneId, char direction)
DECL_HOOKv(RemoveBodyPart, void* ped, int boneId, char direction)
{
    // The original is not called, so no limb or head is removed
}

extern "C" void OnModLoad()
{
    void* hGTASA = aml->GetLibHandle("libGTASA.so");
    if (!hGTASA) return;

    HOOKSYM(RemoveBodyPart, hGTASA, "_ZN4CPed14RemoveBodyPartEic");
}
