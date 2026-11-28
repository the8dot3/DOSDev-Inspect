# DX, the DOSDev file inspector, built from Linux with a DJGPP cross
# compiler.
#   make             build/DX.EXE
#   make test        the host tests (tests/run.sh) and the checks of the
#                    repository's files (tests/files.sh)
#   make test TK=/path/to/dosdev-toolkit
#                    ... and checks that tk/ holds TK's files as they are
#                    at the commit SHARED.md names
#   make tk-refresh TK=/path/to/dosdev-toolkit
#                    copies TK's files into tk/ again, from that folder as
#                    it is now, with new checksums and its commit in SHARED.md
#   make clean       removes the output folder
# The compiler is found on PATH; name another with CC=. The output folder
# is OUT (build by default). The source files are the ones FILES.RSP
# lists, which BUILD.BAT gives GCC in DOS. GCC takes .C for C++, so -x c
# says the sources are C.
# (No '#' is written inside $(shell ...): GNU Make before 4.3 takes it
# as the start of a comment there.)
.RECIPEPREFIX = >
CC     = i586-pc-msdosdjgpp-gcc
CFLAGS = -Wall -O2 -g
OUT    = build
TK     =
SRC   := $(shell tr -d '\r' < FILES.RSP)
HDR    = DX.H FORMAT.H tk/TK.H

all: $(OUT)/DX.EXE

$(OUT)/DX.EXE: $(SRC) $(HDR) FILES.RSP
> mkdir -p $(OUT)
> $(CC) $(CFLAGS) -Itk -o $@ -x c $(SRC)

test:
> sh tests/run.sh
> sh tests/files.sh $(TK)

# TK's files, copied in again: TK.H, the TK*.C files and host/. The old
# ones go first, so a file TK no longer has does not stay behind.
tk-refresh:
> @if [ -z "$(TK)" ] || [ ! -f "$(TK)/TK.H" ]; then echo "Say where TK is: make tk-refresh TK=/path/to/dosdev-toolkit"; exit 2; fi
> rm -f tk/TK.H tk/TK*.C tk/host/TKHOST.C tk/host/TKTEST.H
> cp "$(TK)/TK.H" "$(TK)"/TK*.C tk/
> cp "$(TK)/host/TKHOST.C" "$(TK)/host/TKTEST.H" tk/host/
> cd tk && sha256sum TK.H TK*.C host/TKHOST.C host/TKTEST.H > TK.SHA
> c="$$(git -C "$(TK)" rev-parse HEAD 2>/dev/null || echo unknown)"; \
  if [ -n "$$(git -C "$(TK)" status --porcelain 2>/dev/null)" ]; then c="$$c, with changes not committed"; fi; \
  sed "s|^Commit: .*|Commit: \`$$c\`|" SHARED.md > SHARED.tmp && mv SHARED.tmp SHARED.md
> @grep '^Commit: ' SHARED.md
> sh tests/files.sh

clean:
> rm -rf $(OUT)

.PHONY: all test tk-refresh clean
