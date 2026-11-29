/* DX - the fields panel, and the colours of fields in the bytes.
 *
 * The panel is a window at the right, DX_PANEL_W columns wide, with a
 * TK_List of the fields FORMAT.C found: one row each, its name and its
 * value. While the keys are with the bytes, the panel lights the field
 * the cursor is in; with the keys in the panel (Tab), Up and Down choose
 * a field and Enter takes the cursor to its first byte.
 *
 * In the bytes, field 0 is drawn in one colour, field 1 in another,
 * field 2 in the first again, and so on: next to each other, two fields
 * never look like one. The two are TK's colours for marking data,
 * TK_A_MARK1 and TK_A_MARK2, which every theme makes plain on the
 * window's background.
 *
 * File > About the file is here too: it says what FORMAT.C found. */
#include <stdio.h>
#include <string.h>
#include "TK.H"
#include "DX.H"
#include "FORMAT.H"
#include "PICTURE.H"

static TK_List list;                   /* the panel's list: cur is the field lit */
static DX_PicInfo picture;             /* what PICTURE.C says of the file */
static int can_show;                   /* 1 if F9 shows it */

void dx_panel_reset(void)
{
    memset(&list, 0, sizeof list);
    list.n = dx_fields()->n;
    can_show = dx_pic_info(&picture) == 0;
}

int dx_panel_picture(void)
{
    return can_show;
}

/* Field i's colour: the two take turns, by i's last bit (i % 2). */
int dx_panel_colour(long off)
{
    int i = dx_field_at(off);
    if (i < 0)
        return -1;
    return tk_attr[i % 2 ? TK_A_MARK2 : TK_A_MARK1];
}

/* A row of the list: the name in 12 columns, then the value. TK_List
 * asks for each label as it draws, so one buffer does for all. */
static const char *label(int i, void *ctx)
{
    static char s[96];
    const DX_Field *x = &dx_fields()->f[i];
    (void)ctx;
    snprintf(s, sizeof s, "%-12.12s %s", x->name, x->value);
    return s;
}

void dx_panel_draw(int r, int c, int h, int w, int focus, long cursor)
{
    int i = dx_field_at(cursor);
    if (!focus && i >= 0)
        list.cur = i;
    tk_window(r, c, h, w, "Fields", focus);
    tk_window_foot(r, c, h, w, can_show ? "F9 shows the picture" : picture.brief);
    if (list.n > 0)
        tk_list_draw(&list, r + 1, c + 1, h - 2, w - 2, label, NULL, focus);
    else if (dx_format())
        tk_text(r + 2, c + 2, "This kind has no fields.", tk_attr[TK_A_TEXT], w - 4);
    else
        tk_text(r + 2, c + 2, "No kind DX knows.", tk_attr[TK_A_TEXT], w - 4);
}

int dx_panel_key(int k, long *go)
{
    int used = tk_list_key(&list, k);
    if (used == TK_CHOSEN)
        *go = dx_fields()->f[list.cur].off;
    return used;
}

/* The field lit in the list: its name, its whole value (the panel may
 * cut it), and where its bytes are. */
void dx_panel_status(char *out, int n)
{
    const DX_Field *x;
    out[0] = 0;
    if (list.n == 0)
        return;
    x = &dx_fields()->f[list.cur];
    snprintf(out, (size_t)n, "%s: %s  (at %lX, %ld %s)", x->name, x->value, (unsigned long)x->off, x->len,
             x->len == 1 ? "byte" : "bytes");
}

void dx_field_line(long off, char *out, int n)
{
    int i = dx_field_at(off);
    out[0] = 0;
    if (i >= 0)
        snprintf(out, (size_t)n, "%s: %s", dx_fields()->f[i].name, dx_fields()->f[i].value);
}

/* Line ends, in words, for About the file. */
static const char *line_ends(const DX_TextFacts *t)
{
    if (t->crlf && t->lf)
        return "some CR LF, some LF alone";
    if (t->crlf)
        return "CR LF";
    return t->lf ? "LF" : "none (one line)";
}

/* File > About the file: its name and size, its kind and why DX takes it
 * for one, and, for text, its lines. */
void dx_about_file(void)
{
    char msg[600], size[32];
    const DX_Format *f = dx_format();
    size_t n;
    if (!dx_is_open()) {
        tk_message("About the file", "No file is open.");
        return;
    }
    tk_commas(dx_size(), size);
    snprintf(msg, sizeof msg, "%s\n%s bytes.\n", dx_name(), size);
    n = strlen(msg);
    if (!f)
        snprintf(msg + n, sizeof msg - n, "Kind: not one DX knows, so it has no fields.");
    else
        snprintf(msg + n, sizeof msg - n, "Kind: %s. %s\n%s%sFields: %d.", f->name, f->why, dx_fields()->note,
                 dx_fields()->note[0] ? "\n" : "", dx_fields()->n);
    if (can_show || picture.brief[0]) {
        n = strlen(msg);
        snprintf(msg + n, sizeof msg - n, "\nPicture: %s", can_show ? "F9 shows it." : picture.why);
    }
    if (f == &dx_fmt_text) {
        DX_TextFacts t;
        dx_text_facts(&t);
        n = strlen(msg);
        snprintf(msg + n, sizeof msg - n, "\nLines: %ld. Longest: %ld bytes.\nLine ends: %s.", t.lines, t.longest,
                 line_ends(&t));
    }
    tk_message("About the file", msg);
}
