# Workspaces and the compositor control socket

matcomp keeps four workspaces (indices 0–3). Each workspace owns a scene tree;
exactly the active tree is enabled, so windows on other workspaces are neither
rendered nor hit-testable. Keyboard focus follows the switch: the remembered
window on the target workspace is restored, otherwise any mapped window there,
otherwise focus is cleared. Fullscreen views live in a shared tree gated per
workspace. `matcompctl` (and the shell's workspace chips/OSD) drive the same
machinery from outside the compositor over a unix control socket.

## Hotkeys

Implemented in `compositor/matcomp/src/backend.cpp` (`Keyboard::handle_binding`):

| Keys | Action |
| --- | --- |
| `Super+1` … `Super+4` | Switch to workspace 0…3 |
| `Super+Tab` | Next workspace (wraps 3 → 0) |
| `Super+Shift+Tab` | Previous workspace (wraps 0 → 3) |
| `Super+Shift+1` … `Super+Shift+4` | Move the focused window to workspace 0…3 |
| `Ctrl+Alt+I` | Launch the installer wizard (`matinstall`) |
| `Ctrl+Alt+T` / `Ctrl+Alt+B` | Launch matterminal / matbrowser |
| `Alt+Esc` / `Alt+F4` | Terminate the compositor |

Workspace cycling (`Super+Tab` / `Super+Shift+Tab`) works even with no focused
window; the numbered switch bindings currently require a focused view (the
`super && !focused_view()` guard precedes them). Window management:
`Super+arrows` snap, `Super+M` maximize, `Super+F` fullscreen, `Super+Q` close.

## Control socket protocol

* Path: `$XDG_RUNTIME_DIR/matcomp-control.sock`, AF_UNIX stream, mode 0600,
  created by `ControlSocket::start()` (`compositor/matcomp/src/control.cpp`).
* One command per line (`\n` terminated), one reply line per command. All I/O
  runs on the compositor's `wl_event_loop`, so commands execute on the main
  loop exactly like keybindings. Input is capped at 64 KiB per connection.
* On startup an existing socket is only replaced if nobody answers it (stale
  socket from a crashed instance); a live second instance keeps its socket.
* SIGTERM/SIGINT terminate the display loop cleanly and unlink the socket.

| Command | Reply | Effect |
| --- | --- | --- |
| `status` | `ok current=<n> count=<m>` | Report active workspace / count |
| `workspace <n>` | `ok workspace=<n>` or `err bad-workspace` | Switch (0 ≤ n < count) |
| `next` | `ok workspace=<n>` | Next workspace, wrapping |
| `prev` | `ok workspace=<n>` | Previous workspace, wrapping |
| `launch CMD...` | `ok launched` or `err bad-command` | Fork/exec `CMD` via `/bin/sh -c` on the next idle |
| `close` | `ok` | Send xdg close to the focused view (no-op if none) |
| anything else | `err unknown-command` | — |

### matcompctl

`tools/matcompctl` is a dependency-free C++20 CLI (plain unix sockets, no Qt):

```
matcompctl status | workspace N | next | prev | launch CMD... | close
```

It connects to `$XDG_RUNTIME_DIR/matcomp-control.sock`, sends exactly one
line, prints the reply verbatim, and exits 0 iff the reply starts with `ok`
(usage/argument errors exit 64; connection/protocol failures exit 1). Unknown
single-word commands are forwarded so the compositor's `err unknown-command`
reply is authoritative. Build:

```
cmake -S tools/matcompctl -B build/matcompctl -G Ninja
cmake --build build/matcompctl
```

## Tests and results

All runs below were executed in WSL Ubuntu 22.04 (wlroots 0.15.1, GCC 11.4).
Note: AF_UNIX sockets cannot be bound on the Windows drvfs mount (`/mnt/c`),
so the integration test and the in-process socket check use runtime dirs on
the native Linux filesystem (`/tmp`).

1. **Compositor self-test** — `bash build/test-compositor.sh`
   (`matcomp --headless --self-test`). Extended `Server::self_test()` now:
   * switches workspaces and asserts only the active scene tree is enabled
     (`node.state.enabled`), including wrap-around of `next`/`prev`;
   * maps a real xdg toplevel from an in-process Wayland client
     (`socketpair` + `wl_client_create` + `wl_display_connect_to_fd`, shm
     buffer) and asserts: new view takes focus, focus does not leak across
     switches, returning restores the remembered focus, `move_to_workspace`
     reparents the node and moves focus correctly;
   * exercises `ControlSocket::execute()` for every command incl. error paths,
     and verifies `close` actually reaches the focused client;
   * binds a real control socket in a private temp runtime dir and performs
     `status` / `workspace` round trips over it like matcompctl does.

   Result: **PASS** — `matcomp: self-test passed (workspaces + control socket)`.

2. **Control-socket integration** — `bash build/test-workspaces.sh`.
   Starts headless matcomp with a temp `XDG_RUNTIME_DIR`, waits for the socket,
   then asserts via matcompctl:

   ```
   PASS: headless compositor started, socket at /tmp/matcomp-workspaces-test-*/matcomp-control.sock
   PASS: matcompctl status -> ok current=0 count=4
   PASS: matcompctl workspace 2 -> ok workspace=2
   PASS: matcompctl status -> ok current=2 count=4
   PASS: matcompctl next -> ok workspace=3
   PASS: matcompctl next -> ok workspace=0      (wrap)
   PASS: matcompctl prev -> ok workspace=3      (wrap)
   PASS: matcompctl prev -> ok workspace=2
   PASS: matcompctl workspace 0 -> ok workspace=0
   PASS: matcompctl launch true -> ok launched
   PASS: matcompctl launch sleep 0.2 -> ok launched
   PASS: matcompctl close -> ok
   PASS: matcompctl workspace 9 -> err bad-workspace (exit 1)
   PASS: matcompctl workspace -1 -> err bad-workspace (exit 1)
   PASS: matcompctl frobnicate -> err unknown-command (exit 1)
   PASS: compositor shut down, socket removed
   ALL WORKSPACE TESTS PASSED
   ```

3. **Builds / ctest**
   * `cmake --build build/matcomp -j4` — OK.
   * `cmake --build build/dev --target matcomp -j4` — OK
     (`build/dev/bin/matcomp --headless --self-test` also passes).
   * `ctest --test-dir build/dev` — `m3theme`, `workspace_client_test`,
     `matinstall_core_tests`, `matinstall_core_cli_safety` pass.
     `desktop_smoke_test` (shell team's new test) currently fails one
     unrelated case, `doubleClickOpensLauncher` (Qt Quick offscreen
     double-click delivery); its workspace case
     `workspaceChipsSwitchAndOsd` passes against the protocol above.

### Fixes made along the way

* `control.cpp`: added `#include <sys/stat.h>` (`fchmod` was undeclared).
* `server.hpp`: public `event_loop()` accessor for the self-test helpers.
* `apps/matinstall/CMakeLists.txt`: guard the engine `add_subdirectory` with
  `NOT MAT_ENABLE_INSTALLER` as well as `NOT TARGET matinstall_core` — the
  nested `project()` scope made the TARGET check unreliable and the dev tree
  failed to configure with duplicate targets.
* dev cache: `MAT_M3_IMPORT_PATH` pointed at `build/dev/qml/qml`; the built
  Materialized module lives in `build/dev/qml` (cache-only correction).