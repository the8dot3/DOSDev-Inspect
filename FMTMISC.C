/* DX - a WAV sound, and text.
 *
 * A WAV file is a RIFF file: "RIFF", a size, "WAVE", then chunks. Each
 * chunk is 4 letters that name it, a 32-bit size, and that many bytes
 * (and one more if the size is odd, so the next chunk starts on an even
 * offset). DX walks the chunks, at most 8 of them, and shows the "fmt "
 * chunk's fields: how the sound is kept.
 *
 * Text has no header. DX takes a file for text when its first 4096
 * bytes have no byte below 32 but tab, line feed, form feed, carriage
 * return and Ctrl+Z (DOS's old end-of-text mark). */
#include <stdio.h>
#include <string.h>
#include "DX.H"
#include "FORMAT.H"

/* ---- WAV ------------------------------------------------------------------------------ */

static int wav_match(void)
{
    return dx_is(0, "RIFF") && dx_is(8, "WAVE");
}

static const char *wav_format(unsigned f)
{
    switch (f) {
    case 1: return "PCM";
    case 3: return "float";
    case 0xFFFE: return "extended";
    default: return "not one DX knows";
    }
}

/* The "fmt " chunk's fields, from where its bytes start. */
static void wav_fmt(DX_Fields *fs, long at)
{
    dx_add(fs, at, 2, "Format", "%u (%s)", dx_u16(at), wav_format(dx_u16(at)));
    dx_add(fs, at + 2, 2, "Channels", "%u", dx_u16(at + 2));
    dx_add(fs, at + 4, 4, "Rate", "%lu a second", dx_u32(at + 4));
    dx_add(fs, at + 8, 4, "Byte rate", "%lu a second", dx_u32(at + 8));
    dx_add(fs, at + 12, 2, "Block", "%u bytes", dx_u16(at + 12));
    dx_add(fs, at + 14, 2, "Bits", "%u", dx_u16(at + 14));
}

/* From offset 12, chunk after chunk. A chunk's size is compared with what
 * is left of the file before the next offset is worked out: a size of
 * 4 GB would carry the offset past what a long holds. */
static void wav_chunks(DX_Fields *fs)
{
    long at = 12;
    int count;
    for (count = 0; count < 8 && dx_has(at, 8); count++) {
        char id[8];
        unsigned long size = dx_u32(at + 4);
        unsigned long left = (unsigned long)(dx_size() - at - 8);
        dx_bytes_text(at, 4, id, sizeof id);
        dx_add(fs, at, 4, "Chunk", "'%s'", id);
        dx_add(fs, at + 4, 4, "Size", "%lu", size);
        if (size > left) {
            snprintf(fs->note, sizeof fs->note, "The chunk '%s' at %ld claims more than the file holds.", id, at);
            return;
        }
        if (dx_is(at, "fmt ") && size >= 16)
            wav_fmt(fs, at + 8);
        at += 8 + (long)size;          /* size <= left: at stays inside the file */
        if (size & 1) {                /* an odd size: one byte more, if the file has it */
            if (at >= dx_size())
                return;
            at++;
        }
    }
}

static void wav_fields(DX_Fields *fs)
{
    unsigned long size = dx_u32(4);
    char extra[48] = "";
    if (size != (unsigned long)(dx_size() - 8))
        snprintf(extra, sizeof extra, " (the file has %ld after it)", dx_size() - 8);
    dx_add(fs, 0, 4, "Signature", "RIFF");
    dx_add(fs, 4, 4, "RIFF size", "%lu%s", size, extra);
    dx_add(fs, 8, 4, "Form", "WAVE");
    wav_chunks(fs);
}

const DX_Format dx_fmt_wav = {
    "WAV sound", "It starts with RIFF, and WAVE at 8.", wav_match, wav_fields
};

/* ---- text ----------------------------------------------------------------------------- */

/* 1 if b may be in a text: printable, or tab, LF, form feed, CR, Ctrl+Z.
 * Bytes from 128 up are letters and lines in DOS's code page 437. */
static int texty(int b)
{
    return b >= 32 || b == 9 || b == 10 || b == 12 || b == 13 || b == 26;
}

/* How many bytes at the start a text check looks at. */
#define TEXT_CHECK 4096

static int text_match(void)
{
    long i, n = dx_size() < TEXT_CHECK ? dx_size() : TEXT_CHECK;
    if (n == 0)
        return 0;
    for (i = 0; i < n; i++)
        if (!texty(dx_byte(i)))
            return 0;
    return 1;
}

static void text_fields(DX_Fields *fs)
{
    (void)fs;                          /* text has no header: no fields */
}

const DX_Format dx_fmt_text = {
    "Text", "Its first 4096 bytes (or all, if fewer) are text: no control bytes but tab, line ends, form feed "
    "and Ctrl+Z.",
    text_match, text_fields
};

/* The whole file, byte by byte: lines, the longest (without its CR LF or
 * LF), and how many lines end CR LF and how many LF alone. A last line
 * with no line end counts as a line too. */
void dx_text_facts(DX_TextFacts *t)
{
    long off, len = 0;
    int prev = -1;
    memset(t, 0, sizeof *t);
    for (off = 0; off < dx_size(); off++) {
        int b = dx_byte(off);
        if (b == 10) {
            t->lines++;
            if (prev == 13) {
                t->crlf++;
                len--;                 /* the CR was counted: it is not part of the line */
            } else
                t->lf++;
            if (len > t->longest)
                t->longest = len;
            len = 0;
        } else
            len++;
        prev = b;
    }
    if (len > 0) {
        t->lines++;
        if (len > t->longest)
            t->longest = len;
    }
}
