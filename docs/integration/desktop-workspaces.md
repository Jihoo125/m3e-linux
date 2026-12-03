# Desktop interaction & workspace UI — integration note (Alpha 0.3.0)

## What changed in `shell/matshell`

- **`DesktopMenu.qml`** — right-click context menu on the desktop background.
  Deterministic geometry contract: `menuWidth=280`, `padV=8`, `itemHeight=48`,
  `separatorHeight=9`; top-left = `(min(cursorX+8, W-280), min(cursorY+8, H-409))`.
  Entry order: Terminal, Browser, Files, Settings, Screenshot, Calendar,
  separator, Install Materialized Linux, Change wallpaper…. Launches go through
  `ApplicationModel::launchByName()` (real `.desktop` scan + exec-name fallback);
  a missing binary posts a notification instead of failing silently.
- **`Main.qml`** — `desktopArea` MouseArea: right-click opens the menu at the
  cursor, double-click opens the launcher, single left click dismisses overlays.
- **`Panel.qml`** — workspace chips (`workspaceChips` Row, hidden while
  `matcompctl` is unavailable) driven by `WorkspaceClient`; active chip checked.
- **`WorkspaceOsd.qml`** — transient "Workspace N" pill on workspace change.
- **`workspace_client.cpp/.hpp`** — QProcess calls to `matcompctl`
  (`status` / `workspace N` / `next` / `prev`), 1 s status poll, `available`,
  `current`, `count` properties + change signals.
- **`layer_shell.cpp/.hpp`** — shell presents as a wlr-layer-shell BACKGROUND
  surface; synthesizes `MouseButtonDblClick` from two Wayland presses within
  `styleHints()->mouseDoubleClickInterval()` (Wayland has no double-click
  event), so double-click-to-launcher works in the live session.
- **Bug fixed:** workspace chip / OSD `Behavior on scale` used `SpringAnimation`
  with the `spatialFast` token (spring 1400, damping 0.6). On a scale factor the
  integration diverges numerically (offscreen/first frame), exploding the chip
  Button to ~1e24 px and swallowing every left click on the desktop. Replaced
  with bounded `NumberAnimation { duration: 220; easing: OutBack }`.
  `M3Button`/`M3Switch` keep `SpringAnimation` but only on small pixel deltas
  (radius/x) with `epsilon: 0.25`, where divergence stays sub-pixel.
- Build fixes: shell CMake now enables C and compiles the generated xdg-shell
  client protocol code (layer-shell private code references `xdg_popup_interface`);
  protocol XML arg renamed `namespace`→`ns` (C++ keyword); `QSharedPointer` for
  `grabToImage()`; `XKB_MOD_NAME_LOGO` (no `META` in xkbcommon);
  `set_keyboard_interactivity` enum/request names.

## Tests (run in WSL)

- `bash build/test-shell-desktop.sh` — builds matshell, runs
  `ctest --test-dir build/matshell` (workspace_client_test + desktop_smoke_test:
  right-click menu, menu launch via stub binaries on PATH, dismiss,
  double-click launcher, missing-installer notification, chips switch + OSD),
  then maps/captures matshell as a real Wayland client under headless matcomp.
  **All green 2026-11-28.**

## Shared-file edits (parent applies)

- `platform/packages/stage-session.sh`: `copy_binary "$BUILD_ROOT/matcompctl/matcompctl"` (done).
- `tests/vm/run-qemu.sh`: VNC unix socket + workspace/menu/installer phases (done).
- VM acceptance click coordinates on 1024x768: right-click (512,700) → menu at
  (520,359); Install entry center (660,688); Terminal entry center (660,391).

## Risks

- Offscreen QTest left-press delivery is order-sensitive around Controls popup
  overlays; the smoke test proves double-click on a pristine window first.
- Spring tokens must not drive unbounded scale/opacity integrations; use bounded
  easings for those (see bug above).
