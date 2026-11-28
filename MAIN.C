/* DX - the DOSDev file inspector: a TK program. This file holds what TK
 * asks of a program (tests/run.sh and TK's README say how): the menus,
 * the key row, draw, command and key, and main, which reads the command
 * line. The work is done in the other files: FILE.C reads the file,
 * HEXVIEW.C shows its bytes, GOTO.C reads what Go to was given. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"

/* The commands: what the menus' items do. Any numbers above 0. */
enum { CMD_OPEN = 1, CMD_EXIT, CMD_GOTO, CMD_ABOUT };

/* The menu bar, as data: each item's label (~ marks its letter), the key
 * shown at its right, that key, and its command. */
static const TK_Item file_menu[] = {
    { "~O~pen...", "F3", TK_F3, CMD_OPEN },
    TK_MENU_LINE,
    { "E~x~it", "Alt+X", TK_ALT | 'X', CMD_EXIT },
    TK_MENU_END
};
static const TK_Item search_menu[] = {
    { "~G~o to...", "F5", TK_F5, CMD_GOTO },
    TK_MENU_END
};
static const TK_Item help_menu[] = {
    { "~A~bout DX", "", 0, CMD_ABOUT },
    TK_MENU_END
};
static const TK_Menu menus[] = {
    { "~F~ile", file_menu }, { "~S~earch", search_menu }, { "~H~elp", help_menu }, { NULL }
};

/* The key row at the bottom: each key, and what it does. */
static const TK_KeyItem key_row[] = {
    { "F3 Open", TK_F3 }, { "F5 Go to", TK_F5 }, { "F10 Menu", TK_F10 }, { "Alt+X Exit", TK_ALT | 'X' }, { NULL }
};

static DX_Hex hex;                     /* the bytes view: its cursor, its top row */
static char goto_text[40];             /* what Go to was given last, offered again */

/* The window's title: the file's path and its size, or DX's name when
 * no file is open. */
static void title(char *out, size_t n)
{
    char size[32];
    if (!dx_is_open()) {
        snprintf(out, n, "DX");
        return;
    }
    tk_commas(dx_size(), size);
    snprintf(out, n, "%s, %s %s", dx_name(), size, dx_size() == 1 ? "byte" : "bytes");
}

/* The status row: the numbers at the cursor, or why there are none. */
static void status(void)
{
    char s[256];
    if (!dx_is_open())
        snprintf(s, sizeof s, "No file is open. F3 opens one.");
    else if (dx_size() == 0)
        snprintf(s, sizeof s, "The file is empty.");
    else
        dx_hex_status(hex.cursor, s, tk_cols - 2 < (int)sizeof s - 1 ? tk_cols - 2 : (int)sizeof s - 1);
    tk_status(s, "");
}

/* TK calls this whenever it draws: the window over the desktop, the
 * bytes inside it, and the status row. */
static void draw(void)
{
    char t[TK_PATH + 48];
    title(t, sizeof t);
    tk_window(TK_DESK_TOP, 0, TK_DESK_ROWS, tk_cols, t, 1);
    dx_hex_place(&hex, TK_DESK_TOP + 1, 1, TK_DESK_ROWS - 2, tk_cols - 2);
    dx_hex_draw(&hex, 1);
    status();
}

/* A new file: the cursor and the view go back to its start. */
static void new_file(void)
{
    memset(&hex, 0, sizeof hex);
    hex.per_row = 16;
}

/* File > Open: the file picker, in the open file's folder. A file that
 * can't be opened is said so, and the open one stays. */
static void open_file(void)
{
    char path[TK_PATH], dir[TK_PATH], text[TK_PATH + 64];
    dir[0] = 0;
    if (dx_is_open())
        tk_parent(dx_name(), dir);
    if (tk_pick_file("Open a file", dir, path, TK_DIR_HIDDEN) != 0)
        return;
    if (dx_open(path) != 0) {
        snprintf(text, sizeof text, "DX could not open %s.", path);
        tk_message("Open", text);
        return;
    }
    new_file();
}

/* Search > Go to: asks for an offset, and puts the cursor there, or says
 * what is wrong with what was typed. */
static void go_to(void)
{
    long off;
    const char *why;
    if (!dx_is_open()) {
        tk_message("Go to", "No file is open.");
        return;
    }
    if (tk_input("Go to", "Offset: hex (1A0), decimal (#416), or +N, -N from here", goto_text, sizeof goto_text))
        return;
    if (dx_goto_parse(goto_text, hex.cursor, dx_size(), &off, &why) == 0)
        dx_hex_go(&hex, off);
    else
        tk_message("Go to", why);
}

/* A command, from a menu or from its key. */
static void command(int cmd)
{
    switch (cmd) {
    case CMD_OPEN: open_file(); break;
    case CMD_EXIT: tk_quit(); break;
    case CMD_GOTO: go_to(); break;
    case CMD_ABOUT:
        tk_message("About DX", "DX " DX_VERSION ", the DOSDev file inspector. It shows the bytes of a file, "
                   "and never changes them. Free software: GPL version 2 or later.");
        break;
    }
}

/* Any other key: the bytes view's, when a file is open. */
static int key(int k)
{
    return dx_is_open() && dx_hex_key(&hex, k);
}

/* DX NAME opens NAME; DX alone asks for a file with the picker. A file
 * named on the command line that can't be opened ends DX before it takes
 * the screen, so the message stays readable at the DOS prompt. The file
 * is closed on the way out (and C's exit closes it on any other). */
int main(int argc, char **argv)
{
    static const TK_App app = { menus, key_row, draw, command, key };
    new_file();
    goto_text[0] = 0;
    if (argc > 2) {
        fputs("DX opens one file: DX NAME, or DX alone to pick one.\n", stderr);
        return 1;
    }
    if (argc == 2 && dx_open(argv[1]) != 0) {
        fprintf(stderr, "DX could not open %s.\n", argv[1]);
        return 1;
    }
    if (tk_init(&app)) {
        dx_close();
        fputs("DX needs a text screen of at least 80 columns and 25 rows.\n", stderr);
        return 1;
    }
    if (argc < 2)
        open_file();
    tk_run();
    tk_done();
    dx_close();
    return 0;
}
