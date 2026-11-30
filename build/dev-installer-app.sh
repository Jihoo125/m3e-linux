#!/usr/bin/env bash
# Build the matinstall wizard (Qt6 GUI wrapping installer/matinstall-core) and
# run its backend unit tests. No real disk is touched by any test.
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
BUILD="${BUILD_DIR:-$ROOT/build/matinstall}"
cmake -S apps/matinstall -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD" --parallel 4
ctest --test-dir "$BUILD" --output-on-failure
echo "== matinstall built: $BUILD/matinstall =="