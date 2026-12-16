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
#   make package     build/dx-VERSION.ddev (VERSION is DX.H's), the package
#                    for DOSDev (Modules > Add a package), checked by
#                    tests/package.sh
#   make dist        the package copied into dist/, with SHA256SUMS and
#                    ABOUT.md, to be committed
#   make dos-test    DX.EXE in real DOS (DOSBox-X): menus, sizes, a
#                    dialog, both exits and their codes (tests/dos/dostest.sh
#                    says what it needs; skipped, saying why, without it)
#   make release     the version checked, the tests, the package into
#                    dist/; prints the git commands to commit and tag
#                    (tools/release.sh)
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
STRIP  = i586-pc-msdosdjgpp-strip
HDR    = DX.H FORMAT.H PICTURE.H tk/TK.H dl/DL.H dl/DLTK.H
# The version is DX.H's; the package's files carry DX.LSM's date.
VERSION := $(shell sed -n 's/^.define DX_VERSION "\(.*\)"/\1/p' DX.H)
DATE    := $(shell tr -d '\r' < DX.LSM | awk '$$1 == "Entered-date:" { print $$2; exit }')
DDEV    = $(OUT)/dx-$(VERSION).ddev
# What goes in the package as DX's source: enough to build it, test it,
# and read it with TOUR.md.
PKGSRC  = $(filter-out tk/% dl/%,$(SRC)) DX.H FORMAT.H PICTURE.H MANUAL.H FILES.RSP tk dl tests Makefile BUILD.BAT DX.LSM DX.TXT project.ini \
          README.md CHANGES.md SHARED.md TESTING.md TOUR.md LICENSE
PKGDEPS = $(filter-out tk dl tests,$(PKGSRC)) $(wildcard tk/* tk/host/* dl/* tests/*)

all: $(OUT)/DX.EXE

$(OUT)/DX.EXE: $(SRC) $(HDR) $(OUT)/MANUAL.H FILES.RSP
> mkdir -p $(OUT)
> cmp -s $(OUT)/MANUAL.H MANUAL.H || cp $(OUT)/MANUAL.H MANUAL.H
> $(CC) $(CFLAGS) -Itk -Idl -o $@ -x c $(SRC)

# The manual inside DX (F1) is DX.TXT, as C strings, as DS does it.
# MANUAL.H is kept in the repository, so BUILD.BAT, in DOS, has it too.
# It is made in OUT and copied over MANUAL.H only when it differs.
$(OUT)/MANUAL.H: DX.TXT
> mkdir -p $(OUT)
> awk 'BEGIN { print "/* Made from DX.TXT by make: change DX.TXT, not this. */"; print "static const char *const MANUAL[] = {" } { gsub(/\r/, ""); gsub(/\\/, "\\\\"); gsub(/"/, "\\\""); print "    \"" $$0 "\"," } END { print "    0"; print "};" }' DX.TXT > $@

# The tests check that MANUAL.H is DX.TXT as it is now; when the package
# is there, they check it too (tests/package.sh).
test: $(OUT)/MANUAL.H
> cmp -s $(OUT)/MANUAL.H MANUAL.H || cp $(OUT)/MANUAL.H MANUAL.H
> sh tests/run.sh
> sh tests/files.sh $(TK)
> if [ -f $(DDEV) ]; then sh tests/package.sh $(OUT); fi

# The package holds DX.EXE without its debugging information; the build's
# own keeps it, for GDB. If strip can't run, the package gets DX.EXE as it
# is, which works the same, and make says so.
package: $(DDEV)
> sh tests/package.sh $(OUT)
> @echo "$(DDEV) is ready: add it with Modules > Add a package."

$(OUT)/pkg/DX.EXE: $(OUT)/DX.EXE
> mkdir -p $(OUT)/pkg
> cp $(OUT)/DX.EXE $@.tmp
> if $(STRIP) $@.tmp 2>/dev/null; then :; else cp $(OUT)/DX.EXE $@.tmp; echo "strip ($(STRIP)) did not run: the package holds DX.EXE with its debugging information."; fi
> mv $@.tmp $@

# The .ddev, as DS's Makefile makes one (DOSDev's docs/PACKAGES.md,
# section 7): a gzip tar of one folder, dx/, with module.ini first and
# package.sha256 (the SHA-256 of every other file) second. DX.EXE goes on
# E:\BIN, the manual and the licence in Docs, the source in Docs > sources.
# Names are sorted, and owners, modes and times fixed, so two builds of
# the same files are the same bytes.
$(DDEV): $(OUT)/pkg/DX.EXE $(PKGDEPS)
> rm -rf $(OUT)/ddev $@
> mkdir -p $(OUT)/ddev/dx/drive-e/BIN $(OUT)/ddev/dx/docs/DX $(OUT)/ddev/dx/docs/sources/DX
> printf '%s\n' '[module]' 'format = 1' 'id = dx' 'name = DX, the DOSDev file inspector' 'category = dos-tools' \
    'description = DX, a file inspector for DOS: the bytes of any file in hex or as text, the header fields of eleven kinds of file, and BMP and PCX pictures. E:\BIN\DX.EXE; type DX NAME in the Workbench.' \
    'version = $(VERSION)' 'origin = yours' 'order = 46' '' \
    '[package]' 'contents = full' 'author = DOSDev' 'license = GPL version 2 or later' > $(OUT)/ddev/dx/module.ini
> cp $(OUT)/pkg/DX.EXE $(OUT)/ddev/dx/drive-e/BIN/DX.EXE
> cp DX.TXT LICENSE $(OUT)/ddev/dx/docs/DX/
> tar -cf - $(PKGSRC) | (cd $(OUT)/ddev/dx/docs/sources/DX && tar -xf -)
> cd $(OUT)/ddev && find dx -type d -exec chmod 755 {} + && find dx -type f -exec chmod 644 {} + && find dx -name '*.sh' -exec chmod 755 {} +
> cd $(OUT)/ddev/dx && find . -type f ! -name package.sha256 | sed 's|^\./||' | LC_ALL=C sort | xargs sha256sum > package.sha256
> cd $(OUT)/ddev && { echo dx/module.ini; echo dx/package.sha256; find dx ! -path dx ! -path dx/module.ini ! -path dx/package.sha256 | LC_ALL=C sort; } > files.list
> cd $(OUT)/ddev && tar --no-recursion --format=ustar --owner=0 --group=0 --numeric-owner --mtime='$(DATE) 00:00:00 UTC' -cf - -T files.list | gzip -n -9 > dx.part
> mv $(OUT)/ddev/dx.part $@
> rm -rf $(OUT)/ddev

# dist/ holds the package as built from a commit, for people who do not
# build it. ABOUT.md names that commit; dist/ is committed after it.
dist: package
> mkdir -p dist
> rm -f dist/dx-*.ddev
> cp $(DDEV) dist/
> cd dist && sha256sum dx-$(VERSION).ddev > SHA256SUMS
> c="$$(git rev-parse --short HEAD)"; printf '%s\n' "# DX $(VERSION), built" '' \
    "These are the built files of DX $(VERSION), made by \`make dist\` from this" \
    "repository: the source as of commit $$c." '' \
    "- \`dx-$(VERSION).ddev\`: the package for DOSDev. In DOSDev: Modules > Add a" \
    "  package, pick this file, then type \`DX NAME\` in the Workbench." \
    "- \`SHA256SUMS\`: its checksum, to check a download: \`sha256sum -c SHA256SUMS\`." '' \
    'To build it yourself, see the README at the top of the repository.' > dist/ABOUT.md
> @cat dist/SHA256SUMS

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

dos-test: $(OUT)/DX.EXE
> sh tests/dos/dostest.sh $(OUT)/DX.EXE

release:
> sh tools/release.sh $(OUT)

.PHONY: all test package dist dos-test release tk-refresh clean
