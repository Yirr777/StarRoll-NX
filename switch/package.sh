#!/bin/bash
# Stages the SD card layout and zips it: switch/starroll/{assets/, recompcontrollerdb.txt, README.txt, licenses/}.
# No ROM and nothing made from one goes in it: not the .nro either, which holds code recompiled from the ROM (each
# player builds their own). For your own console only, WITH_NRO=1 adds build-switch/starroll.nro; never publish that.
#   C:\msys64\usr\bin\bash.exe -l switch/package.sh
set -eo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="$ROOT/build-switch"
cd "$ROOT"
if [ -n "$WITH_NRO" ] && [ ! -f "$BUILD/starroll.nro" ]; then
    echo "package.sh: no $BUILD/starroll.nro; run switch/build.sh first" >&2
    exit 1
fi
STAGE="$ROOT/build/switch-package"
OUT="$STAGE/switch/starroll"
rm -rf "$STAGE"
mkdir -p "$OUT/licenses"
[ -n "$WITH_NRO" ] && cp "$BUILD/starroll.nro" "$OUT/"
cp -r assets "$OUT/assets"
cp recompcontrollerdb.txt "$OUT/"
cp switch/README-SD.txt "$OUT/README.txt"
cp switch/THIRD_PARTY.md "$OUT/licenses/"
cp LICENSE "$OUT/licenses/LICENSE-MARIO-PARTY-RECOMPILED.txt"
cp lib/mario-party-engine/LICENSE "$OUT/licenses/LICENSE-MARIO-PARTY-ENGINE.txt"
cp lib/N64ModernRuntime/COPYING "$OUT/licenses/LICENSE-N64MODERNRUNTIME.txt"
cp lib/N64ModernRuntime/N64Recomp/LICENSE "$OUT/licenses/LICENSE-N64RECOMP.txt"
cp lib/rt64/LICENSE "$OUT/licenses/LICENSE-RT64.txt"
cp lib/rt64/src/contrib/plume/LICENSE "$OUT/licenses/LICENSE-PLUME.txt"
cp lib/rt64/src/contrib/hlslpp/LICENSE "$OUT/licenses/LICENSE-HLSLPP.txt"
cp lib/rt64/src/contrib/imgui/LICENSE.txt "$OUT/licenses/LICENSE-IMGUI.txt"
cp lib/rt64/src/contrib/xxHash/LICENSE "$OUT/licenses/LICENSE-XXHASH.txt"
cp lib/RecompFrontend/recompui/lib/RmlUi/LICENSE.txt "$OUT/licenses/LICENSE-RMLUI.txt"
cp switch/LICENSE-LIBNX.txt "$OUT/licenses/"
NVK_NOTICE="$ROOT/../../mp4-switch/extern/nvk-switch/NOTICE.md"
[ -f "$NVK_NOTICE" ] && cp "$NVK_NOTICE" "$OUT/licenses/NOTICE-NVK.md"
# devkitPro's portlibs ship these; the rest are listed with their source in THIRD_PARTY.md.
for lib in bzip2 freetype libpng libzstd zlib; do
    cp -r "/opt/devkitpro/portlibs/switch/licenses/switch-$lib" "$OUT/licenses/" 2>/dev/null || \
        echo "package.sh: no license folder for $lib" >&2
done
# Never ship a ROM or the copy the launcher keeps.
if find "$STAGE" -iname "*.z64" -o -iname "*.n64" -o -iname "*.v64" | grep -q .; then
    echo "package.sh: a ROM found its way into the package" >&2; exit 1
fi
mkdir -p dist
rm -f dist/StarRoll-switch.zip
[ -z "$WITH_NRO" ] && find "$STAGE" -iname "*.nro" | grep -q . && { echo "package.sh: a .nro in the package" >&2; exit 1; }
if command -v zip > /dev/null; then
    (cd "$STAGE" && zip -qrX "$ROOT/dist/StarRoll-switch.zip" switch)
else
    # No zip in MSYS2 by default: Windows' Python makes it, from relative paths.
    (cd "$STAGE" && python -c "import shutil; shutil.make_archive('../../dist/StarRoll-switch', 'zip', '.', 'switch')")
fi
echo "==> dist/StarRoll-switch.zip"
