# ARES-35 on macOS: install guide and full report

**Status, 28 December 2026: playable.** Login, character creation, Copacabana, vendors, sound and clean graphics work on one Mac: Apple M2 Pro, macOS 27.2, Wine 10 (Sikarugir engine shipped with Highball), TEST server launcher v22. Expect about 20-25 FPS on average in Copacabana.

**Linux players: two fixes here may help you too**, the empty vendors (F-0667) and randomly missing sound. Go to [For Linux players](#for-linux-players). I have not tested them on Linux.

This is a community guide, not an official ARES-35 document. No game file is changed: every fix lives in the Wine environment.

---

## Install

You need an Apple Silicon Mac, about 15 GB free, and your own `ARES-35-Setup.exe` from the host. Never share that file or `ARES35-Launcher.ps1`.

1. Install Rosetta, Highball and two small tools ([Homebrew](https://brew.sh) needed):
   ```
   softwareupdate --install-rosetta
   brew install --cask highball
   brew install sevenzip upx
   ```
2. Open Highball once and create a bottle with the **Sikarugir 10** engine. The kit only uses the engine, not the bottle.
3. Download [ares35-mac-kit.zip](https://github.com/krptg0/ARES-35-Mac/releases/latest/download/ares35-mac-kit.zip), unzip it, open Terminal in its folder and run:
   ```
   xattr -dr com.apple.quarantine .
   ./install.sh ~/Downloads/ARES-35-Setup.exe
   ```
   It downloads about 210 MB from Microsoft, checks every file and builds everything in `~/Games/ARES35-Mac`.
4. Run `./play.command`. Log in, click **Install** (about 11 GB) and answer **Yes** to the certificate question.
5. Close the launcher and run `./play.command` again. This second start prepares the vendor fix. Then play.

After that, always start with `play.command`. After a game update, close the launcher and start it again the same way.

**In the game:** Escape > Settings > Video, set **Shadows to Low**. Restart the Mac before a long session: the game's clock has a bug when the computer has been on for a long time.

**To uninstall:** delete `~/Games/ARES35-Mac` and the kit folder.

---

## What was broken, and the fix

| Problem | Cause | Fix |
|---|---|---|
| Launcher does not start | It is a PowerShell script; Wine has no real PowerShell | PowerShell 7.4 in the prefix, started through `wine start` because it needs a console |
| `Play.ps1` stops on process checks | The `CimCmdlets` module needs a Windows API that Wine lacks | Small replacement module that uses Wine's WMI |
| Game stops with `0x1C0103FF` | The game must run the **32-bit** `RedHanded.exe`. On 64-bit Wine it picks the other one, or the 32-bit one quits | Private copy of Wine's 32-bit `kernelbase.dll` that answers like a 32-bit Windows |
| RedHanded crash report crashes | Wine 10 has no `PdhExpandWildCardPathHA` | That export points to `PdhExpandWildCardPathA` |
| "Could not find any IP addresses!" | The game has room for 11 network addresses; Wine also counts adapters without one, and a Mac has about 30 | Private copy of `ws2_32.dll` that skips them |
| Shader errors at startup | Wine's own shader compiler | Microsoft `d3dcompiler_43` and `d3dx9_43` |
| Black squares, flat green / pink / white effects | Not isolated: four changes were made together | Microsoft Visual C++ 2008 DLLs, `dxvk.conf` from the Linux guide, emptied shader cache, strict Metal math (later turned off again, no problem came back) |
| No sound, at random | Wine's `msync` and `esync` modes stop the sound banks from loading | `WINEMSYNC=0 WINEESYNC=0` |
| Vendors empty, "Walk up to a vendor and press E" (F-0667) | See below | Longer timeout in a private copy of `Awesomium.dll` |
| UI flicker | With `DXVK_ASYNC=1`, DXVK skips a draw until its shader is ready | Private copy of `d3d9.dll`: draws without a depth test (the UI) wait for their shader, the 3D scene stays async |

### Empty vendors (F-0667) in detail

The vendor window is a web page shown by Awesomium 1.7.1. The game gives it an object called `Red5` that holds your character id. When the game creates that object, Awesomium waits **800 ms** for its page process. Under Wine that process needed about **800 to 900 ms**, so the call timed out, `Red5` was never created and the page did not know who you are.

A small test program outside the game shows it: with 800 ms the object is missing, with 15 s the page reads the id. With the fix, vendors work in the game.

The change is one value in the unpacked DLL: `C7 46 08 20 03 00 00` becomes `C7 46 08 98 3A 00 00` (800 ms to 15 s). It may also explain "Game callback unavailable" on the intro page; I have not checked that.

---

## For Linux players

You already have a good installer: [ARES-35-Linux](https://github.com/xFrozenStormx/ARES-35-Linux). Keep using it. **Do not run `install.sh` from this kit, it is for macOS only.** With a real 32-bit prefix you should not need the `kernelbase` fix.

### Vendors empty or blank

1. Install `upx`, close the game, then run this in the kit folder. Set `GAME` to your own path:
   ```
   GAME="$HOME/ARES35-Online"
   mkdir -p "$HOME/ares35-dlls/i386-windows"
   upx -d -o /tmp/awesomium-unpacked.dll "$GAME/system/bin/Awesomium.dll"
   python3 patches/patch-awesomium.py /tmp/awesomium-unpacked.dll "$HOME/ares35-dlls/i386-windows/awesomium.dll" --wine
   ```
2. Add these to the environment of the game (the `env` block of `ares35-local.json`). Keep your existing overrides and add `awesomium=b,n` at the end. Write the full path, not `$HOME`:
   ```
   "WINEDLLPATH": "/home/YOU/ares35-dlls",
   "WINEDLLOVERRIDES": "d3d9=n;nvapi,nvapi64=d;awesomium=b,n"
   ```
3. Start the game and talk to a vendor.

If your Wine build ignores `WINEDLLPATH`, run the python line without `--wine` and put the result in the game folder instead, after a backup of `Awesomium.dll`. The launcher's Verify / Update will restore the original.

### Sound missing at random

Try the same environment with `"WINEESYNC": "0"` and `"WINEFSYNC": "0"`. To check, search `console.log` for lines like `Sound bank 1355168291 loaded`: a good start has 25 of them, a bad one had 0 to 2.

**Please report back in F-0667, whether it works or not**, with your Wine version.

---

## Performance: what I measured

- The limit is the game's own main thread, about 98 % busy. DXVK threads were at about 19 %, so another graphics layer would change little.
- Standing still: 23-30 FPS before, **35-37 with low shadows**. 1920x1080 did not help (20-25).
- `DXVK_ASYNC=1` is on: clearly less stutter in the game. It used to make the UI flicker; with the patched `d3d9.dll`, one play session had no flicker. To compare without it: `A35_ASYNC=0 ./play.command`.
- Fast Metal math is on. If effects turn green or pink: `A35_FAST_MATH=0 ./play.command`.
- Tried and dropped: MoltenVK 1.2.10 from CrossOver (black screen, then no faster once patched) and DXVK 3.2.1 (does not start).

## Known limits

- One Mac tested. The installer was tested from zero up to the game's login screen, with game files that were already downloaded.
- Stutter remains when new effects appear.
- The patches fit this engine and this game version. They stop with a message if a file does not match; after a Highball engine update, reinstall.

## What is in the kit

- `install.sh`, `play.command`, `env.sh`: setup, start, settings
- `patches/`: five short Python scripts that patch **your own** copies
- `CimCmdlets/`, `dxvk.conf`, `unpack-launcher.py`: helpers

It contains no game file, no Microsoft file, no server address and no account data.

Thanks to the ARES-35 host, and to FrozenStorm for the Linux guide.
