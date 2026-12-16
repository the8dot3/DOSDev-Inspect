/* Tests of DX as a whole: MAIN.C run on scripted keys and mouse, with
 * the screen read back from TK's stand-in, at 80 x 25 and 80 x 50. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "TESTS.H"
#include "DLTK.H"

/* DX started as "DX path" (or "DX" alone when path is NULL), on the
 * script given, then Alt+X to leave. Returns its exit status. */
static int run(const char *path, const char *script)
{
    char *argv[3];
    argv[0] = "DX";
    argv[1] = (char *)path;
    argv[2] = NULL;
    t_keys(script);
    t_keys("<Alt-X>");
    return dx_main(path ? 2 : 1, argv);
}

/* DX started on a file it can't open: it says so on stderr, which is
 * kept out of the tests' output. Returns its exit status. */
static int quietly(const char *path)
{
    int st, err;
    fflush(stderr);
    err = dup(2);
    if (!freopen("/dev/null", "w", stderr))
        return -2;
    st = run(path, "");
    fflush(stderr);
    dup2(err, 2);
    close(err);
    return st;
}

static int counting(long i) { return (int)(i & 0xFF); }

/* 1 if rows from to to of column col all hold ch: a frame nothing has
 * drawn over. */
static int column_is(int from, int to, int col, int ch)
{
    int r;
    for (r = from; r <= to; r++)
        if (t_char(r, col) != ch)
            return 0;
    return 1;
}

static void starting(void)
{
    static const unsigned char mz[] = { 'M', 'Z', 0x90, 0x00, 0x03, 0x00, 0x00, 0x00, 'H', 'i', '!', 0x7F, 0x0A, 0xFF };
    const char *p = t_make("PROG.EXE", mz, sizeof mz);
    int st, fds = t_open_files();

    t_reset();
    st = run(p, "");
    CHECK(st == 0 && t_inits == 1 && t_dones == 1, "DX NAME: Alt+X leaves, status 0, the screen given back");
    CHECK(!dx_is_open() && t_open_files() == fds, "...and the file is closed");
    CHECK(t_has(0, " File ") && t_has(0, " View ") && t_has(0, " Search ") && t_has(0, " Help "),
          "the menu bar: File, View, Search, Help");
    CHECK(t_has(1, " D:\\PROG.EXE, 14 bytes "), "the window's title: the file and its size");
    CHECK(t_has(2, " 00000000  4D 5A 90 00 03 00 00 00  48 69 21 7F 0A FF        MZ......Hi!...  "),
          "the first row: offset, 16 bytes in two groups of 8, the characters (dots for others)");
    CHECK(t_attr(2, 12) == tk_attr[TK_A_LISTSEL] && t_attr(2, 62) == tk_attr[TK_A_LISTSEL]
          && t_attr(2, 15) == tk_attr[TK_A_TEXT], "the cursor on byte 0, lit in both halves");
    CHECK(t_has(TK_ROW_STATUS, "Offset 0 (0)  Byte 4D (77) 'M'  16-bit 23117  32-bit 9460301"),
          "the status row: offset, byte, the numbers that start there");
    CHECK(t_has(24, "F1 Help") && t_has(24, "F2 Fields") && t_has(24, "F10 Menu") && t_has(24, "F3 Open") && t_has(24, "F4 Text") && t_has(24, "F5 Go to") && t_has(24, "F7 Find")
          && t_has(24, "Alt+X Exit"), "the key row");

    t_reset();
    run(p, "<Right><Right><Right><Down>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 3 (3)  Byte 00 (0)  16-bit 768"), "Right three times; Down: there is no row below");
    t_reset();
    run(p, "<Esc><Right>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 1 (1)"), "Esc does not leave DX");
    t_reset();
    run(p, "<End>");
    CHECK(t_has(TK_ROW_STATUS, "Offset D (13)  Byte FF (255)"), "End: the last byte of a short row");

    t_reset();
    st = quietly("D:\\NOTHERE.BIN");
    CHECK(st == 1 && t_inits == 0 && t_shows == 0, "DX with a file that can't be opened: status 1, no screen");
}

static void moving_and_going(void)
{
    const char *p = t_make_fn("BIG.BIN", 70000, counting);

    t_reset();
    run(p, "<F5>1A0\n");
    CHECK(t_has(TK_ROW_STATUS, "Offset 1A0 (416)  Byte A0 (160)"), "F5, 1A0: the cursor goes to 1A0");
    t_reset();
    run(p, "<F5>#416\n<F5>+10\n");
    CHECK(t_has(TK_ROW_STATUS, "Offset 1B0 (432)"), "F5 #416, then F5 +10: decimal, then 16 on");
    t_reset();
    run(p, "<F5>zz\n<Snap>\n");
    CHECK(t_snap_has(" Go to ") && t_snap_has("'z'") && t_has(TK_ROW_STATUS, "Offset 0 (0)"),
          "F5 zz: a message says what is wrong, and the cursor stays");
    t_reset();
    run(p, "<Alt-S><Snap>g<Esc>");
    CHECK(t_snap_has("Go to...") && t_snap_has("F5") && t_has(TK_ROW_STATUS, "Offset 0 (0)"),
          "Search > Go to is F5; Esc leaves the cursor where it was");

    t_reset();
    run(p, "<Ctrl-End>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 1116F (69999)") && t_has(21, " 00011160  60 61 "),
          "Ctrl+End: the last byte, its row the last row of the window");
    t_reset();
    run(p, "<Ctrl-End><Ctrl-Home>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 0 (0)") && t_has(2, " 00000000  00 01 "), "Ctrl+Home: back to byte 0");
    t_reset();
    run(p, "<PgDn><PgDn>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 280 (640)") && t_has(2, " 00000280 "), "PgDn twice: 20 rows each");

    t_reset();
    t_mouse(TK_PRESS, 5, 62 + 4);
    run(p, "");
    CHECK(t_has(TK_ROW_STATUS, "Offset 34 (52)"), "a press on a character: the cursor on its byte");
    t_reset();
    t_wheel(10, 20, 1);
    run(p, "");
    CHECK(t_has(2, " 00000030 ") && t_has(TK_ROW_STATUS, "Offset 30 (48)"), "the wheel scrolls 3 rows");

    t_reset();
    run(p, "<Ctrl-End>");
    CHECK(column_is(2, 21, 0, TK_CH_VV) && column_is(2, 21, 79, TK_CH_VV), "at 80 x 25, every row inside the frame");
}

static void fifty_lines(void)
{
    const char *p = t_make_fn("BIG.BIN", 70000, counting);
    t_reset();
    t_rows = 50;
    run(p, "<PgDn>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 2D0 (720)") && t_has(2, " 000002D0 "), "at 50 lines: PgDn is 45 rows");
    CHECK(t_has(46, " 00000590 ") && column_is(2, 46, 79, TK_CH_VV) && t_char(47, 79) == TK_CH_BRR,
          "...the 45th row is the last inside the window, and the frame is whole");
    CHECK(t_has(48, "Offset 2D0") && t_has(49, "F1 Help"), "...the status row and key row at the bottom");
    t_rows = 25;
}

static void no_file(void)
{
    const char *p = t_make("EMPTY.BIN", "", 0);
    t_reset();
    run(p, "<Right><Ctrl-End>");
    CHECK(t_has(TK_ROW_STATUS, "The file is empty.") && t_has(1, "EMPTY.BIN, 0 bytes"), "an empty file: the status row says so");

    t_reset();
    run(NULL, "<Snap><Esc>");
    CHECK(t_snap_has("Open a file") && t_has(TK_ROW_STATUS, "No file is open. F3 opens one."),
          "DX alone: the file picker; Esc in it, and no file is open");
    t_reset();
    run(NULL, "<Esc><F3><Snap><Esc><Right><F5>10\n");
    CHECK(t_snap_has("Open a file") && t_extra == 0 && t_has(TK_ROW_STATUS, "No file is open."), "...F3 shows it again; keys do nothing");

    mkdir(t_host_path("D:\\PICK"), 0755);
    t_make("PICK/PICKME.BIN", "pick", 4);
    CHECK(chdir(t_host_path("D:\\PICK")) == 0, "(DX starts in D:\\PICK)");
    t_reset();
    run(NULL, "<End>\n");
    CHECK(t_has(1, "D:\\PICK\\PICKME.BIN, 4 bytes") && t_has(2, "70 69 63 6B"), "...a file chosen in the picker is opened");
    CHECK(chdir(t_host_path("D:\\")) == 0, "(back to D:\\)");
}

static void text_and_find(void)
{
    static const char txt[] = "first line\r\nsecond line\r\nthird line, the end\r\n";
    static unsigned char big[3 * DX_FIND_STEP];
    const char *p = t_make("NOTES.TXT", txt, (long)strlen(txt));

    t_reset();
    run(p, "<F4>");
    CHECK(t_has(2, " first line ") && t_has(3, " second line ") && t_has(4, " third line, the end "),
          "F4: the text view, a line on each row");
    CHECK(t_has(24, "F4 Bytes") && !t_has(24, "F4 Text"), "...the key row says F4 goes back to the bytes");
    CHECK(t_has(TK_ROW_STATUS, "Top line at offset 0 (0)"), "...the status row: where the top line starts");
    {
        static char many[400];
        int i;
        const char *q;
        many[0] = 0;
        for (i = 0; i < 40; i++)       /* "line 00\r\n" ... "line 39\r\n", 9 bytes each */
            snprintf(many + strlen(many), sizeof many - strlen(many), "line %02d\r\n", i);
        q = t_make("LONG.TXT", many, (long)strlen(many));
        t_reset();
        run(q, "<Down><Right><F4>");
        CHECK(t_has(2, " line 01 ") && t_has(TK_ROW_STATUS, "Top line at offset 9 (9)"),
              "from byte 17 of the bytes view, F4: its line at the top");
        t_reset();
        run(q, "<F4><Down><Down><F4>");
        CHECK(t_has(TK_ROW_STATUS, "Offset 12 (18)") && t_has(2, " 00000010 "),
              "and back: the cursor at the top line's start");
        t_reset();
        run(q, "<F4><Ctrl-End>");
        CHECK(t_has(21, " line 39 ") && t_has(2, " line 20 "), "Ctrl+End in the text view: the last line at the bottom");
    }
    t_reset();
    run(p, "<Alt-V><Snap><Esc>");
    CHECK(t_snap_has("Text view") && t_snap_has("F4") && t_snap_has("Screen size") && t_snap_has("Fields"), "the View menu");

    t_reset();
    run(p, "<F7>LINE\n");
    CHECK(t_has(TK_ROW_STATUS, "Offset 6 (6)"), "F7 LINE: found, capitals ignored, the cursor on it");
    t_reset();
    run(p, "<F7>line\n<Shift-F7><Shift-F7>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 1F (31)"), "Shift+F7 twice: the second and third");
    t_reset();
    run(p, "<F7>line\n<Shift-F7><Shift-F7><Shift-F7>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 6 (6)"), "...and again: round to the first");
    t_reset();
    run(p, "<F7>$0D 0A 74\n");
    CHECK(t_has(TK_ROW_STATUS, "Offset 17 (23)"), "F7 $0D 0A 74: bytes in hex");
    t_reset();
    run(p, "<F7>nowhere\n<Snap>\n");
    CHECK(t_snap_has(" Find ") && t_snap_has("not in the file") && t_has(TK_ROW_STATUS, "Offset 0 (0)"),
          "text that is not there: a message, and the cursor stays");
    t_reset();
    run(p, "<F7>$4\n<Snap>\n");
    CHECK(t_snap_has("two hex digits"), "a half byte: a message says what is wrong");
    t_reset();
    run(p, "<F4><F7>third\n");
    CHECK(t_has(4, " third line") && t_attr(4, 2) == tk_attr[TK_A_LISTSEL] && t_attr(4, 3) == tk_attr[TK_A_TEXT],
          "in the text view, the line found is in sight, its first byte lit");
    {
        const char *q = t_make("ABC.TXT", "Mxxabcxxabc", 11);
        t_reset();
        run(q, "<F7>abc\n<F7>$4D 5\n\n<Shift-F7>");
        CHECK(t_has(TK_ROW_STATUS, "Offset 8 (8)"), "F7 abc, then F7 with a wrong entry: Shift+F7 still finds abc");
        t_reset();
        run(q, "<F7>abc\n<F7><Bksp>\n\n<Shift-F7>");
        CHECK(t_has(TK_ROW_STATUS, "Offset 8 (8)"), "...and after an empty entry");
        t_reset();
        run(q, "<F7>abc\n<F7>zzz<Esc><Shift-F7>");
        CHECK(t_has(TK_ROW_STATUS, "Offset 8 (8)"), "...and after Esc");
        t_reset();
        run(q, "<F7>qq\n\n<F7>$4\n\n<Shift-F7><Snap>\n");
        CHECK(t_snap_has("\"qq\" is not in the file"), "...not found again: the message names what is looked for");
    }
    t_reset();
    run(p, "<Shift-F7><Snap><Esc>");
    CHECK(t_snap_has(" Find "), "Shift+F7 before any Find: it asks, as F7 does");

    memset(big, 'x', sizeof big);
    p = t_make("BIG.BIN", big, sizeof big);
    t_reset();
    t_batch = 1;
    run(p, "<F7>nowhere\n<Esc><Snap>\n");
    CHECK(t_snap_has("stopped"), "Esc stops a long search, and a message says so");
    big[sizeof big - 2] = 'Q';
    p = t_make("BIGQ.BIN", big, sizeof big);
    t_reset();
    t_batch = 1;
    run(p, "<F7>q\n<Right><Right><F5><Snap><Esc>");
    CHECK(t_snap_has("Offset 2FFFF (196607)"),
          "keys typed during a long search wait for it: Right, Right after finding Q at 2FFFE");
    t_batch = 0;
}

/* A BMP of 58 bytes: 1 x 1, 24 bits. */
static const char *small_bmp(void)
{
    static unsigned char b[58] = { 'B', 'M', 58, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0, 40, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0,
                                   1, 0, 24, 0 };
    return t_make("DOT.BMP", b, sizeof b);
}

static void fields_panel(int rows)
{
    const char *p = small_bmp();
    int bottom = rows - 3;             /* the window's last row */
    t_reset();
    t_rows = rows;
    run(p, "<F2>");
    CHECK(t_has(1, " Fields ") && t_col(1, " Fields ") > 80 - DX_PANEL_W && t_char(1, 80 - DX_PANEL_W) == TK_CH_TL,
          "F2: the fields panel at the right, 34 columns wide");
    CHECK(t_has(2, "Signature    BM") && t_has(3, "File size    58") && t_has(7, "Width        1"),
          "...a row for each field: its name, then its value");
    CHECK(t_has(2, " 00000000  42 4D 3A 00 00 00 00 00  BM:.....") && t_has(3, " 00000008  00 00 36 00 "),
          "...the bytes in rows of 8 beside it");
    CHECK(column_is(2, bottom - 1, 80 - DX_PANEL_W - 1, TK_CH_VV) && column_is(2, bottom - 1, 79, TK_CH_V)
          && t_char(bottom, 79) == TK_CH_BR && t_char(bottom, 80 - DX_PANEL_W - 1) == TK_CH_BRR,
          "...every row of both inside its frame");
    CHECK(t_attr(2, 15) == tk_attr[TK_A_MARK1] && t_attr(2, 18) == tk_attr[TK_A_MARK2] && t_attr(2, 27) == tk_attr[TK_A_MARK2]
          && t_attr(2, 30) == tk_attr[TK_A_MARK1], "...the fields' bytes in two colours by turns, TK's colours for marking data");
    CHECK(t_has(bottom, " Signature: BM ") && t_attr(2, 80 - DX_PANEL_W + 1) == tk_attr[TK_A_SELECT],
          "...the field under the cursor named at the window's foot, and lit in the panel");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Right><Right><Right>");
    CHECK(t_has(bottom, " File size: 58 ") && t_attr(3, 80 - DX_PANEL_W + 1) == tk_attr[TK_A_SELECT],
          "...moving the cursor into the next field: it is named, and lit");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><Down><Down><Down>\n");
    CHECK(t_has(TK_ROW_STATUS, "Pixels at: 54") && t_char(1, 80 - DX_PANEL_W) == TK_CH_TLL
          && t_has(bottom, " Pixels at: 54 "), "Tab, Down three times, Enter: the panel keeps the keys; the cursor is on that field");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><Down><Down><Down>\n<Esc>");
    CHECK(t_has(TK_ROW_STATUS, "Offset A (10)"), "...Esc: the status row shows the cursor there, the fourth field's first byte");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><Down><Down><Down><Down>");
    CHECK(t_has(TK_ROW_STATUS, "Header size: 40 bytes  (at E, 4 bytes)"),
          "while the panel has the keys, the status row names the field lit, with its whole value");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><Down><Esc><Right>");
    CHECK(t_has(TK_ROW_STATUS, "Offset 1 (1)"), "Esc in the panel gives the keys back to the bytes");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><F4>");
    CHECK(t_has(TK_ROW_KEYS, "F4 Bytes"), "the panel has the keys: F4 still changes the view");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><F5><Snap><Esc>");
    CHECK(t_snap_has(" Go to "), "...F5 opens Go to");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><F7><Snap><Esc>");
    CHECK(t_snap_has(" Find "), "...F7 opens Find");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><F1><Snap><Esc>");
    CHECK(t_snap_has("Starting DX"), "...F1 opens the manual");
    t_reset();
    t_rows = rows;
    run(p, "<F2><Tab><F2>");
    CHECK(!t_has(1, " Fields "), "...and F2 hides the panel");
    t_reset();
    t_rows = rows;
    run(p, "<F2><F2>");
    CHECK(!t_has(1, " Fields ") && t_has(2, " 00000000  42 4D 3A 00 00 00 00 00  00 00 36 00 "), "F2 again hides it: 16 a row");
    t_rows = 25;
}

static void about_file(void)
{
    static const char txt[] = "one\r\ntwo\r\n";
    t_reset();
    run(small_bmp(), "<Alt-F>a<Snap>\n");
    CHECK(t_snap_has(" About the file ") && t_snap_has("Kind: BMP picture.") && t_snap_has("58 bytes")
          && t_snap_has("Fields: 15."), "File > About the file: its kind, why, its size and fields");
    t_reset();
    run(t_make("TWO.TXT", txt, (long)strlen(txt)), "<Alt-F>a<Snap>\n");
    CHECK(t_snap_has("Kind: Text.") && t_snap_has("Lines: 2. Longest: 3 bytes.") && t_snap_has("Line ends: CR LF."),
          "...for text: its lines, the longest, and its line ends");
    t_reset();
    run(t_make("ZERO.BIN", "\0\0\0", 3), "<Alt-F>a<Snap>\n<F2>");
    CHECK(t_snap_has("not one DX knows") && t_has(3, "No kind DX knows."), "...a file of no kind: it says so, and the panel too");
}

static void help(void)
{
    const char *p = t_make("HELP.TXT", "help", 4);
    t_reset();
    run(p, "<F1><Snap><Esc>");
    CHECK(t_snap_has("DX, the DOSDev file inspector") && t_snap_has("Starting DX") && t_snap_has("The fields panel"),
          "F1: the manual, its topics listed");
    t_reset();
    run(p, "<F1><Down><Down>\n<Snap><Esc><Esc>");
    CHECK(t_snap_has("The bytes view") && t_snap_has("Ctrl+Home, Ctrl+End"), "...Enter on a topic shows it");
    t_reset();
    run(p, "<Alt-H><Snap><Esc>");
    CHECK(t_snap_has("Manual") && t_snap_has("The Learner") && t_snap_has("About DX"), "the Help menu: Manual, The Learner and About DX");
    {   /* The Learner: Alt+L, over DX, with the lesson of the folder DX is in */
        FILE *lf = fopen("LESSON.MD", "wb");
        if (lf) {
            fputs("# Reading bytes\n\n## Idea: One\n\nfirst words\n\n## Two\n\nsecond words\n", lf);
            fclose(lf);
        }
        t_reset();
        run(p, "<Alt-L><Snap><Right><Esc>");
        CHECK(t_snap_has(" Reading bytes ") && t_snap_has("Idea") && t_snap_has("first words") && t_snap_has(" 1/2 "),
              "Alt+L: the Learner, with the folder's lesson");
        t_reset();
        run(p, "<Alt-H>l<Snap>c<Snap><Esc><Alt-L>");
        CHECK(t_snap_has("This project") && t_snap_has("Its lesson"), "Help > The Learner: the place kept, and C shows the list");
        remove("LESSON.MD");
        remove("LESSON.PLC");
        dl_tk_done();
    }
    t_reset();
    run(p, "<Alt-H>a<Snap>\n");
    CHECK(t_snap_has(" About DX ") && t_snap_has("DX " DX_VERSION ", the DOSDev file inspector"), "Help > About DX: its name and version");
}

/* DX at a screen size, with or without the panel: every frame whole. */
static int frames_whole(int rows, int cols, int panel)
{
    int w = panel ? cols - DX_PANEL_W : cols, bottom = rows - 3;
    int ok = column_is(2, bottom - 1, 0, TK_CH_VV) && column_is(2, bottom - 1, w - 1, TK_CH_VV)
             && t_char(1, 0) == TK_CH_TLL && t_char(bottom, w - 1) == TK_CH_BRR;
    if (panel)
        ok = ok && column_is(2, bottom - 1, cols - 1, TK_CH_V) && t_char(bottom, cols - 1) == TK_CH_BR;
    return ok;
}

static void sizes(void)
{
    static const int size[4][2] = { { 80, 25 }, { 80, 60 }, { 132, 43 }, { 132, 60 } };
    static const int per_row[4][2] = { { 16, 8 }, { 16, 8 }, { 24, 16 }, { 24, 16 } };
    const char *p = t_make_fn("BIG.BIN", 70000, counting);
    int i, panel;
    for (i = 0; i < 4; i++)
        for (panel = 0; panel < 2; panel++) {
            int cols = size[i][0], rows = size[i][1], n = per_row[i][panel];
            char want[32], what[120];
            t_reset();
            t_cols = cols;
            t_rows = rows;
            run(p, panel ? "<F2><Ctrl-End>" : "<Ctrl-End>");
            snprintf(want, sizeof want, " %08lX ", (69999L / n) * n);
            snprintf(what, sizeof what, "%d x %d%s: %d bytes a row, the last row last, every frame whole", cols, rows,
                     panel ? ", panel" : "", n);
            CHECK(frames_whole(rows, cols, panel) && t_has(rows - 4, want), what);
        }
    t_reset();
    t_cols = 132;
    t_rows = 43;
    t_mouse(TK_PRESS, 4, 1 + 11 + 3 * 21 + 2);
    run(p, "");
    CHECK(t_has(TK_ROW_STATUS, "Offset 45 (69)"), "132 x 43: a press on byte 21's hex in the third row: the cursor on 69");
    t_reset();
    t_cols = 132;
    t_rows = 43;
    t_mouse(TK_PRESS, 4, 1 + 11 + 3 * 24 + 3 + 23);
    run(p, "");
    CHECK(t_has(TK_ROW_STATUS, "Offset 47 (71)"), "...a press on byte 23's character: the cursor on 71");
}

/* Row r of the screen kept by <Snap>, read as cols columns wide (the
 * screen may have been another size than it is now): 1, with the text
 * in out. */
static int snap_row(int r, int cols, char *out, int n)
{
    int i;
    for (i = 0; i < cols && i < n - 1; i++)
        out[i] = (char)(t_snap[r * cols + i] & 0xFF);
    out[i] = 0;
    return t_snapped;
}

/* DX.CFG in D:\BIN: written as text, or read for a line. */
static void write_cfg(const char *text)
{
    FILE *f = fopen(t_host_path("D:\\BIN\\DX.CFG"), "wb");
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

static int cfg_has(const char *what)
{
    char line[80];
    int found = 0;
    FILE *f = fopen(t_host_path("D:\\BIN\\DX.CFG"), "rb");
    while (f && fgets(line, sizeof line, f))
        if (strstr(line, what))
            found = 1;
    if (f)
        fclose(f);
    return found;
}

/* View > Screen size: TK's list; the size chosen is kept in DX.CFG
 * beside DX.EXE, and set again when DX starts. */
static void screen_size(void)
{
    const char *p = t_make("SIZE.BIN", "size", 4);
    char *argv[3];
    FILE *f;
    char line[80] = "";
    mkdir(t_host_path("D:\\BIN"), 0755);
    remove(t_host_path("D:\\BIN\\DX.CFG"));
    argv[0] = "D:\\BIN\\DX.EXE";
    argv[1] = (char *)p;
    argv[2] = NULL;
    t_reset();
    t_keys("<Alt-V>s<Snap><End>\n<Alt-X>");
    dx_main(2, argv);
    CHECK(t_snap_has("132 x 60") && t_snap_has(" 80 x 25"), "View > Screen size: the sizes TK offers");
    f = fopen(t_host_path("D:\\BIN\\DX.CFG"), "rb");
    if (f) {
        while (fgets(line, sizeof line, f) && !strstr(line, "size"))
            ;
        fclose(f);
    }
    CHECK(strstr(line, "size = 132x60") != NULL, "...the size chosen is kept in DX.CFG beside DX.EXE");
    t_reset();
    t_keys("<Snap><Alt-X>");
    dx_main(2, argv);
    CHECK(snap_row(2, 132, line, sizeof line) && strstr(line, " 00000000  73 69 7A 65"),
          "...and DX starts at that size the next time: 132 columns");
    setenv("DOSDEV_SCREEN", "132x43", 1);
    t_reset();
    t_keys("<Snap><Alt-X>");
    dx_main(2, argv);
    CHECK(snap_row(59, 132, line, sizeof line) && strstr(line, "F1 Help"),
          "DX.CFG's own size (132 x 60) wins over DOSDev's (DOSDEV_SCREEN=132x43)");
    t_reset();
    t_keys("<Alt-V>s<Home>\n<Alt-X>");
    dx_main(2, argv);
    CHECK(!cfg_has("size = 1"), "View > Screen size, its first entry (DOSDev's setting): DX.CFG forgets its own size");
    t_reset();
    t_keys("<Snap><Alt-X>");
    dx_main(2, argv);
    CHECK(snap_row(42, 132, line, sizeof line) && strstr(line, "F1 Help"),
          "...so DX starts at DOSDev's size, 132 x 43");
    write_cfg("[screen]\r\nsize = 100x40\r\n");
    t_reset();
    t_keys("<Snap><Alt-X>");
    dx_main(2, argv);
    CHECK(snap_row(42, 132, line, sizeof line) && strstr(line, "F1 Help"),
          "a size of its own the display can't show: DOSDev's");
    unsetenv("DOSDEV_SCREEN");
    t_reset();
    t_keys("<Snap><Alt-X>");
    dx_main(2, argv);
    CHECK(snap_row(24, 80, line, sizeof line) && strstr(line, "F1 Help"), "...and with no DOSDev size either: DOS's own");
    /* DX /SHOW NAME (DS starts DX so on a picture) reads the same DX.CFG */
    write_cfg("[screen]\r\nsize = 132x60\r\n");
    {
        char *show[4];
        show[0] = argv[0];
        show[1] = "/SHOW";
        show[2] = argv[1];
        show[3] = NULL;
        t_reset();
        t_keys("<Snap><Alt-X>");
        dx_main(3, show);
        CHECK(snap_row(59, 132, line, sizeof line) && strstr(line, "F1 Help"),
              "DX /SHOW NAME: DX.CFG beside DX.EXE is read (132 x 60), as for DX NAME");
        t_reset();
        t_keys("<Alt-V>s<Home>\n<Alt-X>");
        dx_main(3, show);
        CHECK(!cfg_has("size = 1"), "...and written there, not in the top folder of the drive");
    }
    remove(t_host_path("D:\\BIN\\DX.CFG"));
    t_reset();
    argv[0] = "D:\\NOWHERE\\DX.EXE";
    t_keys("<Alt-V>s<End>\n<Right><Alt-X>");
    CHECK(dx_main(2, argv) == 0, "a DX.CFG that can't be written: DX goes on, and says nothing");
}

/* DX /CHECK FILE: TK's check that the program starts, for DOSDev's build. */
static void check_run(void)
{
    char *argv[4] = { "DX", "/CHECK", "D:\\OUT.TXT", NULL };
    char line[80] = "";
    FILE *f;
    t_reset();
    CHECK(dx_main(3, argv) == 0 && t_inits == 1 && t_dones == 1, "DX /CHECK FILE: the screen taken and given back, status 0");
    f = fopen(t_host_path("D:\\OUT.TXT"), "rb");
    if (f) {
        if (!fgets(line, sizeof line, f))
            line[0] = 0;
        fclose(f);
    }
    CHECK(!strcmp(line, "DX " DX_VERSION " ok\n"), "...and FILE says \"DX " DX_VERSION " ok\"");
}

/* DX 0.3: two ways out; File > Open in the open file's folder */
static void dx03(void)
{
    int st;
    const char *p = t_make("TWO.BIN", "two", 3);
    unsetenv("DOSDEV_BACK");
    t_reset();
    st = run(p, "<Alt-F><Snap><Esc>");
    CHECK(st == 0 && t_snap_has(" Exit ") && !t_snap_has("Exit to DOS"), "from a DOS prompt: File > Exit (Alt+X), code 0");
    setenv("DOSDEV_BACK", "1", 1);
    t_reset();
    st = run(p, "<Alt-F><Snap><Esc>");
    CHECK(st == 100 && t_snap_has("Exit to DOSDev") && t_snap_has("Exit to DOS "),
          "started by DOSDev's menu: Exit to DOSDev (Alt+X) ends with 100");
    t_reset();
    t_keys("<Alt-F>s");
    {
        char *argv[3] = { "DX", (char *)p, NULL };
        st = dx_main(2, argv);
    }
    CHECK(st == 0, "...Exit to DOS ends with 0");
    unsetenv("DOSDEV_BACK");

    mkdir(t_host_path("D:\\DEEP"), 0755);
    mkdir(t_host_path("D:\\DEEP\\A_LONG_FOLDER_NAME"), 0755);
    t_make("DEEP/A_LONG_FOLDER_NAME/ONE.BIN", "one", 3);
    t_make("DEEP/A_LONG_FOLDER_NAME/TWO.BIN", "two", 3);
    t_reset();
    run("D:\\DEEP\\A_LONG_FOLDER_NAME\\ONE.BIN", "<F3><Snap><Esc>");
    CHECK(t_snap_has("D:\\DEEP\\A_LONG_FOLDER_NAME") && t_snap_has("TWO.BIN"),
          "DX D:\\DEEP\\...\\ONE.BIN, F3: the picker starts in the file's folder");
    CHECK(chdir(t_host_path("D:\\DEEP\\A_LONG_FOLDER_NAME")) == 0, "(DOS in that folder)");
    t_reset();
    run("ONE.BIN", "<F3><Snap><Esc>");
    CHECK(t_has(1, "D:\\DEEP\\A_LONG_FOLDER_NAME\\ONE.BIN") && t_snap_has("TWO.BIN"),
          "DX ONE.BIN (a name alone): its whole path, and F3 starts in its folder");
    t_reset();
    run("D:/DEEP/A_LONG_FOLDER_NAME/ONE.BIN", "");
    CHECK(t_has(1, "\\") && !t_has(1, "/"), "...a path with / is shown with \\");

    /* the forms DOS takes: X:NAME, ..\\NAME, X:..\\NAME, . (DX 0.3 review) */
    CHECK(chdir(t_host_path("D:\\DEEP\\A_LONG_FOLDER_NAME")) == 0, "(DOS in D:\\DEEP\\A_LONG_FOLDER_NAME)");
    t_make("DEEP/UP.BIN", "up", 2);
    t_reset();
    st = run("D:ONE.BIN", "");
    CHECK(st == 0 && t_has(1, "D:\\DEEP\\A_LONG_FOLDER_NAME\\ONE.BIN"), "DX D:ONE.BIN (a drive and a name): opens, in that drive's folder");
    t_reset();
    st = run("d:ONE.BIN", "");
    CHECK(st == 0, "...the drive in a small letter too");
    t_reset();
    st = run("..\\UP.BIN", "<F3><Snap><Esc>");
    CHECK(st == 0 && t_has(1, "D:\\DEEP\\UP.BIN") && !t_has(1, ".."), "DX ..\\UP.BIN: the path kept is D:\\DEEP\\UP.BIN, no ..");
    CHECK(t_snap_has("D:\\DEEP") && !t_snap_has("\\..") && t_snap_has("A_LONG_FOLDER_NAME"), "...F3 starts in D:\\DEEP");
    t_reset();
    run("..\\UP.BIN", "<F3><Bksp><Snap><Esc>");
    CHECK(t_snap_has("DEEP") && !t_snap_has("A_LONG_FOLDER_NAME"), "...and Backspace in it goes up, to D:\\");
    t_reset();
    st = run("D:..\\UP.BIN", "");
    CHECK(st == 0 && t_has(1, "D:\\DEEP\\UP.BIN"), "DX D:..\\UP.BIN: D:\\DEEP\\UP.BIN");
    t_reset();
    st = run(".\\ONE.BIN", "");
    CHECK(st == 0 && t_has(1, "D:\\DEEP\\A_LONG_FOLDER_NAME\\ONE.BIN"), "DX .\\ONE.BIN: no . kept");
    t_reset();
    st = run("D:\\DEEP\\.\\A_LONG_FOLDER_NAME\\..\\UP.BIN", "");
    CHECK(st == 0 && t_has(1, "D:\\DEEP\\UP.BIN"), "DX D:\\DEEP\\.\\A_LONG_FOLDER_NAME\\..\\UP.BIN: D:\\DEEP\\UP.BIN");
    t_reset();
    st = run("..\\..\\..\\..\\DEEP\\UP.BIN", "");
    CHECK(st == 0 && t_has(1, "D:\\DEEP\\UP.BIN"), "...more .. than folders: they stop at the drive's top, as DOS");
    CHECK(quietly("ONE.BIN\\") == 1, "DX ONE.BIN\\ (a backslash after it): can't be opened, ends with 1");
    CHECK(quietly("") == 1, "DX \"\" (an empty argument): ends with 1, nothing opened");
    CHECK(quietly("..\\") == 1, "DX ..\\ (a folder): ends with 1");
    CHECK(chdir(t_host_path("D:\\")) == 0, "(back to D:\\)");
    t_reset();
    run(NULL, "<Snap><Esc>");
    CHECK(t_snap_has("D:\\") && !t_snap_has("Drives"), "DX alone: the picker starts in DOS's folder, not at the drives");
}

void test_main(void)
{
    puts("MAIN.C: DX on the screen");
    starting();
    moving_and_going();
    fifty_lines();
    no_file();
    text_and_find();
    fields_panel(25);
    fields_panel(50);
    about_file();
    help();
    sizes();
    screen_size();
    check_run();
    dx03();
}
