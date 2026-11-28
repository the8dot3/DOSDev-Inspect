/* DX - a DOS program: the MZ header, and the COFF header of a DJGPP
 * program after it.
 *
 * A DOS .EXE starts with "MZ" and a header of 14 numbers of 16 bits: 28
 * bytes. Two of them say how long the DOS part is, in pages of 512 bytes:
 * "pages" counts every page, and "last page" says how many bytes of the
 * last one are used (0: all 512). So the DOS part is
 *   (pages - 1) x 512 + last page    (or pages x 512 when last page is 0)
 * bytes. The header's sizes count paragraphs of 16 bytes: "2 x 16 bytes"
 * is a header of 32 bytes. A DJGPP program is a small DOS program (the stub, which starts
 * DPMI and loads the rest) followed by a COFF program for the 386, whose
 * header starts with the number 014C. DX looks there for it. */
#include <stdio.h>
#include "DX.H"
#include "FORMAT.H"

/* "MZ", or "ZM", which some old linkers wrote. */
static int match(void)
{
    return dx_is(0, "MZ") || dx_is(0, "ZM");
}

/* Where the DOS part ends, from pages and last page; 0 if pages is 0. */
static unsigned long dos_part(void)
{
    unsigned long pages = dx_u16(4), last = dx_u16(2);
    if (pages == 0)
        return 0;
    return (pages - 1) * 512 + (last ? last : 512);
}

/* The COFF file header: 20 bytes, at the end of the DOS part. */
static void coff(DX_Fields *fs, long at)
{
    char date[24];
    if (dx_u32(at + 4) == 0)
        snprintf(date, sizeof date, "0 (not given)");
    else
        dx_unix_date(dx_u32(at + 4), date, sizeof date);
    dx_add(fs, at, 2, "COFF magic", "%04X (i386)", dx_u16(at));
    dx_add(fs, at + 2, 2, "Sections", "%u", dx_u16(at + 2));
    dx_add(fs, at + 4, 4, "COFF time", "%s", date);
    dx_add(fs, at + 8, 4, "Symbols at", "%lu", dx_u32(at + 8));
    dx_add(fs, at + 12, 4, "Symbols", "%lu", dx_u32(at + 12));
    dx_add(fs, at + 16, 2, "Optional hdr", "%u bytes", dx_u16(at + 16));
    dx_add(fs, at + 18, 2, "COFF flags", "%04X", dx_u16(at + 18));
}

static void fields(DX_Fields *fs)
{
    unsigned long end = dos_part();
    dx_add_text(fs, 0, 2, "Signature");
    dx_add(fs, 2, 2, "Last page", "%u bytes", dx_u16(2));
    dx_add(fs, 4, 2, "Pages", "%u x 512 bytes", dx_u16(4));
    dx_add(fs, 6, 2, "Relocations", "%u", dx_u16(6));
    dx_add(fs, 8, 2, "Header size", "%u x 16 bytes", dx_u16(8));
    dx_add(fs, 10, 2, "Min memory", "%u x 16 bytes", dx_u16(10));
    dx_add(fs, 12, 2, "Max memory", "%u x 16 bytes", dx_u16(12));
    dx_add(fs, 14, 4, "SS:SP", "%04X:%04X", dx_u16(14), dx_u16(16));
    dx_add(fs, 18, 2, "Checksum", "%04X", dx_u16(18));
    dx_add(fs, 20, 4, "CS:IP", "%04X:%04X", dx_u16(22), dx_u16(20));
    dx_add(fs, 24, 2, "Reloc table", "at %u", dx_u16(24));
    dx_add(fs, 26, 2, "Overlay", "%u", dx_u16(26));
    /* end is at most 65535 x 512, so it fits in a long, and is compared
     * with the size before it is used as an offset. A DOS part that ends
     * inside the 28-byte header can't be followed by anything. */
    if (end >= 28 && end <= (unsigned long)dx_size() && dx_has((long)end, 20) && dx_u16((long)end) == 0x014C) {
        coff(fs, (long)end);
        snprintf(fs->note, sizeof fs->note, "A DJGPP program: a COFF header follows the DOS part, at %lu.", end);
    } else
        snprintf(fs->note, sizeof fs->note, "A DOS program; no COFF header follows its DOS part (%lu bytes).", end);
}

const DX_Format dx_fmt_mz = {
    "DOS program (MZ)", "It starts with MZ, the mark of a DOS program.", match, fields
};
