#!/usr/bin/env bash
# Probe which QEMU pointer method moves the matcomp software cursor.
set -eu
cd /mnt/c/Users/iris8/Downloads/yes
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.0-amd64.iso --mode uefi --timeout 300 --keep-running &
HAR=$!
MON=/var/tmp/materialized-qemu-0/monitor-uefi.sock
LOG=build/vm/boot-uefi.log
for _ in $(seq 1 300); do grep -a -q 'Materialized session started' "$LOG" 2>/dev/null && break; sleep 1; done
mon() { printf '%s\n' "$1" | socat - "UNIX-CONNECT:$MON" >/dev/null || true; }
dump() { mon "screendump /var/tmp/$1.ppm"; sleep 1; python3 build/ppm2png.py /var/tmp/$1.ppm build/vm/$1.png; }
sleep 2
dump ptr-base
mon 'mouse_move 200 200'; sleep 0.5; dump ptr-smallrel
mon 'input-send-event [{"type":"abs","data":{"axis":"x","value":28000}},{"type":"abs","data":{"axis":"y","value":16000}}]'; sleep 0.5; dump ptr-abs
mon 'mouse_move -255 -255'; mon 'mouse_move -255 -255'; mon 'mouse_move -255 -255'; mon 'mouse_move -255 -255'; sleep 0.3
mon 'mouse_move 255 255'; mon 'mouse_move 255 255'; mon 'mouse_move 255 255'; mon 'mouse_move 205 145'; sleep 0.5; dump ptr-chunked
echo PROBE_DONE
kill "$HAR" 2>/dev/null || true
wait "$HAR" 2>/dev/null || true
