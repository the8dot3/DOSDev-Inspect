/* DX - the DOSDev file inspector: the types and calls DX's files share.
 * Each .C file is one part of DX, and one lesson of TOUR.md. */
#ifndef DX_H
#define DX_H

#define DX_VERSION "0.1"

/* ==== the file (FILE.C) =========================================================== */
/* DX keeps one file open, for reading only, and one piece of it in
 * memory: DX_BUF bytes. Everything else asks for bytes by offset (their
 * place in the file, from 0), and FILE.C reads the piece that holds
 * them. Offsets and sizes are long: 32 bits in DJGPP, so files up to
 * 2 GB less one byte. */
#define DX_BUF 4096

int  dx_open(const char *path);        /* 0, or -1 (the file open before stays open) */
void dx_close(void);                   /* safe when nothing is open */
int  dx_is_open(void);
long dx_size(void);                    /* the size when it was opened; 0 when none is */
const char *dx_name(void);             /* its path, as given; "" when none is open */
/* The byte at off (0 to 255), or -1 if off is outside the file or the
 * byte can't be read (the file shrank, or the disk failed). */
int  dx_byte(long off);
int  dx_failed(void);                  /* 1 if a read failed since the file was opened */
long dx_reads(void);                   /* how many times a piece was read, ever: for the tests */

/* ==== numbers from bytes (BYTES.C) ================================================= */
/* A byte outside the file counts as 0 in these; dx_has says whether all
 * the bytes are there. "le": little end first, as on the PC; "be": big
 * end first, as in PNG files. */
int dx_has(long off, long n);          /* 1 if the n bytes from off are all inside the file */
unsigned int  dx_u16(long off);
unsigned long dx_u32(long off);
unsigned int  dx_u16be(long off);
unsigned long dx_u32be(long off);
long dx_s32(long off);                 /* dx_u32, read as a signed number */

#endif
