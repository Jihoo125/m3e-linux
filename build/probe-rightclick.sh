#!/usr/bin/env bash
# Kept-alive probe: right-click bare wallpaper via USB tablet, dump pointer trace.
set -eu
cd /mnt/c/Users/iris8/Downloads/yes
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.0-amd64.iso --mode uefi --timeout 300 --keep-running &
HAR=$!
MON=/var/tmp/materialized-qemu-0/monitor-uefi.sock
LOG=build/vm/boot-uefi.log
for _ in $(seq 1 300); do grep -a -q 'Materialized session started' "$LOG" 2>/dev/null && break; sleep 1; done
sleep 2
mon() { printf '%s\n' "$1" | socat - "UNIX-CONNECT:$MON" >/dev/null || true; }
# Proven 1:1 relative PS/2 path: clamp to origin with repeated -255 moves, then
# move in <=255 chunks; HMP mouse_button presses/releases (2=right).
for _ in 1 2 3 4 5 6 7 8; do mon 'mouse_move -255 -255'; done
sleep 0.3
mon 'mouse_move 255 255'; mon 'mouse_move 255 255'; mon 'mouse_move 255 255'; mon 'mouse_move 205 145'
sleep 0.5
mon 'mouse_button 2'; sleep 0.15; mon 'mouse_button 0'
sleep 1
mon "screendump /var/tmp/rc.ppm"; sleep 1; python3 build/ppm2png.py /var/tmp/rc.ppm build/vm/rightclick-probe.png
echo '=== dbg motion ==='; grep -a 'matcomp: dbg motion' "$LOG" | tail -6
echo '=== dbg button ==='; grep -a 'matcomp: dbg button' "$LOG" | tail -6
echo '=== layershell dbg ==='; grep -a 'layershell: dbg' "$LOG" | tail -6
echo '=== desktop clicked ==='; grep -a 'desktop clicked' "$LOG" | tail -6
echo PROBE_RC_DONE
kill "$HAR" 2>/dev/null || true; wait "$HAR" 2>/dev/null || true
