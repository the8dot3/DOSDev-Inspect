/* DX - the DOSDev file inspector: a TK program. This file holds what TK
 * asks of a program (TK's README says how): the menus, the key row, and
 * the functions draw, command and key; and main, which reads the command
 * line. The work is done in the other files: FILE.C reads the file,
 * HEXVIEW.C and TEXTVIEW.C show it, GOTO.C and FIND.C read what was typed
 * and act on it, FORMAT.C finds the file's kind and PANEL.C shows its
 * fields. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"
#include "FORMAT.H"
#include "PICTURE.H"
#include "DLTK.H"
#include "MANUAL.H"                  /* DX.TXT as C strings: MANUAL */

/* The commands: what the menus' items do. Any numbers above 0. */
enum { CMD_OPEN = 1, CMD_ABOUT_FILE, CMD_EXIT, CMD_FIELDS, CMD_VIEW, CMD_PICTURE, CMD_SIZE, CMD_GOTO, CMD_FIND, CMD_AGAIN,
       CMD_MANUAL, CMD_LEARNER, CMD_ABOUT };

static int ticked(int cmd);

/* The menu bar, as data: each item's label (~ marks its letter), the key
 * shown at its right, that key, its command, and for View's items the
 * function that says whether to draw a tick before it. */
static const TK_Item file_menu[] = {
    { "~O~pen...", "F3", TK_F3, CMD_OPEN },
    { "~A~bout the file", "", 0, CMD_ABOUT_FILE },
    TK_MENU_LINE,
    TK_EXIT_ITEMS(CMD_EXIT),           /* Exit; or, from DOSDev's menu, to DOSDev and to DOS */
    TK_MENU_END
};
static const TK_Item view_menu[] = {
    { "~F~ields", "F2", TK_F2, CMD_FIELDS, ticked },
    { "~T~ext view", "F4", TK_F4, CMD_VIEW, ticked },
    { "~P~icture", "F9", TK_F9, CMD_PICTURE },
    { "Screen ~s~ize...", "", 0, CMD_SIZE },
    TK_MENU_END
};
static const TK_Item search_menu[] = {
    { "~F~ind...", "F7", TK_F7, CMD_FIND },
    { "Find ~a~gain", "Shift+F7", TK_SHIFT | TK_F7, CMD_AGAIN },
    { "~G~o to...", "F5", TK_F5, CMD_GOTO },
    TK_MENU_END
};
static const TK_Item help_menu[] = {
    { "~M~anual", "F1", TK_F1, CMD_MANUAL },
    { "The ~L~earner", "Alt+L", TK_ALT | 'L', CMD_LEARNER },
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
static int no_picture(void) { return !dx_panel_picture(); }

/* The key row at the bottom: each key, and what it does. F4 says which
 * view it goes to: in_bytes and in_text choose which of its two is shown.
 * F9 Show is there only for a picture DX can show, and takes F10 Menu's
 * place, as the row has room for 80 columns of keys. */
static const TK_KeyItem key_row[] = {
    { "F1 Help", TK_F1 }, { "F2 Fields", TK_F2 }, { "F3 Open", TK_F3 },
    { "F4 Text", TK_F4, in_bytes }, { "F4 Bytes", TK_F4, in_text },
    { "F5 Go to", TK_F5 }, { "F7 Find", TK_F7 }, { "F9 Show", TK_F9, dx_panel_picture },
    { "F10 Menu", TK_F10, no_picture }, { "Alt+X Exit", TK_ALT | 'X' },
    { NULL }
};

static DX_Hex hex;                     /* the bytes view: its cursor, its top row */
static DX_Text text;                   /* the text view: its top line */
static int fields_shown;               /* 1: the fields panel is shown */
static int in_panel;                   /* 1: the keys go to the panel (Tab) */

/* View's ticks: each item while what it shows is shown. */
static int ticked(int cmd)
{
    return cmd == CMD_FIELDS ? fields_shown : text_mode;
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

/* The status row in the bytes view: HEXVIEW.C's parts, through TK, which
 * leaves out the last ones when the row is too narrow. */
static void status_parts(void)
{
    char parts[DX_STATUS_PARTS][64];
    const char *p[DX_STATUS_PARTS];
    int n = dx_hex_status(hex.cursor, parts), i;
    for (i = 0; i < n; i++)
        p[i] = parts[i];
    tk_status_parts(p, n, "");
}

/* The status row: the numbers at the cursor (or the text view's place,
 * or, while the panel has the keys, the field lit in it), or why there
 * are none. */
static void status(void)
{
    char s[256];
    int width = tk_cols - 2 < (int)sizeof s - 1 ? tk_cols - 2 : (int)sizeof s - 1;
    if (!dx_is_open())
        snprintf(s, sizeof s, "No file is open. F3 opens one.");
    else if (dx_size() == 0)
        snprintf(s, sizeof s, "The file is empty.");
    else if (in_panel)
        dx_panel_status(s, width + 1);   /* the field lit, with its whole value */
    else if (text_mode)
        dx_text_status(&text, s, width);
    else {
        status_parts();
        return;
    }
    tk_status(s, "");
}

/* The field under the cursor, named in the bottom edge of the bytes
 * window (w columns wide), as its title is in the top edge. */
static void field_foot(int w)
{
    char s[96];
    dx_field_line(hex.cursor, s, (int)sizeof s);
    tk_window_foot(TK_DESK_TOP, 0, TK_DESK_ROWS, w, s);
}

/* TK calls this whenever it draws: the window over the desktop, the
 * view inside it, the fields panel at its right when it is shown, and
 * the status row. */
static void draw(void)
{
    char t[TK_PATH + 48];
    int w = fields_shown ? tk_cols - DX_PANEL_W : tk_cols;
    int r = TK_DESK_TOP + 1, h = TK_DESK_ROWS - 2;
    title(t, sizeof t);
    tk_window(TK_DESK_TOP, 0, TK_DESK_ROWS, w, t, !in_panel);
    if (text_mode) {
        dx_text_place(&text, r, 1, h, w - 2);
        dx_text_draw(&text, hex.cursor);
    } else {
        dx_hex_place(&hex, r, 1, h, w - 2);
        dx_hex_draw(&hex, !in_panel, fields_shown ? dx_panel_colour : NULL);
    }
    if (fields_shown) {
        dx_panel_draw(TK_DESK_TOP, w, TK_DESK_ROWS, DX_PANEL_W, in_panel, hex.cursor);
        if (!text_mode)
            field_foot(w);
    }
    status();
}

/* A new file: both views go back to its start, and its kind and fields
 * are found. */
static void new_file(void)
{
    memset(&hex, 0, sizeof hex);
    hex.per_row = 16;
    memset(&text, 0, sizeof text);
    dx_format_load();
    dx_panel_reset();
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

/* File > Open: the file picker, in the open file's folder (dx_name is
 * a whole path), else in the folder of the file picked last in this run,
 * else in the folder DOS is in. A file that can't be opened is said so,
 * and the open one stays. */
static char last_dir[TK_PATH];         /* the folder of the file picked last */

static void open_file(void)
{
    char path[TK_PATH], dir[TK_PATH], msg[TK_PATH + 64];
    if (dx_is_open())
        tk_parent(dx_name(), dir);
    else if (last_dir[0])
        snprintf(dir, sizeof dir, "%s", last_dir);
    else
        tk_cwd(dir);
    if (tk_pick_file("Open a file", dir, path, TK_DIR_HIDDEN) != 0)
        return;
    tk_parent(path, last_dir);
    if (dx_open(path) != 0) {
        snprintf(msg, sizeof msg, "DX could not open %s.", path);
        tk_message("Open", msg);
        return;
    }
    new_file();
}

/* Search > Go to: GOTO.C asks; the cursor goes there. */
static void go_to(void)
{
    long off;
    cursor_from_text();
    if (dx_goto_ask(hex.cursor, &off) == 0)
        go(off);
}

/* Search > Find (again 0) and Find again (again 1): FIND.C asks and
 * looks; the cursor goes to what it found. */
static void find(int again)
{
    long at;
    cursor_from_text();
    at = dx_find_ask(again, hex.cursor);
    if (at >= 0)
        go(at);
}

/* F2 shows and hides the panel; the keys go back to the view. */
static void toggle_fields(void)
{
    fields_shown = !fields_shown;
    in_panel = 0;
}

/* View > Screen size: TK's list. A size chosen is kept as DX's own; the
 * list's first entry (DOSDev's setting) forgets DX's own. */
static void size_chosen(int r)
{
    if (r == 0)
        dx_options_save(0);
    else if (r == TK_SIZE_DEFAULT)
        dx_options_save(1);
}

/* A command, from a menu or from its key. */
static void command(int cmd)
{
    switch (cmd) {
    case CMD_OPEN: open_file(); break;
    case CMD_ABOUT_FILE: dx_about_file(); break;
    case CMD_EXIT: tk_quit(); break;
    case CMD_FIELDS: toggle_fields(); break;
    case CMD_VIEW: switch_view(); break;
    case CMD_PICTURE: dx_picture(0); break;
    case CMD_SIZE:
        size_chosen(tk_pick_size());
        break;
    case CMD_GOTO: go_to(); break;
    case CMD_FIND: find(0); break;
    case CMD_AGAIN: find(1); break;
    case CMD_MANUAL: tk_manual(MANUAL, NULL); break;
    /* The Learner (DL): the lesson of the project DX was started in,
     * its README and notes, and DOSDev's shelf. */
    case CMD_LEARNER: dl_tk_learner("."); break;
    case CMD_ABOUT:
        tk_message("About DX", "DX " DX_VERSION ", the DOSDev file inspector. It shows the bytes of a file, "
                   "and never changes them. Free software: GPL version 2 or later.");
        break;
    }
}

/* 1 if the mouse event is over the panel. */
static int on_panel(void)
{
    return fields_shown && tk_mouse.row >= TK_DESK_TOP && tk_mouse.row < TK_DESK_TOP + TK_DESK_ROWS
           && tk_mouse.col >= tk_cols - DX_PANEL_W;
}

/* A key for the panel: its list's keys, Enter to go to the field lit,
 * Esc (or Tab) to give the keys back to the view. Returns 0 for any
 * other key, so the menus' keys (F2, Alt+X ...) still work. */
static int panel_key(int k)
{
    long off;
    int used;
    if (k == TK_ESC || k == TK_TAB) {
        in_panel = 0;
        return 1;
    }
    used = dx_panel_key(k, &off);
    if (used == TK_CHOSEN)
        go(off);
    return used != 0;
}

/* Any other key: Tab between the view and the panel; a press of the
 * mouse gives the keys to the part it is on; the rest go to the part
 * that has the keys. */
static int key(int k)
{
    if (!dx_is_open())
        return 0;
    if (k == TK_MOUSE && tk_mouse.event == TK_PRESS)
        in_panel = on_panel();
    if (k == TK_MOUSE && tk_mouse.event == TK_WHEEL && on_panel())
        return panel_key(k);
    if (in_panel)
        return panel_key(k);
    if (k == TK_TAB && fields_shown) {
        in_panel = 1;
        return 1;
    }
    return text_mode ? dx_text_key(&text, k) : dx_hex_key(&hex, k);
}

/* DX /CHECK FILE starts and stops, and writes "DX 0.3.1 ok" in FILE: a
 * build's check that the program runs (TK's tk_check). Else:
 * DX NAME opens NAME; DX /SHOW NAME also shows it as a picture first, if
 * it is one DX can show (DS starts DX so on a picture: Esc or Enter there
 * end DX, back to DS; Tab goes on to the bytes); DX /TEXT NAME opens it in
 * the text view (DS's F3 on a text file); DX alone asks for a file with
 * the picker. A file
 * named on the command line that can't be opened ends DX before it takes
 * the screen, so the message stays readable at the DOS prompt. The file
 * is closed on the way out (and C's exit closes it on any other). */
int main(int argc, char **argv)
{
    static const TK_App app = { menus, key_row, draw, command, key };
    int st = tk_check(argc, argv, "DX " DX_VERSION), show = 0, text_view = 0;
    const char *self = argv[0];        /* DX's own path, for DX.CFG beside it (kept: /SHOW shifts argv) */
    DX_PicInfo pi;
    if (st >= 0)                       /* DX /CHECK FILE: started, stopped, said so in FILE */
        return st;
    text_mode = fields_shown = in_panel = 0;
    dx_find_forget();
    if (argc == 3 && (argv[1][0] == '/' || argv[1][0] == '-')
        && (tk_eq_nocase(argv[1] + 1, "SHOW") || tk_eq_nocase(argv[1] + 1, "TEXT"))) {
        show = tk_eq_nocase(argv[1] + 1, "SHOW");   /* DX /SHOW NAME: a picture shown first (DS does this) */
        text_view = !show;                          /* DX /TEXT NAME: the text view first */
        argv++;
        argc--;
    }
    if (argc > 2) {
        fputs("DX opens one file: DX NAME, DX /SHOW NAME (a picture first), DX /TEXT NAME (its text), or DX alone to pick one.\n", stderr);
        return 1;
    }
    if (argc == 2 && dx_open(argv[1]) != 0) {
        fprintf(stderr, "DX could not open %s.\n", argv[1]);
        return 1;
    }
    new_file();
    if (tk_init(&app)) {
        dx_close();
        fputs("DX needs a text screen of at least 80 columns and 25 rows.\n", stderr);
        return 1;
    }
    dx_options_load(self);
    if (argc < 2)
        open_file();
    if (text_view && dx_is_open())
        switch_view();                 /* DX /TEXT NAME: the text view (DS's F3 on a text file) */
    if (!(show && dx_pic_info(&pi) == 0 && dx_picture(1)))
        tk_run();                      /* (Esc or Enter on the picture: back to DS at once; Tab: the bytes) */
    tk_done();
    dx_close();
    return tk_exit_code();             /* 100: back to DOSDev's menu (it started DX); 0: DOS */
}
