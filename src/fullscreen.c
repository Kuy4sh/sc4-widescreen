/*
 * fullscreen.c - Mode=fullscreen: run the game's own fullscreen at a high refresh rate.
 *
 * The game switches the display mode through DirectDraw (and sometimes
 * ChangeDisplaySettingsA) without asking for a refresh rate, so Windows
 * picks 60 Hz. The mod fills in the rate from sc4panorama.ini, or the highest
 * the monitor supports. If the monitor refuses it, the game's own request is
 * retried unchanged.
 *
 * Getting at DirectDraw takes two steps:
 *   - The game loads ddraw.dll late, with LoadLibrary + GetProcAddress. A
 *     GetProcAddress hook hands it wrapped DirectDrawCreate / DirectDrawCreateEx.
 *   - Each DirectDraw object has a method table. SetDisplayMode (entry 21,
 *     the same in IDirectDraw, 2, 4 and 7) is replaced with the mod's version.
 *     Windows' compatibility layer (GOG starts the game in "Windows XP" mode)
 *     sometimes writes its own entry back, so the table is checked again every
 *     time the game creates a DirectDraw object.
 */
#include "panorama.h"

/* ---- picking a refresh rate ---------------------------------------------- */

/* does the monitor offer width x height at 32-bit color? */
int display_mode_exists(DWORD width, DWORD height)
{
    DEVMODEA mode;
    DWORD i;

    for (i = 0;; i++) {
        ZeroMemory(&mode, sizeof mode);
        mode.dmSize = sizeof mode;
        if (!EnumDisplaySettingsA(NULL, i, &mode))
            return 0;
        if (mode.dmPelsWidth == width && mode.dmPelsHeight == height && mode.dmBitsPerPel == 32)
            return 1;
    }
}

/*
 * The refresh rate to use for width x height:
 *   RefreshRate=auto -> the highest the monitor offers
 *   RefreshRate=N    -> N if offered, else the closest lower one,
 *                       else the closest higher one
 * Returns 0 if the monitor lists no rate for that size.
 */
DWORD best_refresh_rate(DWORD width, DWORD height, DWORD bits_per_pixel)
{
    DWORD want = (DWORD)cfg.refresh_rate;
    DWORD highest = 0, exact = 0, below = 0, above = 0, hz, i;
    DEVMODEA mode;

    for (i = 0;; i++) {
        ZeroMemory(&mode, sizeof mode);
        mode.dmSize = sizeof mode;
        if (!EnumDisplaySettingsA(NULL, i, &mode))
            break;
        if (mode.dmPelsWidth != width || mode.dmPelsHeight != height)
            continue;
        if (bits_per_pixel && mode.dmBitsPerPel != bits_per_pixel)
            continue;
        if ((hz = mode.dmDisplayFrequency) <= 1) /* 0 and 1 mean "hardware default" */
            continue;

        if (hz > highest)
            highest = hz;
        if (!want)
            continue;
        if (hz == want)
            exact = hz;
        else if (hz < want && hz > below)
            below = hz;
        else if (hz > want && (!above || hz < above))
            above = hz;
    }
    if (!want)
        return highest;
    return exact ? exact : below ? below : above;
}

/* ---- ChangeDisplaySettingsA ---------------------------------------------- */

typedef LONG (WINAPI *ChangeDisplaySettingsA_t)(DEVMODEA *, DWORD);
static ChangeDisplaySettingsA_t real_ChangeDisplaySettingsA;

static LONG WINAPI hook_ChangeDisplaySettingsA(DEVMODEA *requested, DWORD flags)
{
    DEVMODEA mode;
    DWORD hz;
    LONG result;

    /* only full mode changes; leave "restore the desktop" (NULL) and the rest alone */
    if (!requested || (requested->dmFields & (DM_PELSWIDTH | DM_PELSHEIGHT)) != (DM_PELSWIDTH | DM_PELSHEIGHT))
        return real_ChangeDisplaySettingsA(requested, flags);

    /* work on a copy: the game may pass an older, shorter DEVMODE */
    ZeroMemory(&mode, sizeof mode);
    memcpy(&mode, requested, min(requested->dmSize, sizeof mode));
    mode.dmSize = sizeof mode;
    mode.dmDriverExtra = 0;

    hz = best_refresh_rate(mode.dmPelsWidth, mode.dmPelsHeight,
                           (mode.dmFields & DM_BITSPERPEL) ? mode.dmBitsPerPel : 0);
    if (hz) {
        mode.dmDisplayFrequency = hz;
        mode.dmFields |= DM_DISPLAYFREQUENCY;
        result = real_ChangeDisplaySettingsA(&mode, flags);
        log_line("ChangeDisplaySettings %ux%u at %u Hz -> %d", mode.dmPelsWidth, mode.dmPelsHeight, hz, result);
        if (result == DISP_CHANGE_SUCCESSFUL)
            return result;
    }
    return real_ChangeDisplaySettingsA(requested, flags); /* fall back to what the game asked for */
}

/* ---- DirectDraw SetDisplayMode ------------------------------------------- */

#define SET_DISPLAY_MODE 21 /* method table entry, same in every IDirectDraw version */

typedef HRESULT (WINAPI *SetDisplayMode1_t)(void *, DWORD, DWORD, DWORD);               /* IDirectDraw */
typedef HRESULT (WINAPI *SetDisplayMode_t)(void *, DWORD, DWORD, DWORD, DWORD, DWORD);  /* 2, 4, 7     */

typedef struct {
    void **methods;   /* the patched method table */
    int version;      /* 1, 2, 4 or 7 */
    void *original;   /* the SetDisplayMode that was there before the patch */
} patched_table_t;

static patched_table_t tables[16];
static int table_count;

static patched_table_t *table_of(void *object)
{
    void **methods = *(void ***)object;
    int i;

    for (i = 0; i < table_count; i++)
        if (tables[i].methods == methods)
            return &tables[i];
    return NULL;
}

static void *swap_method(void **methods, int index, void *replacement)
{
    void *original = methods[index];
    DWORD protect;

    VirtualProtect(&methods[index], sizeof(void *), PAGE_READWRITE, &protect);
    methods[index] = replacement;
    VirtualProtect(&methods[index], sizeof(void *), protect, &protect);
    return original;
}

/* IDirectDraw2 / 4 / 7: same arguments, including a refresh rate */
static HRESULT WINAPI hook_SetDisplayMode(void *self, DWORD width, DWORD height, DWORD bpp,
                                          DWORD game_hz, DWORD flags)
{
    patched_table_t *t = table_of(self);
    SetDisplayMode_t original;
    DWORD hz;
    HRESULT result;

    if (!t)
        return DDERR_GENERIC;
    original = (SetDisplayMode_t)t->original;

    hz = best_refresh_rate(width, height, bpp);
    log_line("game sets %ux%u, %u-bit, %u Hz", width, height, bpp, game_hz);
    if (!hz || hz == game_hz)
        return original(self, width, height, bpp, game_hz, flags);

    result = original(self, width, height, bpp, hz, flags);
    log_line("  -> using %u Hz: %08x", hz, result);
    if (FAILED(result))
        result = original(self, width, height, bpp, game_hz, flags);
    return result;
}

/* IDirectDraw (version 1) has no refresh rate argument: go through IDirectDraw7 */
static HRESULT WINAPI hook_SetDisplayMode1(IDirectDraw *self, DWORD width, DWORD height, DWORD bpp)
{
    patched_table_t *t = table_of(self);
    IDirectDraw7 *dd7;
    HRESULT result;

    if (SUCCEEDED(self->lpVtbl->QueryInterface(self, &IID_IDirectDraw7, (void **)&dd7))) {
        if (table_of(dd7)) {
            result = dd7->lpVtbl->SetDisplayMode(dd7, width, height, bpp, 0, 0);
            dd7->lpVtbl->Release(dd7);
            return result;
        }
        dd7->lpVtbl->Release(dd7);
    }
    return t ? ((SetDisplayMode1_t)t->original)(self, width, height, bpp) : DDERR_GENERIC;
}

/* patch SetDisplayMode in every interface version of a new DirectDraw object */
static void patch_directdraw(IUnknown *object)
{
    static const IID *const iids[4] = { &IID_IDirectDraw7, &IID_IDirectDraw4, &IID_IDirectDraw2, &IID_IDirectDraw };
    static const int versions[4] = { 7, 4, 2, 1 };
    patched_table_t *t;
    IUnknown *iface;
    void *replacement;
    int i;

    if (!object || !cfg.enabled)
        return;
    for (i = 0; i < 4; i++) {
        if (FAILED(object->lpVtbl->QueryInterface(object, iids[i], (void **)&iface)))
            continue;
        replacement = versions[i] == 1 ? (void *)hook_SetDisplayMode1 : (void *)hook_SetDisplayMode;

        if ((t = table_of(iface)) == NULL && table_count < 16) {
            t = &tables[table_count++];
            t->methods = *(void ***)iface;
            t->version = versions[i];
            t->original = NULL;
        }
        /* new table, or the compatibility layer replaced the mod's entry: (re)install */
        if (t && t->methods[SET_DISPLAY_MODE] != replacement) {
            t->original = swap_method(t->methods, SET_DISPLAY_MODE, replacement);
            log_line("patched IDirectDraw%d::SetDisplayMode", t->version);
        }
        iface->lpVtbl->Release(iface);
    }
}

/* ---- catching DirectDraw being created ----------------------------------- */

typedef HRESULT (WINAPI *DirectDrawCreate_t)(GUID *, LPDIRECTDRAW *, IUnknown *);
typedef HRESULT (WINAPI *DirectDrawCreateEx_t)(GUID *, LPVOID *, REFIID, IUnknown *);
typedef FARPROC (WINAPI *GetProcAddress_t)(HMODULE, LPCSTR);

static DirectDrawCreate_t   real_DirectDrawCreate;
static DirectDrawCreateEx_t real_DirectDrawCreateEx;
static GetProcAddress_t     real_GetProcAddress;

static HRESULT WINAPI wrap_DirectDrawCreate(GUID *driver, LPDIRECTDRAW *out, IUnknown *outer)
{
    HRESULT result = real_DirectDrawCreate(driver, out, outer);

    if (SUCCEEDED(result) && out)
        patch_directdraw((IUnknown *)*out);
    return result;
}

static HRESULT WINAPI wrap_DirectDrawCreateEx(GUID *driver, LPVOID *out, REFIID iid, IUnknown *outer)
{
    HRESULT result = real_DirectDrawCreateEx(driver, out, iid, outer);

    if (SUCCEEDED(result) && out)
        patch_directdraw((IUnknown *)*out);
    return result;
}

/* when the game looks up DirectDrawCreate(Ex) in ddraw.dll, give it the mod's wrappers */
static FARPROC WINAPI hook_GetProcAddress(HMODULE module, LPCSTR name)
{
    FARPROC proc = real_GetProcAddress(module, name);

    /* HIWORD(name) == 0 means a lookup by number, not by name */
    if (!proc || !HIWORD(name) || module != GetModuleHandleA("ddraw.dll"))
        return proc;
    if (!lstrcmpA(name, "DirectDrawCreate")) {
        real_DirectDrawCreate = (DirectDrawCreate_t)proc;
        return (FARPROC)wrap_DirectDrawCreate;
    }
    if (!lstrcmpA(name, "DirectDrawCreateEx")) {
        real_DirectDrawCreateEx = (DirectDrawCreateEx_t)proc;
        return (FARPROC)wrap_DirectDrawCreateEx;
    }
    return proc;
}

void fullscreen_install(HMODULE game)
{
    *(void **)&real_ChangeDisplaySettingsA =
        iat_hook(game, "user32.dll", "ChangeDisplaySettingsA", (void *)hook_ChangeDisplaySettingsA);
    *(void **)&real_GetProcAddress =
        iat_hook(game, "kernel32.dll", "GetProcAddress", (void *)hook_GetProcAddress);
    if (!real_GetProcAddress)
        log_line("warning: could not hook GetProcAddress, refresh rate will stay at the default");
}
