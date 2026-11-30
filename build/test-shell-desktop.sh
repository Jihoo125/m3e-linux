#!/usr/bin/env bash
# Build matshell, run its ctest suite (workspace-client parsing + desktop
# interaction smoke with real mouse events), then verify the shell maps and
# exposes as a real Wayland client under the headless compositor.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

cmake -S shell/matshell -B build/matshell -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/matshell -j4

export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-$ROOT/build/desktop-runtime}"
mkdir -p "$XDG_RUNTIME_DIR/materialized/theme"
chmod 0700 "$XDG_RUNTIME_DIR"
export QML2_IMPORT_PATH="$ROOT/build/qml/qml${QML2_IMPORT_PATH:+:$QML2_IMPORT_PATH}"
if [ -x "$ROOT/build/matsessiond/matsessiond" ] && [ -f "$ROOT/design/wallpaper/materialized-dawn.png" ]; then
    "$ROOT/build/matsessiond/matsessiond" --once --no-dbus \
        --output "$XDG_RUNTIME_DIR/materialized/theme" \
        --wallpaper "$ROOT/design/wallpaper/materialized-dawn.png" --mode "${MAT_MODE:-dark}" || true
    export MAT_SCHEME_PATH="$XDG_RUNTIME_DIR/materialized/theme/scheme-${MAT_MODE:-dark}.json"
    export MAT_WALLPAPER="$ROOT/design/wallpaper/materialized-dawn.png"
fi

ctest --test-dir build/matshell --output-on-failure

# Headless compositor smoke (pattern of build/test-wayland-client.sh).
if [ ! -x "$ROOT/build/matcomp/matcomp" ]; then
    echo "matcomp not built; skipping the Wayland smoke (ctest already ran)."
    exit 0
fi
export WLR_RENDERER=pixman
rm -f "$XDG_RUNTIME_DIR/wayland-0" "$XDG_RUNTIME_DIR/wayland-0.lock"
"$ROOT/build/matcomp/matcomp" --headless > "$ROOT/build/desktop-comp.log" 2>&1 &
COMP=$!
trap 'kill "$COMP" 2>/dev/null || true; wait "$COMP" 2>/dev/null || true' EXIT
for _ in $(seq 1 50); do [ -S "$XDG_RUNTIME_DIR/wayland-0" ] && break; sleep 0.1; done
[ -S "$XDG_RUNTIME_DIR/wayland-0" ] || { cat "$ROOT/build/desktop-comp.log"; exit 1; }
export WAYLAND_DISPLAY=wayland-0
export QT_QPA_PLATFORM=wayland
export QT_QUICK_BACKEND=software
export QT_QUICK_CONTROLS_STYLE=Basic
export LIBGL_ALWAYS_SOFTWARE=1
mkdir -p "$ROOT/build/screenshots"
export MAT_SCREENSHOT_PATH="$ROOT/build/screenshots/shell-desktop-wayland.png"
"$ROOT/build/matshell/matshell" > "$ROOT/build/desktop-shell.log" 2>&1
grep -q "Saved" "$ROOT/build/desktop-shell.log" || { cat "$ROOT/build/desktop-shell.log"; exit 1; }
echo "matshell mapped, exposed and captured under headless matcomp."