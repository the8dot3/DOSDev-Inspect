/* DX - the kinds of file DX knows, as a table of structs with function
 * pointers. Each kind is a DX_Format: its name, why DX takes a file for
 * one, a function that looks at the first bytes and says yes or no
 * (match), and one that lists the fields of the header (fields). FORMAT.C
 * holds the table and tries each in turn; FMTEXE.C, FMTPIC.C, FMTARC.C and
 * FMTMISC.C hold the kinds, by family. To add one: write its two
 * functions and its DX_Format in one of those files (or a new one), name
 * it below, and add it to the table in FORMAT.C. */
#ifndef FORMAT_H
#define FORMAT_H

/* One field of a header: where its bytes are, its name, and its value
 * as text. */
typedef struct {
    long off, len;
    char name[16];
    char value[64];
} DX_Field;

/* The fields of one file, and a sentence about it as a whole. */
#define DX_FIELDS 48
typedef struct {
    DX_Field f[DX_FIELDS];
    int n;
    char note[96];                     /* "" or a sentence for About the file */
} DX_Fields;

typedef struct {
    const char *name;                  /* "BMP picture" */
    const char *why;                   /* "It starts with BM, and ..." */
    int  (*match)(void);               /* 1 if the open file looks like one */
    void (*fields)(DX_Fields *out);    /* adds its fields to out */
} DX_Format;

/* The kinds, in the order the table tries them. */
extern const DX_Format dx_fmt_mz;      /* FMTEXE.C */
extern const DX_Format dx_fmt_sprite, dx_fmt_bmp, dx_fmt_pcx, dx_fmt_gif, dx_fmt_png;   /* FMTPIC.C */
extern const DX_Format dx_fmt_zip, dx_fmt_gzip, dx_fmt_tar;             /* FMTARC.C */
extern const DX_Format dx_fmt_wav, dx_fmt_text;                          /* FMTMISC.C */

/* ---- FORMAT.C ----------------------------------------------------------------------- */
/* Finds the open file's kind and its fields: after every dx_open. */
void dx_format_load(void);
const DX_Format *dx_format(void);      /* the kind found, or NULL for none */
const DX_Fields *dx_fields(void);      /* its fields (none for no kind) */
int  dx_field_at(long off);            /* the number of the field that holds off, or -1 */

/* For the kinds' own files. dx_add adds a field, its value written as
 * printf writes it. A field that starts outside the file, or before the
 * last one added ends, is left out; one that runs past the end is cut at
 * the end, and its value says so instead, as its number would be made of
 * bytes that are not there. */
void dx_add(DX_Fields *fs, long off, long len, const char *name, const char *fmt, ...);
/* A field of len bytes of text at off (dx_bytes_text), "(empty)" when it
 * has none: a value is never "". */
void dx_add_text(DX_Fields *fs, long off, long len, const char *name);
int  dx_is(long off, const char *s);   /* 1 if the bytes at off are the characters of s */
/* Up to n bytes from off as text, into out (max bytes): stops at a 0
 * byte or the file's end; bytes that are not printable are dots; "..."
 * when it is cut at max. */
void dx_bytes_text(long off, long n, char *out, int max);
/* Seconds since 1970-01-01 00:00 (UTC) as "2026-11-28 17:45:00". */
void dx_unix_date(unsigned long t, char *out, int max);

/* ---- FMTMISC.C: what About the file says of a text ------------------------------------ */
typedef struct { long lines, longest, crlf, lf; } DX_TextFacts;
void dx_text_facts(DX_TextFacts *t);

#endif
