# 1080 Snowboarding decompilation

A matching decompilation of *1080° Snowboarding* (N64, USA 1.0), plus a native PC port built from it.
Shared tooling and the project docs live in the [djsaunde/decomp](https://github.com/djsaunde/decomp) monorepo.
Progress is tracked on [bytematch.dev](https://bytematch.dev/djsaunde/1080-decomp).

## Status

All 3,579 functions are matched: 852,564 of 852,564 code bytes and 1,680 of 1,680 data bytes.
`make` builds `tenshoe.z64`, which is byte-identical to the original ROM; it fails on any difference.
Every match is C or C++ that compiles to the original bytes. No instruction bytes are patched in afterwards.

The original was built with several compilers, and each file uses the one it was built with:

- IDO 7.1 for most C (`-O2` for game code, `-O1` for most of libultra);
- IDO 5.3 for some libultra and libc objects (`*_ido53_*`);
- the IDO 7.1 NCC front end for C++ (`*.cpp`);
- the MIPSpro 7.2.1 front end for a few functions (`*_mp72_*`).

Current work is on readability: naming functions, globals and structs while keeping the ROM byte-identical.
`renames.tsv` records every rename. For an overview of the code, start with `docs/1080_PORTING_GUIDE.md` in the monorepo.

## ROM layout

The game loads its code as USOs, a custom relocatable overlay format; some are Yay0-compressed.
Each USO is split at `VRAM=0` and matched on its unrelocated bytes, with a symbol prefix per USO (`gl_func_`, `gui_func_`, ...).

| Segment | Functions | Contents |
|---|---|---|
| `kernel` | 197 | libultra, USO loader, audio (`0x80000000`) |
| `bootup_uso` | 349 | libgdl engine (C++) |
| `game_libs` | 1,892 | support libraries, including a static libultra |
| `game_uso` | 240 | main game loop |
| `timproc_uso_b{1,3,5}` | 315 | timer-process variants |
| effect and object USOs | 255 | `snoweffects`, `viewrec`, `heli`, `checkpoint`, `balloon`, `fire`, `nameent`, `trnproc` |
| process and menu USOs | 331 | `gui`, `titproc`, `arcproc`, `h2hproc`, `mgrproc`, `eddproc`, `n64proc`, `boarder{1..5}`, `map4_data` |

## Building the ROM

Requirements: `mips-linux-gnu` binutils, Python 3, IDO 7.1 and 5.3 from
[ido-static-recomp](https://github.com/decompals/ido-static-recomp/releases/latest)
(in `tools/ido-static-recomp/build/{7.1,5.3}/out/`), and the MIPSpro front end (`tools/fetch-mipspro721.sh`).

```bash
cp /path/to/your/rom.z64 baserom.z64
make setup    # extract assets from the ROM (once)
make          # build and verify tenshoe.z64
```

No ROM data is committed. `make setup` extracts the assets from your ROM.

## PC port

`port/` builds the game as a native program. Each build reads your own US 1.0 ROM at startup and contains no ROM data.
CI publishes a download for each platform:

| Platform | CI artifact | Player notes |
|---|---|---|
| Linux x86-64 | `tenshoe-linux-x86_64` ([Build & Report](https://github.com/djsaunde/1080-decomp/actions/workflows/build.yml)) | below |
| Windows | `tenshoe-windows-i686` (Build & Report) | `port/win32/README-windows.txt` |
| macOS (Apple Silicon + Intel, 10.15+) | `1080-pc-macos-universal` (macOS port) | `port/wasm/macos/README-macos.txt` |
| Android (arm64) | `1080-snowboarding-android-arm64` (Android port) | `port/android/README-android.txt` |

**Linux:** extract the archive and put your ROM next to `tenshoe` as `baserom.z64`. You need X11 or Xwayland, EGL and OpenGL (`libx11-6 libegl1 libgl1`), plus `libpulse0` for sound. Then run:

```bash
PORT_NATIVE=1 ./tenshoe --rom baserom.z64 --realtime
```

**Windows:** put `tenshoe.exe` and `baserom.z64` in one folder and run the exe. Without a ROM it asks for one.

**macOS:** the app isn't notarized. On first launch, allow it in System Settings > Privacy & Security > Open Anyway.
Put the ROM in `~/Library/Application Support/1080-pc/` as `baserom.z64`, or pick it when asked.

**Android:** install the APK and pick your ROM when asked. Select + Start opens the settings.

**Controls:** arrows or WASD steer; X or Space is A; Z is B; C is Z; Q and E are L and R; Enter is Start.
IJKL are the C buttons and TFGH the D-pad. Gamepads use the Xbox layout.
F1 opens settings and rebinding, F11 toggles fullscreen and Esc quits.
Widescreen, 4x anti-aliasing and 60 fps (interpolated) are on by default; the settings' first Graphics row,
"Original N64 look", puts back 4:3 at 30 fps without anti-aliasing (or `PORT_ORIGINAL=1`).
Saves, `1080.ini` and `1080.log` go next to the program (macOS: the folder above).

### Building the port

| Platform | Commands |
|---|---|
| Linux | `port/tools/play.sh` builds the native game on first use and runs it |
| Windows (cross-compiled on Linux) | `port/win32/setup-mingw.sh`, `port/gfx/fast3d/setup-lus.sh`, then `cmake -S port -B build-win -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/port/win32/mingw-i686.cmake -DPORT_WIN32=ON -DPORT_LINK=ON && cmake --build build-win --target tenshoe` |
| macOS | see `.github/workflows/macos.yml`: wasi-sdk, then `wasm2c`, then a native SDL2 host |
| Android | `port/android/setup-android.sh`, `port/gfx/fast3d/setup-lus.sh`, `port/android/build-apk.sh` |

The design and history of the port are in `docs/1080_PC_PORT_PLAN.md` in the monorepo.

## References

- [splat](https://github.com/ethteck/splat), [spimdisasm](https://github.com/Decompollaborate/spimdisasm) — ROM splitting and disassembly
- [asm-processor](https://github.com/simonlindholm/asm-processor) — mixing C with `INCLUDE_ASM`
- [objdiff](https://github.com/encounter/objdiff), [decomp.me](https://decomp.me) — matching and progress
- [libreultra](https://github.com/n64decomp/libreultra) — libultra reference
- [libultraship](https://github.com/Kenix3/libultraship) — Fast3D renderer used by the PC port
