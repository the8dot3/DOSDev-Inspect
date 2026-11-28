/* DX - the DOSDev file inspector. For now, it opens the file named on
 * the command line and says its size and first byte: the screen comes in
 * the next step of the plan (docs/DESIGN.md). */
#include <stdio.h>
#include "DX.H"

/* DX NAME: opens NAME, says its size and first byte, and closes it. */
int main(int argc, char **argv)
{
    if (argc < 2 || dx_open(argv[1]) != 0) {
        fputs("Usage: DX NAME (NAME must be a file DX can open)\n", stderr);
        return 1;
    }
    printf("%s: %ld bytes, the first is %d\n", argv[1], dx_size(), dx_byte(0));
    dx_close();
    return 0;
}
