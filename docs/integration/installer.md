# Installer integration (matinstall)

The graphical installer is a Qt 6 / QML wizard in `apps/matinstall/` wrapped
around the dependency-free, safety-gated engine in
`installer/matinstall-core/`. The wizard never talks to disks directly: every
destructive capability lives in the core engine, and the GUI only adds
enumeration, firmware detection, dry-run preview and explicit confirmation.

## Components

| Piece | Path | Role |
| --- | --- | --- |
| Wizard binary | `apps/matinstall/main.cpp` | QML host + private `--install-worker` mode |
| Backend | `apps/matinstall/install_backend.cpp/.hpp` | `InstallBackend` QObject exposed to QML as `installer` |
| Pages | `apps/matinstall/Main.qml`, `WelcomePage.qml`, `DiskPage.qml`, `OptionsPage.qml`, `SummaryPage.qml`, `ConfirmPage.qml`, `ProgressPage.qml`, `DonePage.qml` | 7-step wizard (Welcome → Disk → Options → Summary → Confirm → Progress → Done) |
| Engine | `installer/matinstall-core/` (`matinstall_core` static lib + `matinstall-core` CLI) | answer validation, read-only probing, dry-run planning, gated execution |
| Unit tests | `apps/matinstall/install_test.cpp` | backend tests (filtering, gates, redaction, plan) |
| Desktop entry | `platform/packages/desktop-entries/matinstall.desktop` | live-session launcher (`Exec=matinstall`) |
| Staging | `platform/packages/stage-session.sh` | copies `build/matinstall/matinstall` into the session rootfs |

The QML pages use the shared `Materialized` M3 module (`libs/libm3-qt`). At
runtime the module is resolved through `QML2_IMPORT_PATH` (development:
`build/qml/qml`; live session: `/usr/share/materialized/qml`, exported by
`stage-session.sh` / the session startup).

## Build and test

Development host: WSL Ubuntu 22.04, Qt 6.2.4, CMake 3.22, Ninja. All commands
run from the repository root.

```bash
cmake -S apps/matinstall -B build/matinstall -G Ninja \
      -DCMAKE_BUILD_TYPE=Release -DMAT_ENABLE_TESTS=ON
cmake --build build/matinstall -j4
ctest --test-dir build/matinstall --output-on-failure
```

Verified output (2026-11-27):

```text
1/3 Test #1: matinstall .......................   Passed    0.02 sec
2/3 Test #2: matinstall_core_tests ............   Passed    0.01 sec
3/3 Test #3: matinstall_core_cli_safety .......   Passed    0.18 sec
100% tests passed, 0 tests failed out of 3
```

The existing engine regression must stay green and is run unchanged:

```bash
bash build/test-installer.sh
```

```text
1/2 Test #1: matinstall_core_tests ............   Passed    0.01 sec
2/2 Test #2: matinstall_core_cli_safety .......   Passed    0.20 sec
100% tests passed, 0 tests failed out of 2
```

The full wizard acceptance script (build + unit tests + offscreen QML load +
optional Wayland smoke test under headless `matcomp` + engine regression):

```bash
bash build/test-installer-app.sh
# => matinstall: all checks passed
```

`build/dev-installer-app.sh` is the build+test subset used by it.

## Safety requirements (verified in source)

1. **Disk enumeration is read-only and conservative.**
   `InstallBackend::enumerateDisks()` runs
   `lsblk -J -b -o NAME,SIZE,MODEL,TRAN,TYPE,MOUNTPOINTS` and nothing else.
   `filterDiskJson()` keeps only `type == "disk"` rows with positive size and
   excludes `loop*`, `zram*`, `sr*`, `ram*`, `fd*`, `dm-*` names. Mountpoints
   are collected recursively through partition children; any disk with *any*
   mount (including `[SWAP]`) is excluded, and live mountpoints (`/`, `/cdrom`,
   `/run/live`, `/lib/live/mount`, incl. subpaths) mark live media. Covered by
   `testDiskFiltering` / `testLiveMountpoints`.
2. **Firmware detection** is `QFileInfo("/sys/firmware/efi").isDir()` →
   `"uefi"`, otherwise `"bios"` (`detectFirmware()` / `firmwareFromPath()`).
3. **`plan()` is dry-run only.** It validates the answer
   (`matinstall::parse_answer`), re-checks disk eligibility, probes geometry
   read-only (`inspect_disk`, refuses read-only/in-use disks) and calls
   `make_installation_plan` + `installation_plan_to_json`. No command is ever
   executed; the plan JSON carries `"dry_run": true` and redacted stdin
   (`chpasswd  # stdin: <redacted>`).
4. **`install()` is explicitly gated.** `installRefusalReason()` refuses when
   an install is already running, when no validated plan exists, or when the
   `confirmed` property (set only by the erase checkbox on the Confirm page)
   is false. It then re-enumerates disks and refuses if the target became
   live media / mounted / absent. The core engine independently requires
   `destructive:true` **and** `--i-understand-this-erases-data`, euid 0, a
   readable regular SquashFS, an unmounted whole disk and a full tool
   preflight before its first destructive step.
5. **Passwords are never logged.** The user password is remembered at
   `plan()` time; every log line passes `redactSecrets()` before `appendLog`
   / `logText`. The worker redacts with the answer password before printing.
   The sudo password travels over stdin only (`sudo -S -p ''`), is remembered
   for redaction, and never appears in argv. The answer file is written 0600
   inside a private `QTemporaryDir` (0700) and removed when the worker ends.
   Covered by `testDryRunPlanRedaction` / `testLogSignalRedaction`.
6. **QML gating.** The Install button is `enabled: eraseCheck.checked &&
   !installer.installing`; leaving the Confirm page resets
   `installer.confirmed = false` (`Main.qml onStepChanged`). Summary shows the
   real dry-run plan; Progress streams redacted worker log lines.
7. **Startup marker.** After a successful QML load, `main.cpp` prints exactly
   `matinstall: wizard started (live mode)` to stderr (the VM acceptance gate
   greps for this line). Verified offscreen (see below).

## Safe runtime checks

`build/agent-matinstall-runtime.sh` performs only read-only / refusal-path
checks (no real disk is ever written):

1. read-only `lsblk` with the backend's exact query;
2. `matinstall-core plan` with supplied geometry (no device probing) —
   asserts `"dry_run": true`, password absent, `chpasswd` stdin redacted;
3. `plan` against a nonexistent disk → refused
   (`not an existing direct block device`);
4. `matinstall-core run` without `destructive:true` → refused
   (`run requires destructive:true in the answer`);
5. `matinstall --install-worker … --i-understand-this-erases-data` as
   non-root → refused at the euid gate before any device access
   (`root is required…`, `MATINSTALL-RESULT {"success":false…}`), password
   absent from output;
6. worker without the erase flag → usage refusal, exit 64;
7. offscreen QML load (`QT_QPA_PLATFORM=offscreen`,
   `QML2_IMPORT_PATH=build/qml/qml`, `QT_QUICK_BACKEND=software`): wizard
   stays alive and stderr contains the exact startup marker.

Verified output ends with `== all safe runtime checks passed ==`.

## Live-session integration

- `stage-session.sh` copies `build/matinstall/matinstall` to `/usr/bin` and
  installs `matinstall.desktop`; the session exports
  `QML2_IMPORT_PATH=/usr/share/materialized/qml`.
- The install source is auto-detected from the live medium
  (`/run/live/medium/live/filesystem.squashfs`, legacy `/lib/live/mount`,
  `/cdrom` variants) and can be overridden with `MATINSTALL_SOURCE`
  (used by tests; the Welcome page warns when no image is found).
- Non-root wizard runs authenticate through `sudo` (live-user password field
  on the Confirm page); root runs spawn the worker directly.
- Reboot is only ever triggered by the explicit Reboot button on the Done
  page (`systemctl reboot`).

## Risks and limitations

- **Whole-disk erase is irreversible.** The only protections are the gates
  above; a user who confirms on real hardware loses the target disk. The
  wizard deliberately offers no partition-level or dual-boot install.
- **Mounted-disk exclusion is conservative but not a security boundary
  against root.** A root user can still invoke `matinstall-core run`
  directly with a crafted answer; the engine's own gates (unmounted whole
  disk, live-media refusal, tool preflight) are the last line of defense.
- **WSL/dev hosts enumerate virtual disks.** On WSL, unmounted virtual disks
  (e.g. a small unmounted `sda`) appear as eligible targets. Never confirm an
  install on a dev host; acceptance testing uses VMs with disposable disks.
- **Qt 6.2 compatibility.** The M3 module is loaded as a filesystem plugin
  module on Qt 6.2/6.4 (no resource-only qmldir plugins); `QML2_IMPORT_PATH`
  must point at a built module or the wizard exits before the marker.
- **No percentage progress.** The Progress page shows the real streamed log
  only; a stalled tool (e.g. slow `unsquashfs`) looks like a stall, by design.
- **sudo password handling** relies on `sudo -S` stdin; a misconfigured
  live user without sudo rights fails with an authentication error surfaced
  on the Done page, never a partial install (the worker gates run first).
- **Log redaction is substring-based.** Secrets are scrubbed from every log
  path, but a tool that transforms a password (hashing, encoding) before
  printing would not be caught; the core only ever feeds passwords via
  stdin to `chpasswd`/`useradd` to avoid this.