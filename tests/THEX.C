/* Tests of HEXVIEW.C (rows of bytes, from a cursor to a cell and back)
 * and GOTO.C (parsing an offset), without the screen. */
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "TESTS.H"

static int counting(long i) { return (int)(i & 0xFF); }

static void layout(void)
{
    DX_Hex v;
    int row, hc, cc;
    memset(&v, 0, sizeof v);
    dx_open(t_make_fn("ROWS.BIN", 1000, counting));

    dx_hex_place(&v, 2, 1, 20, 78);
    CHECK(v.per_row == 16, "78 columns: 16 bytes a row");
    dx_hex_place(&v, 2, 1, 20, DX_HEX_WIDE - 1);
    CHECK(v.per_row == 8, "one column less than DX_HEX_WIDE: 8 bytes a row");
    dx_hex_place(&v, 2, 1, 20, DX_HEX_WIDE);
    CHECK(v.per_row == 16, "DX_HEX_WIDE columns: 16 again");

    CHECK(dx_hex_cell(&v, 0, &row, &hc, &cc) == 0 && row == 2 && hc == 1 + 11 && cc == 1 + 61,
          "byte 0: the first row, hex after the offset, its character after the hex");
    CHECK(dx_hex_cell(&v, 7, &row, &hc, &cc) == 0 && hc == 12 + 21 && cc == 62 + 7, "byte 7: three columns a byte");
    CHECK(dx_hex_cell(&v, 8, &row, &hc, &cc) == 0 && hc == 12 + 25 && cc == 62 + 8,
          "byte 8: one more space between the two groups of 8");
    CHECK(dx_hex_cell(&v, 15, &row, &hc, &cc) == 0 && hc + 1 < cc - 1 && cc == 62 + 15 && cc < 1 + DX_HEX_WIDE,
          "byte 15: the last hex digit before the characters, which end inside the area");
    CHECK(dx_hex_cell(&v, 17, &row, &hc, &cc) == 0 && row == 3 && hc == 12 + 3, "byte 17: the second row");
    CHECK(dx_hex_cell(&v, 20 * 16, &row, &hc, &cc) == -1, "a byte below the last row is not in sight");

    CHECK(dx_hex_at(&v, 3, 15) == 17 && dx_hex_at(&v, 3, 16) == 17 && dx_hex_at(&v, 3, 62 + 1) == 17,
          "back from a cell: both hex digits of byte 17, and its character");
    CHECK(dx_hex_at(&v, 3, 17) == -1 && dx_hex_at(&v, 3, 5) == -1 && dx_hex_at(&v, 1, 14) == -1,
          "...the space between bytes, the offset, and a row above the area are no byte");
    dx_hex_go(&v, 999);
    CHECK(dx_hex_at(&v, 21, 12 + 3 * 7) == 999 && dx_hex_at(&v, 21, 12 + 3 * 8 + 1) == -1,
          "...on the short last row, the places after the last byte are none either");
    dx_hex_go(&v, 0);

    dx_hex_place(&v, 2, 1, 20, 44);
    CHECK(v.per_row == 8, "44 columns: 8 a row");
    CHECK(dx_hex_cell(&v, 7, &row, &hc, &cc) == 0 && cc == 1 + 36 + 7 && cc < 1 + 44,
          "...the last character of a row of 8 ends inside 44 columns");
    CHECK(dx_hex_cell(&v, 9, &row, &hc, &cc) == 0 && row == 3 && hc == 12 + 3, "...byte 9 is on the second row");
}

/* The bytes a row for each width, and for every byte of a row: its
 * cells, and back from each of them to the byte. */
static void widths(void)
{
    static const int w[] = { 44, 76, 77, 96, 109, 110, 130, 142, 143 };
    static const int n[] = { 8, 8, 16, 16, 16, 24, 24, 24, 32 };
    DX_Hex v;
    int i, p, ok = 1, fits = 1;
    dx_open(t_make_fn("WIDE.BIN", 4096, counting));
    for (i = 0; i < 9; i++) {
        memset(&v, 0, sizeof v);
        dx_hex_place(&v, 2, 1, 10, w[i]);
        if (v.per_row != n[i]) {
            printf("    %d columns: %d a row, not %d\n", w[i], v.per_row, n[i]);
            ok = 0;
        }
        for (p = 0; p < v.per_row; p++) {
            int row, hc, cc;
            long off = 3L * v.per_row + p;
            if (dx_hex_cell(&v, off, &row, &hc, &cc) != 0 || row != 5 || dx_hex_at(&v, row, hc) != off
                || dx_hex_at(&v, row, hc + 1) != off || dx_hex_at(&v, row, cc) != off)
                ok = 0;
            if (cc >= 1 + w[i] || (p > 0 && p % 8 == 0 && dx_hex_at(&v, row, hc - 2) != -1))
                fits = 0;
        }
    }
    CHECK(ok, "bytes a row from the width, in 8s: 8 under 77 columns, 16 from 77, 24 from 110, 32 from 143");
    CHECK(fits, "...every character inside the area, and a space more between each group of 8");
    dx_close();
}

static void moving(void)
{
    DX_Hex v;
    memset(&v, 0, sizeof v);
    dx_open(t_make_fn("MOVE.BIN", 1000, counting));
    dx_hex_place(&v, 2, 1, 10, 78);

    CHECK(dx_hex_key(&v, TK_RIGHT) && v.cursor == 1, "Right: the next byte");
    dx_hex_key(&v, TK_LEFT);
    dx_hex_key(&v, TK_LEFT);
    CHECK(v.cursor == 0, "Left: the byte before, and never before 0");
    dx_hex_key(&v, TK_DOWN);
    CHECK(v.cursor == 16, "Down: the same column, a row down");
    dx_hex_key(&v, TK_END);
    CHECK(v.cursor == 31, "End: the row's last byte");
    dx_hex_key(&v, TK_HOME);
    CHECK(v.cursor == 16, "Home: the row's first byte");
    dx_hex_key(&v, TK_PGDN);
    CHECK(v.cursor == 16 + 160 && v.top == 160, "PgDn: a window of rows on, and the top follows");
    dx_hex_key(&v, TK_PGUP);
    CHECK(v.cursor == 16 && v.top == 0, "PgUp: back again, the top too");
    dx_hex_key(&v, TK_CTRL | TK_END);
    CHECK(v.cursor == 999 && v.top == 992 - 9 * 16, "Ctrl+End: the last byte, on the last row");
    dx_hex_key(&v, TK_DOWN);
    dx_hex_key(&v, TK_PGDN);
    dx_hex_key(&v, TK_RIGHT);
    CHECK(v.cursor == 999, "...Down, PgDn and Right go no further");
    dx_hex_key(&v, TK_END);
    CHECK(v.cursor == 999, "...End on the short last row: its last byte");
    dx_hex_key(&v, TK_UP);
    CHECK(v.cursor == 983, "...Up from there");
    dx_hex_key(&v, TK_CTRL | TK_HOME);
    CHECK(v.cursor == 0 && v.top == 0, "Ctrl+Home: byte 0");
    dx_hex_key(&v, TK_UP);
    dx_hex_key(&v, TK_PGUP);
    CHECK(v.cursor == 0, "...Up and PgUp go no further");
    CHECK(!dx_hex_key(&v, 'x'), "a letter is not the view's");

    dx_hex_go(&v, 500);
    CHECK(v.cursor == 500 && v.top <= 496 && v.top + 160 > 500, "dx_hex_go: the cursor there, in sight");
    dx_hex_go(&v, 5000);
    CHECK(v.cursor == 999, "...past the end: the last byte");
    dx_hex_go(&v, -4);
    CHECK(v.cursor == 0, "...before the start: byte 0");

    tk_mouse.event = TK_WHEEL;
    tk_mouse.row = 5;
    tk_mouse.col = 20;
    tk_mouse.wheel = 1;
    CHECK(dx_hex_key(&v, TK_MOUSE) && v.top == 48 && v.cursor == 48, "the wheel: 3 rows on, the cursor kept in sight");
    tk_mouse.wheel = -1;
    dx_hex_key(&v, TK_MOUSE);
    CHECK(v.top == 0 && v.cursor == 48, "...and back; the cursor stays where it is when it is in sight");
    tk_mouse.event = TK_PRESS;
    tk_mouse.row = 4;
    tk_mouse.col = 62 + 3;
    CHECK(dx_hex_key(&v, TK_MOUSE) && v.cursor == 35, "a press on a character puts the cursor on its byte");
    tk_mouse.row = 0;
    CHECK(!dx_hex_key(&v, TK_MOUSE) && v.cursor == 35, "...a press outside the area is not the view's");

    dx_open(t_make("NONE.BIN", "", 0));
    memset(&v, 0, sizeof v);
    dx_hex_place(&v, 2, 1, 10, 78);
    dx_hex_key(&v, TK_RIGHT);
    dx_hex_key(&v, TK_CTRL | TK_END);
    CHECK(v.cursor == 0 && v.top == 0, "an empty file: the cursor stays at 0");
    dx_close();
}

/* The status row's parts for the byte at off, joined two spaces apart
 * as tk_status_parts joins them, into s. */
static void status_of(long off, char *s)
{
    char parts[DX_STATUS_PARTS][64];
    int n = dx_hex_status(off, parts), i;
    s[0] = 0;
    for (i = 0; i < n; i++) {
        if (i)
            strcat(s, "  ");
        strcat(s, parts[i]);
    }
}

static void status(void)
{
    static const unsigned char b[] = { 'M', 'Z', 0x90, 0x00, 0x01 };
    char s[300];
    dx_open(t_make("STATUS.BIN", b, sizeof b));
    status_of(0, s);
    CHECK(strcmp(s, "Offset 0 (0)  Byte 4D (77) 'M'  16-bit 23117  32-bit 9460301") == 0,
          "the status row's parts: offset, byte, the 16-bit and 32-bit numbers");
    status_of(2, s);
    CHECK(strcmp(s, "Offset 2 (2)  Byte 90 (144)  16-bit 144") == 0, "...a byte that is not a letter has no character");
    status_of(3, s);
    CHECK(strcmp(s, "Offset 3 (3)  Byte 00 (0)  16-bit 256") == 0, "...no 32-bit number where fewer than 4 bytes are left");
    status_of(4, s);
    CHECK(strcmp(s, "Offset 4 (4)  Byte 01 (1)") == 0, "...nor a 16-bit one at the last byte");

    dx_open(t_make_fn("SHRUNK.BIN", 2 * DX_BUF, counting));
    CHECK(truncate(t_host_path("D:\\SHRUNK.BIN"), 10) == 0, "(a file cut short while DX has it open)");
    status_of(DX_BUF + 1, s);
    CHECK(strstr(s, "could not be read") != NULL, "...the status row says part of it could not be read");
    dx_close();
}

/* The rows on TK's stand-in screen: a byte that can't be read is ??. */
static void drawing(void)
{
    static const TK_App none = { 0 };
    DX_Hex v;
    t_reset();
    tk_init(&none);
    dx_open(t_make_fn("CUT.BIN", 40, counting));
    CHECK(truncate(t_host_path("D:\\CUT.BIN"), 20) == 0, "(a file of 40 bytes cut to 20)");
    memset(&v, 0, sizeof v);
    dx_hex_place(&v, 2, 1, 5, 78);
    dx_hex_draw(&v, 1, NULL);
    tk_show(0, 0, 0);
    CHECK(t_has(3, " 00000010  10 11 12 13 ?? ?? ?? ?? "), "bytes that can't be read show as ??");
    CHECK(t_has(4, " 00000020  ?? ?? ?? ?? ?? ?? ?? ??     ") && !t_has(4, "?? ?? ?? ?? ?? ?? ?? ?? ??"),
          "...up to the size the file had, and no further");
    CHECK(t_has(2, "................") && t_has(3, "....????????????"), "...and as ? among the characters");
    dx_close();
    tk_done();
}

/* A file that says it is LONG_MAX bytes (dx_pretend): every move, the
 * mouse, the status row and drawing, at the largest offsets. The
 * sanitizers stop the test at any arithmetic that overflows. */
static void huge(void)
{
    static const TK_App none = { 0 };
    DX_Hex v;
    char s[200];
    int row, hc, cc;
    t_reset();
    tk_init(&none);
    dx_pretend(LONG_MAX);
    memset(&v, 0, sizeof v);
    dx_hex_place(&v, 2, 1, 20, 78);
    dx_hex_key(&v, TK_CTRL | TK_END);
    CHECK(v.cursor == LONG_MAX - 1 && v.top == (LONG_MAX - 1) - (LONG_MAX - 1) % 16 - 19 * 16,
          "LONG_MAX bytes: Ctrl+End, the last byte on the last row");
    dx_hex_key(&v, TK_PGDN);
    dx_hex_key(&v, TK_DOWN);
    dx_hex_key(&v, TK_RIGHT);
    dx_hex_key(&v, TK_END);
    tk_mouse.event = TK_WHEEL;
    tk_mouse.row = 5;
    tk_mouse.col = 20;
    tk_mouse.wheel = 1;
    dx_hex_key(&v, TK_MOUSE);
    CHECK(v.cursor == LONG_MAX - 1, "...PgDn, Down, Right, End and the wheel go no further");
    CHECK(dx_hex_cell(&v, LONG_MAX - 1, &row, &hc, &cc) == 0 && row == 21 && dx_hex_at(&v, 21, hc) == LONG_MAX - 1
          && dx_hex_at(&v, 21, cc + 1) == -1, "...from the last byte to its cell and back; nothing after it");
    dx_hex_draw(&v, 1, NULL);
    tk_show(0, 0, 0);
    CHECK(t_has(21, " 7FFFFFFFFFFFFFF0  ?? ") || t_has(21, "?? ??"), "...the rows are drawn");
    status_of(LONG_MAX - 1, s);
    CHECK(strstr(s, "Byte ??") && !strstr(s, "16-bit"), "...the status row at the last byte: no 16-bit number");
    status_of(LONG_MAX - 3, s);
    CHECK(strstr(s, "16-bit") && !strstr(s, "32-bit"), "...three bytes from the end: a 16-bit number, no 32-bit");
    dx_close();
    tk_done();
}

static void go_to(void)
{
    long off = -1;
    const char *why = "";
    CHECK(dx_goto_parse("1A0", 0, 1000, &off, &why) == 0 && off == 0x1A0, "Go to 1A0: hex");
    CHECK(dx_goto_parse("  1a0 ", 0, 1000, &off, &why) == 0 && off == 0x1A0, "...small letters and spaces around");
    CHECK(dx_goto_parse("#416", 0, 1000, &off, &why) == 0 && off == 416, "#416: decimal");
    CHECK(dx_goto_parse("+10", 100, 1000, &off, &why) == 0 && off == 116, "+10: 16 bytes on");
    CHECK(dx_goto_parse("-#10", 100, 1000, &off, &why) == 0 && off == 90, "-#10: 10 bytes back");
    CHECK(dx_goto_parse("+ 10", 100, 1000, &off, &why) == 0 && off == 116, "+ 10: spaces after the sign");
    CHECK(dx_goto_parse(" - #10 ", 100, 1000, &off, &why) == 0 && off == 90, "- #10: and after the #");
    CHECK(dx_goto_parse("0", 5, 1000, &off, &why) == 0 && off == 0, "0: the start");
    CHECK(dx_goto_parse("3E7", 5, 1000, &off, &why) == 0 && off == 999, "the last byte");
    off = -1;
    CHECK(dx_goto_parse("3E8", 5, 1000, &off, &why) == -1 && off == -1 && strstr(why, "3E7"),
          "past the end: no, and the sentence says where the file ends");
    CHECK(dx_goto_parse("-#6", 5, 1000, &off, &why) == -1 && strstr(why, "before"), "before the start: no");
    CHECK(dx_goto_parse("", 5, 1000, &off, &why) == -1 && why[0], "nothing typed: no");
    CHECK(dx_goto_parse("#", 5, 1000, &off, &why) == -1, "# alone: no");
    CHECK(dx_goto_parse("12G", 5, 1000, &off, &why) == -1 && strstr(why, "G"), "a letter that is not hex: no, and which");
    CHECK(dx_goto_parse("#1A", 5, 1000, &off, &why) == -1, "hex after #: no");
    CHECK(dx_goto_parse("1 2", 5, 1000, &off, &why) == -1, "two numbers: no");
    CHECK(dx_goto_parse("+-5", 5, 1000, &off, &why) == -1, "two signs: no");
    CHECK(dx_goto_parse("7FFFFFFF", 0, DX_MAX_OFF, &off, &why) == -1, "7FFFFFFF in a file of 7FFFFFFF bytes: past its end");
    CHECK(dx_goto_parse("7FFFFFFE", 0, DX_MAX_OFF, &off, &why) == 0 && off == 0x7FFFFFFEL, "...7FFFFFFE is its last byte");
    CHECK(dx_goto_parse("80000000", 0, DX_MAX_OFF, &off, &why) == -1 && strstr(why, "large"), "80000000: too large for DX");
    CHECK(dx_goto_parse("FFFFFFFFFFFFFFFFFFFF", 0, DX_MAX_OFF, &off, &why) == -1 && strstr(why, "large"),
          "twenty Fs: too large, without overflowing");
    CHECK(dx_goto_parse("#99999999999999999999", 0, DX_MAX_OFF, &off, &why) == -1 && strstr(why, "large"),
          "...and in decimal");
    CHECK(dx_goto_parse("+7FFFFFFF", 10, DX_MAX_OFF, &off, &why) == -1, "+7FFFFFFF from 10: past the end, no overflow");
    CHECK(dx_goto_parse("0", 0, 0, &off, &why) == -1 && strstr(why, "empty"), "an empty file: no place to go");
}

void test_hex(void)
{
    puts("HEXVIEW.C and GOTO.C");
    layout();
    widths();
    moving();
    status();
    drawing();
    huge();
    go_to();
}
