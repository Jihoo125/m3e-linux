#!/usr/bin/env bash
# Verify matinstall: backend unit tests, offscreen QML load with the exact
# startup marker, and (when matcomp is built) a real Wayland client smoke test
# under the headless compositor. No test writes to any disk.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
BUILD="${BUILD_DIR:-$ROOT/build/matinstall}"

bash "$ROOT/build/dev-installer-app.sh"

export QML2_IMPORT_PATH="$ROOT/build/qml/qml"
export QT_QUICK_CONTROLS_STYLE=Basic
export QT_QUICK_BACKEND=software
export LIBGL_ALWAYS_SOFTWARE=1
MARKER='matinstall: wizard started (live mode)'

echo "== offscreen QML load check =="
QT_QPA_PLATFORM=offscreen "$BUILD/matinstall" > "$ROOT/build/matinstall-offscreen.log" 2>&1 &
PID=$!
sleep 3
if ! kill -0 "$PID" 2>/dev/null; then
    echo "matinstall: FAILED to stay alive offscreen" >&2
    cat "$ROOT/build/matinstall-offscreen.log" >&2
    exit 1
fi
kill "$PID" 2>/dev/null || true
wait "$PID" 2>/dev/null || true
if ! grep -qF "$MARKER" "$ROOT/build/matinstall-offscreen.log"; then
    echo "matinstall: startup marker missing from stderr" >&2
    cat "$ROOT/build/matinstall-offscreen.log" >&2
    exit 1
fi
echo "matinstall: offscreen load OK, startup marker present"

if [ -x "$ROOT/build/matcomp/matcomp" ]; then
    echo "== Wayland client smoke test (headless matcomp) =="
    export XDG_RUNTIME_DIR="/tmp/materialized-matinstall-$UID"
    mkdir -p "$XDG_RUNTIME_DIR"
    chmod 0700 "$XDG_RUNTIME_DIR"
    export WLR_RENDERER=pixman
    rm -f "$XDG_RUNTIME_DIR/wayland-0" "$XDG_RUNTIME_DIR/wayland-0.lock"
    "$ROOT/build/matcomp/matcomp" --headless > "$ROOT/build/matinstall-comp.log" 2>&1 &
    COMP=$!
    trap 'kill "$COMP" 2>/dev/null || true; wait "$COMP" 2>/dev/null || true' EXIT
    for _ in $(seq 1 50); do [ -S "$XDG_RUNTIME_DIR/wayland-0" ] && break; sleep 0.1; done
    if [ ! -S "$XDG_RUNTIME_DIR/wayland-0" ]; then
        echo "matcomp did not create the Wayland socket" >&2
        cat "$ROOT/build/matinstall-comp.log" >&2
        exit 1
    fi
    WAYLAND_DISPLAY=wayland-0 QT_QPA_PLATFORM=wayland "$BUILD/matinstall" \
        > "$ROOT/build/matinstall-wayland.log" 2>&1 &
    APP=$!
    sleep 3
    if ! kill -0 "$APP" 2>/dev/null; then
        echo "matinstall: FAILED to stay alive as a Wayland client" >&2
        cat "$ROOT/build/matinstall-wayland.log" >&2
        exit 1
    fi
    kill "$APP" 2>/dev/null || true
    wait "$APP" 2>/dev/null || true
    grep -qF "$MARKER" "$ROOT/build/matinstall-wayland.log" || {
        echo "matinstall: startup marker missing under Wayland" >&2
        cat "$ROOT/build/matinstall-wayland.log" >&2
        exit 1
    }
    echo "matinstall: running as a real Wayland client, startup marker present"
else
    echo "== skipping Wayland smoke test: build/matcomp/matcomp not built =="
fi

echo "== matinstall-core regression (existing tests must stay green) =="
bash "$ROOT/build/test-installer.sh"
echo "matinstall: all checks passed"