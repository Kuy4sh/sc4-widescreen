/*
 * main.c - entry point: settings, logging, version check, startup order.
 *
 * Everything happens once, while Windows loads this dll and before the game's
 * own code runs. See panorama.h for the overall picture.
 */
#include "panorama.h"
#include <string.h>

config_t cfg;

/* Name and version as plain text inside the dll, so this file can be recognised. */
const char panorama_tag[] = "SC4Panorama/" PANORAMA_VERSION;

static char ini_path[MAX_PATH];
static char log_path[MAX_PATH];

/* Append one line to sc4panorama.log. Does nothing unless Log=1. */
void log_line(const char *fmt, ...)
{
    char line[1100]; /* wvsprintfA never writes more than 1024 characters */
    va_list args;
    HANDLE file;
    DWORD len;

    if (!cfg.logging)
        return;
    va_start(args, fmt);
    len = wvsprintfA(line, fmt, args);
    va_end(args);
    line[len++] = '\r';
    line[len++] = '\n';

    file = CreateFileA(log_path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return;
    WriteFile(file, line, len, &len, NULL);
    CloseHandle(file);
}

/* Write one value back to sc4panorama.ini; comments and other lines stay. */
void save_setting(const char *section, const char *key, const char *value)
{
    if (!WritePrivateProfileStringA(section, key, value, ini_path))
        log_line("warning: could not save %s to sc4panorama.ini, error %u", key, GetLastError());
}

/*
 * Read a number from sc4panorama.ini.
 *   missing or empty -> fallback
 *   yes / true / on  -> 1
 *   "auto" or text   -> 0
 */
static int ini_number(const char *section, const char *key, int fallback)
{
    char text[32], *p;
    int value = 0, digits;

    GetPrivateProfileStringA(section, key, "", text, sizeof text, ini_path);
    for (p = text; *p == ' ' || *p == '\t'; p++)
        ;
    if (!*p)
        return fallback;
    if (!_strnicmp(p, "yes", 3) || !_strnicmp(p, "true", 4) || !_strnicmp(p, "on", 2))
        return 1;
    for (digits = 0; digits < 5 && *p >= '0' && *p <= '9'; p++, digits++)
        value = value * 10 + (*p - '0');
    return value;
}

/*
 * Only SimCity 4 Deluxe 1.1.641 (GOG, Steam, EA) is supported. On anything else
 * the mod stays out of the way. The version is read from the game's own version
 * resource, which is already in memory.
 */
static int game_version_ok(void)
{
    HMODULE game = GetModuleHandleA(NULL);
    HRSRC res = FindResourceA(game, MAKEINTRESOURCEA(1), (LPCSTR)RT_VERSION);
    VS_FIXEDFILEINFO *info = NULL;
    BYTE *p, *end;

    if (res && (p = LockResource(LoadResource(game, res))) != NULL) {
        for (end = p + SizeofResource(game, res) - sizeof *info; p <= end; p += 4)
            if (((VS_FIXEDFILEINFO *)p)->dwSignature == VS_FFI_SIGNATURE) {
                info = (VS_FIXEDFILEINFO *)p;
                break;
            }
    }
    if (info && info->dwFileVersionMS == 0x00010001 && HIWORD(info->dwFileVersionLS) == 641)
        return 1;
    log_line("off: SimCity 4.exe is not version 1.1.641");
    return 0;
}

/* sc4panorama.ini and .log live next to this dll, in the game's Apps folder. */
static void find_paths(HMODULE self)
{
    char *slash;

    GetModuleFileNameA(self, ini_path, MAX_PATH);
    if ((slash = strrchr(ini_path, '\\')) != NULL)
        slash[1] = '\0';
    lstrcpyA(log_path, ini_path);
    lstrcatA(ini_path, "sc4panorama.ini");
    lstrcatA(log_path, "sc4panorama.log");
}

/* a strength from the [CRT] section, 0..100 */
static int ini_percent(const char *key, int fallback)
{
    int value = ini_number("CRT", key, fallback);

    return value > 100 ? 100 : value;
}

static void read_settings(void)
{
    char mode[16];

    cfg.enabled      = ini_number("Panorama", "Enabled", 1);
    cfg.logging      = ini_number("Panorama", "Log", 0);
    cfg.width        = ini_number("Display", "Width", 0);
    cfg.height       = ini_number("Display", "Height", 0);
    cfg.refresh_rate = ini_number("Display", "RefreshRate", 0);

    GetPrivateProfileStringA("Display", "Mode", "borderless", mode, sizeof mode, ini_path);
    cfg.borderless = _strnicmp(mode, "full", 4) != 0;

    cfg.crt           = ini_number("CRT", "Filter", 0);
    cfg.crt_scanlines = ini_percent("Scanlines", CRT_DEFAULT_SCANLINES);
    cfg.crt_mask      = ini_percent("Mask", CRT_DEFAULT_MASK);
    cfg.crt_vignette  = ini_percent("Vignette", CRT_DEFAULT_VIGNETTE);
    cfg.crt_line_size = ini_number("CRT", "ScanlineSize", 0);
}

static BOOL start(HMODULE self)
{
    HMODULE game = GetModuleHandleA(NULL);
    DEVMODEA desktop;

    find_paths(self);
    read_settings();
    if (cfg.logging)
        DeleteFileA(log_path); /* fresh log for every run */
    log_line("%s", panorama_tag);

    /*
     * Load the real dsound.dll first, even when the mod is switched off: the
     * game needs it for sound. If it can't be loaded, refuse to load ourselves
     * so Windows reports a clear error instead of the game crashing later.
     */
    if (!dsound_load_real())
        return FALSE;

    if (!cfg.enabled) {
        log_line("off: Enabled=0");
        return TRUE;
    }
    if (!game_version_ok()) {
        cfg.enabled = 0;
        return TRUE;
    }

    /*
     * Without this, Windows display scaling (125%, 150%...) would blur the game
     * and could make the sizes below come out scaled. Done before reading them.
     */
    if (cfg.borderless)
        SetProcessDPIAware();

    ZeroMemory(&desktop, sizeof desktop);
    desktop.dmSize = sizeof desktop;
    if (!EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &desktop) || desktop.dmPelsWidth < 640) {
        log_line("off: could not read the desktop display mode");
        cfg.enabled = 0;
        return TRUE;
    }

    if (cfg.borderless) {
        /* Like modern games: borderless always uses the desktop as it is. */
        cfg.width = desktop.dmPelsWidth;
        cfg.height = desktop.dmPelsHeight;
        log_line("borderless %dx%d, desktop refresh rate %u Hz",
                 cfg.width, cfg.height, desktop.dmDisplayFrequency);
    } else {
        if (cfg.crt)
            log_line("warning: the CRT filter needs Mode=borderless, not shown");
        if (cfg.width >= 640 && cfg.height >= 480 && !display_mode_exists(cfg.width, cfg.height)) {
            log_line("warning: %dx%d is not supported by the monitor, using the desktop size",
                     cfg.width, cfg.height);
            cfg.width = 0;
        }
        if (cfg.width < 640 || cfg.height < 480) { /* "auto" or nonsense */
            cfg.width = desktop.dmPelsWidth;
            cfg.height = desktop.dmPelsHeight;
        }
        log_line("fullscreen %dx%d, RefreshRate=%d -> %u Hz", cfg.width, cfg.height,
                 cfg.refresh_rate, best_refresh_rate(cfg.width, cfg.height, 32));
    }

    cmdline_install(game);
    if (cfg.borderless)
        borderless_install(game, desktop.dmPelsWidth, desktop.dmPelsHeight);
    else
        fullscreen_install(game);
    return TRUE;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID process_exiting)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        return start(self);
    }
    if (reason == DLL_PROCESS_DETACH && !process_exiting)
        dsound_unload_real();
    return TRUE;
}
