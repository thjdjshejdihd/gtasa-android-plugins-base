// No Dismemberment - AML plugin for GTA San Andreas (classic mobile)
#include <mod/amlmod.h>
#include <stdio.h>
#include <stdarg.h>

static void LOG(const char* fmt, ...)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/NoDismember.txt", aml->GetAndroidDataPath());

    FILE* f = fopen(path, "a");
    if (!f) return;

    va_list args;
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);

    fputc('\n', f);
    fclose(f);
}

MYMOD(net.yourname.nodismember, NoDismember, 1.0, YourName)

// CPed::RemoveBodyPart(int boneId, char direction)
DECL_HOOKv(RemoveBodyPart, void* ped, int boneId, char direction)
{
    // The original is not called, so no limb or head is removed
    LOG("hook called, bone %d", boneId);
}

extern "C" void OnModLoad()
{
    LOG("--- plugin loaded ---");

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
