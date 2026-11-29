/* DX - pictures: which kind, and DX's fixed palette.
 *
 * A picture on a 256-colour screen is one byte a pixel: a colour number,
 * and a palette that says, for each number, how much red, green and blue
 * it is. BMP and PCX files of 8 bits or fewer a pixel come with such a
 * palette. Files of 24 or 32 bits give each pixel's red, green and blue
 * itself, and a screen of 256 colours can't show them all: DX gives each
 * pixel the nearest of a fixed palette instead.
 *
 * The fixed palette is a cube: 6 steps of red, 6 of green and 6 of blue
 * (0, 51, 102, 153, 204, 255), 216 colours, numbered red x 36 + green x 6
 * + blue. The other 40 numbers are greys, as greys are where a cube of 6
 * steps looks worst. There is no dithering: each pixel is the nearest
 * colour, alone, so smooth shading shows bands. */
#include <string.h>
#include "DX.H"
#include "FORMAT.H"                    /* dx_is */
#include "PICTURE.H"

int dx_pic_info(DX_PicInfo *p)
{
    memset(p, 0, sizeof *p);
    if (dx_is(0, "BM"))
        return dx_bmp_info(p);
    if (dx_byte(0) == 0x0A)
        return dx_pcx_info(p);
    strcpy(p->why, dx_is(0, "GIF8") ? "GIF pictures are not shown in DX 0.2."
                                    : "DX shows BMP and PCX pictures, and this is neither.");
    strcpy(p->brief, dx_is(0, "GIF8") ? "GIF is not shown" : "");
    return -1;
}

/* Each kind reads its palette, makes the picture blank with
 * dx_pic_blank, then fills in the pixels the file holds: what a file cut
 * short does not hold stays blank. */
int dx_pic_decode(const DX_PicInfo *p, unsigned char *pix, unsigned char pal[768])
{
    memset(pal, 0, 768);
    if (p->kind == DX_PIC_BMP)
        return dx_bmp_decode(p, pix, pal);
    return dx_pcx_decode(p, pix, pal);
}

/* Blank is the palette's darkest colour, so a part that is missing looks
 * like the background around the picture, not like colour 0, which may
 * be anything (red, in a picture that starts with red). */
void dx_pic_blank(const DX_PicInfo *p, unsigned char *pix, const unsigned char pal[768])
{
    memset(pix, dx_pic_dark(pal), (size_t)(p->w * p->h));
}

void dx_pic_cube(unsigned char pal[768])
{
    int i;
    for (i = 0; i < 216; i++) {
        pal[3 * i] = (unsigned char)(i / 36 * 51);
        pal[3 * i + 1] = (unsigned char)(i / 6 % 6 * 51);
        pal[3 * i + 2] = (unsigned char)(i % 6 * 51);
    }
    for (i = 0; i < 40; i++)           /* greys from 0 to 255 in 39 steps */
        memset(pal + 3 * (216 + i), i * 255 / 39, 3);
}

/* A colour whose red, green and blue are near each other is a grey: the
 * nearest of the 40. Any other is the cube's nearest: (v + 25) / 51
 * rounds 0..255 to the nearest of 6 steps. */
int dx_pic_nearest(int r, int g, int b)
{
    int hi = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int lo = r < g ? (r < b ? r : b) : (g < b ? g : b);
    if (hi - lo < 24)
        return 216 + ((r + g + b) / 3 * 39 + 127) / 255;
    return (r + 25) / 51 * 36 + (g + 25) / 51 * 6 + (b + 25) / 51;
}

/* dx_pic_nearest for a 24-bit pixel, through a table: each of red,
 * green and blue cut to 5 bits (32 steps), so 32 x 32 x 32 = 32768
 * colours, each worked out once, the first time. A picture of a million
 * pixels then costs a million look-ups, not a million searches: on a
 * slow PC that is seconds saved. */
int dx_pic_quick(int r, int g, int b)
{
    static unsigned char table[32768];
    static int made;
    if (!made) {
        int i;
        for (i = 0; i < 32768; i++)    /* i is 5 bits of red, of green, of blue: rrrrrgggggbbbbb */
            table[i] = (unsigned char)dx_pic_nearest((i >> 10) * 255 / 31, (i >> 5 & 31) * 255 / 31, (i & 31) * 255 / 31);
        made = 1;
    }
    return table[(r >> 3) << 10 | (g >> 3) << 5 | b >> 3];
}

/* The darkest colour: the smallest red + green + blue. */
int dx_pic_dark(const unsigned char pal[768])
{
    int i, best = 0, low = 3 * 255 + 1;
    for (i = 0; i < 256; i++) {
        int sum = pal[3 * i] + pal[3 * i + 1] + pal[3 * i + 2];
        if (sum < low) {
            low = sum;
            best = i;
        }
    }
    return best;
}
