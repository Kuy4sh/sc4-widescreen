/*
 * borderless.c - borderless window mode (the default).
 *
 * The game is started windowed (-w, see cmdline.c). When it creates its main
 * window, its title bar and frame are dropped and the window is made to cover
 * the screen. If the game later tries to put a frame back, move the window or
 * shrink it to fit above the taskbar, that is undone.
 *
 * Because the display mode never changes, alt-tab is instant and the game
 * doesn't lose its textures. The README section "Why borderless?" explains
 * what goes wrong in the game's own fullscreen mode.
 */
#include "panorama.h"

/* everything that draws a title bar or a border */
#define FRAME_STYLES    (WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | \
                         WS_MAXIMIZEBOX | WS_BORDER | WS_DLGFRAME)
#define FRAME_EX_STYLES (WS_EX_WINDOWEDGE | WS_EX_CLIENTEDGE | WS_EX_DLGMODALFRAME | WS_EX_STATICEDGE)

typedef HWND (WINAPI *CreateWindowExA_t)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int,
                                         HWND, HMENU, HINSTANCE, LPVOID);
typedef BOOL (WINAPI *SetWindowPos_t)(HWND, HWND, int, int, int, int, UINT);
typedef BOOL (WINAPI *MoveWindow_t)(HWND, int, int, int, int, BOOL);
typedef LONG (WINAPI *SetWindowLongA_t)(HWND, int, LONG);
typedef BOOL (WINAPI *AdjustWindowRect_t)(LPRECT, DWORD, BOOL);
typedef BOOL (WINAPI *AdjustWindowRectEx_t)(LPRECT, DWORD, BOOL, DWORD);
typedef BOOL (WINAPI *SystemParametersInfoA_t)(UINT, UINT, PVOID, UINT);

static CreateWindowExA_t       real_CreateWindowExA;
static SetWindowPos_t          real_SetWindowPos;
static MoveWindow_t            real_MoveWindow;
static SetWindowLongA_t        real_SetWindowLongA;
static AdjustWindowRect_t      real_AdjustWindowRect;
static AdjustWindowRectEx_t    real_AdjustWindowRectEx;
static SystemParametersInfoA_t real_SystemParametersInfoA;

static HWND game_window;     /* the game's main window, once created */
static int screen_w, screen_h;

/*
 * The game's main window is the first top-level window with a title bar.
 * (It's called "GDriverWindow--DirectX". The game also makes a hidden
 * clipboard helper window, which is left alone.)
 */
static HWND WINAPI hook_CreateWindowExA(DWORD ex_style, LPCSTR class_name, LPCSTR title, DWORD style,
                                        int x, int y, int w, int h, HWND parent, HMENU menu,
                                        HINSTANCE inst, LPVOID param)
{
    HWND window;

    if (game_window || parent || (style & WS_CHILD) || !(style & WS_CAPTION))
        return real_CreateWindowExA(ex_style, class_name, title, style, x, y, w, h, parent, menu, inst, param);

    log_line("main window '%s' style %x, %dx%d -> borderless %dx%d",
             HIWORD(title) ? title : "", style, w, h, screen_w, screen_h);

    style = (style & ~FRAME_STYLES) | WS_POPUP;
    ex_style &= ~FRAME_EX_STYLES;
    window = real_CreateWindowExA(ex_style, class_name, title, style, 0, 0, screen_w, screen_h,
                                  parent, menu, inst, param);
    if (window) {
        game_window = window;
        crt_attach(window, screen_w, screen_h);
    }
    return window;
}

/* keep the window at the top-left corner, screen-sized */
static BOOL WINAPI hook_SetWindowPos(HWND window, HWND after, int x, int y, int w, int h, UINT flags)
{
    if (window && window == game_window)
        x = 0, y = 0, w = screen_w, h = screen_h;
    return real_SetWindowPos(window, after, x, y, w, h, flags);
}

static BOOL WINAPI hook_MoveWindow(HWND window, int x, int y, int w, int h, BOOL repaint)
{
    if (window && window == game_window)
        x = 0, y = 0, w = screen_w, h = screen_h;
    return real_MoveWindow(window, x, y, w, h, repaint);
}

/* don't let the game add the frame back */
static LONG WINAPI hook_SetWindowLongA(HWND window, int index, LONG value)
{
    if (window && window == game_window) {
        if (index == GWL_STYLE)
            value = (value & ~FRAME_STYLES) | WS_POPUP;
        else if (index == GWL_EXSTYLE)
            value &= ~FRAME_EX_STYLES;
    }
    return real_SetWindowLongA(window, index, value);
}

/*
 * The game asks "how big must the window be for a 1920x1080 picture?".
 * Without a frame the answer is "1920x1080", so leave the rectangle as it is.
 */
static BOOL WINAPI hook_AdjustWindowRect(LPRECT rect, DWORD style, BOOL menu)
{
    return rect ? TRUE : real_AdjustWindowRect(rect, style, menu);
}

static BOOL WINAPI hook_AdjustWindowRectEx(LPRECT rect, DWORD style, BOOL menu, DWORD ex_style)
{
    return rect ? TRUE : real_AdjustWindowRectEx(rect, style, menu, ex_style);
}

/* report the whole screen as usable, so the game doesn't shrink to fit above the taskbar */
static BOOL WINAPI hook_SystemParametersInfoA(UINT action, UINT uparam, PVOID pparam, UINT flags)
{
    if (action == SPI_GETWORKAREA && pparam) {
        SetRect((RECT *)pparam, 0, 0, screen_w, screen_h);
        return TRUE;
    }
    return real_SystemParametersInfoA(action, uparam, pparam, flags);
}

#define HOOK(name) (*(void **)&real_##name = iat_hook(game, "user32.dll", #name, (void *)hook_##name))

void borderless_install(HMODULE game, int screen_width, int screen_height)
{
    screen_w = screen_width;
    screen_h = screen_height;

    if (!HOOK(CreateWindowExA))
        log_line("warning: could not hook CreateWindowExA, the window will keep its frame");
    HOOK(SetWindowPos);
    HOOK(MoveWindow);
    HOOK(SetWindowLongA);
    HOOK(AdjustWindowRect);
    HOOK(AdjustWindowRectEx);
    HOOK(SystemParametersInfoA);
}
