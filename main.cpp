// No Dismemberment - AML plugin for GTA San Andreas (classic mobile)
#include <mod/amlmod.h>
#include <android/log.h>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "NoDismember", __VA_ARGS__)

MYMOD(net.yourname.nodismember, NoDismember, 1.0, YourName)

// CPed::RemoveBodyPart(int boneId, char direction)
DECL_HOOKv(RemoveBodyPart, void* ped, int boneId, char direction)
{
    // The original is not called, so no limb or head is removed
    LOG("hook called, bone %d", boneId);
}

extern "C" void OnModLoad()
{
    void* hGTASA = aml->GetLibHandle("libGTASA.so");
    if (!hGTASA)
    {
        LOG("libGTASA.so not found");
        return;
    }

    uintptr_t addr = aml->GetSym(hGTASA, "_ZN4CPed14RemoveBodyPartEic");
    LOG("RemoveBodyPart at %p", (void*)addr);

    HOOKSYM(RemoveBodyPart, hGTASA, "_ZN4CPed14RemoveBodyPartEic");
}
