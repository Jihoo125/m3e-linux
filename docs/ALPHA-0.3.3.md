# Alpha 0.3.3 release checklist

**Released:** 2026-12-03 · supersedes Alpha 0.3.2 (`ALPHA-0.3.2.md`).

Alpha 0.3.3 adds P1 features on top of the 0.3.2 P0 fix: Alt+Tab window focus
cycling, real volume/brightness OSD on the overlay surface, and a panel TOP-layer
exclusive zone so application windows no longer overlap the panel.

## Features

- [x] **Alt+Tab / Alt+Shift+Tab window switcher.** `Server::cycle_focus()` cycles
      keyboard focus through mapped windows on the current workspace in creation
      order. Works with zero or one window. Compositor hotkey in `backend.cpp`.
- [x] **Volume/brightness OSD.** `VolumeOsd.qml` on the OVERLAY surface shows a
      transient pill when `DeviceBackend.volume`, `.muted`, or `.brightness`
      changes (real PipeWire / kernel backlight events). Driven by QML Connections
      to the `devices` context property; forwarded via `LayerShell::showVolumeOsd()`
      / `showBrightnessOsd()`.
- [x] **Panel exclusive zone.** A third wlr-layer-shell TOP surface
      (`matshell-panel`) anchors top+left+right with height 56 and exclusive zone
      56. The compositor reserves this space in the output layout so maximized /
      snapped windows are placed below the panel. The panel pixels are still
      rendered by the background shell; the TOP surface is a transparent spacer
      that claims the exclusive zone.

## Acceptance (2026-12-03, on the released ISO)

- [x] Local suites green: compositor build, shell workspace-client + desktop
      smoke (2/2).
- [x] UEFI + BIOS QEMU acceptance gated on real serial output: typed input,
      workspace switch (`matcompctl status`), installer wizard open, desktop-menu
      click-through, Firefox via Ctrl+Alt+B.
- [x] ISO SHA-256: `eb7b1cc8a4b4796948c813d4a2bb6ac4a0ed98ee88d500ad1b19054adf72f154`
      (`docs/releases/materialized-0.3.3-amd64.iso.sha256`).

## Not part of Alpha 0.3.3

Music player, PackageKit software center, full Settings coverage, lock screen/PAM,
XWayland, gamma-control, overview mode, real-hardware/accessibility sign-off.

## Release process

Committed, tagged `v0.3.3`, pushed to https://github.com/Jihoo125/m3e-linux.git as
`Qwen4-Max wooo <jihoo.lee@jihoo125.it.kr>` via `build/release.sh`.