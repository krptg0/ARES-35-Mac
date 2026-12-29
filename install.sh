#!/bin/zsh
# install.sh /path/to/ARES-35-Setup.exe : prepares an isolated Wine environment for ARES-35 on an Apple Silicon Mac
setopt err_exit pipe_fail null_glob; export LC_ALL=C
K="${0:A:h}"; A35_X87=0; . "$K/env.sh"; SETUP="${1:A}"   # the install itself runs on the plain engine
die(){ echo "STOP: $*"; exit 1; }
[ -f "$SETUP" ] || die "usage: ./install.sh /path/to/ARES-35-Setup.exe (the file the ARES-35 host gave you)"
[ -n "$A35_WINE" ] || die "Wine engine not found. Install Highball, open it once and create a bottle with the Sikarugir 10 engine."
for t in 7zz upx python3; do command -v $t >/dev/null || die "$t is missing (brew install sevenzip upx)"; done
[ -e "$A35_ROOT/prefix" ] && die "$A35_ROOT/prefix already exists; move it away first"
D="$A35_ROOT/downloads"; W="$WINEPREFIX/drive_c/windows"; M="$A35_ROOT/wine-dlls"; mkdir -p "$D" "$M"
get(){ # name sha256 url
  [ -f "$D/$1" ] || { echo "downloading $1"; curl -fL --progress-bar -o "$D/$1.part" "$3"; mv "$D/$1.part" "$D/$1"; }
  [ "$(shasum -a 256 "$D/$1" | cut -d' ' -f1)" = "$2" ] || die "$1: wrong checksum"; }
MS=https://download.microsoft.com/download
get PowerShell-7.4.22-win-x64.zip 5f89f51860a1a3b07937945663afd7cbd44387361ff9985f5758939cb9bd6359 https://github.com/PowerShell/PowerShell/releases/download/v7.4.22/PowerShell-7.4.22-win-x64.zip
get directx_Jun2010_redist.exe 053f76dcbb28802e23341b6a787e3b0791c0fa5c8d4d011b1044172dbf89c73b $MS/8/4/A/84A35BF1-DAFE-4AE8-82AF-AD2AE20B6B14/directx_Jun2010_redist.exe
get vcredist_x86.exe 8742bcbf24ef328a72d2a27b693cc7071e38d3bb4b9b44dec42aa3d2c8d61d92 $MS/5/D/8/5D8C65CB-C849-4025-8E95-C3966CAFD8AE/vcredist_x86.exe
get vcredist_x64.exe c5e273a4a16ab4d5471e91c7477719a2f45ddadb76c7f98a38fa5074a6838654 $MS/5/D/8/5D8C65CB-C849-4025-8E95-C3966CAFD8AE/vcredist_x64.exe
echo "1/7 Wine DLL copies"
L="$A35_WINE/engine/lib/wine"
/bin/cp -R "$A35_WINE/frameworks/renderer/d9vk/wine/." "$M/"; mkdir -p "$M/x86_64-unix"
ln -sf "$L/x86_64-unix/ws2_32.so" "$M/x86_64-unix/ws2_32.so"
python3 -I "$K/patches/patch-kernelbase.py" "$L/i386-windows/kernelbase.dll" "$M/i386-windows/kernelbase.dll"
python3 -I "$K/patches/patch-ws2_32.py" "$L/i386-windows/ws2_32.dll" "$M/i386-windows/ws2_32.dll"
python3 -I "$K/patches/patch-d3d9-ui.py" "$A35_WINE/frameworks/renderer/d9vk/wine/i386-windows/d3d9.dll" "$M/i386-windows/d3d9.dll"
echo "2/7 Wine prefix"
"$A35_BIN/wine" wineboot -u >/dev/null 2>&1; "$A35_BIN/wineserver" -w
echo "3/7 PowerShell 7.4 (the launcher is a PowerShell script)"
V="$W/system32/WindowsPowerShell/v1.0"; mkdir -p "$V"; ditto -xk "$D/PowerShell-7.4.22-win-x64.zip" "$V"; /bin/cp "$V/pwsh.exe" "$V/powershell.exe"
mv "$V/Modules/CimCmdlets" "$A35_ROOT/CimCmdlets-original"; /bin/cp -R "$K/CimCmdlets" "$V/Modules/CimCmdlets"
echo "4/7 DirectX 9 and Visual C++ 2008 from Microsoft"
T="$(mktemp -d)"
for a in x86 x64; do
  d="$W/system32"; [ $a = x86 ] && d="$W/syswow64"
  7zz e -y -bso0 -bsp0 -o"$T/$a" "$D/directx_Jun2010_redist.exe" Jun2010_D3DCompiler_43_$a.cab Jun2010_d3dx9_43_$a.cab
  for c in "$T/$a"/*.cab; do 7zz e -y -bso0 -bsp0 -o"$T/$a" "$c" '*.dll'; done
  for f in "$T/$a"/*.dll; do /bin/cp "$f" "$d/${${f:t}:l}"; done
  /bin/cp "$D/vcredist_$a.exe" "$WINEPREFIX/drive_c/"; "$A35_BIN/wine" "C:\\vcredist_$a.exe" /q >/dev/null 2>&1 || true
done
"$A35_BIN/wineserver" -w
# the installer keeps Wine's own DLLs in place, so put Microsoft's there ourselves
7zz e -y -bso0 -bsp0 -o"$T/vc" "$D/vcredist_x86.exe" vc_red.cab; 7zz e -y -bso0 -bsp0 -o"$T/vc" "$T/vc/vc_red.cab" 'nosxs_msvc?90.dll'
x=("$W"/winsxs/x86_microsoft.vc90.crt_*30729.6161*); [ -d "$x[1]" ] || die "VC90 folder not found in the prefix"
for f in msvcr90 msvcp90 msvcm90; do rm -f "$x[1]/$f.dll"; /bin/cp "$T/vc/nosxs_$f.dll" "$x[1]/$f.dll"; done
# the game must find Microsoft's vcomp90.dll: with Wine's own one, characters and effects vanish in the game
x=("$W"/winsxs/x86_microsoft.vc90.openmp_*30729.6161*/vcomp90.dll); [ -f "$x[1]" ] || die "Microsoft vcomp90.dll not found in the prefix"
echo "5/7 pdh.dll and DXVK settings"
for d in system32 syswow64; do python3 -I "$K/patches/patch-pdh.py" "$W/$d/pdh.dll" "$T/pdh.dll"; rm -f "$W/$d/pdh.dll"; /bin/cp "$T/pdh.dll" "$W/$d/pdh.dll"; done
/bin/cp "$K/dxvk.conf" "$WINEPREFIX/drive_c/a35-dxvk.conf"
echo "6/7 ARES-35 launcher"
python3 -I "$K/unpack-launcher.py" "$SETUP" "$WINEPREFIX/drive_c/ARES35-Launcher"
echo "7/7 x87 accelerator and mouse fix"
"$K/speedup.sh" || echo "The speed-ups were not installed (message above). The game works without them; run ./speedup.sh again later."
echo "Done. Start it with: $K/play.command"
