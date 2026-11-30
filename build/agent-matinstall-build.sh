#!/usr/bin/env bash
# Subagent helper: configure + build the matinstall wizard standalone.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
echo "== toolchain =="
cmake --version | head -1
ninja --version
qmake6 --version 2>/dev/null || true
ls /usr/lib/x86_64-linux-gnu/cmake/ | grep -i qt6 | head -5 || true
echo "== configure =="
cmake -S apps/matinstall -B build/matinstall -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAT_ENABLE_TESTS=ON
echo "== build =="
cmake --build build/matinstall -j4