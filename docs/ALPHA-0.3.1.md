# Alpha 0.3.1 release checklist

**Released:** 2026-12-03 · supersedes Alpha 0.3.0 (`ALPHA-0.3.md`).

Alpha 0.3.1 is a hardening release on top of 0.3.0. It removes temporary debug
instrumentation from the compositor/shell, fixes acceptance-harness reliability
(complete-PPM capture gating; deterministic relative pointer injection), and
normalizes script line endings. No new features.

## Changes

- [x] Removed temporary `dbg` trace logging from `matcomp` pointer path and the
      shell layer-shell handlers (production code clean).
- [x] Acceptance harness waits for fully-written screendump PPMs before conversion
      (fixes "incomplete PPM pixel data" aborts).
- [x] Deterministic relative PS/2 pointer injection (repeated −255 clamps + ≤255
      chunks + HMP `mouse_button`) for menu click-through gates.
- [x] Shell-script CRLF→LF normalization so repack runs under bash reliably.

## Acceptance (2026-12-03, on the released ISO)

- [x] Local suites green: unified dev 5/5; compositor self-test (workspaces +
      control socket); `build/test-workspaces.sh`; shell workspace-client + desktop
      smoke; installer backend + core safety.
- [x] UEFI + BIOS QEMU acceptance gated on real serial output: typed input,
      workspace switch (`matcompctl status`), installer wizard open, desktop-menu
      click-through, Firefox via Ctrl+Alt+B.
- [x] VMware Workstation Pro 25H2 boot + input (see `RUNNING-ON-VMS.md`).
- [x] ISO SHA-256: `6d7b8ec34d88f44369e9cdadf7c4097d2ad82564bc090444fe4989f88abc9b30`
      (`docs/releases/materialized-0.3.1-amd64.iso.sha256`).

## Known follow-up (P0 carryover to 0.3.2)

- Live background right-click / double-click pointer routing to the layer-shell
  surface, and rendering the desktop menu / workspace OSD on a dedicated overlay
  layer (currently occluded by app windows). Desktop interaction is proven with
  real mouse events in `desktop_smoke_test`; the installer also opens via the live
  `Ctrl+Alt+I` hotkey. These remain the next P0 items.

## Release process

Committed, tagged `v0.3.1`, pushed to https://github.com/Jihoo125/m3e-linux.git as
`Qwen4-Max wooo <jihoo.lee@jihoo125.it.kr>` via `build/release.sh`.
