# Alpha 0.3.0 release checklist

**Released:** 2026-11-30 · supersedes Alpha 0.2.1 (`ALPHA-0.2.1.md`).

Alpha 0.3.0 adds three user-visible features on top of the 0.2.1 correctness
base: a real graphical installer wizard openable from the live ISO, an
interactive desktop background, and fully working workspaces with a compositor
control socket + CLI and a panel switcher.

## Features

- [x] **Graphical installer wizard `matinstall`.** Wraps the safe installer core:
      Welcome → Disk (real `lsblk` enumeration, live media excluded) → Options
      (ext4 default / Btrfs, hostname/username/password) → Summary (dry-run plan,
      password-redacted) → Confirm (erase checkbox gates Install) → Progress (live
      subprocess stream) → Done (Reboot on click only). No simulated installs, no
      fake progress, no telemetry. Openable from the live desktop menu or
      `Ctrl+Alt+I`. Verified open in the live ISO (see `installer-uefi.png`).
- [x] **Interactive desktop background.** Right-click opens an in-scene Material 3
      context menu with real launch entries (Terminal, Browser, Files, Settings,
      Screenshot, Calendar, — Install Materialized Linux, Change wallpaper…);
      double-click opens the launcher; single click dismisses. Proven with real
      QMouseEvents in `desktop_smoke_test` and a Wayland-client smoke.
- [x] **Workspaces fully working.** Super+1..4 switch, Super+Shift+symbol move,
      Super+Tab / Super+Shift+Tab cycle; control socket
      `$XDG_RUNTIME_DIR/matcomp-control.sock`; `matcompctl` CLI; panel chips with
      active emphasis + change OSD. Verified live via `matcompctl status` gate.

## Acceptance (2026-11-30, on the released ISO)

- [x] Local suites green: compositor self-test (workspaces + control socket),
      `build/test-workspaces.sh`, `matshell` workspace-client + desktop smoke,
      `matinstall` backend + core safety tests, unified dev suite 5/5.
- [x] UEFI + BIOS QEMU acceptance, gated on real serial output:
      typed `echo input-ok > /dev/ttyS0` executes (`input-*.png`);
      Super+2 + `matcompctl status` → `ok current=1` (`ws2-*.png`);
      installer wizard opens (`installer-*.png`); desktop-menu click-through
      (`menu-ok` on serial); Firefox via Ctrl+Alt+B (`apps-*.png`).
- [x] VMware Workstation Pro 25H2: boot + input (see `RUNNING-ON-VMS.md`).
- [x] ISO SHA-256: `6c21c31e6166e907b614a7e4cb5efced28a9f7ee0e1b6ac9c99c62edc38f948b`
      (`docs/releases/materialized-0.3.0-amd64.iso.sha256`).

## Known follow-ups

- Live layer-shell pointer delivery to the background surface: the right-click
  menu / double-click are proven by the desktop smoke test (real mouse events) and
  the installer also opens via the live `Ctrl+Alt+I` hotkey; moving the menu to a
  dedicated overlay layer and full live background-pointer routing is a follow-up.
- The workspace-chip / OSD scale motion uses a bounded overshoot easing (the raw
  `spatialFast` SpringAnimation diverges on scale factors).

## Not part of Alpha 0.3.0

Music player, PackageKit software center, full Settings coverage, lock screen/PAM,
XWayland, gamma-control, overview mode, real-hardware/accessibility sign-off.

## Release process

Committed, tagged `v0.3.0`, pushed to https://github.com/Jihoo125/m3e-linux.git as
`Qwen4-Max wooo <jihoo.lee@jihoo125.it.kr>` via `build/release.sh`.
