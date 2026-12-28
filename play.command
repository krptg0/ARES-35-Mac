#!/bin/zsh
# Starts the ARES-35 launcher. After the game is installed (or updated) it also prepares the vendor fix.
setopt null_glob; export LC_ALL=C; K="${0:A:h}"; . "$K/env.sh"
[ -d "$WINEPREFIX/drive_c/ARES35-Launcher" ] || { echo "Run install.sh first."; exit 1; }
O="$WINEDLLPATH_PREPEND/i386-windows/awesomium.dll"
for g in "$WINEPREFIX"/drive_c/ARES35-*/system/bin/Awesomium.dll; do
  h=$(shasum -a 256 "$g" | cut -d' ' -f1); [ -f "$O" ] && [ "$(cat "$A35_ROOT/awesomium.sha256" 2>/dev/null)" = "$h" ] && continue
  if pgrep -f 'ARES35-[A-Za-z]*.system.bin.FirefallClient' >/dev/null; then echo "Close the game first."; exit 1; fi
  t=$(mktemp -d); if upx -d -qqq -o "$t/a.dll" "$g" && python3 -I "$K/patches/patch-awesomium.py" "$t/a.dll" "$t/b.dll" --wine; then rm -f "$O"; /bin/cp "$t/b.dll" "$O"; echo "$h" > "$A35_ROOT/awesomium.sha256"; else echo "Vendor fix not applied (other Awesomium version?)."; fi
done
[ -f "$O" ] || echo "First run: install the game in the launcher, close the launcher, then start play.command again (vendor fix)."
"$A35_BIN/wine" start /d 'C:\ARES35-Launcher' cmd /c 'C:\ARES35-Launcher\ARES-35 Launcher.cmd' >/dev/null 2>&1 </dev/null
