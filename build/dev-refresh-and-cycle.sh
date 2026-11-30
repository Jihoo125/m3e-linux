#!/usr/bin/env bash
# Refresh the stale dev-tree desktop smoke test, verify the unified suite,
# then run the 0.3.0 repack + two-firmware acceptance cycle.
set -eu
cd /mnt/c/Users/iris8/Downloads/yes
cmake --build build/dev --target desktop_smoke_test -j4 2>&1 | tail -3
ctest --test-dir build/dev --output-on-failure 2>&1 | tail -8
bash build/cycle-030.sh
