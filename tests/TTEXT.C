/* Tests of TEXTVIEW.C (finding lines in bytes, scrolling both ways) and
 * FIND.C (searching bytes, parsing what was typed). */
#include <stdio.h>
#include <string.h>
#include "TESTS.H"

static const char lines[] = "one\r\ntwo\n\nthree\tx\n\x01\x02 end";

static void finding_lines(void)
{
    dx_open(t_make("LINES.TXT", lines, (long)strlen(lines)));
    CHECK(dx_line_next(0) == 5 && dx_line_next(5) == 9 && dx_line_next(9) == 10 && dx_line_next(10) == 18,
          "dx_line_next: after each LF (CR LF and LF alike, an empty line too)");
    CHECK(dx_line_next(18) == dx_size(), "...the last line has no LF: after it, the end");
    CHECK(dx_line_prev(18) == 10 && dx_line_prev(10) == 9 && dx_line_prev(9) == 5 && dx_line_prev(5) == 0,
          "dx_line_prev: back again, line by line");
    CHECK(dx_line_prev(0) == 0, "...and the first has none before it");
    CHECK(dx_line_start(0) == 0 && dx_line_start(4) == 0 && dx_line_start(7) == 5 && dx_line_start(9) == 9
          && dx_line_start(dx_size() - 1) == 18, "dx_line_start: the line that holds a byte (its LF too)");

    {
        static unsigned char longline[3 * DX_LINE_MAX + 100];
        memset(longline, 'a', sizeof longline);
        longline[10] = '\n';
        longline[10 + 2 * DX_LINE_MAX + 50] = '\n';
        dx_open(t_make("LONG.TXT", longline, sizeof longline));
        CHECK(dx_line_next(11) == 11 + DX_LINE_MAX && dx_line_next(11 + DX_LINE_MAX) == 11 + 2 * DX_LINE_MAX,
              "a long line is shown as pieces of DX_LINE_MAX bytes");
        CHECK(dx_line_next(11 + 2 * DX_LINE_MAX) == 11 + 2 * DX_LINE_MAX + 50,
              "...the last piece ends at the LF");
        CHECK(dx_line_prev(11 + 2 * DX_LINE_MAX + 50) == 11 + 2 * DX_LINE_MAX
              && dx_line_prev(11 + 2 * DX_LINE_MAX) == 11 + DX_LINE_MAX && dx_line_prev(11 + DX_LINE_MAX) == 11,
              "...and going back finds the same pieces");
        CHECK(dx_line_start(11 + DX_LINE_MAX + 7) == 11 + DX_LINE_MAX, "...dx_line_start too");
        CHECK(dx_line_next(sizeof longline - 5) == (long)sizeof longline, "a line ended by the file's end");
    }
    dx_close();
}

static void scrolling(void)
{
    static char text[2000];
    DX_Text v;
    int i;
    text[0] = 0;
    for (i = 0; i < 100; i++)          /* "line 0\n" ... "line 99\n": 790 bytes */
        snprintf(text + strlen(text), sizeof text - strlen(text), "line %d\n", i);
    dx_open(t_make("HUNDRED.TXT", text, (long)strlen(text)));
    memset(&v, 0, sizeof v);
    dx_text_place(&v, 2, 1, 10, 78);
    dx_text_key(&v, TK_DOWN);
    CHECK(v.top == 7, "Down: the next line at the top");
    dx_text_key(&v, TK_PGDN);
    CHECK(v.top == dx_line_start(7 + 10 * 7 + 3), "PgDn: 10 lines on");
    dx_text_key(&v, TK_PGUP);
    dx_text_key(&v, TK_UP);
    dx_text_key(&v, TK_UP);
    CHECK(v.top == 0, "PgUp, Up: back to the first, and no further");
    dx_text_key(&v, TK_CTRL | TK_END);
    CHECK(v.top == dx_line_start(dx_size() - 1 - 9 * 8), "Ctrl+End: the last line at the bottom");
    dx_text_key(&v, TK_DOWN);
    CHECK(v.top == dx_line_start(dx_size() - 1 - 9 * 8), "...and Down goes no further");
    dx_text_key(&v, TK_CTRL | TK_HOME);
    CHECK(v.top == 0, "Ctrl+Home: the first line");
    dx_text_key(&v, TK_RIGHT);
    dx_text_key(&v, TK_RIGHT);
    CHECK(v.left == 2, "Right: a column sideways");
    dx_text_key(&v, TK_LEFT);
    CHECK(v.left == 1, "Left: back a column");
    dx_text_key(&v, TK_HOME);
    dx_text_key(&v, TK_LEFT);
    CHECK(v.left == 0, "Home: the first column, and Left goes no further");
    dx_text_go(&v, 100);
    CHECK(v.top == dx_line_start(100), "dx_text_go: the line holding a byte at the top");
    CHECK(dx_text_shows(&v, 100) && dx_text_shows(&v, v.top + 9 * 8) && !dx_text_shows(&v, v.top - 1)
          && !dx_text_shows(&v, dx_line_start(v.top + 10 * 8 + 1)), "dx_text_shows: the lines in sight, and only those");
    tk_mouse.event = TK_WHEEL;
    tk_mouse.row = 4;
    tk_mouse.col = 4;
    tk_mouse.wheel = 1;
    dx_text_key(&v, TK_MOUSE);
    CHECK(v.top == dx_line_start(100) + 3 * 8 - 1 || v.top == dx_line_next(dx_line_next(dx_line_next(dx_line_start(100)))),
          "the wheel: 3 lines");
    dx_close();
}

static void drawing(void)
{
    static const TK_App none = { 0 };
    DX_Text v;
    t_reset();
    tk_init(&none);
    dx_open(t_make("LINES.TXT", lines, (long)strlen(lines)));
    memset(&v, 0, sizeof v);
    dx_text_place(&v, 2, 1, 6, 20);
    dx_text_draw(&v, 7);
    tk_show(0, 0, 0);
    CHECK(t_has(2, " one ") && t_has(3, " two ") && t_has(5, " three   x ") && t_has(6, " .. end "),
          "lines as text: CR LF not shown, a tab to column 8, other bytes as dots");
    CHECK(t_char(3, 1 + 1 + 2) == 'o' && t_attr(3, 1 + 1 + 2) == tk_attr[TK_A_LISTSEL] && t_attr(3, 1 + 1 + 1) == tk_attr[TK_A_TEXT],
          "the mark (offset 7, the o of two) is lit");
    v.left = 2;
    tk_fill(2, 1, 6, 20, ' ', tk_attr[TK_A_TEXT]);          /* as the window is, each time it is drawn */
    dx_text_draw(&v, -1);
    tk_show(0, 0, 0);
    CHECK(t_has(2, " e ") && t_has(5, " ree   x "), "scrolled sideways: from column 2");
    dx_close();
    tk_done();
}

static int stops;
static int stop_now(void) { stops++; return 1; }
static int never(void) { stops++; return 0; }

static void searching(void)
{
    DX_Pattern p;
    const char *why;
    static unsigned char big[3 * DX_FIND_STEP];
    CHECK(dx_find_parse("Hello", &p, &why) == 0 && p.n == 5 && p.nocase && !memcmp(p.b, "Hello", 5), "text: as typed");
    CHECK(dx_find_parse("$4D 5a", &p, &why) == 0 && p.n == 2 && !p.nocase && p.b[0] == 0x4D && p.b[1] == 0x5A,
          "$4D 5a: bytes in hex, capitals or not");
    CHECK(dx_find_parse("$4d5A00", &p, &why) == 0 && p.n == 3 && p.b[2] == 0, "$4d5A00: without spaces too");
    CHECK(dx_find_parse("$4D 5", &p, &why) == -1 && why[0], "$4D 5: half a byte is no byte");
    CHECK(dx_find_parse("$4G", &p, &why) == -1 && strstr(why, "G"), "$4G: G is no hex digit");
    CHECK(dx_find_parse("$", &p, &why) == -1, "$ alone: nothing to find");
    CHECK(dx_find_parse("", &p, &why) == -1, "nothing typed: nothing to find");
    {
        char many[DX_FIND_MAX + 2];
        memset(many, 'x', sizeof many - 1);
        many[sizeof many - 1] = 0;
        CHECK(dx_find_parse(many, &p, &why) == -1 && strstr(why, "64"), "more than 64 bytes: too long, and it says so");
    }

    dx_open(t_make("FIND.TXT", "abcABCxyzabc", 12));
    dx_find_parse("ABC", &p, &why);
    CHECK(dx_find(&p, 0, NULL) == 0 && dx_find(&p, 1, NULL) == 3 && dx_find(&p, 4, NULL) == 9,
          "text is found without regard to capitals, from where it starts");
    CHECK(dx_find(&p, 10, NULL) == 0, "...past the last, it goes on from the start");
    dx_find_parse("$61 62 63", &p, &why);
    CHECK(dx_find(&p, 1, NULL) == 9, "bytes are found as they are: 61 62 63 is abc, not ABC");
    dx_find_parse("zabc", &p, &why);
    CHECK(dx_find(&p, 0, NULL) == 8, "a match that ends at the file's end");
    dx_find_parse("bcz", &p, &why);
    CHECK(dx_find(&p, 0, NULL) == -1, "nowhere: -1");
    dx_find_parse("abcd", &p, &why);
    CHECK(dx_find(&p, 11, NULL) == -1, "...also when it would run past the end");

    memset(big, 0, sizeof big);
    big[DX_BUF - 1] = 'e';
    big[DX_BUF] = 'd';
    big[DX_BUF + 1] = 'g';
    big[sizeof big - 2] = 'Q';
    dx_open(t_make("BIGFIND.BIN", big, sizeof big));
    dx_find_parse("EDG", &p, &why);
    CHECK(dx_find(&p, 0, NULL) == DX_BUF - 1, "a match across the buffer's edge");
    dx_find_parse("q", &p, &why);
    stops = 0;
    CHECK(dx_find(&p, 0, never) == (long)sizeof big - 2 && stops == 2, "stop is asked every 64 KB: twice in 192 KB");
    stops = 0;
    CHECK(dx_find(&p, 0, stop_now) == -2 && stops == 1, "...and when it says stop, the search stops: -2");
    dx_close();
    dx_open(t_make("EMPTY.BIN", "", 0));
    CHECK(dx_find(&p, 0, NULL) == -1, "an empty file: nowhere");
    dx_close();
}

void test_text(void)
{
    puts("TEXTVIEW.C and FIND.C");
    finding_lines();
    scrolling();
    drawing();
    searching();
}
