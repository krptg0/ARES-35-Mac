#!/bin/zsh
# speedup.sh : adds the x87 accelerator and the mouse fix to an install made with this kit.
# install.sh runs it as its last step. Run it alone to upgrade an install made with kit v1.0 (game and launcher closed).
setopt err_exit pipe_fail null_glob; export LC_ALL=C
K="${0:A:h}"; A35_X87=0; . "$K/env.sh"
die(){ echo "STOP: $*"; exit 1; }
[ -n "$A35_WINE" ] || die "Wine engine not found. Install Highball, open it once and create a bottle with the Sikarugir 10 engine."
[ -d "$WINEPREFIX/drive_c" ] || die "no install found in $A35_ROOT: run install.sh first"
clang --version >/dev/null 2>&1 || die "clang is missing (xcode-select --install)"
pgrep -f 'ARES35-[A-Za-z]*.system.bin.FirefallClient' >/dev/null && die "close the game first"
D="$A35_ROOT/downloads"; M="$A35_ROOT/wine-dlls"; X="$A35_ROOT/x87"; E="$A35_ROOT/engine-x87"; mkdir -p "$D" "$X" "$M/i386-windows"
get(){ # name sha256 url
  [ -f "$D/$1" ] || { echo "downloading $1"; curl -fL --progress-bar -o "$D/$1.part" "$3"; mv "$D/$1.part" "$D/$1"; }
  [ "$(shasum -a 256 "$D/$1" | cut -d' ' -f1)" = "$2" ] || die "$1: wrong checksum"; }
V=v1.9.1; G=https://github.com/athei/x87sidecar/releases/download/$V; R=https://raw.githubusercontent.com/athei/x87sidecar/$V
get x87sidecar-$V.tar.xz e18d1c2443f1440ae5a8e137dd0c85ec33e53506b67604675826094122106615 $G/x87sidecar.tar.xz
get coop_handshake-$V.c f80a4b8e64f676092637d87654753b1b1a201e1bd9a088c84441ce795ba49f2c $R/tests/coop_handshake.c
get coop_proto-$V.h 4e3ca5cba65ae6d8a0b65509bab26b6d30bee3eb1bb5842c26cb9da9a296be53 $R/rosetta_loader/src/coop_proto.h
echo "- mouse fix"
/bin/cp "$K/a35fix/xinput1_3.dll" "$M/i386-windows/xinput1_3.dll"
echo "- x87sidecar $V, its handshake library and the front loader"
tar xf "$D/x87sidecar-$V.tar.xz" -C "$X"; /bin/cp "$D/coop_handshake-$V.c" "$X/coop_handshake.c"; /bin/cp "$D/coop_proto-$V.h" "$X/coop_proto.h"
clang -arch x86_64 -arch arm64 -O2 -dynamiclib -I"$X" -o "$X/libx87coop.dylib" "$X/coop_handshake.c"
clang -arch arm64 -arch x86_64 -O2 -o "$X/a35-loader" "$K/x87/a35-loader.c"
echo "- private clone of the Wine engine (an APFS clone takes no extra space)"
T="$E.new"; rm -rf "${T:?}"; mkdir -p "$T"
/bin/cp -c -R "$A35_WINE/engine" "$T/engine"; ln -s "$A35_WINE/frameworks" "$T/frameworks"
mkdir "$T/engine/bin2"; mv "$T/engine/bin/wine" "$T/engine/bin2/wine"; /bin/cp "$X/a35-loader" "$T/engine/bin/wine"
if [ -d "$E" ]; then rm -rf "${E:?}.old"; mv "$E" "$E.old"; fi
mv "$T" "$E"; rm -rf "${E:?}.old"
"$X/x87sidecar" --probe 2>/dev/null | tail -1 | grep -qx supported || echo "NOTE: x87sidecar does not know this version of Rosetta. The game runs, without the acceleration."
echo "Speed-ups installed."
