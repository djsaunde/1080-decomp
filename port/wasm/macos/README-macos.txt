1080 Snowboarding - PC port, macOS build (universal: Apple Silicon and Intel; macOS 10.15 or later)
====================================================================================================

No game data is included. You need your own 1080 Snowboarding (USA, 1.0) cartridge dump.

First start
  1. Unzip 1080-pc-macos.zip. Move 1080.app wherever you like (Applications, or a folder of its own).
  2. The app is not signed with an Apple Developer ID, so macOS blocks the first double-click
     ("cannot be opened because the developer cannot be verified" / "is damaged"). Either:
       - macOS 15 (Sequoia) and later: click Done in the "Not Opened" dialog (NOT Move to Trash), open
         System Settings > Privacy & Security, scroll to Security, click "Open Anyway" next to
         '"1080" was blocked', and confirm with your password / Touch ID;
       - macOS 14 and earlier: right-click (or Control-click) 1080.app, choose Open, then Open again; or
       - in Terminal (any version):  xattr -dr com.apple.quarantine /path/to/1080.app
     You only do this once.
  3. Give it your ROM, one of:
       - put it next to 1080.app (in the same folder) as baserom.z64 (.n64 / .v64 dumps work too; if it is the
         only ROM in that folder, any name works);
       - or put it in ~/Library/Application Support/1080-pc/ (same rules);
       - or just open the app: it asks for the ROM with a file dialog and remembers the choice (rom-path.txt).
         Pick the ROM file itself, not 1080.app; a file that is not an N64 ROM is refused and it asks again.
  The save (1080.sram), the settings (1080.ini) and the log (1080.log) go to
  ~/Library/Application Support/1080-pc/  (Finder: Go > Go to Folder..., paste that path). So does
  1080-gfx.cache, the list of shaders and texture sizes the game builds ahead to avoid hitches when a scene
  starts (safe to delete).

Keys (rebindable: F1; on a MacBook, F1 / F11 may need the fn key)
  Stick       arrow keys or W A S D (Shift = half tilt)
  A / B       X or Space / Z
  Z trigger   C
  L / R       Q / E
  START       Enter
  C buttons   I J K L (up left down right)
  D-pad       T F G H (up left down right)
  F1 settings menu   F11 fullscreen   Esc quit
  F3 perf log on / off: once a second a "perf:" line goes to 1080.log (where the time goes, for a bug
     report about slow or choppy play; [debug] perf = 1 in 1080.ini turns it on from the start)

Graphics (F1 > Graphics)
  By default the picture fills the window's width (widescreen; the HUD moves to the edges), edges are smoothed
  (4x MSAA) and 60 frames a second are shown (the game still runs at 30 steps a second: the frames between two
  steps are interpolated). The first row, "Original N64 look", sets everything back to the N64's picture in one
  press (4:3, no anti-aliasing, 30 fps); "Enhanced defaults" brings the extras back. Each setting stays changeable
  on its own afterwards. In 1080.ini: [graphics] original = 1 (or the environment variable PORT_ORIGINAL=1).
  Settings files written by an older build keep any extra you had turned on; the old off values become the new
  defaults once.

Gamepads (the controllers SDL knows: Xbox, PlayStation, Switch Pro, MFi ...; up to 4)
  Left stick = stick, A = A, B / X = B, Y = C-up, LB / LT = Z, RB / RT = R, Back = L, Start = START,
  right stick = C buttons, D-pad = D-pad. Gamepad 1 is controller 1; more pads and players in F1.

Command line (optional; Terminal)
  1080.app/Contents/MacOS/1080 --rom PATH --sram PATH --realtime    play with explicit paths (set PORT_NATIVE=1
                                                                      for the window)
  1080.app/Contents/MacOS/1080 --rom PATH --frames N --trace LOG    the headless test mode of the Linux build

How it works: the game is compiled to WebAssembly (a 32-bit data model, as on the N64) and translated to C with
wasm2c, then built natively for both arm64 and x86_64 (one universal app: Apple Silicon Macs run the arm64 code,
Intel Macs the x86_64 code; no Rosetta needed). Rendering is OpenGL 4.1 (libultraship's Fast3D), sound and input
SDL2. Intel Macs: any Mac that runs macOS 10.15 has a 4.1 GPU driver (Intel HD / Iris, AMD Radeon, NVIDIA); on
older integrated GPUs (HD 4000 / 5000, Iris 5100) turn off "anti-aliasing" or "60 fps" in F1 > Graphics if the
game is not smooth.
