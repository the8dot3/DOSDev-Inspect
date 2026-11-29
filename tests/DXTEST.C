/* DX's host tests: runs every group of tests, and prints the totals.
 *   dxtest WORKDIR
 * WORKDIR is an empty folder for the files the tests make. Drive D: is
 * WORKDIR/D, as TK's stand-in platform maps drives to folders. */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "TESTS.H"

static char work[200];

/* WORK/D/NAME is written with n bytes, each from byte_at (or from
 * bytes, when byte_at is NULL). Returns "D:\NAME". */
static const char *make(const char *name, const unsigned char *bytes, long n, int (*byte_at)(long i))
{
    static char dos[8][64];
    static int next;
    char host[400];
    FILE *f;
    long i;
    char *out = dos[next];
    next = (next + 1) % 8;
    snprintf(host, sizeof host, "%s/D/%s", work, name);
    f = fopen(host, "wb");
    if (!f) {
        perror(host);
        exit(2);
    }
    for (i = 0; i < n; i++)
        fputc(byte_at ? byte_at(i) : bytes[i], f);
    fclose(f);
    snprintf(out, 64, "D:\\%s", name);
    return out;
}

const char *t_make(const char *name, const void *bytes, long n)
{
    return make(name, bytes, n, NULL);
}

const char *t_make_fn(const char *name, long n, int (*byte_at)(long i))
{
    return make(name, NULL, n, byte_at);
}

const char *t_host_path(const char *dos)
{
    static char p[400];
    if (t_host(dos, p, sizeof p))
        return "";
    return p;
}

int t_open_files(void)
{
    DIR *d = opendir("/proc/self/fd");
    int n = 0;
    if (!d)
        return -1;
    while (readdir(d))
        n++;
    closedir(d);
    return n;
}

int main(int argc, char **argv)
{
    char d[300];
    setvbuf(stdout, NULL, _IOLBF, 0);
    snprintf(work, sizeof work, "%s", argc > 1 ? argv[1] : "/tmp/dxtest");
    mkdir(work, 0755);
    snprintf(d, sizeof d, "%s/D", work);
    mkdir(d, 0755);
    snprintf(t_root, sizeof t_root, "%s", work);
    unsetenv("DOSDEV_PALETTE");
    unsetenv("DOSDEV_THEME");

    test_file();
    test_hex();
    test_text();
    test_formats();
    test_pictures();
    test_main();

    printf("\nDX: %d passed, %d failed\n", t_passes, t_fails);
    return t_fails != 0;
}
