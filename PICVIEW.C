/* DX - the picture view: which mode, which part, and the keys.
 *
 * The screen of a graphics mode is a frame of pixels, fw x fh, each a
 * colour number, as the picture is. Showing the picture is choosing, for
 * each pixel of the frame, a pixel of the picture: with a scale of s and
 * the picture's pixel ox, oy at the top left, the frame's pixel fx, fy
 * shows the picture's ox + fx x s, oy + fy x s. That is "nearest pixel":
 * a picture made smaller loses the pixels between, with no smoothing.
 *
 * Everything here is plain C but dx_picture, which uses TK for its
 * messages and keys, and PICDOS.C for the screen. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TK.H"
#include "DX.H"
#include "PICTURE.H"

int dx_pic_choose(const DX_Mode *modes, int n, long w, long h, int *scale)
{
    int i;
    long s = 1;
    if (n < 1 || modes[n - 1].w < 1 || modes[n - 1].h < 1)
        return -1;                     /* nothing to fit it in: the loop below would never end */
    for (i = 0; i < n; i++)
        if (w <= modes[i].w && h <= modes[i].h) {
            *scale = 1;
            return i;
        }
    /* None holds it: the largest, and the smallest s that makes it fit.
     * (w + s - 1) / s is w / s rounded up: the pixels it takes. */
    i = n - 1;
    while ((w + s - 1) / s > modes[i].w || (h + s - 1) / s > modes[i].h)
        s++;
    *scale = (int)s;
    return i;
}

/* The picture's size on the screen at the view's scale, and the margin
 * that puts it in the middle when it is smaller than the screen. */
static long shown(long size, int scale) { return (size + scale - 1) / scale; }
static long margin(long size, int scale, int room) { return shown(size, scale) < room ? (room - shown(size, scale)) / 2 : 0; }

/* Row by row: a row of the screen above or below the picture is all
 * background; in a row of it, the pixels are taken a step of scale apart,
 * starting at the margin. Working out the picture's row once a row, not
 * once a pixel, keeps this quick on a slow PC. */
void dx_pic_frame(const DX_View *v, const unsigned char *pix, int bg, unsigned char *frame)
{
    long mx = margin(v->w, v->scale, v->fw), my = margin(v->h, v->scale, v->fh);
    int fx, fy;
    for (fy = 0; fy < v->fh; fy++) {
        unsigned char *out = frame + (long)fy * v->fw;
        long py = v->oy + (fy - my) * v->scale, px = v->ox;
        const unsigned char *row;
        memset(out, bg, (size_t)v->fw);
        if (fy < my || py >= v->h)
            continue;
        row = pix + py * v->w;
        if (v->scale == 1) {           /* a pixel each: the row's part, copied whole */
            long n = v->w - px < v->fw - mx ? v->w - px : v->fw - mx;
            if (n > 0)
                memcpy(out + mx, row + px, (size_t)n);
            continue;
        }
        for (fx = (int)mx; fx < v->fw && px < v->w; fx++, px += v->scale)
            out[fx] = row[px];
    }
}

/* Keeps the top left inside the picture: no further right or down than
 * leaves a screen of it to show. */
static void clamp(DX_View *v)
{
    long xmax = v->w - (long)v->fw * v->scale, ymax = v->h - (long)v->fh * v->scale;
    if (v->ox > xmax)
        v->ox = xmax;
    if (v->oy > ymax)
        v->oy = ymax;
    if (v->ox < 0)
        v->ox = 0;
    if (v->oy < 0)
        v->oy = 0;
}

/* A new scale, keeping the picture's pixel in the middle of the screen
 * where it was. */
static void zoom(DX_View *v, int scale)
{
    long cx = v->ox + (long)v->fw * v->scale / 2, cy = v->oy + (long)v->fh * v->scale / 2;
    if (scale < 1 || scale > v->fit)
        return;
    v->scale = scale;
    v->ox = cx - (long)v->fw * scale / 2;
    v->oy = cy - (long)v->fh * scale / 2;
    clamp(v);
}

int dx_pic_key(DX_View *v, int k)
{
    long sx = (long)v->fw * v->scale, sy = (long)v->fh * v->scale;   /* a screen, in the picture's pixels */
    DX_View was = *v;                  /* to tell whether anything changed */
    switch (k) {
    case TK_ESC: case TK_ENTER: case TK_CTRL | 'C': return 0;
    case TK_LEFT: v->ox -= sx / 8; break;
    case TK_RIGHT: v->ox += sx / 8; break;
    case TK_UP: v->oy -= sy / 8; break;
    case TK_DOWN: v->oy += sy / 8; break;
    case TK_PGUP: v->oy -= sy; break;
    case TK_PGDN: v->oy += sy; break;
    case TK_HOME: v->ox = v->oy = 0; break;
    case TK_END: v->ox = v->w; break;
    case '+': case '=': zoom(v, v->scale - 1); break;
    case '-': zoom(v, v->scale + 1); break;
    }
    clamp(v);
    return v->ox != was.ox || v->oy != was.oy || v->scale != was.scale ? 1 : 2;
}

/* What can go wrong before the screen changes: said in a message, and
 * nothing else happens. */
static int cannot(const char *why)
{
    tk_message("Picture", why);
    return -1;
}

/* Says, over the screen, that the picture is being read: on a slow PC a
 * large one takes a while. */
static void reading(void)
{
    int w = 40, r = tk_rows / 2 - 2, c = (tk_cols - w) / 2;
    tk_paint();
    tk_frame(r, c, 5, w, "Picture");
    tk_text(r + 2, c + 3, "Reading the picture.", tk_attr[TK_A_DIALOG], w - 6);
    tk_show(0, 0, 0);
}

/* The picture into memory, the mode chosen, then the screen: left, drawn
 * after each key, and given back. Every way out frees what it took. */
/* Words in the frame's last ten rows, on the darkest colour, in the
 * brightest, in the BIOS's 8 x 8 characters: what the keys do. Below the
 * picture when it leaves room; over its last rows when it doesn't, and
 * then any key but Esc, Enter and Tab hides them, and the next shows
 * them again. */
static void caption(unsigned char *frame, int fw, int fh, const char *s, int bg, int fg)
{
    unsigned char font[128 * 8];
    int x, y, i;
    if (fh < 10 || dx_gfx_font(font) != 0)
        return;
    memset(frame + (long)(fh - 10) * fw, bg, (size_t)10 * fw);
    for (i = 0; s[i] && 4 + 8 * (i + 1) <= fw; i++)
        for (y = 0; y < 8; y++)
            for (x = 0; x < 8; x++)
                if (font[(s[i] & 0x7F) * 8 + y] & (0x80 >> x))
                    frame[(long)(fh - 9 + y) * fw + 4 + 8 * i + x] = (unsigned char)fg;
}

/* Are the frame's last ten rows below the picture (background only)? */
static int room_below(const DX_View *v)
{
    long my = margin(v->h, v->scale, v->fh), rows = (v->h - v->oy + v->scale - 1) / v->scale;
    return v->fh - my - rows >= 10;
}

int dx_picture(int from_ds)
{
    DX_PicInfo pi;
    DX_Mode modes[4];
    DX_View v;
    unsigned char pal[768], *pix = NULL, *frame = NULL;
    int n, m, bg, k = 1, key, leave = 0, words = 1;
    if (!dx_is_open() || dx_pic_info(&pi) != 0) {
        cannot(dx_is_open() ? pi.why : "No file is open.");
        return 0;
    }
    n = dx_gfx_modes(modes, 4);
    if (n < 1) {
        cannot("This display has no 256-colour mode DX knows.");
        return 0;
    }
    memset(&v, 0, sizeof v);
    m = dx_pic_choose(modes, n, pi.w, pi.h, &v.scale);
    if (m < 0) {
        cannot("This display has no 256-colour mode DX knows.");
        return 0;
    }
    reading();
    pix = malloc((size_t)(pi.w * pi.h));
    frame = malloc((size_t)modes[m].w * modes[m].h);
    if (!pix || !frame || dx_pic_decode(&pi, pix, pal) != 0)
        cannot("There is not enough memory for the picture.");
    else if (dx_gfx_enter(&modes[m], pal) != 0)
        cannot("The display could not set the graphics mode.");
    else {
        v.w = pi.w;
        v.h = pi.h;
        v.fw = modes[m].w;
        v.fh = modes[m].h;
        v.fit = v.scale;
        bg = dx_pic_dark(pal);
        do {                           /* drawn first, then again only when the view changes */
            if (k == 1) {
                dx_pic_frame(&v, pix, bg, frame);
                if (from_ds && (words || room_below(&v)))
                    caption(frame, v.fw, v.fh, "Esc Back    Tab The bytes", bg, dx_pic_light(pal));
                dx_gfx_show(frame);
            }
            key = tk_key();
            if (from_ds && key == TK_TAB)
                break;                 /* on to the bytes */
            if (from_ds && (key == TK_ESC || key == TK_ENTER))
                leave = 1;
            k = dx_pic_key(&v, key);
            if (from_ds && k && !room_below(&v)) {
                words = !words;        /* over the picture: any other key hides the words, the next shows them */
                k = 1;
            }
        } while (k != 0);
        dx_gfx_leave();
    }
    free(pix);
    free(frame);
    return leave;
}
