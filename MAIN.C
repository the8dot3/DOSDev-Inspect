/* DX - the DOSDev file inspector: a TK program. This file holds what TK
 * asks of a program (TK's README says how): the menus, the key row, and
 * the functions draw, command and key; and main, which reads the command
 * line. The work is done in the other files: FILE.C reads the file,
 * HEXVIEW.C and TEXTVIEW.C show it, GOTO.C and FIND.C read what was typed
 * and act on it. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"

/* The commands: what the menus' items do. Any numbers above 0. */
enum { CMD_OPEN = 1, CMD_EXIT, CMD_VIEW, CMD_LINES, CMD_GOTO, CMD_FIND, CMD_AGAIN, CMD_ABOUT };

static int ticked(int cmd);

/* The menu bar, as data: each item's label (~ marks its letter), the key
 * shown at its right, that key, its command, and for View's items the
 * function that says whether to draw a tick before it. */
static const TK_Item file_menu[] = {
    { "~O~pen...", "F3", TK_F3, CMD_OPEN },
    TK_MENU_LINE,
    { "E~x~it", "Alt+X", TK_ALT | 'X', CMD_EXIT },
    TK_MENU_END
};
static const TK_Item view_menu[] = {
    { "~T~ext view", "F4", TK_F4, CMD_VIEW, ticked },
    { "~F~ifty lines", "", 0, CMD_LINES, ticked },
    TK_MENU_END
};
static const TK_Item search_menu[] = {
    { "~F~ind...", "F7", TK_F7, CMD_FIND },
    { "Find ~a~gain", "Shift+F7", TK_SHIFT | TK_F7, CMD_AGAIN },
    { "~G~o to...", "F5", TK_F5, CMD_GOTO },
    TK_MENU_END
};
static const TK_Item help_menu[] = {
    { "~A~bout DX", "", 0, CMD_ABOUT },
    TK_MENU_END
};
static const TK_Menu menus[] = {
    { "~F~ile", file_menu }, { "~V~iew", view_menu }, { "~S~earch", search_menu }, { "~H~elp", help_menu },
    { NULL }
};

static int text_mode;                  /* 1: the text view is shown, 0: the bytes view */
static int in_bytes(void) { return !text_mode; }
static int in_text(void) { return text_mode; }

/* The key row at the bottom: each key, and what it does. F4 says which
 * view it goes to: in_bytes and in_text choose which of its two is shown. */
static const TK_KeyItem key_row[] = {
    { "F3 Open", TK_F3 }, { "F4 Text", TK_F4, in_bytes }, { "F4 Bytes", TK_F4, in_text },
    { "F5 Go to", TK_F5 }, { "F7 Find", TK_F7 }, { "F10 Menu", TK_F10 }, { "Alt+X Exit", TK_ALT | 'X' },
    { NULL }
};

static DX_Hex hex;                     /* the bytes view: its cursor, its top row */
static DX_Text text;                   /* the text view: its top line */
static char goto_text[40];             /* what Go to was given last, offered again */
static char find_text[200];            /* what Find was given last */
static DX_Pattern pattern;             /* ...and what it means */
static int have_pattern;               /* 1 once Find has been given something it took */

/* View's ticks: Text view while it is shown, Fifty lines at 50 lines. */
static int ticked(int cmd)
{
    return cmd == CMD_VIEW ? text_mode : tk_rows == 50;
}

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

/* The status row: the numbers at the cursor (or the text view's place),
 * or why there are none. */
static void status(void)
{
    char s[256];
    int width = tk_cols - 2 < (int)sizeof s - 1 ? tk_cols - 2 : (int)sizeof s - 1;
    if (!dx_is_open())
        snprintf(s, sizeof s, "No file is open. F3 opens one.");
    else if (dx_size() == 0)
        snprintf(s, sizeof s, "The file is empty.");
    else if (text_mode)
        dx_text_status(&text, s, width);
    else
        dx_hex_status(hex.cursor, s, width);
    tk_status(s, "");
}

/* TK calls this whenever it draws: the window over the desktop, the
 * view inside it, and the status row. */
static void draw(void)
{
    char t[TK_PATH + 48];
    int r = TK_DESK_TOP + 1, h = TK_DESK_ROWS - 2, w = tk_cols - 2;
    title(t, sizeof t);
    tk_window(TK_DESK_TOP, 0, TK_DESK_ROWS, tk_cols, t, 1);
    if (text_mode) {
        dx_text_place(&text, r, 1, h, w);
        dx_text_draw(&text, hex.cursor);
    } else {
        dx_hex_place(&hex, r, 1, h, w);
        dx_hex_draw(&hex, 1);
    }
    status();
}

/* A new file: both views go back to its start. */
static void new_file(void)
{
    memset(&hex, 0, sizeof hex);
    hex.per_row = 16;
    memset(&text, 0, sizeof text);
}

/* In the text view, the cursor is the byte last found or gone to. When
 * it is not on a line in sight, the top line's start takes its place, so
 * Find and F4 start from what is on the screen. */
static void cursor_from_text(void)
{
    if (text_mode && !dx_text_shows(&text, hex.cursor))
        hex.cursor = text.top;
}

/* F4: from one view to the other, at the same place in the file. */
static void switch_view(void)
{
    cursor_from_text();
    if (text_mode) {
        hex.top = hex.cursor;          /* the cursor's row at the top (dx_hex_go makes it a row start) */
        dx_hex_go(&hex, hex.cursor);
    } else {
        text.left = 0;
        dx_text_go(&text, hex.cursor);
    }
    text_mode = !text_mode;
}

/* The cursor to off, in both views. */
static void go(long off)
{
    dx_hex_go(&hex, off);
    if (!dx_text_shows(&text, off))
        dx_text_go(&text, off);
}

/* File > Open: the file picker, in the open file's folder. A file that
 * can't be opened is said so, and the open one stays. */
static void open_file(void)
{
    char path[TK_PATH], dir[TK_PATH], msg[TK_PATH + 64];
    dir[0] = 0;
    if (dx_is_open())
        tk_parent(dx_name(), dir);
    if (tk_pick_file("Open a file", dir, path, TK_DIR_HIDDEN) != 0)
        return;
    if (dx_open(path) != 0) {
        snprintf(msg, sizeof msg, "DX could not open %s.", path);
        tk_message("Open", msg);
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
    cursor_from_text();
    if (tk_input("Go to", "Offset: hex (1A0), decimal (#416), or +N, -N from here", goto_text, sizeof goto_text))
        return;
    if (dx_goto_parse(goto_text, hex.cursor, dx_size(), &off, &why) == 0)
        go(off);
    else
        tk_message("Go to", why);
}

/* While a search runs: 1 if Esc was pressed. A key that is not Esc is
 * taken and dropped, as TK has no way to look at a key and leave it. */
static int esc_pressed(void)
{
    return tk_pending() && tk_key() == TK_ESC;
}

/* Says, over the screen, that a long search is running. */
static void searching(void)
{
    int w = 40, r = tk_rows / 2 - 2, c = (tk_cols - w) / 2;
    tk_paint();
    tk_frame(r, c, 5, w, "Find");
    tk_text(r + 2, c + 3, "Searching. Esc stops it.", tk_attr[TK_A_DIALOG], w - 6);
    tk_show(0, 0, 0);
}

/* Asks what to find. Returns 0 when pattern holds something to find. */
static int ask_pattern(void)
{
    const char *why;
    if (tk_input("Find", "Text (capitals ignored), or $ and bytes in hex ($4D 5A)", find_text, sizeof find_text))
        return -1;
    if (dx_find_parse(find_text, &pattern, &why)) {
        tk_message("Find", why);
        return -1;
    }
    have_pattern = 1;
    return 0;
}

/* F7 (again 0) asks, then finds from the cursor on. Shift+F7 (again 1)
 * finds the same again, from the byte after the cursor. */
static void find(int again)
{
    char msg[260];
    long at;
    if (!dx_is_open()) {
        tk_message("Find", "No file is open.");
        return;
    }
    if ((!again || !have_pattern) && ask_pattern())
        return;
    cursor_from_text();
    if (dx_size() > DX_FIND_STEP)
        searching();
    at = dx_find(&pattern, again ? hex.cursor + 1 : hex.cursor, esc_pressed);
    if (at >= 0) {
        go(at);
        return;
    }
    if (at == -1)
        snprintf(msg, sizeof msg, "\"%s\" is not in the file.", find_text);
    else
        snprintf(msg, sizeof msg, "The search was stopped. The cursor is where it was.");
    tk_message("Find", msg);
}

/* A command, from a menu or from its key. */
static void command(int cmd)
{
    switch (cmd) {
    case CMD_OPEN: open_file(); break;
    case CMD_EXIT: tk_quit(); break;
    case CMD_VIEW: switch_view(); break;
    case CMD_LINES: tk_lines(tk_rows == 50 ? 25 : 50); break;
    case CMD_GOTO: go_to(); break;
    case CMD_FIND: find(0); break;
    case CMD_AGAIN: find(1); break;
    case CMD_ABOUT:
        tk_message("About DX", "DX " DX_VERSION ", the DOSDev file inspector. It shows the bytes of a file, "
                   "and never changes them. Free software: GPL version 2 or later.");
        break;
    }
}

/* Any other key: the view's, when a file is open. */
static int key(int k)
{
    if (!dx_is_open())
        return 0;
    return text_mode ? dx_text_key(&text, k) : dx_hex_key(&hex, k);
}

/* DX NAME opens NAME; DX alone asks for a file with the picker. A file
 * named on the command line that can't be opened ends DX before it takes
 * the screen, so the message stays readable at the DOS prompt. The file
 * is closed on the way out (and C's exit closes it on any other). */
int main(int argc, char **argv)
{
    static const TK_App app = { menus, key_row, draw, command, key };
    new_file();
    text_mode = have_pattern = 0;
    goto_text[0] = find_text[0] = 0;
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
