#!/usr/bin/env bash
# P0 debug: build instrumented matcomp+matshell, repack, live UEFI probe, dump trace.
set -eu
cd /mnt/c/Users/iris8/Downloads/yes
cmake --build build/matcomp -j4 2>&1 | tail -2
cmake --build build/matshell -j4 2>&1 | tail -2
bash build/rebuild-session-iso.sh > /var/tmp/rebuild-p0dbg.log 2>&1 || { tail -10 /var/tmp/rebuild-p0dbg.log; exit 1; }
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.0-amd64.iso --mode uefi --timeout 360 || true
echo '=== matcomp dbg button/motion ==='
grep -a 'matcomp: dbg' build/vm/boot-uefi.log | tail -25
echo '=== layershell dbg ==='
grep -a 'layershell: dbg' build/vm/boot-uefi.log | tail -25
echo '=== desktop QML clicks ==='
grep -a 'desktop clicked\|desktop pressed' build/vm/boot-uefi.log | tail -10
