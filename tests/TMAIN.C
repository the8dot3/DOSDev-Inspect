/* Tests of DX as a whole: MAIN.C run on scripted keys and mouse, with
 * the screen read back from TK's stand-in, at 80 x 25 and 80 x 50. */
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "TESTS.H"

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
    CHECK(t_has(0, " File ") && t_has(0, " Search ") && t_has(0, " Help "), "the menu bar: File, Search, Help");
    CHECK(t_has(1, " D:\\PROG.EXE, 14 bytes "), "the window's title: the file and its size");
    CHECK(t_has(2, " 00000000  4D 5A 90 00 03 00 00 00  48 69 21 7F 0A FF        MZ......Hi!...  "),
          "the first row: offset, 16 bytes in two groups of 8, the characters (dots for others)");
    CHECK(t_attr(2, 12) == tk_attr[TK_A_LISTSEL] && t_attr(2, 62) == tk_attr[TK_A_LISTSEL]
          && t_attr(2, 15) == tk_attr[TK_A_TEXT], "the cursor on byte 0, lit in both halves");
    CHECK(t_has(TK_ROW_STATUS, "Offset 0 (0)  Byte 4D (77) 'M'  16-bit 23117  32-bit 9460301"),
          "the status row: offset, byte, the numbers that start there");
    CHECK(t_has(24, "F3 Open") && t_has(24, "F5 Go to") && t_has(24, "Alt+X Exit"), "the key row");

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
    CHECK(t_has(48, "Offset 2D0") && t_has(49, "F3 Open"), "...the status row and key row at the bottom");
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

void test_main(void)
{
    puts("MAIN.C: DX on the screen");
    starting();
    moving_and_going();
    fifty_lines();
    no_file();
}
