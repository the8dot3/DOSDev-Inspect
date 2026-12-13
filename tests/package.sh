#!/bin/sh
# Checks the package that "make package" made: OUT/dx-VERSION.ddev, for
# DOSDev (Modules > Add a package). Made after DS's test/package.sh.
#   sh tests/package.sh [OUT]      (OUT is build by default)
# make package runs it, and make test does too when the .ddev is there.
# It needs tar, gzip and sha256sum.
set -e
T="$(cd "$(dirname "$0")" && pwd)"; R="$(cd "$T/.." && pwd)"; OUT="${1:-$R/build}"
VERSION="$(sed -n 's/^#define DX_VERSION "\(.*\)"/\1/p' "$R/DX.H")"
PKG="$OUT/dx-$VERSION.ddev"
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
bad=0; n=0
ok()   { n=$((n + 1)); }
fail() { echo "  FAIL  $1"; bad=1; }
check() { # what command...
    what="$1"; shift
    if "$@"; then ok; else fail "$what"; fi
}

[ -f "$PKG" ] || { echo "package.sh: there's no $PKG (make package makes it)" >&2; exit 2; }

# ---- the version is the same everywhere it is written ---------------------------------
lsm="$(tr -d '\r' < "$R/DX.LSM" | awk '$1 == "Version:" { print $2; exit }')"
check "DX.LSM's version ($lsm) is DX.H's ($VERSION)" [ "$lsm" = "$VERSION" ]
readme="$(sed -n 's/^This is DX \([0-9.]*\)\..*/\1/p' "$R/README.md")"
check "README.md's version ($readme) is DX.H's ($VERSION)" [ "$readme" = "$VERSION" ]
news="$(sed -n 's/^## \([0-9.]*\)$/\1/p' "$R/CHANGES.md" | head -n 1)"
check "CHANGES.md's first entry ($news) is DX.H's version ($VERSION)" [ "$news" = "$VERSION" ]
testing="$(sed -n '1s/^# Testing DX \([0-9.]*\) by hand$/\1/p' "$R/TESTING.md")"
check "TESTING.md is for DX.H's version ($testing)" [ "$testing" = "$VERSION" ]
manual="$(tr -d '\r' < "$R/DX.TXT" | sed -n 's/^Version \([0-9.]*\)\. .*/\1/p' | head -n 1)"
check "DX.TXT's version ($manual) is DX.H's ($VERSION)" [ "$manual" = "$VERSION" ]

# ---- the .ddev: module.ini first, the checksums second, all inside dx/ ---------------
tar -tzf "$PKG" > "$W/list"
check "the first member is dx/module.ini (it is $(sed -n 1p "$W/list"))" [ "$(sed -n 1p "$W/list")" = dx/module.ini ]
check "the second member is dx/package.sha256" [ "$(sed -n 2p "$W/list")" = dx/package.sha256 ]
out="$(awk '$0 !~ /^dx\// || $0 ~ /(^|\/)\.\.(\/|$)/' "$W/list")"
check "every name is inside dx/ (not: $out)" [ -z "$out" ]
out="$(tar -tvzf "$PKG" | awk '{ c = substr($1, 1, 1) } c != "-" && c != "d"')"
check "only files and folders, no links or devices (not: $out)" [ -z "$out" ]
out="$(sort "$W/list" | uniq -d)"
check "no name is in it twice (not: $out)" [ -z "$out" ]

mkdir "$W/x"; tar -xzf "$PKG" -C "$W/x"; P="$W/x/dx"
if (cd "$P" && sha256sum -c --quiet package.sha256) > "$W/sums" 2>&1; then ok; else fail "the checksums match: $(cat "$W/sums")"; fi
(cd "$P" && find . -type f ! -name package.sha256 | sed 's|^\./||' | LC_ALL=C sort) > "$W/files"
sed 's/^[0-9a-f]*  //' "$P/package.sha256" | LC_ALL=C sort > "$W/listed"
check "package.sha256 lists every other file, and only those" cmp -s "$W/files" "$W/listed"

# ---- module.ini, laid out as DS's is ------------------------------------------------------
cat > "$W/want" <<'EOF'
format = 1
id = dx
name = DX, the DOSDev file inspector
category = dos-tools
description = DX, a file inspector for DOS: the bytes of any file in hex or as text, the header fields of eleven kinds of file, and BMP and PCX pictures. E:\BIN\DX.EXE; type DX NAME in the Workbench.
origin = yours
order = 46
contents = full
author = DOSDev
license = GPL version 2 or later
EOF
echo "version = $VERSION" >> "$W/want"
check "module.ini starts with [module]" [ "$(sed -n 1p "$P/module.ini")" = "[module]" ]
check "module.ini has a [package] section" grep -qx '\[package\]' "$P/module.ini"
while IFS= read -r line; do
    key="${line%% =*}"
    got="$(grep "^$key = " "$P/module.ini" || true)"
    check "module.ini has \"$line\" (it has \"$got\")" [ "$got" = "$line" ]
done < "$W/want"

# ---- what it holds --------------------------------------------------------------------------
for f in drive-e/BIN/DX.EXE docs/DX/DX.TXT docs/DX/LICENSE docs/sources/DX/Makefile docs/sources/DX/BUILD.BAT \
         docs/sources/DX/FILES.RSP docs/sources/DX/MANUAL.H docs/sources/DX/TOUR.md docs/sources/DX/tk/TK.H \
         docs/sources/DX/tk/TK.SHA docs/sources/DX/tests/run.sh docs/sources/DX/DX.LSM docs/sources/DX/project.ini; do
    check "the package has dx/$f" [ -f "$P/$f" ]
done
check "the package's DX.TXT is DX.TXT" cmp -s "$P/docs/DX/DX.TXT" "$R/DX.TXT"
check "the package's LICENSE is LICENSE" cmp -s "$P/docs/DX/LICENSE" "$R/LICENSE"
for f in $(tr -d '\r' < "$R/FILES.RSP") DX.H FORMAT.H PICTURE.H MANUAL.H; do
    check "the package's source has $f as it is" cmp -s "$P/docs/sources/DX/$f" "$R/$f"
done
out="$(cd "$P/docs/sources/DX" && find . -name build -o -name .git -o -name dist -o -name docs)"
check "the source has no build output, dist, docs or git folder (not: $out)" [ -z "$out" ]
check "BUILD.BAT keeps its CR LF line ends" grep -q "$(printf '\r')\$" "$P/docs/sources/DX/BUILD.BAT"
check "DX.TXT keeps its CR LF line ends" grep -q "$(printf '\r')\$" "$P/docs/DX/DX.TXT"
(cd "$P/docs/sources/DX/tk" && sha256sum -c --quiet TK.SHA) > /dev/null 2>&1 && ok || fail "the package's tk/ matches its TK.SHA"

# ---- DX.EXE -----------------------------------------------------------------------------------
first="$(head -n 1 "$R/DX.TXT" | tr -d '\r')"
tr -c '[:print:]' '\n' < "$P/drive-e/BIN/DX.EXE" > "$W/strings"
check "DX.EXE holds the manual's first line ($first)" grep -qxF "$first" "$W/strings"
check "DX.EXE holds its name and version (DX $VERSION, the DOSDev file inspector)" \
    grep -qF "DX $VERSION, the DOSDev file inspector" "$W/strings"
check "DX.EXE is a DOS program (MZ)" [ "$(head -c 2 "$P/drive-e/BIN/DX.EXE")" = MZ ]
# Stripped: the COFF header (after the 2048-byte stub) counts 0 symbols,
# and the file is smaller than the build's own DX.EXE, which keeps them.
syms="$(od -An -tu4 -j 2060 -N 4 "$P/drive-e/BIN/DX.EXE" | tr -d ' ')"
check "the package's DX.EXE is stripped: its COFF header counts $syms symbols, not more than 0" [ "$syms" = 0 ]
if [ -f "$OUT/DX.EXE" ]; then
    check "...and it is smaller than $OUT/DX.EXE" [ "$(wc -c < "$P/drive-e/BIN/DX.EXE")" -lt "$(wc -c < "$OUT/DX.EXE")" ]
fi

# ---- the manual names every menu item ------------------------------------------------------
# Each label in MAIN.C's menu tables ({ "~O~pen...", ...), without its ~
# marks and dots, is in the manual's topic "The menus".
tr -d '\r' < "$R/DX.TXT" | awk '/^The menus$/ { on = 1; next } /^Limits$/ { on = 0 } on' > "$W/menus"
check "DX.TXT has the topic \"The menus\"" [ -s "$W/menus" ]
sed -n 's/^    { "\([^"]*\)", "[^"]*", [^,]*, CMD_.*/\1/p' "$R/MAIN.C" | tr -d '~' | sed 's/\.\.\.$//' > "$W/labels"
check "MAIN.C's menus have items (Open is one)" grep -qx Open "$W/labels"
while IFS= read -r label; do
    check "the manual's topic \"The menus\" names \"$label\"" grep -qF "$label" "$W/menus"
done < "$W/labels"

if [ "$bad" = 0 ]; then
    echo "package.sh: $n checks passed ($(basename "$PKG"))"
else
    echo "package.sh: if DX changed since the package was made, make package makes it again."
fi
exit $bad
