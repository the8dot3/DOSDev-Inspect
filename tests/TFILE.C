/* Tests of FILE.C (reading a large file through a small window) and
 * BYTES.C (numbers from bytes), on files made here. */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "TESTS.H"

/* Byte i of a made-up file: a pattern that differs at every offset of a
 * buffer, so a byte read from the wrong place shows. */
static int pattern(long i)
{
    return (int)((i * 7 + i / 251) & 0xFF);
}

/* 1 if every byte of the open file, read from the last to the first,
 * is pattern's. */
static int all_right_backwards(long size)
{
    long i;
    for (i = size - 1; i >= 0; i--)
        if (dx_byte(i) != pattern(i))
            return 0;
    return 1;
}

static void opening(void)
{
    const char *p;
    int fds = t_open_files();

    CHECK(dx_open("D:\\NOTHERE.BIN") == -1 && !dx_is_open(), "a file that is not there: -1, nothing open");
    CHECK(dx_size() == 0 && dx_byte(0) == -1, "...no size, no bytes");

    p = t_make("EMPTY.BIN", "", 0);
    CHECK(dx_open(p) == 0 && dx_is_open() && dx_size() == 0, "an empty file opens, size 0");
    CHECK(dx_byte(0) == -1 && dx_byte(-1) == -1, "...and has no byte 0");
    CHECK(strcmp(dx_name(), p) == 0, "...dx_name is its path");

    p = t_make("ONE.BIN", "A", 1);
    CHECK(dx_open(p) == 0 && dx_size() == 1, "a file of 1 byte");
    CHECK(dx_byte(0) == 'A' && dx_byte(1) == -1 && dx_byte(-1) == -1, "...byte 0 is there, byte 1 and -1 are not");

    CHECK(dx_open("D:\\NOTHERE.BIN") == -1 && dx_is_open() && dx_byte(0) == 'A',
          "a file that can't be opened leaves the open one open");
    CHECK(t_open_files() == fds + 1, "...one file is open, not two");
    dx_close();
    CHECK(!dx_is_open() && dx_byte(0) == -1 && t_open_files() == fds, "dx_close closes it");
    dx_close();
    CHECK(!dx_is_open(), "...and is safe to call twice");

    t_make("A.BIN", "a", 1);
    t_make("B.BIN", "b", 1);
    dx_open("D:\\A.BIN");
    dx_open("D:\\B.BIN");
    CHECK(dx_byte(0) == 'b' && t_open_files() == fds + 1, "opening a second file closes the first");
    dx_close();
}

static void buffer_edges(void)
{
    long reads;
    const char *p = t_make_fn("FULL.BIN", DX_BUF, pattern);

    CHECK(dx_open(p) == 0 && dx_size() == DX_BUF, "a file of exactly one buffer");
    reads = dx_reads();
    CHECK(dx_byte(0) == pattern(0) && dx_byte(DX_BUF - 1) == pattern(DX_BUF - 1), "...its first and last bytes");
    CHECK(dx_byte(DX_BUF) == -1, "...nothing after the last");
    CHECK(dx_reads() == reads + 1, "...all from one read");
    CHECK(!dx_failed(), "...no read failed");

    p = t_make_fn("EDGE.BIN", DX_BUF + 1, pattern);
    dx_open(p);
    reads = dx_reads();
    CHECK(dx_byte(DX_BUF - 1) == pattern(DX_BUF - 1) && dx_byte(DX_BUF) == pattern(DX_BUF),
          "one byte past a buffer: both sides of the edge are right");
    CHECK(dx_reads() == reads + 2, "...two reads, one for each piece");
    CHECK(dx_byte(DX_BUF + 1) == -1, "...and the end is the end");

    p = t_make_fn("BIG.BIN", 3L * DX_BUF + 5, pattern);
    dx_open(p);
    reads = dx_reads();
    CHECK(all_right_backwards(3L * DX_BUF + 5), "read backwards, every byte of four pieces is right");
    CHECK(dx_reads() == reads + 4, "...with one read for each piece, not one for each byte");
    CHECK(dx_byte(2L * DX_BUF + 7) == pattern(2L * DX_BUF + 7) && dx_byte(5) == pattern(5)
          && dx_byte(3L * DX_BUF + 4) == pattern(3L * DX_BUF + 4), "...and jumping about too");
    dx_close();
}

static void shrinking(void)
{
    const char *p = t_make_fn("SHRINK.BIN", 2L * DX_BUF, pattern);
    dx_open(p);
    CHECK(dx_byte(0) == pattern(0), "a file that shrinks while open: its start is read");
    CHECK(truncate(t_host_path(p), 100) == 0, "...(the file is cut to 100 bytes)");
    CHECK(dx_size() == 2L * DX_BUF, "...the size is still the one it had when opened");
    CHECK(dx_byte(DX_BUF + 10) == -1 && dx_failed(), "...a byte now gone is -1, and dx_failed says so");
    CHECK(dx_byte(DX_BUF + 11) == -1, "...and so is the next one, again");
    dx_close();
    CHECK(!dx_failed(), "...closing forgets the failure");
}

static void numbers(void)
{
    static const unsigned char b[] = { 0x34, 0x12, 0x78, 0x56, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x80 };
    unsigned char edge[DX_BUF + 4];
    const char *p = t_make("NUMBERS.BIN", b, sizeof b);

    dx_open(p);
    CHECK(dx_u16(0) == 0x1234 && dx_u16(2) == 0x5678, "dx_u16: little end first");
    CHECK(dx_u32(0) == 0x56781234UL, "dx_u32: little end first");
    CHECK(dx_u16be(0) == 0x3412 && dx_u32be(0) == 0x34127856UL, "dx_u16be, dx_u32be: big end first");
    CHECK(dx_u32(4) == 0xFFFFFFFFUL, "dx_u32 of FF FF FF FF is 4294967295");
    CHECK(dx_s32(4) == -1L, "dx_s32 of FF FF FF FF is -1");
    CHECK(dx_s32(8) == -2147483647L - 1, "dx_s32 of 00 00 00 80 is -2147483648");
    CHECK(dx_s32(0) == 0x56781234L, "dx_s32 of a positive number is that number");
    CHECK(dx_has(0, 12) && !dx_has(0, 13) && dx_has(8, 4) && !dx_has(9, 4) && !dx_has(-1, 1),
          "dx_has: n bytes from off are in the file, or not");
    CHECK(!dx_has(4, -1) && dx_has(12, 0) && !dx_has(13, 0), "...a length below 0, or a place past the end, is not");
    CHECK(dx_u16(11) == 0x0080 && dx_u32(10) == 0x00008000UL, "a number cut by the end: the missing bytes count as 0");

    memset(edge, 0, sizeof edge);
    edge[DX_BUF - 2] = 0x11;
    edge[DX_BUF - 1] = 0x22;
    edge[DX_BUF] = 0x33;
    edge[DX_BUF + 1] = 0x44;
    p = t_make("EDGENUM.BIN", edge, sizeof edge);
    dx_open(p);
    CHECK(dx_u32(DX_BUF - 2) == 0x44332211UL && dx_u32be(DX_BUF - 2) == 0x11223344UL,
          "a number across the buffer's edge");
    CHECK(dx_u16(DX_BUF - 1) == 0x3322, "...and a 16-bit one");
    dx_close();
}

/* dx_read: many bytes at once, through the same piece. */
static void reading(void)
{
    unsigned char out[3 * DX_BUF];
    long i, reads;
    int ok = 1;
    dx_open(t_make_fn("READ.BIN", 2L * DX_BUF + 10, pattern));
    reads = dx_reads();
    CHECK(dx_read(DX_BUF - 5, out, DX_BUF) == DX_BUF && dx_reads() == reads + 2,
          "dx_read across a piece's edge: every byte, two reads");
    for (i = 0; i < DX_BUF; i++)
        if (out[i] != pattern(DX_BUF - 5 + i))
            ok = 0;
    CHECK(ok, "...the right bytes");
    CHECK(dx_read(2L * DX_BUF, out, 100) == 10 && out[9] == pattern(2L * DX_BUF + 9), "...at the end: what there is");
    CHECK(dx_read(-1, out, 5) == 0 && dx_read(2L * DX_BUF + 10, out, 5) == 0 && dx_read(0, out, 0) == 0,
          "...outside the file, or nothing asked: 0");
    dx_close();
}

void test_file(void)
{
    puts("FILE.C and BYTES.C");
    opening();
    buffer_edges();
    shrinking();
    numbers();
    reading();
}
