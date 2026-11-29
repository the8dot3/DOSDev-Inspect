/* DX - options in a file: DX.CFG, beside DX.EXE.
 *
 * DX keeps one option: the screen size chosen with View > Screen size.
 * At the start, the size is chosen as every DOSDev program chooses it:
 * DX's own saved size, if the screen can show it; else DOSDev's default
 * (the DOS variable DOSDEV_SCREEN, which TK reads: tk_size_default);
 * else the size DOS had.
 * It is a settings file in the .ini form TK reads and writes (TKINI.C):
 *
 *   [screen]
 *   size = 132x43
 *
 * DX.CFG is found from argv[0], the path DOS gives a program to itself
 * ("C:\DOSDEV\BIN\DX.EXE"): the same folder, another name. Saving is best
 * effort. DX may be run from a place it can't write to (a CD, a folder
 * that is read-only); then the size is simply not kept, and DX says
 * nothing, as nothing has gone wrong with the file the user is looking
 * at. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"

static char cfg[TK_PATH];              /* DX.CFG's path */

/* cfg is argv0 up to its last \, / or :, then DX.CFG. With no folder in
 * argv0, it is DX.CFG in the current folder. */
static void find_cfg(const char *argv0)
{
    const char *base = tk_base_name(argv0);
    size_t dir = (size_t)(base - argv0);
    if (dir + 7 > sizeof cfg)
        dir = 0;                       /* a path too long to add to: the current folder */
    memcpy(cfg, argv0, dir);
    strcpy(cfg + dir, "DX.CFG");
}

void dx_options_load(const char *argv0)
{
    TK_Ini ini = { 0 };
    const char *v;
    int cols, rows;
    find_cfg(argv0 ? argv0 : "");
    int own = 0;
    if (tk_ini_load(&ini, cfg) == 0) {
        v = tk_ini_get(&ini, "screen", "size");
        /* sscanf reads two numbers with an x between; it returns how many
         * it read, so 2 means the line was right. */
        own = v && sscanf(v, "%dx%d", &cols, &rows) == 2;
    }
    tk_ini_free(&ini);
    /* tk_set_size answers 0 when the screen is that size now. */
    if ((!own || tk_set_size(cols, rows) != 0) && tk_size_default(&cols, &rows) == 0)
        tk_set_size(cols, rows);
}

void dx_options_save(int forget)
{
    TK_Ini ini = { 0 };
    char v[32] = "";                   /* forget: "size =" with nothing, which is no size */
    tk_ini_load(&ini, cfg);            /* none yet is no error: it starts empty */
    if (!forget)
        snprintf(v, sizeof v, "%dx%d", tk_cols, tk_rows);
    tk_ini_set(&ini, "screen", "size", v);
    tk_ini_save(&ini, cfg);            /* best effort: see the top of the file */
    tk_ini_free(&ini);
}
