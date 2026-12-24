# Release verification and limits

The single download is `BOER-Crosshair.exe` from the private repository's Releases page. The checksum, source SHA, Actions link and benchmark are published in the corresponding release notes. GitHub's automatic source snapshots are not required.

CI runs the portable geometry, preset and policy suite and a real Windows executable smoke test. It creates the native editor and dialogs, exercises reticle editing and four-slot import/export with invalid file rejection, checks profile metadata persistence, displays and clips a synthetic layered window, and verifies that enabling without an approved application is prohibited. No game is launched or inspected. A paused tray benchmark measures working set, peak working set, and average one-core CPU on the hosted Windows runner.

The release job accepts only a built executable with matching SHA256, publishes one asset, downloads it again and checks its digest. This is integrity verification, not publisher identity or Windows code signing. Smart App Control may still block the unsigned development binary; no Windows security settings are changed.

Real display combinations, hotkey conflicts and application publisher permissions must still be checked by the user. Exclusive fullscreen overlays are unsupported. Fortnite and Call of Duty are deliberately excluded. No game memory reads, screen capture, injection, automated game actions, or automated weapon recognition are included.
