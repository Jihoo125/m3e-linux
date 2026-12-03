#!/usr/bin/env bash
# 0.3.0 release cycle: repack the ISO from the freshly built session, then run
# the full two-firmware acceptance (typed input, workspaces, desktop menu ->
# installer wizard, menu -> terminal, browser hotkey).
set -eu
cd /mnt/c/Users/iris8/Downloads/yes
bash build/rebuild-session-iso.sh > /var/tmp/rebuild-030.log 2>&1 || { tail -20 /var/tmp/rebuild-030.log; exit 1; }
tail -3 /var/tmp/rebuild-030.log
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.1-amd64.iso --mode uefi --timeout 360
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.1-amd64.iso --mode bios --timeout 360
cat build/iso/materialized-0.3.1-amd64.iso.sha256
