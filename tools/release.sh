#!/bin/sh
# DX, the DOSDev file inspector - make release: the version checked
# everywhere it is written (DX.H, DX.LSM, README.md, CHANGES.md,
# TESTING.md, DX.TXT: tests/package.sh checks them), the tests run, the
# package made, and dist/ made from it: dx-VERSION.ddev, SHA256SUMS and
# ABOUT.md (an older version's package is taken out with git rm). Then it
# prints the git commands to commit and tag it. It commits, tags and
# pushes nothing.
#   sh tools/release.sh [OUT]          (or: make release)
set -e
R="$(cd "$(dirname "$0")/.." && pwd)"; cd "$R"
OUT="${1:-build}"
v="$(sed -n 's/^#define DX_VERSION "\(.*\)"/\1/p' DX.H)"
echo "release: DX $v"
make -s test
for f in dist/dx-*.ddev; do
    [ -f "$f" ] && [ "$f" != "dist/dx-$v.ddev" ] && git ls-files --error-unmatch "$f" >/dev/null 2>&1 \
        && git rm -q --cached "$f" && echo "release: git rm $f"
done
make -s dist OUT="$OUT"               # the package (tests/package.sh: the versions), into dist/
c="$(git rev-parse --short HEAD)"
echo
echo "To commit and tag it (nothing is pushed or tagged here):"
echo "  git add dist && git commit -m \"DX $v, built: dist/ from $c\""
echo "  git tag -a v$v -m \"DX $v\""
echo "  git push && git push --tags"
