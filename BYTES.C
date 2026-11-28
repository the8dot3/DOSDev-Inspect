/* DX - numbers from bytes: little end first, and big end first.
 *
 * A byte holds 0 to 255. A bigger number is kept in several bytes, and a
 * file format must say in which order. The PC keeps the little end first:
 * the number 0x1234 is the two bytes 34 12. PNG files, and the networks
 * they came from, keep the big end first: 12 34.
 *
 * To build a number, each byte is moved to its place with a shift, and
 * the places are put together with |. In 0x12345678, the byte 0x12 is
 * worth 0x12 << 24, 0x34 is worth 0x34 << 16, and so on.
 *
 * The bytes come from dx_byte (FILE.C), one at a time, so a number that
 * crosses the edge of DX's buffer, or the end of the file, needs no care
 * here: a byte outside the file is -1, and counts as 0. */
#include "DX.H"

/* The byte at off as a number to shift: 0 for a byte outside the file.
 * It is unsigned long, 32 bits or more, before any shift: shifting an int
 * 24 places could reach its sign bit, which C does not allow. */
static unsigned long b(long off)
{
    int v = dx_byte(off);
    return v < 0 ? 0UL : (unsigned long)v;
}

/* 1 if off to off + n - 1 are all inside the file. Written as
 * off <= size - n, not off + n <= size: off + n could be more than a long
 * can hold, when a header gives a wild length; size - n cannot. */
int dx_has(long off, long n)
{
    return off >= 0 && n >= 0 && n <= dx_size() && off <= dx_size() - n;
}

/* Two bytes, the little end first: 34 12 is 0x1234. */
unsigned int dx_u16(long off)
{
    return (unsigned int)(b(off) | b(off + 1) << 8);
}

/* Four bytes, the little end first: 78 56 34 12 is 0x12345678. */
unsigned long dx_u32(long off)
{
    return b(off) | b(off + 1) << 8 | b(off + 2) << 16 | b(off + 3) << 24;
}

/* Two bytes, the big end first: 12 34 is 0x1234. */
unsigned int dx_u16be(long off)
{
    return (unsigned int)(b(off) << 8 | b(off + 1));
}

/* Four bytes, the big end first: 12 34 56 78 is 0x12345678. */
unsigned long dx_u32be(long off)
{
    return b(off) << 24 | b(off + 1) << 16 | b(off + 2) << 8 | b(off + 3);
}

/* Four bytes, little end first, as a signed number: the top bit counts
 * -2147483648 instead of +2147483648 (two's complement). Converting an
 * unsigned number too big for a long into a long is not defined the same
 * by every compiler, so the top half is worked out by hand: 0xFFFFFFFF is
 * -1, 0x80000000 is -2147483648. */
long dx_s32(long off)
{
    unsigned long u = dx_u32(off) & 0xFFFFFFFFUL;
    if (u < 0x80000000UL)
        return (long)u;
    return -(long)(0xFFFFFFFFUL - u) - 1;
}
