# BOER Crosshair

[Official BOER Crosshair website, live designer, gallery and download guide](https://thatboer.github.io/BOER-Crosshair/)

**A compact native Windows reticle designer for applications and game modes that permit external crosshairs.**

An original BOER Studio project by Jesse Bohmer. This is a newly released project, first released in December 2026; it is not an established security-reviewed product. No Electron, web server, background model, GPU inference, screen recording, game-memory access, DLL injection, drivers, automation, or anti-cheat bypass. The preview is yours to customize independently of any game.

## Windows downloads temporarily paused

> [!WARNING]
> A user reported a severe Trojan detection in a downloaded BOER Crosshair executable on December 25, 2026. The exact affected file and cause are still under investigation. Do not download, run, restore, or allow previous executables, and do not disable Windows security protections. The [browser designer](https://thatboer.github.io/BOER-Crosshair/) remains available without installing an executable. Automated build tests and hashes are not malware clearance.

## Desktop workflow (reference only; downloads paused)

1. Desktop testing is on hold pending the security investigation. The remaining workflow is retained for reference only.
2. Create a custom shape in the **Default designer**, or browse the 24 original visual presets; the preview has three backgrounds and 1×–6× zoom. Use **Quick start** at any time.
3. Only for an application and mode that explicitly permit external crosshairs: **Add permitted application**, select its actual executable, and confirm. The exact foreground executable path is matched; other windows never display the overlay.
4. Rename or duplicate approved app profiles, then edit General, AR / rifle, Shotgun, or Sniper independently. Configure the desired profile, Save profiles, and enable. The desktop and other applications do not get a generic always-on crosshair.
5. In the approved app, use the keyboard shortcuts below (rebindable in the editor). The overlay follows the app's client area when it is foreground, then disappears when focus leaves. Borderless/windowed modes only; exclusive fullscreen may not compose desktop overlays. Do not attempt to force it into exclusive fullscreen.
6. Close the editor to the tray. Click the tray icon (or use the editor hotkey) to edit without closing the game. Use the tray's Exit or the editor Exit button when finished.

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
| Ctrl + E | Compact quick editor (approved foreground only) |
 
All nine are rebindable. Ctrl+E is registered only while an explicitly approved foreground app is active (and while its quick editor is in use), so ordinary Ctrl+E stays available outside approved foreground applications. If Windows rejects a conflicting combination, the editor restores the previous set. These shortcuts control BOER Crosshair only; they never send game inputs.

## v0.9 development preview

The default workspace is a simple three-step walkthrough: choose a preset (clicking a preset opens Customize), customize the essentials, then use Continue to setup. Select Add permitted application and approve the precise executable, then Enable overlay. For an existing permitted profile, Copy current default crosshair to app can apply the default design to the selected weapon slot. Advanced reveals full layers, weapon slots, transforms, keybinds and profile import/export controls. The overlay remains paused at launch, and every new executable requires explicit approval.

**If a previous version is running:** select Exit inside the old editor or its tray menu. Closing using the ordinary window X hides the app in the tray; it does not exit. Do not launch another executable during the investigation. v0.3.1 and later show an explicit warning when another version is already running, rather than silently displaying its editor. Settings remain intact.

The preview introduces an original BOER studio layout inspired by the general live-editor, gallery, and keybinding workflow described on Crosshair X’s official product site. The studio adds per-application/weapon session undo/redo (40 edits per stack), direct canvas drag to position the selected visual layer, arrow-key nudges (Shift moves 5 pixels), mouse-wheel zoom, a toggleable selection guide, clear layer cards, and local gallery sorting/saved-state indicators. The v0.8 refresh includes a restrained BOER Crosshair brand and matching Windows icon, native Lucide outlined actions, centered preview sampling, aligned controls and typography, and adds actual local Discover metrics, actionable empty states, a persistent current-reticle thumbnail, keyboard gallery arrows/Space, compact in-card save/favorite actions, improved compact-window scaling and dark steppers/inputs. Settings supports exact X/Y entry with validation and undo. Ctrl+Z / Ctrl+Y operate only inside the Designer (text/hotkey fields retain their native key handling). History is session-only; saved designs and settings remain persistent. The refined studio is resizable and maximizable with proportional native control scaling, an immersive dark Windows title bar where supported, rounded card and button states, a clear two-tab Geometry / Transform inspector, violet sliders, and 1×–6× canvas preview zoom (the overlay remains actual pixels). The new sidebar offers Discover (curated original designs and accurate local counts), Browse (searchable 24 original presets by visual category and paging), Saved designs (up to 48 named local creations, favorites, search, categories and paging), Designer (large canvas, up to two independent visual layers per weapon with precise position, rotation, geometry, colors and opacity), App profiles, Keybinds and Settings. Save and reuse entire composite designs, duplicate or remove the second layer, and adjust current-layer size and position from Settings. No community server or social statistics are included. It is not a clone; no proprietary assets or code are used. All previous desktop releases are unsigned and should not be used while the current investigation is pending.

## Quick editor

With the overlay enabled in a permitted foreground application, press Ctrl+E for a compact, draggable native panel. Select a weapon slot, cycle presets, scale complete base-layer geometry and opacity, cycle color with a live swatch, or open the full editor. Press Escape or Close to return to the approved application. Switching to an unrelated window automatically closes the panel and hides the overlay. The panel is not injected into another application and is not available for excluded games.

## Customization
Four weapon slots per approved application, copied from your default designer when added. Individual top/bottom/left/right arms, center dot, and ring; precision steppers for arm length, central gap, thickness, dot diameter, ring radius, outline size/color, fill color, opacity, rotation, and pixel offsets. See the actual shape update on three preview backgrounds, independent of gameplay. Browse 24 original presets in a visual gallery. Rename authorized app profiles, duplicate their four reticles only to a separately approved executable, and remove profiles. Import/export one reticle or all four slots as a small validated INI (version 2 supports both layers; version 1 is accepted) (no executable path or app permission). Invalid/missing/out-of-range fields reject the entire import; saving and exports replace files atomically. The editor scales to fit the monitor and preview magnification stays independent of overlay size. All profiles, layer settings, named designs and favorites are stored locally in `%LOCALAPPDATA%\BOER Crosshair\profiles.ini`. Neither game content nor input is captured or transmitted.

## Compatibility and boundaries

- **Fortnite:** [Epic's support page](https://www.epicgames.com/help/c-34254770/c-33726977/a20560581) says custom crosshairs are not supported. [Third-party software guidance](https://www.epicgames.com/help/c-34254770/c-40491939/will-i-be-banned-if-i-use-third-party-software-with-fortnite-a15028164) also does not officially support it. BOER Crosshair excludes known Fortnite paths.
- **Call of Duty:** [Activision's enforcement policy](https://support.activision.com/articles/call-of-duty-security-and-enforcement-policy) prohibits unauthorized software used to facilitate gameplay or gain an unfair advantage. Known Call of Duty paths are excluded.
- Do not authorize an unsupported competitive game, even if it is not recognized by the exclusions. Publisher policies can change, and matching an executable name/path is not comprehensive detection. BOER Crosshair makes no claim of approval, undetectability, or ban safety.
- **Automatic weapon recognition is not included.** The overlay never reads weapon data, game files, or captured screen pixels. Only a documented publisher-authorized game telemetry interface could justify a future optional automatic integration. Use manual profile hotkeys for the first build.
- Standard Windows layered click-through overlay, no hooks into game rendering; Windows sends ordinary foreground/window-location notifications to update position and visibility. The process image name is queried only to match an explicitly approved full executable path. No polling render loop, no network requests, no telemetry, no memory reads from other applications.
- The executable is currently an unsigned development release. Windows may warn about unsigned apps. Do not disable SmartScreen or other security features; verify source and artifact hashes.

## Build and verify

Historical source build instructions, retained for audit reference. Do not build or run an executable for normal use during the security pause.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Without Windows, the geometry/premultiplied-color/preset/policy core is portable C++17:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -I src tests/core_test.cpp -o core_test
./core_test
```

Windows CI compiles the native executable and runs a deterministic ≥5,000-case independent bitmap/geometry/layer/policy matrix, actual multi-size native layout checks and automated geometry, restrictions, native window, actual synthetic layered-window and settings smoke tests, measures a paused tray process on Windows, then publishes exactly one standalone EXE release asset after successful tests. CI publishes checksums and measurements as verification evidence and in the release notes (not an Authenticode signature), then re-downloads the release asset to compare SHA256. Local user verification is still required for visible rendering, true RAM usage on your PC, hotkey conflicts, multi-monitor scaling and permitted-app compatibility. Target design uses negligible idle CPU and a compact process working set; see the release notes and CI measurements for CI idle RAM and CPU; local results can differ.

## License, privacy and signing

The original project source and assets are available under the [MIT License](LICENSE). The [privacy policy](PRIVACY.md) describes local-only settings and uninstall instructions. See the [code signing status](docs/code-signing.md) for the current unsigned release and proposed signing process. Third-party Windows system/compiler components retain their own terms; the MIT license does not relicense them.


### Interface icons

The native interface uses original Lucide v0.468.0 outline icon geometry, flattened into compiled vector strokes without a web engine or SVG runtime. Lucide ISC and Feather MIT license notices are included in [src/lucide-license.txt](src/lucide-license.txt) and embedded in each EXE as resource 103. [Lucide source](https://github.com/lucide-icons/lucide/tree/0.468.0/icons).
