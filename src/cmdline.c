/*
 * cmdline.c - pass the mod's display options to the game.
 *
 * SimCity 4 reads its options from the command line once, at startup:
 *   -w / -f                                   windowed / fullscreen
 *   -CustomResolution:enabled -r1920x1080x32  any resolution (the in-game list stops at 1600x1200)
 *
 * GetCommandLineA is hooked so the game gets a copy of its command line where
 * those options are replaced by the ones from sc4panorama.ini. Everything else (e.g. GOG's -CPUCount:1)
 * stays as it was. This is why no shortcut or launcher needs editing.
 */
#include "panorama.h"
#include <string.h>

static char *new_cmdline;

/* Options the mod sets itself, so any existing copy is dropped. */
static int is_display_option(const char *arg, int len)
{
    if (len == 2 && arg[0] == '-' && ((arg[1] | 32) == 'w' || (arg[1] | 32) == 'f'))
        return 1; /* -w, -f */
    if (len > 2 && arg[0] == '-' && (arg[1] | 32) == 'r' && arg[2] >= '0' && arg[2] <= '9')
        return 1; /* -r1920x1080x32 */
    return len >= 17 && !_strnicmp(arg, "-CustomResolution", 17);
}

static char *build_cmdline(const char *original)
{
    const char *p = original, *arg;
    char *result, *out;
    int len, quoted, first = 1;

    /* at most 47 characters are added ("-w -CustomResolution:enabled -r99999x99999x32") */
    result = out = HeapAlloc(GetProcessHeap(), 0, lstrlenA(original) + 64);
    if (!result)
        return (char *)original;

    while (*p) {
        /* one argument: up to the next space that isn't inside quotes */
        for (arg = p, quoted = 0; *p && (quoted || (*p != ' ' && *p != '\t')); p++)
            if (*p == '"')
                quoted = !quoted;

        if ((len = (int)(p - arg)) > 0) {
            /* the first argument is the program path, always kept */
            if (first || !is_display_option(arg, len)) {
                if (out > result)
                    *out++ = ' ';
                memcpy(out, arg, len);
                out += len;
            }
            first = 0;
        }
        while (*p == ' ' || *p == '\t')
            p++;
    }

    wsprintfA(out, " %s -CustomResolution:enabled -r%dx%dx32",
              cfg.borderless ? "-w" : "-f", cfg.width, cfg.height);
    return result;
}

static LPSTR WINAPI hook_GetCommandLineA(void)
{
    static int reads;

    if (reads++ == 0)
        log_line("game read the command line");
    return new_cmdline;
}

void cmdline_install(HMODULE game)
{
    const char *original = GetCommandLineA();

    new_cmdline = build_cmdline(original);
    log_line("command line before: %s", original);
    log_line("command line after:  %s", new_cmdline);

    if (!iat_hook(game, "kernel32.dll", "GetCommandLineA", (void *)hook_GetCommandLineA))
        log_line("warning: could not hook GetCommandLineA");
}
