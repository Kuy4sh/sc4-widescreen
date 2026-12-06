/*
 * dsound_proxy.c - stand in for the real dsound.dll.
 *
 * The game imports DSOUND.dll, so Windows loads the dsound.dll in the game's
 * folder (this mod) before the one in System32. That gives the mod a chance to run
 * before the game's own code, which is when its command line is read.
 *
 * Every DirectSound function is passed on, untouched, to the real dsound.dll
 * from the Windows system folder. Sound is never altered.
 *
 * The export numbers in dsound_proxy.def must match the real dll: the game
 * imports DirectSoundCreate and DirectSoundEnumerateA by number (1 and 2).
 */
#include "panorama.h"

static HMODULE real_dsound;

/* index = export number - 1 */
static FARPROC real_functions[12];
static const char *const function_names[12] = {
    "DirectSoundCreate",            /*  1 */
    "DirectSoundEnumerateA",        /*  2 */
    "DirectSoundEnumerateW",        /*  3 */
    "DllCanUnloadNow",              /*  4 */
    "DllGetClassObject",            /*  5 */
    "DirectSoundCaptureCreate",     /*  6 */
    "DirectSoundCaptureEnumerateA", /*  7 */
    "DirectSoundCaptureEnumerateW", /*  8 */
    "GetDeviceID",                  /*  9 */
    "DirectSoundFullDuplexCreate",  /* 10 */
    "DirectSoundCreate8",           /* 11 */
    "DirectSoundCaptureCreate8",    /* 12 */
};

/*
 * Each export is a single jump to the real function, with the stack left
 * exactly as the game set it up, so the arguments don't need to be known.
 */
#define FORWARD(index, name) \
    __declspec(naked) void proxy_##name(void) { __asm jmp dword ptr [real_functions + index * 4] }

FORWARD(0, DirectSoundCreate)
FORWARD(1, DirectSoundEnumerateA)
FORWARD(2, DirectSoundEnumerateW)
FORWARD(3, DllCanUnloadNow)
FORWARD(4, DllGetClassObject)
FORWARD(5, DirectSoundCaptureCreate)
FORWARD(6, DirectSoundCaptureEnumerateA)
FORWARD(7, DirectSoundCaptureEnumerateW)
FORWARD(8, GetDeviceID)
FORWARD(9, DirectSoundFullDuplexCreate)
FORWARD(10, DirectSoundCreate8)
FORWARD(11, DirectSoundCaptureCreate8)

/* load C:\Windows\System32\dsound.dll (SysWOW64 for this 32-bit game) */
BOOL dsound_load_real(void)
{
    char path[MAX_PATH];
    int i;

    GetSystemDirectoryA(path, MAX_PATH);
    lstrcatA(path, "\\dsound.dll");
    if (!(real_dsound = LoadLibraryA(path))) {
        log_line("error: cannot load %s (%u)", path, GetLastError());
        return FALSE;
    }
    for (i = 0; i < 12; i++)
        real_functions[i] = GetProcAddress(real_dsound, function_names[i]);
    return TRUE;
}

void dsound_unload_real(void)
{
    if (real_dsound)
        FreeLibrary(real_dsound);
    real_dsound = NULL;
}
