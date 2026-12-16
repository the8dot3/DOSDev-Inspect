#!/bin/sh
# DX's tests on Linux, under the address and undefined-behaviour
# sanitizers. DX's files and TK's are compiled with tk/host/TKHOST.C, TK's
# stand-in for the screen, keys and files, in place of tk/TKDOS.C.
# MAIN.C's main is renamed dx_main, for the tests to call.
#   sh tests/run.sh      (or: make test)
# With DX_KEEP=path, the test program is kept there too, to run it again
# by itself or in gdb: DX_KEEP=/tmp/dxtest sh tests/run.sh
set -e
T="$(cd "$(dirname "$0")" && pwd)"; R="$(cd "$T/.." && pwd)"; W="$(mktemp -d)"
trap 'rm -rf "$W"' EXIT
SAN="-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined"
INC="-I$R -I$R/tk -I$R/tk/host -I$R/dl"
# DX's own files are the ones FILES.RSP lists (the list BUILD.BAT and the
# Makefile use), but TK's.
DX=""
for f in $(tr -d '\r' < "$R/FILES.RSP"); do
    case "$f" in
    tk/*|dl/*|PICDOS.C) ;;                  # PICDOS.C knows DOS: tests/PICHOST.C stands in for it
    *) DX="$DX $R/$f" ;;
    esac
done
mkdir "$W/tk" "$W/dx" "$W/t"
# TK, as TK's own tests build it. Its tables leave out fields they don't
# use, as C allows; -Wextra would say so for each.
(cd "$W/tk" && gcc -x c -std=gnu99 $SAN -Wall -Wextra -Wno-missing-field-initializers $INC -c \
    "$R/tk/TKSCREEN.C" "$R/tk/TKMAIN.C" "$R/tk/TKMENU.C" "$R/tk/TKDIALOG.C" "$R/tk/TKFILES.C" \
    "$R/tk/TKINI.C" "$R/tk/host/TKHOST.C" "$R/dl/DL.C" "$R/dl/DLTK.C")
# DX: plain C99, every warning on. main is renamed dx_main, for the tests,
# and DX_TEST adds dx_pretend (FILE.C).
(cd "$W/dx" && gcc -x c -std=c99 -pedantic $SAN -Wall -Wextra -Wno-missing-field-initializers $INC \
    -Dmain=dx_main -DDX_TEST -c $DX)
# The tests use Linux's calls too (truncate, /proc), so they are gnu99.
(cd "$W/t" && gcc -x c -std=gnu99 $SAN -Wall -Wextra -DDX_TEST $INC -c "$T"/T*.C "$T/DXTEST.C" "$T/PICHOST.C")
gcc $SAN -o "$W/dxtest" "$W"/tk/*.o "$W"/dx/*.o "$W"/t/*.o
if [ -n "$DX_KEEP" ]; then cp "$W/dxtest" "$DX_KEEP"; fi
"$W/dxtest" "$W/files"
