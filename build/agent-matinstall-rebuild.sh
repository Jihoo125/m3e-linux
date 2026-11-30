#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
touch apps/matinstall/*.cpp apps/matinstall/*.hpp apps/matinstall/*.qml apps/matinstall/CMakeLists.txt
cmake -S apps/matinstall -B build/matinstall -G Ninja -DCMAKE_BUILD_TYPE=Release -DMAT_ENABLE_TESTS=ON
cmake --build build/matinstall -j4
ctest --test-dir build/matinstall --output-on-failure