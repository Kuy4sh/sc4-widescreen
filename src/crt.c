/*
 * crt.c - optional CRT (tube monitor) look. Off unless [CRT] Filter=1 or it is
 * switched on in the Ctrl+F11 menu (crt_menu.c).
 *
 * This does not touch the game's drawing at all. A second window of the same
 * size is laid over the game window. It holds one still, half-transparent
 * picture - scanlines, a faint red/green/blue stripe mask and darker corners -
 * which Windows blends over whatever the game draws. Mouse clicks go straight
 * through it to the game.
 *
 * Because it is a separate window, this only works in borderless mode, and it
 * can only tint and darken: no screen curvature, blur or glow.
 */
#include "panorama.h"

#define CLASS_NAME      "SC4PanoramaCRT"
#define VISIBILITY_MS   200
#define ROWS_PER_PIXEL  540 /* ScanlineSize=auto: 1 pixel of line height per this many rows */

static HWND game_window, overlay;
static int screen_w, screen_h;

/*
 * Fill a width x height picture, top row first. Each pixel is 0xAARRGGBB with
 * the color already multiplied by its alpha, as layered windows expect.
 */
static void paint_filter(DWORD *pixels, int width, int height)
{
    int period = cfg.crt_line_size;
    int scan_max = cfg.crt_scanlines * 255 / 100;
    int mask = cfg.crt_mask * 255 / 100;
    int vignette_max = cfg.crt_vignette * 255 / 100;
    int x, y;

    if (period < 2)
        period = (height + ROWS_PER_PIXEL / 2) / ROWS_PER_PIXEL; /* 1080: 2, 1440: 3, 2160: 4 */
    if (period < 2)
        period = 2;

    for (y = 0; y < height; y++) {
        /* within each group of rows: bright at the top, darkest at the bottom */
        int phase = y % period;
        int scan = scan_max * phase * phase / ((period - 1) * (period - 1));
        int ny = (2 * y - height) * 1024 / height; /* -1024 (top) .. 1024 (bottom) */

        for (x = 0; x < width; x++) {
            int nx = (2 * x - width) * 1024 / width;
            int dist = (nx * nx + ny * ny) / 2048;            /* 0 center .. 1024 corner */
            int vignette = vignette_max * dist / 1024 * dist / 1024;
            int light = (255 - scan) * (255 - vignette) / 255; /* what gets through */
            int alpha = 255 - (255 - mask) * light / 255;
            int stripe = mask * light / 255;                   /* color of the mask */

            *pixels++ = (DWORD)alpha << 24 | (DWORD)stripe << (16 - 8 * (x % 3));
        }
    }
}

/* hand the picture to Windows; it keeps its own copy, so ours is freed again */
static BOOL set_overlay_picture(HWND window, int width, int height)
{
    BITMAPINFO info;
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    POINT origin = { 0, 0 };
    SIZE size;
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ previous;
    void *pixels = NULL;
    BOOL ok = FALSE;

    ZeroMemory(&info, sizeof info);
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height; /* negative: top row first */
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    size.cx = width;
    size.cy = height;

    if ((dc = CreateCompatibleDC(NULL)) == NULL)
        return FALSE;
    bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, NULL, 0);
    if (bitmap) {
        paint_filter((DWORD *)pixels, width, height);
        previous = SelectObject(dc, bitmap);
        ok = UpdateLayeredWindow(window, NULL, &origin, &size, dc, &origin, 0, &blend, ULW_ALPHA);
        SelectObject(dc, previous);
        DeleteObject(bitmap);
    }
    DeleteDC(dc);
    return ok;
}

/* show the overlay only while it is on and the game window itself is on screen */
static void CALLBACK follow_game_window(HWND window, UINT message, UINT_PTR id, DWORD time)
{
    BOOL wanted = cfg.crt && IsWindowVisible(game_window) && !IsIconic(game_window);

    if (wanted != IsWindowVisible(window))
        ShowWindow(window, wanted ? SW_SHOWNOACTIVATE : SW_HIDE);
}

/*
 * The overlay is "owned" by the game window, so Windows keeps it just above the
 * game (and not above other programs after alt-tab) and destroys it together
 * with the game window.
 */
static void create_overlay(void)
{
    WNDCLASSA window_class;

    ZeroMemory(&window_class, sizeof window_class);
    window_class.lpfnWndProc = DefWindowProcA;
    window_class.hInstance = GetModuleHandleA(NULL);
    window_class.lpszClassName = CLASS_NAME;
    RegisterClassA(&window_class);

    /* LAYERED + TRANSPARENT lets the mouse through; it never takes focus */
    overlay = CreateWindowExA(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                              CLASS_NAME, NULL, WS_POPUP, 0, 0, screen_w, screen_h,
                              game_window, NULL, window_class.hInstance, NULL);
    if (overlay)
        SetTimer(overlay, 1, VISIBILITY_MS, follow_game_window);
}

/* make the screen match the current settings: at startup and after each menu change */
void crt_apply(void)
{
    if (cfg.crt) {
        if (!overlay)
            create_overlay();
        if (!overlay || !set_overlay_picture(overlay, screen_w, screen_h)) {
            log_line("warning: could not create the CRT filter, error %u", GetLastError());
            return;
        }
        log_line("CRT filter on: scanlines %d, mask %d, vignette %d",
                 cfg.crt_scanlines, cfg.crt_mask, cfg.crt_vignette);
    }
    if (overlay)
        follow_game_window(overlay, 0, 0, 0);
}

/* called once, right after the game's main window is created */
void crt_attach(HWND game, int width, int height)
{
    game_window = game;
    screen_w = width;
    screen_h = height;
    crt_menu_install(game, width, height);
    crt_apply();
}
