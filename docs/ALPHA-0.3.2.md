# Alpha 0.3.2 release checklist

**Released:** 2026-12-03 · supersedes Alpha 0.3.1 (`ALPHA-0.3.1.md`).

Alpha 0.3.2 fixes the P0 live-desktop pointer routing bug and adds a true OVERLAY
layer surface for the desktop context menu and workspace OSD. No new applications
or theme features.

## Fixes

- [x] **Layer surfaces correctly routed by layer.** `Server::arrange_layer()` now
      parents each layer surface into the scene tree matching its requested layer
      (BACKGROUND/BOTTOM/TOP/OVERLAY). Previously ALL layers were parented into
      `top_tree_`, so the shell's BACKGROUND surface rendered above app windows and
      stole their pointer input. This was the root cause of the live background
      right-click / double-click not reaching the shell.
- [x] **Non-interactive layers no longer steal keyboard focus.** `on_cursor_button`
      and `on_layer_mapped` only call `focus_layer()` when the layer's
      `keyboard_interactive` flag is set. A non-interactive desktop background must
      not take the seat keyboard from apps.
- [x] **True OVERLAY surface for menu/OSD.** `matshell` now creates a second
      wlr-layer-shell OVERLAY surface hosting `DesktopMenu.qml` and
      `WorkspaceOsd.qml`. Pointer events on this surface are routed to the overlay
      QML view; the main shell forwards open/close/show requests via the LayerShell
      backend. The menu renders above application windows.
- [x] **Pointer routing by entered surface.** A single `wl_pointer` dispatches to
      whichever surface (background or overlay) was last entered, tracked via
      `m_pointerOnOverlay`. Double-click synthesis remains on the background
      surface only.

## Acceptance (2026-12-03, on the released ISO)

- [x] Local suites green: compositor self-test (workspaces + control socket),
      `build/test-workspaces.sh`, shell workspace-client + desktop smoke (2/2),
      installer backend + core safety, unified dev suite.
- [x] UEFI + BIOS QEMU acceptance gated on real serial output: typed input,
      workspace switch (`matcompctl status`), installer wizard open, desktop-menu
      click-through, Firefox via Ctrl+Alt+B.
- [x] VMware Workstation Pro 25H2 boot + input (see `RUNNING-ON-VMS.md`).
- [x] ISO SHA-256: `0461c545393e16e8fe1728b50cb398d88f10ef7580e9b6ec184fdd1505705f33`
      (`docs/releases/materialized-0.3.2-amd64.iso.sha256`).

## Not part of Alpha 0.3.2

Music player, PackageKit software center, full Settings coverage, lock screen/PAM,
XWayland, gamma-control, overview mode, real-hardware/accessibility sign-off.

## Release process

Committed, tagged `v0.3.2`, pushed to https://github.com/Jihoo125/m3e-linux.git as
`Qwen4-Max wooo <jihoo.lee@jihoo125.it.kr>` via `build/release.sh`.