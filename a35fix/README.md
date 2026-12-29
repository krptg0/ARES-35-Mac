# a35fix: the mouse fix

`xinput1_3.dll` here is a small DLL that the game loads in place of Wine's `xinput1_3.dll`. It forwards the four XInput calls to `xinput1_4.dll` and fixes the mouse. `speedup.sh` copies it to `wine-dlls/i386-windows/` in the install folder. No game file is changed.

## What it fixes

The game puts the cursor back to the centre of its window every frame (`SetCursorPos`, measured 57 times per second). With Wine's Mac driver, every such call drops the mouse moves that were still waiting. The camera then turns in steps instead of following the hand.

The DLL replaces three functions in the import table of `FirefallClient.exe`: `SetCursorPos`, `GetCursorPos`, `ClipCursor`. While the game holds the mouse and the real cursor stays in the middle half of the window, a recentering only moves an offset that the DLL keeps, and the real cursor is left alone. Near the edges the real call goes through.

Turn it off for one start: `A35_MOUSE=0 ./play.command` (`env.sh` passes it on as `A35_SOURIS=0`, the name the DLL reads).

## The probe

The same DLL holds a measuring probe, off by default. `A35_SONDE=1 ./play.command` writes one block per second to `C:\a35test\sonde-<pid>.log` in the prefix (create the `a35test` folder first): frame times, draws per frame, rate of timer and wait calls, mouse calls, occlusion queries. The log text is in French.

Both switches also exist as empty files in the prefix, for a launcher that is already open: `C:\a35test\a35-souris.off` (mouse fix off) and `C:\a35test\a35-sonde.on` (probe on).

## Build it yourself

The DLL in this folder is the one that was tested in the game. SHA-256:

```
de1022508f13c6c69fb121740222e95133a872c838f4a45c22392260202ad2f1  xinput1_3.dll
```

With zig 0.17.1 (`pip install ziglang`):

```
zig cc -target x86-windows-gnu -shared -O2 a35fix.c xinput.def -o xinput1_3.dll
python3 -c "d=bytearray(open('xinput1_3.dll','rb').read()); d[0x40:0x60]=b'Wine builtin DLL'.ljust(32,b'\0'); open('xinput1_3.dll','wb').write(d)"
```

The second line adds the mark that lets Wine load the DLL from `WINEDLLPATH`. The result is the same file except for 20 bytes: the linker's build ID and the timestamp derived from it. Code and data are identical.
