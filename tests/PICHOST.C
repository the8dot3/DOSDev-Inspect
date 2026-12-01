/* The stand-in for PICDOS.C on Linux: a display with the three modes DX
 * uses, that keeps what DX asked of it, so a test can look at the mode,
 * the palette and the last frame drawn. As PICDOS.C does, it gives TK's
 * screen up and takes it back with tk_screen_give and tk_screen_take. */
#include <stdlib.h>
#include <string.h>
#include "TESTS.H"

int t_gfx_enters, t_gfx_leaves, t_gfx_shows, t_gfx_fail, t_gfx_nmodes = 3;
DX_Mode t_gfx_mode, t_gfx_list[4] = { { 0x13, 320, 200 }, { 0x101, 640, 480 }, { 0x103, 800, 600 } };
unsigned char t_gfx_pal[768], *t_gfx_frame;

void t_gfx_reset(void)
{
    t_gfx_enters = t_gfx_leaves = t_gfx_shows = t_gfx_fail = 0;
    t_gfx_nmodes = 3;
    memset(&t_gfx_mode, 0, sizeof t_gfx_mode);
    free(t_gfx_frame);
    t_gfx_frame = NULL;
}

int dx_gfx_modes(DX_Mode *out, int max)
{
    int i;
    for (i = 0; i < t_gfx_nmodes && i < max; i++)
        out[i] = t_gfx_list[i];
    return i;
}

int dx_gfx_enter(const DX_Mode *m, const unsigned char pal[768])
{
    tk_screen_give();                  /* as PICDOS.C: given first, then the mode tried */
    if (t_gfx_fail) {
        t_gfx_fail = 0;
        tk_screen_take();              /* ...and taken back when it fails */
        return -1;
    }
    t_gfx_enters++;
    t_gfx_mode = *m;
    memcpy(t_gfx_pal, pal, 768);
    free(t_gfx_frame);
    t_gfx_frame = calloc((size_t)m->w * m->h, 1);
    return 0;
}

void dx_gfx_show(const unsigned char *frame)
{
    t_gfx_shows++;
    if (t_gfx_frame)
        memcpy(t_gfx_frame, frame, (size_t)t_gfx_mode.w * t_gfx_mode.h);
}

/* A stand-in for the BIOS's characters: a space is empty, any other
 * character a box (all eight rows lit but the last). */
int dx_gfx_font(unsigned char font[128 * 8])
{
    int c;
    memset(font, 0, 128 * 8);
    for (c = 33; c < 128; c++)
        memset(font + c * 8, 0xFE, 7);
    return 0;
}

void dx_gfx_leave(void)
{
    t_gfx_leaves++;
    tk_screen_take();
}
