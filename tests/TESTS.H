/* What DX's tests share: TK's test helpers (CHECK, the scripted keys,
 * the stand-in screen), DX's own calls, and a way to make a file for a
 * test to open. Each tests/T*.C file holds the tests of one lesson;
 * DXTEST.C runs them all. */
#ifndef TESTS_H
#define TESTS_H

#include "TKTEST.H"
#include "DX.H"

/* Makes the file D:\NAME (on the host: WORK/D/NAME) holding n bytes,
 * and returns its DOS path, "D:\NAME", in a buffer of its own for each
 * of the last 8 calls. */
const char *t_make(const char *name, const void *bytes, long n);
/* The same, with byte i of the file given by byte_at(i). */
const char *t_make_fn(const char *name, long n, int (*byte_at)(long i));
/* The host's path of a DOS path, for a test that changes a file. */
const char *t_host_path(const char *dos);
/* How many files this process has open now (Linux: /proc/self/fd). */
int t_open_files(void);

void test_file(void);                  /* TFILE.C: FILE.C and BYTES.C */
void test_hex(void);                   /* THEX.C: HEXVIEW.C and GOTO.C */
void test_text(void);                  /* TTEXT.C: TEXTVIEW.C and FIND.C */
void test_formats(void);               /* TFORMAT.C: FORMAT.C and the formats */
void test_pictures(void);              /* TPIC.C: the pictures, and F9 */
void test_main(void);                  /* TMAIN.C: DX on the screen */

int dx_main(int argc, char **argv);

/* tests/PICHOST.C, the stand-in for PICDOS.C: what DX asked of the
 * graphics screen. t_gfx_reset forgets it; t_gfx_fail makes the next
 * dx_gfx_enter fail. */
#include "PICTURE.H"
extern int t_gfx_enters, t_gfx_leaves, t_gfx_shows, t_gfx_fail, t_gfx_nmodes;
extern DX_Mode t_gfx_mode, t_gfx_list[4];
extern unsigned char t_gfx_pal[768], *t_gfx_frame;
void t_gfx_reset(void);    /* MAIN.C's main, renamed (tests/run.sh) */

#endif
