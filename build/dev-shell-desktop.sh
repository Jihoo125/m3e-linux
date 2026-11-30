#!/usr/bin/env bash
# Dev loop for the interactive desktop + workspace switcher: rebuild matshell,
# capture the desktop states (context menu, launcher, workspace chips/OSD) via
# the offscreen smoke test, then run the shell as a real Wayland client under
# the headless compositor and grab a full-shell screenshot.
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

mkdir -p "$ROOT/build/screenshots"
export MAT_SHELL_SHOT_DIR="$ROOT/build/screenshots"
"$ROOT/build/matshell/tests/desktop_smoke_test"

if [ -x "$ROOT/build/matcomp/matcomp" ]; then
    export WLR_RENDERER=pixman
    rm -f "$XDG_RUNTIME_DIR/wayland-0" "$XDG_RUNTIME_DIR/wayland-0.lock"
    "$ROOT/build/matcomp/matcomp" --headless > "$ROOT/build/desktop-comp.log" 2>&1 &
    COMP=$!
    trap 'kill "$COMP" 2>/dev/null || true; wait "$COMP" 2>/dev/null || true' EXIT
    for _ in $(seq 1 50); do [ -S "$XDG_RUNTIME_DIR/wayland-0" ] && break; sleep 0.1; done
    if [ -S "$XDG_RUNTIME_DIR/wayland-0" ]; then
        export WAYLAND_DISPLAY=wayland-0
        export QT_QPA_PLATFORM=wayland
        export QT_QUICK_BACKEND=software
        export QT_QUICK_CONTROLS_STYLE=Basic
        export LIBGL_ALWAYS_SOFTWARE=1
        export MAT_SCREENSHOT_PATH="$ROOT/build/screenshots/shell-desktop-wayland.png"
        "$ROOT/build/matshell/matshell" > "$ROOT/build/desktop-shell.log" 2>&1 || true
    fi
fi
echo "Screenshots in $ROOT/build/screenshots:"
ls -1 "$ROOT/build/screenshots" | grep -E 'desktop-|shell-desktop' || true