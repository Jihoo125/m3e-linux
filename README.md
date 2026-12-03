# Materialized Linux

<!-- Repository stats -->
![Stars](https://img.shields.io/github/stars/Jihoo125/m3e-linux?style=flat&logo=github)
![Forks](https://img.shields.io/github/forks/Jihoo125/m3e-linux?style=flat&logo=github)
![Watchers](https://img.shields.io/github/watchers/Jihoo125/m3e-linux?style=flat&logo=github)
![Issues](https://img.shields.io/github/issues/Jihoo125/m3e-linux)
![Pull Requests](https://img.shields.io/github/issues-pr/Jihoo125/m3e-linux)
![Last Commit](https://img.shields.io/github/last-commit/Jihoo125/m3e-linux)
![Commit Activity](https://img.shields.io/github/commit-activity/m/Jihoo125/m3e-linux)
![Repo Size](https://img.shields.io/github/repo-size/Jihoo125/m3e-linux)
![Code Size](https://img.shields.io/github/languages/code-size/Jihoo125/m3e-linux)
![Contributors](https://img.shields.io/github/contributors/Jihoo125/m3e-linux)

<!-- Project info -->
![License](https://img.shields.io/github/license/Jihoo125/m3e-linux)
![Version](https://img.shields.io/badge/version-0.3.2-blue)
![Status](https://img.shields.io/badge/status-alpha-orange)
![Platform](https://img.shields.io/badge/platform-x86__64-informational)
![Architecture](https://img.shields.io/badge/architecture-Intel%20%7C%20AMD-blue)
![OS](https://img.shields.io/badge/OS-Debian%2013-A81D33?logo=debian&logoColor=white)
![Kernel](https://img.shields.io/badge/kernel-Linux-FCC624?logo=linux&logoColor=black)

<!-- Technologies -->
![C++](https://img.shields.io/badge/C++-00599C?logo=cplusplus&logoColor=white)
![Qt](https://img.shields.io/badge/Qt-41CD52?logo=qt&logoColor=white)
![QML](https://img.shields.io/badge/QML-41CD52?logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-064F8C?logo=cmake&logoColor=white)
![Python](https://img.shields.io/badge/Python-3776AB?logo=python&logoColor=white)
![Bash](https://img.shields.io/badge/Bash-4EAA25?logo=gnubash&logoColor=white)
![Wayland](https://img.shields.io/badge/Wayland-FFBC00?logo=wayland&logoColor=black)
![wlroots](https://img.shields.io/badge/wlroots-compositor-informational)

<!-- Desktop / design -->
![Material Design](https://img.shields.io/badge/Material%20Design-757575?logo=materialdesign&logoColor=white)
![Material You](https://img.shields.io/badge/Material%20You-6750A4)
![Material 3](https://img.shields.io/badge/Material%203-6750A4)
![Dynamic Color](https://img.shields.io/badge/dynamic%20color-supported-6750A4)
![Dark Mode](https://img.shields.io/badge/dark%20mode-supported-222222)
![Light Mode](https://img.shields.io/badge/light%20mode-supported-FAFAFA?logoColor=black)

<!-- Build / testing -->
![Build System](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake&logoColor=white)
![Tests](https://img.shields.io/badge/tests-unit%20%2B%20QEMU-blue)
![Virtualization](https://img.shields.io/badge/VM-QEMU-FF6600?logo=qemu&logoColor=white)
![ISO](https://img.shields.io/badge/image-Live%20ISO-informational)
![UEFI](https://img.shields.io/badge/boot-UEFI-informational)
![BIOS](https://img.shields.io/badge/boot-BIOS-informational)

<!-- GitHub releases -->
![Release](https://img.shields.io/github/v/release/Jihoo125/m3e-linux)
![Latest Release](https://img.shields.io/github/release-date/Jihoo125/m3e-linux)
![Pre-release](https://img.shields.io/github/v/release/Jihoo125/m3e-linux?include_prereleases)
![Downloads](https://img.shields.io/github/downloads/Jihoo125/m3e-linux/total)

<!-- Community -->
![Open Source](https://img.shields.io/badge/open%20source-yes-brightgreen)
![Contributions](https://img.shields.io/badge/contributions-welcome-brightgreen)
![Issues Welcome](https://img.shields.io/badge/issues-welcome-blue)
![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen)
![Made with Linux](https://img.shields.io/badge/made%20with-Linux-FCC624?logo=linux&logoColor=black)
![Built Different](https://img.shields.io/badge/built-different-purple)
![Powered by C++](https://img.shields.io/badge/powered%20by-C++-00599C?logo=cplusplus&logoColor=white)
![No Telemetry](https://img.shields.io/badge/telemetry-none-success)

**A Material 3 desktop distribution for x86_64 Intel and AMD computers.**

> **Status (2026-12-03): Alpha 0.3.3 released.** P1 features on top of the 0.3.2
> P0 fix: Alt+Tab / Alt+Shift+Tab window focus cycling, real volume/brightness OSD
> on the overlay surface (PipeWire / kernel backlight events), and a panel TOP-layer
> exclusive zone so application windows no longer overlap the panel. The 0.3.x
> feature set stands: graphical installer wizard (`matinstall`), interactive desktop
> background, and fully working workspaces (control socket + `matcompctl` + panel
> switcher). Boots to the visible QML desktop in UEFI and BIOS QEMU with end-to-end
> typed-input, workspace, installer and browser gates, and on VMware Workstation
> Pro 25H2.
> Release checklist: [`docs/ALPHA-0.3.3.md`](docs/ALPHA-0.3.3.md).
> The complete distribution described in the roadmap is **not** finished: the
> music player, software center, full Settings coverage and lock screen are still
> in progress.
>
> Do not install on a production machine. Test it in a VM or on a dedicated spare
> machine.

---

## Table of contents

- [What is Materialized Linux?](#what-is-materialized-linux)
- [What is implemented](#what-is-implemented)
- [Current scope versus the full vision](#current-scope-versus-the-full-vision)
- [Requirements](#requirements)
- [Build](#build)
- [Run and test locally](#run-and-test-locally)
- [Build the live ISO](#build-the-live-iso)
- [Test in QEMU](#test-in-qemu)
- [Running on other hypervisors](#running-on-other-hypervisors)
- [Repository map](#repository-map)
- [Documentation](#documentation)
- [Release history](#release-history)
- [Contributing](#contributing)
- [License and upstream credits](#license-and-upstream-credits)

---

## What is Materialized Linux?

Materialized Linux is a **real Debian 13 (trixie) based x86_64 distribution** with
a custom Wayland compositor, a custom Material 3 desktop shell, and a suite of
Material 3 system applications. It is not a theme, not a mockup, and not a web UI.
Every component is a real Linux system component: the compositor speaks Wayland
over wlroots, the shell renders QML over Qt Quick, Settings talks to
NetworkManager/BlueZ/UPower/UDisks2/logind/timedated over D-Bus, and the installer
wraps a safety-gated C++ engine that partitions, formats, deploys and configures a
real disk.

The design language is **Material 3 Expressive**: dynamic color derived from the
wallpaper via a from-spec CAM16/HCT implementation (`libm3`), spring-physics motion
tokens, press shape morphing, emphasized variable-weight typography, and a single
token source of truth compiled into every consumer (QML, C++, GTK CSS, xrdb, icons).
No hand-written colors anywhere in the tree.

### Key principles

| Principle | Implementation |
|---|---|
| One coherent design language | `design/tokens/*.json` → token compiler → generated artifacts for every toolkit |
| Real dynamic color (Material You) | From-spec CAM16/HCT in `libm3`, verified against material-color-utilities fixtures |
| Smooth animation on modest hardware | Damage-tracked scene-graph compositing; QML animations client-side; compositor animates only window geometry |
| Everything is a real system component | No mock UI, no simulated installs, no telemetry |
| Reproducible, scriptable build | Pinned upstream sources with SHA-256, Debian snapshot mirror pinning |
| Installable on UEFI and legacy BIOS | GRUB 2 hybrid ISO with both `i386-pc` and `x86_64-efi` paths |

---

## What is implemented

### Compositor (`matcomp`)

Real C++20 Wayland server over wlroots (pinned 0.15 ABI):

- Headless and DRM/libinput hardware backends
- xdg-shell windows with focus, snapping, maximizing, fullscreen
- **Layer-shell surfaces correctly routed by layer** (BACKGROUND/BOTTOM/TOP/OVERLAY)
  — fixed in 0.3.2; previously all layers were parented into `top_tree_`
- Four workspaces with per-workspace scene trees, keyboard focus restoration,
  and pointer re-hit-testing on switch
- Control socket (`$XDG_RUNTIME_DIR/matcomp-control.sock`) + `matcompctl` CLI
- XKB keyboard input, libinput pointer input, software cursors locked per output
- wlr-screencopy screen capture for the screenshot tool
- App-launch hotkeys: Ctrl+Alt+T (terminal), Ctrl+Alt+B (browser), Ctrl+Alt+I (installer)
- Workspace hotkeys: Super+1..4, Super+Tab/Super+Shift+Tab cycle, Super+Shift+1..4 move
- Window management: Super+arrows snap, Super+M maximize, Super+F fullscreen, Super+Q close

### Material 3 engine (`libm3`)

Dependency-free C++20, fully unit-testable on any host:

- CAM16 forward/inverse transforms with M3 viewing conditions
- HCT solver (bisection + Newton on the CAM16 inverse)
- Tonal palettes (tones 0–100), core palette (primary/secondary/tertiary/neutral/error)
- Dynamic schemes: TonalSpot, Expressive, Fidelity, Vibrant, Monochrome, Content, Neutral
- Celebi quantization (Wu box → k-means in HCT) + Score ranking for wallpaper seeds
- Contrast-aware color roles, temperature cache for expressive schemes
- Token loader: resolves role → HCT → ARGB tables, emits scheme.json/theme.qml/gtk.css/xrdb

### Material 3 Expressive

- Spring-physics motion tokens: under-damped spatial springs, critically damped effects springs
- Press shape morphing on buttons, spring-driven switch thumbs
- Emphasized variable-weight typography (`fontEmphasized`, `M3Label.emphasized`)
- Expressive color variant selectable in Settings → Appearance → Color style
- Bounded overshoot easing for scale/opacity (raw SpringAnimation diverges on scale factors)

### Live theme service (`matsessiond`)

- Decodes wallpaper with Qt, downscales to ≤128×128, runs QuantizerCelebi + Score
- Builds light + dark DynamicScheme for the user's variant/contrast choice
- Writes artifacts atomically to `/run/user/$UID/materialized/theme/`
- Publishes `org.materialized.Theme1` D-Bus API; pushes updates to all clients
- Generates Firefox `userChrome.css` from the live scheme

### Material shell (`matshell`)

One process, multiple Wayland surfaces:

- **Background layer**: wallpaper, dock, panel, launcher, quick settings, notifications
- **Overlay layer** (new in 0.3.2): desktop context menu + workspace OSD above app windows
- Top panel with clock, workspace chips, tray, quick-settings & notification buttons
- Application launcher with fuzzy search
- Notification service (`org.freedesktop.Notifications`)
- Quick settings with real volume/brightness backends (PipeWire, kernel backlight)
- XDG autostart (honors OnlyShowIn/NotShowIn/Hidden)
- Right-click desktop context menu with real launch entries
- Double-click opens launcher; single click dismisses overlays
- Workspace chips with active emphasis + change OSD

### Applications

All apps share `libm3-qt` components, `libmatdbus`, and consistent `.desktop`/icons:

| App | Backend | Notes |
|---|---|---|
| Calculator (`matcalc`) | Expression parser (shunting-yard) + history | Unit tested |
| Text editor (`mattext`) | QTextDocument, atomic writer | Unit tested |
| System monitor (`matsysmon`) | `/proc`, `/sys`, systemd D-Bus | Per-process list |
| File manager (`matfiles`) | Qt file model, GIO mounts | Grid/list, tabs |
| Settings (`matsettings`) | D-Bus: NM, BlueZ, UPower, UDisks2, logind, timedated | Real controllers |
| Terminal (`matterminal`) | GTK4 + VTE, forkpty PTY + VT emulator | Documented exception (D-022) |
| Image viewer (`matview`) | Qt ImageFormats, directory browsing | Metadata, navigation |
| Screenshot (`matshot`) | wlr-screencopy-unstable-v1 client | Region/window/fullscreen |
| Calendar (`matcal`) | Persistent JSON events | Unit tested |
| Browser (`matbrowser`) | Firefox ESR + generated M3 chrome | Native Wayland, dedicated profile |
| Installer (`matinstall`) | QML wizard wrapping matinstall-core | 7-step, safety-gated |

### Installer

Graphical wizard (`matinstall`) wrapping the safe engine (`matinstall-core`):

- Welcome → Disk (real `lsblk` enumeration, live media excluded) → Options
  (ext4 default / Btrfs, hostname/username/password) → Summary (dry-run plan,
  password-redacted) → Confirm (erase checkbox gates Install) → Progress (live
  subprocess stream) → Done (Reboot on click only)
- No simulated installs, no fake progress, no telemetry
- Openable from the live desktop menu or Ctrl+Alt+I
- Engine independently requires `destructive:true` + `--i-understand-this-erases-data`,
  euid 0, readable SquashFS, unmounted whole disk, full tool preflight

### Image pipeline

- Real Debian 13 live rootfs via debootstrap/live-build
- squashfs root + tmpfs overlay (own initramfs hook, not casper)
- GRUB hybrid UEFI/BIOS ISO (El Torito EFI + i386-pc boot image)
- QEMU acceptance harness with serial gates, screendump capture, VNC input injection
- SHA-256 + package manifest recorded per release

---

## Current scope versus the full vision

| Area | Alpha 0.3.2 | Full roadmap |
|---|---|---|
| Wayland compositor | Working core, correct layer routing, overlay surface, workspaces, control socket, screencopy, hotkeys | Lock, gamma/Night Light, XWayland, decorations, gestures |
| Dynamic theming | Wallpaper → scheme → live QML theme; Expressive variant + spring motion | Full contrast/density matrix, GTK compatibility polish |
| Desktop shell | Panel, launcher, notifications, quick settings, XDG autostart, overlay menu/OSD | Overview, tray, gestures, lock screen |
| Applications | 10 apps + Firefox ESR + installer wizard | Software center, music player |
| Settings | Appearance, basic network info, hostname, timezone, keyboard, storage/about | Complete NM/BlueZ/UPower/UDisks2/PackageKit coverage |
| Installation | Graphical wizard + safe core + live ISO | Unattended install VM matrix, dual-boot, Btrfs snapshots, real-hardware validation |
| Platforms | x86_64, Debian 13, Wayland, systemd, GRUB hybrid UEFI/BIOS | Performance/accessibility sign-off, real GPU validation |

The remaining work is tracked in [`docs/ROADMAP.md`](docs/ROADMAP.md) and
[`docs/TODO.md`](docs/TODO.md). [`docs/DECISIONS.md`](docs/DECISIONS.md) records
the architecture choices.

---

## Requirements

For development on Windows, WSL2 Ubuntu is sufficient. For an ISO build, use a
Linux host or WSL2 with the following installed:

```bash
bash build/bootstrap-wsl.sh --all
bash build/bootstrap-runtime.sh
```

The scripts install GCC/CMake/Ninja, Qt 6, wlroots, Wayland development files,
D-Bus/system libraries, debootstrap, live-build, squashfs-tools, xorrisofs,
GRUB, and QEMU. Debian 13 is the release target; Ubuntu 22.04 is the development
compatibility environment and has older Qt/wlroots APIs.

If WSL clock drift causes `Release file ... is not valid yet` or Ninja repeatedly
re-runs CMake, run:

```bash
sudo bash build/fix-wsl-clock.sh
sudo bash build/normalize-source-times.sh
```

Nested virtualization is optional. If `/dev/kvm` is unavailable, QEMU uses TCG
and is slower. Enable in `%USERPROFILE%\.wslconfig`:

```ini
[wsl2]
nestedVirtualization=true
```

Then `wsl --shutdown` from Windows and reopen WSL.

---

## Build

Build the pieces used by the live session:

```bash
# In WSL, from the repository root
cmake -S libs/libm3 -B build/m3 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/m3 --parallel

cmake -S compositor/matcomp -B build/matcomp -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/matcomp --parallel

cmake -S libs/libm3-qt -B build/qml -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DQT_QML_OUTPUT_DIRECTORY="$PWD/build/qml"
cmake --build build/qml --parallel

cmake -S shell/matsessiond -B build/matsessiond -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/matsessiond --parallel

cmake -S shell/matshell -B build/matshell -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/matshell --parallel

bash build/build-core-apps.sh
```

Or use the unified preset:

```bash
cmake --preset dev
cmake --build --preset dev -j4
ctest --test-dir build/dev --output-on-failure
```

Presets: `dev` (Debug, all components + tests), `rel` (Release + LTO),
`nogui` (color engine/tools only), `asan` (AddressSanitizer/UBSan).

---

## Run and test locally

### Compositor and a real Qt/Wayland client

```bash
bash build/test-compositor.sh
bash build/test-wayland-client.sh
```

### Live wallpaper-derived theme

```bash
bash build/test-theme.sh
```

Generates a scheme from `design/wallpaper/materialized-dawn.png`, loads it in the
QML gallery, and captures a screenshot in `build/screenshots/`.

### Shell screenshot

```bash
bash build/screenshot-shell.sh
```

### Unit tests

```bash
bash build/test-installer.sh
python3 -m unittest tests.unit.token_compiler_test -v
ctest --test-dir build/matshell --output-on-failure
ctest --test-dir build/qml --output-on-failure
```

### Workspace integration

```bash
bash build/test-workspaces.sh
```

Starts headless matcomp, exercises every control-socket command via matcompctl,
asserts wrap-around, error paths, and clean shutdown.

---

## Build the live ISO

```bash
sudo bash platform/iso/build.sh
```

Output:

```text
build/iso/materialized-0.3.3-amd64.iso
build/iso/materialized-0.3.3-amd64.iso.sha256
build/iso/materialized-0.3.3-amd64.iso.packages
```

The live environment uses a `materialized` account with password `materialized`.
That account is for evaluation only; change/remove it before using the image
outside a VM. TTY1 starts the Materialized session. Other TTYs remain available
for recovery.

Fast repack after code changes (no full debootstrap):

```bash
bash build/rebuild-session-iso.sh
```

---

## Test in QEMU

```bash
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.3-amd64.iso --mode uefi
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.3-amd64.iso --mode bios
```

The harness gates on real serial output:

- `Materialized session started` + `Shell visible=1 exposed=1`
- Typed `echo input-ok > /dev/ttyS0` executes
- Super+2 + `matcompctl status` → `ok current=1`
- Installer wizard opens (`matinstall: wizard started`)
- Desktop-menu click-through (`menu-ok` on serial)
- Firefox via Ctrl+Alt+B

Screenshots and logs are saved in `build/vm/`. Use `--keep-running` to inspect
the VM and `--timeout 360` on a slow TCG host.

---

## Running on other hypervisors

See [`docs/RUNNING-ON-VMS.md`](docs/RUNNING-ON-VMS.md) for the full matrix:

| Hypervisor | Status | Notes |
|---|---|---|
| QEMU/KVM (UEFI + BIOS) | ✅ verified | virtio-vga, pixman software renderer |
| VMware Workstation Pro 25H2 | ✅ boot + input verified | SVGA II, 3D off |
| VirtualBox 7.x | 🧪 expected | VMSVGA, 3D off |
| Hyper-V Gen 2 | 🧪 expected | hyperv_drm, Secure Boot off |
| GNOME Boxes / virt-manager | 🧪 expected | virtio video, UEFI |
| UTM (Apple Silicon) | 🧪 slow emulation | x86_64 TCG, virtio-gpu-pci |

Requirements: x86_64 guest, DRM/KMS virtual GPU, Secure Boot OFF, ≥2 vCPUs,
≥3 GB RAM, 3D acceleration NOT required.

---

## Repository map

```text
libs/libm3/              Material color engine (CAM16/HCT, palettes, schemes)
libs/libm3-qt/           Qt/QML theme singleton and Material controls
libs/libmatdbus/         Thin D-Bus binding layer
compositor/matcomp/      wlroots Wayland compositor
compositor/protocols/    Vendored Wayland XML + generated bindings
shell/matsessiond/       Wallpaper/theme/session service
shell/matshell/          Panel, launcher, notifications, quick settings, overlay
apps/                    Core system applications (10 + installer)
installer/matinstall-core/  Safe installation engine
platform/                Packaging, live ISO, session integration, configs
design/                  Material tokens, specs, wallpapers
tests/                   Unit, VM, and autopilot tests
tools/                   matcompctl, token compiler, icon build, reference checks
build/                   Bootstrap scripts, CMake presets, CI, release automation
docs/                    Architecture, decisions, roadmap, build, release checklists
third_party/             Pinned upstream sources (material-color-utilities)
```

---

## Documentation

Canonical documentation lives in the **Zensical docs site**:
<https://docs.m3e.jihoo125.it.kr/> (source:
[Jihoo125/m3e-linux-docs](https://github.com/Jihoo125/m3e-linux-docs)).

The GitHub wiki is kept as a mirror. Key documents in this repo:

| Document | Purpose |
|---|---|
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) | System design from firmware to pixels |
| [`docs/DECISIONS.md`](docs/DECISIONS.md) | Every consequential choice with rationale |
| [`docs/ROADMAP.md`](docs/ROADMAP.md) | Milestones and completion state |
| [`docs/BUILDING.md`](docs/BUILDING.md) | Build commands that exist in the tree |
| [`docs/RUNNING-ON-VMS.md`](docs/RUNNING-ON-VMS.md) | Hypervisor matrix and troubleshooting |
| [`docs/TODO.md`](docs/TODO.md) | Current short-term task list |
| [`docs/ALPHA-0.3.2.md`](docs/ALPHA-0.3.2.md) | Latest release checklist |
| [`docs/integration/`](docs/integration/) | Desktop/workspaces/installer integration notes |

Project site: <https://m3e-linux-site.vercel.app/>
([Jihoo125/m3e-linux-site](https://github.com/Jihoo125/m3e-linux-site))

---

## Release history

| Version | Date | Highlights | ISO SHA-256 |
|---|---|---|---|
| 0.3.2 | 2026-12-03 | P0 fix: correct layer routing + overlay menu/OSD | *(recorded on release)* |
| 0.3.1 | 2026-12-03 | Hardening: debug removal, harness reliability, EOL normalization | `6d7b8ec3…` |
| 0.3.0 | 2026-11-30 | Installer wizard, desktop interaction, workspaces | `6c21c31e…` |
| 0.2.1 | 2026-11-21 | Input/cursor correctness, demo autostart removed | `c5d2b42c…` |
| 0.2.0 | 2026-11-21 | Expressive motion, 4 new apps, Firefox ESR | `c7956d68…` |
| 0.1.0 | 2026-11-19 | Runnable desktop base, UEFI+BIOS boot | `8986f897…` |

Every release is committed, tagged, and pushed to
<https://github.com/Jihoo125/m3e-linux.git> as
`Qwen4-Max wooo <jihoo.lee@jihoo125.it.kr>` via `build/release.sh`.

---

## Contributing

See [`CONTRIBUTING.md`](CONTRIBUTING.md). Security reports:
[`SECURITY.md`](SECURITY.md) (email: jihoo.lee@jihoo125.it.kr).

---

## License and upstream credits

MIT license. See [`LICENSE.md`](LICENSE.md) and [`NOTICE.md`](NOTICE.md).

Materialized Linux uses Debian, Qt, wlroots, Linux, systemd, GRUB, PipeWire,
NetworkManager, BlueZ, UPower, UDisks2, PackageKit, Inter, and Noto. The Material
color implementation follows the public Material Color Utilities algorithms;
upstream reference sources are retained under `third_party/` with their license.

No telemetry is collected by the session components. Crash and test artifacts
stay local unless you explicitly share them.