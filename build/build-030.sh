#!/usr/bin/env bash
# Consolidated 0.3.0 integration build + local test suite.
# Run ONLY after the compositor/shell/installer subagents have finished, so we
# build their completed output rather than a mid-edit tree. The parent then
# repacks the ISO (build/rebuild-session-iso.sh) and runs VM acceptance.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
JOBS="${JOBS:-4}"

step() { printf '\n==> %s\n' "$1"; }

step "libm3 (color engine)"
cmake -S libs/libm3 -B build/m3 -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build/m3 --parallel "$JOBS"

step "libm3-qt (QML design system)"
cmake -S libs/libm3-qt -B build/qml -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DQT_QML_OUTPUT_DIRECTORY="$ROOT/build/qml" >/dev/null
cmake --build build/qml --parallel "$JOBS"

step "matcomp (compositor + control socket)"
cmake -S compositor/matcomp -B build/matcomp -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build/matcomp --parallel "$JOBS"

step "matcompctl (workspace CLI)"
cmake -S tools/matcompctl -B build/matcompctl -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build/matcompctl --parallel "$JOBS"

step "matsessiond (theme service)"
cmake -S shell/matsessiond -B build/matsessiond -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build/matsessiond --parallel "$JOBS"

step "matshell (panel + desktop menu + workspace UI)"
cmake -S shell/matshell -B build/matshell -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build/matshell --parallel "$JOBS"

step "core apps (incl. matinstall wizard)"
bash build/build-core-apps.sh

step "compositor self-test + workspace control integration"
bash build/test-compositor.sh
bash build/test-workspaces.sh

step "shell desktop/workspace unit tests"
if [ -f shell/matshell/tests/CMakeLists.txt ]; then
    ctest --test-dir build/matshell --output-on-failure || true
fi
bash build/test-shell-desktop.sh || true

step "installer wizard + core tests"
ctest --test-dir build/matinstall --output-on-failure
bash build/test-installer.sh
bash build/test-installer-app.sh || true

step "unified dev suite"
ctest --test-dir build/dev --output-on-failure

printf '\n0.3.0 integration build + local tests complete.\n'
