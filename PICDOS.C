/* DX - from text mode to graphics and back: the only file of DX's own
 * that knows the PC. On Linux, tests/PICHOST.C stands in for it.
 *
 * The screen is set by the video BIOS, interrupt 10h, called through
 * DPMI (__dpmi_int), as DJGPP's programs run in protected mode:
 *   AH=00h      set a VGA mode: 13h is 320 x 200, 256 colours, one byte a
 *               pixel at A0000h, which is all of it (64,000 bytes);
 *   AX=4F01h    ask the VESA BIOS about a mode: its size, and how its
 *               memory is reached;
 *   AX=4F02h    set a VESA mode: 101h is 640 x 480, 103h 800 x 600;
 *   AX=4F05h    move the window: a VESA mode's memory is more than the
 *               64 KB window at A0000h shows, so the program says which
 *               part of it the window shows ("banks");
 *   AH=0Fh, AX=4F03h   which mode is set now: the text mode to go back to.
 * The palette is set at the VGA's ports 3C8h and 3C9h: the first colour's
 * number, then red, green and blue, 0 to 63 each.
 *
 * Going in and back: TK gives its screen up with tk_screen_give (DOS's
 * own text mode, as for another program), and takes it again with
 * tk_screen_take, from whatever mode DX left: its size, colours, mouse,
 * and every cell drawn again. Between the two, TK still reads the keys,
 * and if DX crashes, TK sets the text mode again. */
#include <dpmi.h>
#include <go32.h>
#include <pc.h>
#include <string.h>
#include <sys/movedata.h>
#include "TK.H"
#include "DX.H"
#include "PICTURE.H"

static DX_Mode now;                    /* the graphics mode set */
static long gran, win, line;           /* the VESA mode's window step and size, and bytes a row */
static int bank = -1;                  /* the part of its memory the window shows now */

/* INT 10h with ax (and cx), answering into a buffer the BIOS can write:
 * DJGPP's transfer buffer __tb, below 1 MB, copied out with dosmemget.
 * Returns AX. */
static int bios(int ax, int bx, int cx, unsigned char *answer, int size)
{
    __dpmi_regs r;
    memset(&r, 0, sizeof r);
    r.x.ax = (unsigned short)ax;
    r.x.bx = (unsigned short)bx;
    r.x.cx = (unsigned short)cx;
    r.x.es = (unsigned short)(__tb >> 4);
    r.x.di = (unsigned short)(__tb & 15);
    __dpmi_int(0x10, &r);
    if (answer)
        dosmemget(__tb, size, answer);
    return r.x.ax;
}

static int word(const unsigned char *p) { return p[0] | p[1] << 8; }

/* INT 10h AX=1130h, BH=03h: where the BIOS keeps its 8 x 8 characters 0
 * to 127, answered in ES:BP (real mode). */
int dx_gfx_font(unsigned char font[128 * 8])
{
    __dpmi_regs r;
    memset(&r, 0, sizeof r);
    r.x.ax = 0x1130;
    r.h.bh = 3;
    __dpmi_int(0x10, &r);
    if (!r.x.es && !r.x.bp)
        return -1;
    dosmemget((unsigned long)r.x.es * 16 + r.x.bp, 128 * 8, font);
    return 0;
}

/* A VESA mode DX can draw in: there, a graphics mode, 8 bits a pixel,
 * packed (one byte a pixel), and a window at A000h that can be written.
 * In the BIOS's answer: 0 the attributes, 2 window A's, 4 the window's
 * step and 6 its size (in KB), 8 its segment, 16 the bytes a row, 18
 * and 20 the width and height, 25 the bits a pixel, 27 the memory's
 * kind. */
static int vesa_ok(int mode, DX_Mode *out)
{
    unsigned char m[256];
    if (bios(0x4F01, 0, mode, m, sizeof m) != 0x004F)
        return 0;
    if ((word(m) & 0x11) != 0x11 || m[25] != 8 || m[27] != 4 || (m[2] & 5) != 5 || word(m + 8) != 0xA000)
        return 0;
    /* What DX's drawing needs, as the BIOS says it: a window of at most
     * 64 KB, moved in steps no larger than it, and a size. A card that
     * says otherwise gets mode 13h. */
    if (word(m + 4) < 1 || word(m + 4) > word(m + 6) || word(m + 6) > 64 || word(m + 18) < 1 || word(m + 20) < 1
        || word(m + 16) < word(m + 18))
        return 0;
    out->mode = mode;
    out->w = word(m + 18);
    out->h = word(m + 20);
    return 1;
}

int dx_gfx_modes(DX_Mode *out, int max)
{
    int n = 0;
    if (max < 1)
        return 0;
    out[n].mode = 0x13;                /* every VGA has it */
    out[n].w = 320;
    out[n++].h = 200;
    if (n < max && vesa_ok(0x101, &out[n]))
        n++;
    if (n < max && vesa_ok(0x103, &out[n]))
        n++;
    return n;
}

static void palette(const unsigned char pal[768])
{
    int i;
    outportb(0x3C8, 0);
    for (i = 0; i < 768; i++)
        outportb(0x3C9, pal[i] >> 2);  /* the VGA's colours have 6 bits */
}

int dx_gfx_enter(const DX_Mode *m, const unsigned char pal[768])
{
    unsigned char info[256];
    tk_screen_give();
    if (m->mode == 0x13) {
        __dpmi_regs r;
        memset(&r, 0, sizeof r);
        r.x.ax = 0x0013;               /* AH=00h: set mode AL */
        __dpmi_int(0x10, &r);
    } else {
        if (bios(0x4F01, 0, m->mode, info, sizeof info) != 0x004F || bios(0x4F02, m->mode, 0, NULL, 0) != 0x004F) {
            tk_screen_take();
            return -1;
        }
        gran = word(info + 4) * 1024L;
        win = word(info + 6) * 1024L;
        line = word(info + 16);
        if (gran <= 0 || win <= 0 || line < m->w) {
            tk_screen_take();
            return -1;
        }
    }
    now = *m;
    bank = -1;
    palette(pal);
    return 0;
}

/* AX=4F05h, BX=0 (window A), DX the part of the screen's memory to show,
 * counted in steps of gran bytes. */
static void set_bank(int b)
{
    __dpmi_regs r;
    if (b == bank)
        return;
    memset(&r, 0, sizeof r);
    r.x.ax = 0x4F05;
    r.x.dx = (unsigned short)b;
    __dpmi_int(0x10, &r);
    bank = b;
}

/* Mode 13h: the frame is the screen's memory, byte for byte. A VESA
 * mode: each row starts at y x line in the screen's memory; the part of
 * it the window shows is chosen first, and a row that crosses the
 * window's end goes in two pieces. */
void dx_gfx_show(const unsigned char *frame)
{
    long y;
    if (now.mode == 0x13) {
        dosmemput(frame, 320 * 200, 0xA0000);
        return;
    }
    for (y = 0; y < now.h; y++) {
        long at = y * line, done = 0;
        while (done < now.w) {
            long b = (at + done) / gran, in = (at + done) - b * gran, n = now.w - done;
            if (n > win - in)
                n = win - in;
            set_bank((int)b);
            dosmemput(frame + y * now.w + done, n, 0xA0000 + in);
            done += n;
        }
    }
}

void dx_gfx_leave(void)
{
    tk_screen_take();                  /* from any mode: TK's text screen, all of it */
}
