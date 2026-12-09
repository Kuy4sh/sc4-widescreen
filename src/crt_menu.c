/*
 * crt_menu.c - the in-game settings menu for the CRT filter (borderless only).
 *
 *   Ctrl+F11      open / close
 *   Up, Down      choose a line
 *   Left, Right   change it
 *   Enter         switch the filter on/off, or reset to the defaults
 *   Esc           close
 *
 * Keys are read with a keyboard hook on the game's own window thread, so only
 * keys typed into the game are seen; nothing system-wide. While the menu is
 * open the six menu keys are kept from the game. Changes show at once and are
 * written to sc4panorama.ini when the menu closes.
 */
#include "panorama.h"

#define CLASS_NAME "SC4PanoramaMenu"

enum { ROW_FILTER, ROW_SCANLINES, ROW_MASK, ROW_VIGNETTE, ROW_LINE_SIZE, ROW_RESET, ROW_COUNT };

#define MAX_LINE_SIZE 8

static HWND game_window, menu;
static int selected, changed, unit;  /* unit: pixels per menu "point", grows with the screen */
static int menu_x, menu_y, menu_w, menu_h;
static BYTE kept[256];               /* keys whose press was kept from the game */

static const char *const labels[ROW_COUNT] = {
    "Filter", "Scanlines", "Mask", "Vignette", "Scanline size", "Reset to defaults"
};

static void row_value(int row, char *text)
{
    switch (row) {
    case ROW_FILTER:    lstrcpyA(text, cfg.crt ? "On" : "Off"); break;
    case ROW_SCANLINES: wsprintfA(text, "%d", cfg.crt_scanlines); break;
    case ROW_MASK:      wsprintfA(text, "%d", cfg.crt_mask); break;
    case ROW_VIGNETTE:  wsprintfA(text, "%d", cfg.crt_vignette); break;
    case ROW_LINE_SIZE:
        if (cfg.crt_line_size < 2)
            lstrcpyA(text, "Auto");
        else
            wsprintfA(text, "%d px", cfg.crt_line_size);
        break;
    default:            text[0] = '\0';
    }
}

/* ---- drawing ------------------------------------------------------------- */

static void draw_text(HDC dc, int line, const char *text, UINT align, COLORREF color)
{
    RECT box;

    SetRect(&box, 16 * unit, (10 + 22 * line) * unit, menu_w - 16 * unit, (32 + 22 * line) * unit);
    SetTextColor(dc, color);
    DrawTextA(dc, text, -1, &box, align | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
}

static void draw_menu(HDC dc)
{
    HFONT font, old_font;
    HBRUSH brush;
    RECT box;
    char value[16];
    int row;

    SetRect(&box, 0, 0, menu_w, menu_h);
    brush = CreateSolidBrush(RGB(16, 20, 28));
    FillRect(dc, &box, brush);
    DeleteObject(brush);

    SetRect(&box, 8 * unit, (10 + 22 * (selected + 1)) * unit,
            menu_w - 8 * unit, (32 + 22 * (selected + 1)) * unit);
    brush = CreateSolidBrush(RGB(48, 80, 128));
    FillRect(dc, &box, brush);
    DeleteObject(brush);

    font = CreateFontA(-14 * unit, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, "Segoe UI");
    old_font = (HFONT)SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);

    draw_text(dc, 0, "CRT FILTER", DT_CENTER, RGB(255, 210, 90));
    for (row = 0; row < ROW_COUNT; row++) {
        row_value(row, value);
        draw_text(dc, row + 1, labels[row], DT_LEFT, RGB(235, 235, 235));
        draw_text(dc, row + 1, value, DT_RIGHT, RGB(235, 235, 235));
    }
    draw_text(dc, ROW_COUNT + 1, "Arrows: change    Enter: select    Esc: close",
              DT_CENTER, RGB(150, 160, 175));

    SelectObject(dc, old_font);
    DeleteObject(font);
}

static LRESULT CALLBACK menu_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    PAINTSTRUCT paint;

    if (message == WM_PAINT) {
        BeginPaint(window, &paint);
        draw_menu(paint.hdc);
        EndPaint(window, &paint);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

/* ---- opening, closing, changing ------------------------------------------ */

static void open_menu(void)
{
    /* like the filter window: mouse clicks pass through, never takes focus */
    menu = CreateWindowExA(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                           CLASS_NAME, NULL, WS_POPUP, menu_x, menu_y, menu_w, menu_h,
                           game_window, NULL, GetModuleHandleA(NULL), NULL);
    if (!menu) {
        log_line("warning: could not open the CRT menu, error %u", GetLastError());
        return;
    }
    SetLayeredWindowAttributes(menu, 0, 235, LWA_ALPHA);
    selected = ROW_FILTER;
    changed = 0;
    ShowWindow(menu, SW_SHOWNOACTIVATE);
    UpdateWindow(menu);
}

static void save_number(const char *key, int value)
{
    char text[16];

    wsprintfA(text, "%d", value);
    save_setting("CRT", key, text);
}

static void close_menu(void)
{
    DestroyWindow(menu);
    menu = NULL;
    if (!changed)
        return;
    save_number("Filter", cfg.crt);
    save_number("Scanlines", cfg.crt_scanlines);
    save_number("Mask", cfg.crt_mask);
    save_number("Vignette", cfg.crt_vignette);
    if (cfg.crt_line_size < 2)
        save_setting("CRT", "ScanlineSize", "auto");
    else
        save_number("ScanlineSize", cfg.crt_line_size);
}

static int step_percent(int value, int step)
{
    value += step;
    return value < 0 ? 0 : value > 100 ? 100 : value;
}

/* direction: -1 left, +1 right */
static void change_row(int direction)
{
    switch (selected) {
    case ROW_FILTER:    cfg.crt = !cfg.crt; break;
    case ROW_SCANLINES: cfg.crt_scanlines = step_percent(cfg.crt_scanlines, 5 * direction); break;
    case ROW_MASK:      cfg.crt_mask = step_percent(cfg.crt_mask, 2 * direction); break;
    case ROW_VIGNETTE:  cfg.crt_vignette = step_percent(cfg.crt_vignette, 5 * direction); break;
    case ROW_LINE_SIZE: /* Auto, 2, 3 ... MAX_LINE_SIZE */
        if (cfg.crt_line_size < 2)
            cfg.crt_line_size = direction > 0 ? 2 : 0;
        else
            cfg.crt_line_size += direction;
        if (cfg.crt_line_size > MAX_LINE_SIZE)
            cfg.crt_line_size = MAX_LINE_SIZE;
        if (cfg.crt_line_size < 2)
            cfg.crt_line_size = 0;
        break;
    default:
        return;
    }
    changed = 1;
    crt_apply();
}

static void reset_to_defaults(void)
{
    cfg.crt_scanlines = CRT_DEFAULT_SCANLINES;
    cfg.crt_mask = CRT_DEFAULT_MASK;
    cfg.crt_vignette = CRT_DEFAULT_VIGNETTE;
    cfg.crt_line_size = 0;
    changed = 1;
    crt_apply();
}

static void menu_key(WPARAM key)
{
    switch (key) {
    case VK_UP:     selected = (selected + ROW_COUNT - 1) % ROW_COUNT; break;
    case VK_DOWN:   selected = (selected + 1) % ROW_COUNT; break;
    case VK_LEFT:   change_row(-1); break;
    case VK_RIGHT:  change_row(1); break;
    case VK_RETURN:
        if (selected == ROW_FILTER)
            change_row(1);
        else if (selected == ROW_RESET)
            reset_to_defaults();
        break;
    case VK_ESCAPE:
        close_menu();
        return;
    }
    /* the filter window may have just appeared: keep the menu above it */
    SetWindowPos(menu, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    InvalidateRect(menu, NULL, FALSE);
    UpdateWindow(menu);
}

/* ---- keyboard ------------------------------------------------------------ */

static int is_menu_key(WPARAM key)
{
    return key == VK_UP || key == VK_DOWN || key == VK_LEFT || key == VK_RIGHT ||
           key == VK_RETURN || key == VK_ESCAPE;
}

/* returning 1 keeps the key from the game */
static LRESULT CALLBACK keyboard_hook(int code, WPARAM key, LPARAM info)
{
    int released = (info & 0x80000000) != 0;
    int alt = (info & 0x20000000) != 0;

    if (code != HC_ACTION || key > 255)
        return CallNextHookEx(NULL, code, key, info);

    if (released) {
        if (kept[key]) {
            kept[key] = 0;
            return 1;
        }
    } else if (key == VK_F11 && !alt && GetKeyState(VK_CONTROL) < 0) {
        if (!(info & 0x40000000)) { /* not auto-repeat */
            if (menu)
                close_menu();
            else
                open_menu();
        }
        kept[key] = 1;
        return 1;
    } else if (menu && is_menu_key(key)) {
        menu_key(key);
        kept[key] = 1;
        return 1;
    }
    return CallNextHookEx(NULL, code, key, info);
}

/* called once, on the thread that owns the game window */
void crt_menu_install(HWND game, int screen_width, int screen_height)
{
    WNDCLASSA window_class;

    game_window = game;
    unit = screen_height >= 2160 ? 3 : screen_height >= 1440 ? 2 : 1;
    menu_w = 320 * unit;
    menu_h = (20 + 22 * (ROW_COUNT + 2)) * unit;
    menu_x = (screen_width - menu_w) / 2;
    menu_y = (screen_height - menu_h) / 2;

    ZeroMemory(&window_class, sizeof window_class);
    window_class.lpfnWndProc = menu_proc;
    window_class.hInstance = GetModuleHandleA(NULL);
    window_class.lpszClassName = CLASS_NAME;
    RegisterClassA(&window_class);

    if (!SetWindowsHookExA(WH_KEYBOARD, keyboard_hook, NULL, GetCurrentThreadId()))
        log_line("warning: could not watch the keyboard, Ctrl+F11 will not work");
}
