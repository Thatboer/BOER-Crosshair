# BOER Crosshair

**A compact native Windows reticle designer for applications and game modes that permit external crosshairs.**

An original BOER Studio project. No Electron, web server, background model, GPU inference, screen recording, game-memory access, DLL injection, drivers, automation, or anti-cheat bypass. The preview is yours to customize independently of any game.

## First preview — Windows 10 / 11 x64

1. Download the verified portable build from Actions (sign in to this private repository); extract the archive and launch `BOER-Crosshair.exe`. The app runs as your normal user, not administrator. It starts **paused** every time.
2. Create a custom shape in the **Default designer**. The preview has three backgrounds and 1×–3× zoom.
3. Only for an application and mode that explicitly permit external crosshairs: **Add permitted application**, select its actual executable, and confirm. The exact foreground executable path is matched; other windows never display the overlay.
4. Edit General, AR / rifle, Shotgun, or Sniper independently. Configure the desired profile in the editor, Save profiles, and enable. The desktop and other applications do not get a generic always-on crosshair.
5. In the approved app, use the keyboard shortcuts below (rebindable in the editor). The overlay follows the app's client area when it is foreground, then disappears when focus leaves. Borderless/windowed modes only; exclusive fullscreen may not compose desktop overlays. Do not attempt to force it into exclusive fullscreen.
6. Close the editor to the tray. Double-click the tray icon (or use the editor hotkey) to edit without closing the game. Use the tray's Exit or the editor Exit button when finished.

| Default shortcut | Action |
|---|---|
| Ctrl + Shift + F2 | General |
| Ctrl + Shift + F3 | AR / rifle |
| Ctrl + Shift + F4 | Shotgun |
| Ctrl + Shift + F5 | Sniper |
| Ctrl + Shift + F6 | Next weapon profile |
| Ctrl + Shift + F7 | Previous weapon profile |
| Ctrl + Shift + F8 | Pause / enable |
| Ctrl + Shift + F9 | Open editor |
 
All eight are rebindable. If Windows rejects a conflicting combination, the editor restores the previous set. These shortcuts control BOER Crosshair only; they never send game inputs.

## Customization
Four weapon slots per approved application, copied from your default designer when added. Individual top/bottom/left/right arms, center dot, and ring; arm length, central gap, thickness, dot diameter, ring radius, outline size/color, fill color, opacity, rotation, and pixel offsets. See the actual shape update on three preview backgrounds, independent of gameplay. Import/export the selected reticle as a small INI without any application permission or executable path. All profile settings are stored locally in `%LOCALAPPDATA%\BOER Crosshair\profiles.ini`. Neither game content nor input is captured or transmitted.

## Compatibility and boundaries

- **Fortnite:** [Epic's support page](https://www.epicgames.com/help/c-34254770/c-33726977/a20560581) says custom crosshairs are not supported. [Third-party software guidance](https://www.epicgames.com/help/c-34254770/c-40491939/will-i-be-banned-if-i-use-third-party-software-with-fortnite-a15028164) also does not officially support it. BOER Crosshair excludes known Fortnite paths.
- **Call of Duty:** [Activision's enforcement policy](https://support.activision.com/articles/call-of-duty-security-and-enforcement-policy) prohibits unauthorized software used to facilitate gameplay or gain an unfair advantage. Known Call of Duty paths are excluded.
- Do not authorize an unsupported competitive game, even if it is not recognized by the exclusions. Publisher policies can change, and matching an executable name/path is not comprehensive detection. BOER Crosshair makes no claim of approval, undetectability, or ban safety.
- **Automatic weapon recognition is not included.** The v0.1 overlay never reads weapon data, game files, or captured screen pixels. Only a documented publisher-authorized game telemetry interface could justify a future optional automatic integration. Use manual profile hotkeys for the first build.
- Standard Windows layered click-through overlay, no hooks into game rendering; Windows sends ordinary foreground/window-location notifications to update position and visibility. The process image name is queried only to match an explicitly approved full executable path. No polling render loop, no network requests, no telemetry, no memory reads from other applications.
- The executable is currently an unsigned development preview. Windows may warn about unsigned apps. Do not disable SmartScreen or other security features; verify source and artifact hashes.

## Build and verify

On a Windows x64 machine with Visual Studio C++ Build Tools and CMake:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\BOER-Crosshair.exe
```

Without Windows, the geometry/premultiplied-color/preset/policy core is portable C++17:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -I src tests/core_test.cpp -o core_test
./core_test
```

Windows CI compiles the native executable, runs automated geometry, restrictions, native window, actual synthetic layered-window and settings smoke tests, measures a paused tray process on Windows, then packages a portable artifact with SHA256 checksums (not an Authenticode signature). Local user verification is still required for visible rendering, true RAM usage on your PC, hotkey conflicts, multi-monitor scaling and permitted-app compatibility. Target design uses negligible idle CPU and a compact process working set; see the packaged measurements for CI idle RAM and CPU; local results can differ.
