#!/bin/sh
# Builds the Calc-U-1600 harness program calcu from the calc-u release tag in VERSION.
# Usage: emu/build.sh
# Rerun after a change of VERSION. Needs git, curl, g++, cmake, ninja and network
# (github.com, api.github.com, raw.githubusercontent.com, release-assets.githubusercontent.com) for the
# first build.
set -eu

EMU=$(cd "$(dirname "$0")" && pwd)
REPO=https://github.com/tinue/calc-u
TAG=$(cat "$EMU/VERSION")
SRC=$EMU/src
PRODUCT=$SRC/products/calc-u-1600

if ! git -C "$SRC" tag --points-at HEAD 2>/dev/null | grep -qxF "$TAG"; then
    rm -rf "$SRC"
    git init -q "$SRC"
    git -C "$SRC" fetch -q --depth 1 "$REPO" tag "$TAG"
    git -C "$SRC" -c advice.detachedHead=false checkout -q "$TAG"
fi

[ -f "$SRC/vendor/sharpdx/libsharpdx-linux.a" ] || "$SRC/tools/sharpdx/fetch.sh"

# calcu starts only with the full ROM set, checked by md5. Upstream fetch_roms.sh downloads it.
"$PRODUCT/roms/fetch_roms.sh" 2>"$SRC/fetch_roms.log" || { cat "$SRC/fetch_roms.log"; exit 1; }

cmake -S "$SRC" -B "$SRC/build/tools" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCALCU_FRONTEND_QT=OFF -DCALCU_TESTS=OFF >"$SRC/build.log" 2>&1 &&
cmake --build "$SRC/build/tools" --target calcu >>"$SRC/build.log" 2>&1 ||
    { cat "$SRC/build.log"; exit 1; }

echo "emu: built $TAG"
echo "emu: the test suites need CALCU=$SRC/build/tools/library/harness/cli/calcu"
