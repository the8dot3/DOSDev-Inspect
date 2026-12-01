/* DX - pictures: reading BMP and PCX pixels, and showing them.
 *
 * Three parts, each in its own files:
 *   PICTURE.C, PICBMP.C, PICPCX.C   plain C: from a file's bytes to a
 *       picture in memory, one byte a pixel (a colour number, 0 to 255,
 *       top row first) and a palette of 256 colours;
 *   PICVIEW.C   plain C, and TK's keys: which graphics mode, which part of
 *       the picture is on the screen, and the loop of F9;
 *   PICDOS.C    the only one that knows the PC: graphics modes, the
 *       palette, the screen's memory. On Linux, tests/PICHOST.C stands in
 *       for it. */
#ifndef PICTURE_H
#define PICTURE_H

/* The largest picture DX shows: one byte a pixel must fit in memory. */
#define DX_PIC_SIDE 4096L
#define DX_PIC_PIXELS 4194304L         /* 2048 x 2048, or 4096 x 1024 ... */

enum { DX_PIC_BMP = 1, DX_PIC_PCX };

/* What the header says, as the decoders need it. */
typedef struct {
    int kind;                          /* DX_PIC_BMP or DX_PIC_PCX */
    long w, h;                         /* the size in pixels */
    int bits;                          /* bits a pixel in a plane: 1, 4, 8, 24, 32 */
    int planes;                        /* PCX: 1, 3 or 4; BMP: 1 */
    int rle;                           /* 1 if the pixels are run-length coded */
    int top_down;                      /* BMP: 1 when the top row is stored first */
    long data;                         /* where the pixels start in the file */
    long line;                         /* the bytes of one stored row (of all its planes) */
    long pal;                          /* where the palette starts, or -1 for none */
    int pal_n;                         /* its colours */
    int pal_step;                      /* bytes a colour: 4 (BMP), 3 (old BMP, PCX) */
    int cube;                          /* 1: the colours are made with DX's fixed palette */
    char why[160];                     /* when it can't be shown: why */
    char brief[48];                    /* ...in a few words, for the panel */
} DX_PicInfo;

/* ---- PICTURE.C ---------------------------------------------------------------------- */
/* Reads the open file's header. 0 if the picture can be shown, or -1 with
 * why and brief saying why not. */
int  dx_pic_info(DX_PicInfo *p);
/* Fills pix (p->w x p->h bytes, top row first) and pal (256 colours, red,
 * green, blue, 0 to 255 each). Pixels the file does not hold (cut short)
 * are blank: the palette's darkest colour. Returns 0, or -1 if memory
 * ran out. */
int  dx_pic_decode(const DX_PicInfo *p, unsigned char *pix, unsigned char pal[768]);
/* DX's fixed palette, for pictures of 24 and 32 bits: a cube of 6 x 6 x 6
 * colours (0 to 215) and 40 greys (216 to 255). */
void dx_pic_cube(unsigned char pal[768]);
int  dx_pic_nearest(int r, int g, int b);   /* the colour of the cube nearest r, g, b */
/* The same, quickly, for the loops that make every pixel of a picture:
 * two tables of 256 (PICTURE.C) in place of divisions, and no call, as
 * "static inline" lets the compiler put the body where it is used. A
 * test checks it gives dx_pic_nearest's colour for every colour. */
extern const unsigned char dx_pic_step[256], dx_pic_grey[256];
static inline int dx_pic_near(int r, int g, int b)
{
    int hi = r > g ? r : g, lo = r < g ? r : g;
    if (b > hi)
        hi = b;
    if (b < lo)
        lo = b;
    if (hi - lo < 24)
        return dx_pic_grey[(r + g + b) / 3];
    return dx_pic_step[r] * 36 + dx_pic_step[g] * 6 + dx_pic_step[b];
}
/* The colour of pal nearest black: the picture's background. */
int  dx_pic_dark(const unsigned char pal[768]);
void dx_pic_blank(const DX_PicInfo *p, unsigned char *pix, const unsigned char pal[768]);

/* ---- PICBMP.C, PICPCX.C: each kind's two halves -------------------------------------- */
int  dx_bmp_info(DX_PicInfo *p);
int  dx_bmp_decode(const DX_PicInfo *p, unsigned char *pix, unsigned char pal[768]);
int  dx_pcx_info(DX_PicInfo *p);
int  dx_pcx_decode(const DX_PicInfo *p, unsigned char *pix, unsigned char pal[768]);

/* ---- PICVIEW.C ------------------------------------------------------------------------ */
/* A graphics mode: its number for the BIOS, and its size. */
typedef struct { int mode; int w, h; } DX_Mode;
/* Which part of the picture is shown, and how small. */
typedef struct {
    long w, h;                         /* the picture */
    int fw, fh;                        /* the screen, in pixels */
    int scale;                         /* 1: a pixel each; 2: every second ... */
    int fit;                           /* the scale that shows it whole */
    long ox, oy;                       /* the picture's pixel at the screen's top left */
} DX_View;
/* The smallest of n modes (smallest first) that holds a w x h picture,
 * or else the last, with the whole-number step down (*scale) that makes
 * it fit. Returns the mode's place in modes, or -1 if there is none, or
 * the last has no size. */
int  dx_pic_choose(const DX_Mode *modes, int n, long w, long h, int *scale);
/* The screen's pixels (fw x fh) from the view: nearest pixel, the
 * picture in the middle when it is smaller than the screen, bg around. */
void dx_pic_frame(const DX_View *v, const unsigned char *pix, int bg, unsigned char *frame);
/* A key in the picture: the arrows, PgUp, PgDn, Home, End move; + (or
 * =) and - zoom in and out. Returns 0 for Esc, Enter or Ctrl+C (the
 * end), 1 if the view changed (draw it again), 2 if it did not. */
int  dx_pic_key(DX_View *v, int k);
/* View > Picture (F9): shows the open file's picture, and comes back.
 * With from_ds (DX /SHOW NAME: DS started DX on a picture), the
 * picture's last rows say "Esc Back  Tab The bytes"; Esc or Enter then
 * returns 1 (leave DX: back to DS) and Tab 0 (on to the bytes). Without
 * it, Esc or Enter come back to DX: 0. */
int  dx_picture(int from_ds);
int  dx_pic_light(const unsigned char pal[768]);   /* the brightest colour, by red + green + blue */

/* ---- PICDOS.C (tests/PICHOST.C on Linux) ----------------------------------------------- */
int  dx_gfx_modes(DX_Mode *out, int max);    /* the modes the display has, smallest first */
/* Gives TK's text screen up (tk_screen_give) and sets mode m, with the
 * palette. 0, or -1 (then TK's screen is back, as it was). */
int  dx_gfx_enter(const DX_Mode *m, const unsigned char pal[768]);
void dx_gfx_show(const unsigned char *frame);   /* the frame (m->w x m->h) to the screen */
void dx_gfx_leave(void);               /* the text screen back, as TK had it (tk_screen_take) */
/* The BIOS's 8 x 8 characters 0 to 127 (8 bytes each, a row a byte, the
 * left dot the high bit), for words drawn on a picture. 0, or -1. */
int  dx_gfx_font(unsigned char font[128 * 8]);

#endif
