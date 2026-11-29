/* DX - options in a file: DX.CFG, beside DX.EXE.
 *
 * DX keeps one option: the screen size chosen with View > Screen size.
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
    if (tk_ini_load(&ini, cfg) == 0) {
        v = tk_ini_get(&ini, "screen", "size");
        /* sscanf reads two numbers with an x between; it returns how many
         * it read, so 2 means the line was right. */
        if (v && sscanf(v, "%dx%d", &cols, &rows) == 2 && (cols != tk_cols || rows != tk_rows))
            tk_set_size(cols, rows);   /* a size the screen can't show is not set */
    }
    tk_ini_free(&ini);
}

void dx_options_save(void)
{
    TK_Ini ini = { 0 };
    char v[32];
    tk_ini_load(&ini, cfg);            /* none yet is no error: it starts empty */
    snprintf(v, sizeof v, "%dx%d", tk_cols, tk_rows);
    tk_ini_set(&ini, "screen", "size", v);
    tk_ini_save(&ini, cfg);            /* best effort: see the top of the file */
    tk_ini_free(&ini);
}
