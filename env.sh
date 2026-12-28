# Wine environment for ARES-35 on macOS. Everything lives in $A35_ROOT; the game files are never changed.
export A35_ROOT="${A35_ROOT:-$HOME/Games/ARES35-Mac}"
export WINEPREFIX="$A35_ROOT/prefix" WINEDEBUG="${WINEDEBUG:--all}"
if [ -z "$A35_WINE" ]; then for d in "$HOME/Library/Application Support/Highball/engines/"*sikarugir10*; do [ -x "$d/engine/bin/wine" ] && A35_WINE="$d"; done; fi
export A35_WINE
A35_BIN="$A35_WINE/engine/bin"
# do NOT disable mscoree here: PowerShell needs it
export WINEDLLOVERRIDES="winemenubuilder.exe=d;powershell.exe=n;mshtml=d;pdh=n,b;d3dcompiler_43,d3dx9_43=n,b;msvcr90,msvcp90,msvcm90,vcomp90=n,b;awesomium=b,n"
export WINEDLLPATH_PREPEND="$A35_ROOT/wine-dlls"      # private, patched copies of Wine DLLs + DXVK's d3d9.dll
export WINEMSYNC=0 WINEESYNC=0                        # msync and esync randomly stop the sound banks from loading
export DOTNET_EnableWriteXorExecute=0 POWERSHELL_TELEMETRY_OPTOUT=1 POWERSHELL_UPDATECHECK=Off
export DXVK_CONFIG_FILE='C:\a35-dxvk.conf' MVK_CONFIG_LOG_LEVEL=1
export MVK_CONFIG_FAST_MATH_ENABLED="${A35_FAST_MATH:-1}"   # set A35_FAST_MATH=0 if effects turn green or pink
export DXVK_ASYNC="${A35_ASYNC:-1}"                         # less stutter; the patched d3d9.dll keeps the UI from flickering
