/*
 * SC4 Panorama - shared declarations.
 *
 * How the mod works, in short:
 *
 *   SC4 Panorama is a dsound.dll that sits next to "SimCity 4.exe". The game
 *   imports DSOUND.dll, so Windows loads this file before the game starts.
 *   From there the mod:
 *
 *     1. reads sc4panorama.ini                         (main.c)
 *     2. passes every DirectSound call on to the real
 *        Windows dsound.dll, so sound works as usual    (dsound_proxy.c)
 *     3. adds the mod's display options to the game's
 *        command line: -w or -f, -r<width>x<height>x32  (cmdline.c)
 *     4. borderless mode: removes the window frame and
 *        covers the screen                              (borderless.c)
 *        fullscreen mode: asks for a high refresh rate  (fullscreen.c)
 *     5. optional, borderless only: lays a CRT monitor
 *        look over the game window                      (crt.c)
 *        and a Ctrl+F11 menu to adjust it               (crt_menu.c)
 *
 *   "Hooking" here always means the same thing: in the game's import table
 *   (the list of Windows functions it calls) one entry is swapped for a
 *   replacement function, which adjusts the arguments and then calls the real one
 *   (iat.c). The game's files are never changed. The only files this dll
 *   writes are sc4panorama.log (when Log=1) and the [CRT] lines of
 *   sc4panorama.ini (when changed in the menu). It never goes online.
 */
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <ddraw.h>

#define PANORAMA_VERSION "1.1.0"

#define CRT_DEFAULT_SCANLINES 15
#define CRT_DEFAULT_MASK      4
#define CRT_DEFAULT_VIGNETTE  15

typedef struct {
    int enabled;      /* [Panorama] Enabled - 0 turns everything off            */
    int logging;      /* [Panorama] Log     - 1 writes sc4panorama.log           */
    int borderless;   /* [Display] Mode     - 1 borderless (default), 0 fullscreen */
    int width;        /* resolution the game will run at (worked out at startup) */
    int height;
    int refresh_rate; /* [Display] RefreshRate, fullscreen only. 0 = "auto"      */
    int crt;           /* [CRT] Filter - 1 draws the tube monitor look, borderless only */
    int crt_scanlines; /* [CRT] strengths in percent, 0..100                    */
    int crt_mask;
    int crt_vignette;
    int crt_line_size; /* [CRT] ScanlineSize in pixels. 0 = "auto"              */
} config_t;

extern config_t cfg;
extern const char panorama_tag[];

/* main.c */
void log_line(const char *fmt, ...);
void save_setting(const char *section, const char *key, const char *value);

/* iat.c */
void *iat_hook(HMODULE module, const char *dll, const char *function, void *replacement);

/* dsound_proxy.c */
BOOL dsound_load_real(void);
void dsound_unload_real(void);

/* cmdline.c */
void cmdline_install(HMODULE game);

/* borderless.c */
void borderless_install(HMODULE game, int screen_width, int screen_height);

/* crt.c */
void crt_attach(HWND game, int width, int height);
void crt_apply(void);

/* crt_menu.c */
void crt_menu_install(HWND game, int screen_width, int screen_height);

/* fullscreen.c */
int   display_mode_exists(DWORD width, DWORD height);
DWORD best_refresh_rate(DWORD width, DWORD height, DWORD bits_per_pixel);
void  fullscreen_install(HMODULE game);
