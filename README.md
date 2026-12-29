# ARES-35 on macOS: install guide and full report

**Status, 29 December 2026: playable.** Login, character creation, Copacabana, vendors, sound and clean graphics work on one Mac: Apple M2 Pro, macOS 27.2, Wine 10 (Sikarugir engine shipped with Highball), TEST server launcher v24. Standing still in Copacabana I get about 57 FPS at 2560x1440 (the game caps at 60), less while moving.

**New in v1.1:** an x87 accelerator (43-49 FPS before, about 57 now, standing still), a mouse fix (the camera no longer turns in steps) and a warning about Wine's OpenMP library, which makes characters vanish. Installed with v1.0? Go to [Upgrade from v1.0](#upgrade-from-v10).

**Linux players: three things here may help you too**, the empty vendors (F-0667), randomly missing sound, and characters that vanish. Go to [For Linux players](#for-linux-players). I have not tested them on Linux.

This is a community guide, not an official ARES-35 document. No game file is changed: every fix lives in the Wine environment.

---

## Install

You need an Apple Silicon Mac, about 15 GB free, and your own `ARES-35-Setup.exe` from the host. Never share that file or `ARES35-Launcher.ps1`.

1. Install Rosetta, Highball and two small tools ([Homebrew](https://brew.sh) needed; it also brings Apple's command line tools, which the kit uses):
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
   It downloads about 210 MB (Microsoft files, PowerShell, x87sidecar), checks every file and builds everything in `~/Games/ARES35-Mac`.
4. Run `./play.command`. Log in, click **Install** (about 11 GB) and answer **Yes** to the certificate question.
5. Close the launcher and run `./play.command` again. This second start prepares the vendor fix. Then play.

After that, always start with `play.command`. After a game update, close the launcher and start it again the same way.

**In the game:** Escape > Settings > Video, set **Shadows to Low**.

**Before a long session:** the launcher checks how long your Mac has been on. If it warns about uptime, restart the Mac: the game's clock has a bug then.

**Mouse wheel far too fast?** Quit your scroll-smoothing tool (Mos, for example) while you play.

**To uninstall:** delete `~/Games/ARES35-Mac` and the kit folder.

### Upgrade from v1.0

1. Close the game and the launcher.
2. Download the new kit and put its folder in place of the old kit folder.
3. In that folder run:
   ```
   xattr -dr com.apple.quarantine .
   ./speedup.sh
   ```

It takes about a minute and keeps your game files. Then start with `play.command` as before.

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
| Low FPS, the sound thread holds the game back | Rosetta runs x87 floating-point code about 80 times slower than SSE code, and the game's sound limiter is x87 code | [x87sidecar](https://github.com/athei/x87sidecar), started by a small loader in a private clone of the engine. See below |
| The camera turns in steps | The game recenters the cursor every frame; Wine's Mac driver then drops the mouse moves that were waiting | Small `xinput1_3.dll` that makes the recentering virtual. See [a35fix](a35fix/README.md) |
| Characters, enemies and light effects vanish, depending on where the camera looks | Wine's built-in `vcomp90.dll` (OpenMP) | Keep Microsoft's `vcomp90.dll`. This kit always did; I hit the problem when I tried Wine's one for speed. See below |

### Empty vendors (F-0667) in detail

The vendor window is a web page shown by Awesomium 1.7.1. The game gives it an object called `Red5` that holds your character id. When the game creates that object, Awesomium waits **800 ms** for its page process. Under Wine that process needed about **800 to 900 ms**, so the call timed out, `Red5` was never created and the page did not know who you are.

A small test program outside the game shows it: with 800 ms the object is missing, with 15 s the page reads the id. With the fix, vendors work in the game.

The change is one value in the unpacked DLL: `C7 46 08 20 03 00 00` becomes `C7 46 08 98 3A 00 00` (800 ms to 15 s). It may also explain "Game callback unavailable" on the intro page; I have not checked that.

### Slow x87 code under Rosetta in detail

The game is a 32-bit program and still uses x87 floating-point instructions in places. Rosetta translates them slowly: in a test loop, 387 ns per iteration against 4.8 ns for the same math in SSE. In the game, the peak limiter of the sound engine is such code. Its thread spent about 80 % of its time there and held back the main thread.

[x87sidecar](https://github.com/athei/x87sidecar) (MIT licence) replaces Rosetta's x87 translation with a fast one. Its cooperative mode needs no password, but the program has to announce itself to it, and Wine does not. So `speedup.sh` makes a private clone of the engine (an APFS clone, no extra disk space) and puts a small loader in place of its `wine` program. That loader starts `FirefallClient.exe` through `x87sidecar --cooperative`, with the handshake library from x87sidecar's own tests, and starts every other program as before. The Highball engine itself is not changed.

On a fresh install of this kit, a test loop of x87 code took 175 ns per iteration without x87sidecar and 5.6 ns with it, with the same result.

x87sidecar computes in 64-bit doubles and ignores the x87 precision setting. The game's render thread uses the 53-bit setting, which is the precision of a double; I did not check the other threads. To compare without it: `A35_X87=0 ./play.command`.

### Vanishing characters: Wine's `vcomp90.dll` in detail

The game splits work over several threads with Microsoft's OpenMP library, `vcomp90.dll`. That library wakes its threads in a way that is slow under Wine, so on 28 December I tried Wine's built-in one. The processor load went down, but my character, other players, enemies and holographic signs started to vanish, depending on the direction of the camera.

Same automatic camera sweep on the Copacabana plaza, 70 screenshots each time: with Wine's library the character was missing on about 13 to 16 screenshots, with Microsoft's on 0. The x87 accelerator and the mouse fix made no difference.

The game uses 6 functions of that library. On a test program, Wine 10.0 differs from Microsoft in three ways:

1. **Chunk size.** In 22 loops the game calls `_vcomp_for_dynamic_init` with flags `0x62` and a chunk size of 1, 3, 8 or 10. Microsoft hands out chunks of exactly that size. Wine does not know the `0x20` bit, reports unsupported flags and falls back to the *guided* schedule, with chunks of other sizes.
2. **Thread numbers.** With Microsoft, thread number k is always the same system thread. With Wine the numbers move between threads at every parallel region.
3. **Teams.** Microsoft gives each calling thread its own team of worker threads, and they never exit. Wine shares one pool and stops idle workers after 5 seconds.

Which of the three makes objects vanish is not proven. The safe rule: install Visual C++ 2008 and keep the override `vcomp90=n,b`. `install.sh` stops if Microsoft's file is missing.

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

### Characters, enemies or effects vanish

Check which `vcomp90.dll` the game loads: start it once with `WINEDEBUG=+loaddll` and look for the `vcomp90.dll` line. It must say `native`, which means Microsoft's file from Visual C++ 2008. If it says `builtin`, the game runs on Wine's own library, the one that made characters vanish on my Mac. Details in [Vanishing characters](#vanishing-characters-wines-vcomp90dll-in-detail).

---

## Performance: what I measured

One Mac (M2 Pro), 2560x1440, low shadows. The game caps at 60 FPS.

| Where | Kit v1.0 | Kit v1.1 |
|---|---|---|
| Standing still in Copacabana | 43 to 49 FPS | 53 to 58 FPS, 57 on average |
| Same scene, cap lifted and render scale halved, so that only the processor limits | 49 FPS | 74 FPS |
| Moving through town | not measured | 24 to 52 FPS, 36 on average |

- The two "standing still" numbers were taken a few metres apart, on the plaza and on a roof next to it, 42 seconds for v1.1.
- "Moving through town" is one 28-second sample from a real session, while terrain was loading. It is the weak spot now and I have not looked into it.
- The limit is the game's own main thread. Before the x87 accelerator it was about 98 % busy while the DXVK threads were at about 19 %, so another graphics layer would change little.
- Low shadows gave 35-37 FPS against 23-30, measured before the x87 accelerator. 1920x1080 did not help.
- `DXVK_ASYNC=1` is on: clearly less stutter in the game. It used to make the UI flicker; the patched `d3d9.dll` fixes that. To compare without it: `A35_ASYNC=0 ./play.command`.
- Fast Metal math is on. If effects turn green or pink: `A35_FAST_MATH=0 ./play.command`.
- Tried and dropped: MoltenVK 1.2.10 from CrossOver (black screen, then no faster once patched), DXVK 3.2.1 (does not start) and Wine's built-in `vcomp90.dll` (less processor load, but characters vanish).

## Known limits

- One Mac tested. Kit v1.1 was installed from zero in a separate folder, with game files that were already downloaded: the game reached its login screen with x87sidecar attached, the mouse fix and Microsoft's `vcomp90.dll` loaded, and all 25 sound banks. Inside the game, the speed-ups were played on my own install, which uses the same DLL and the same loader code.
- FPS drops while moving through town, and stutter remains when new effects appear.
- x87sidecar knows specific versions of Rosetta. On a macOS it does not know, the game runs without the acceleration, and `speedup.sh` says so.
- The patches fit this engine and this game version. They stop with a message if a file does not match; after a Highball engine update, reinstall.

## What is in the kit

- `install.sh`, `speedup.sh`, `play.command`, `env.sh`: setup, speed-ups, start, settings
- `patches/`: five short Python scripts that patch **your own** copies
- `x87/a35-loader.c`: the loader that starts the game through x87sidecar, compiled on your Mac
- `a35fix/`: the mouse fix, as source and as the compiled DLL (281 KB)
- `CimCmdlets/`, `dxvk.conf`, `unpack-launcher.py`: helpers

It contains no game file, no Microsoft file, no server address and no account data. x87sidecar is not in the kit either: `speedup.sh` downloads version 1.9.1 from its own repository and checks it.

Thanks to the ARES-35 host, to FrozenStorm for the Linux guide, and to the author of [x87sidecar](https://github.com/athei/x87sidecar).
