#!/usr/bin/env bash
# Acceptance-only rerun (ISO already repacked with the 0.3.0 session).
set -eu
cd /mnt/c/Users/iris8/Downloads/yes
bash -n tests/vm/run-qemu.sh
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.1-amd64.iso --mode uefi --timeout 360
bash tests/vm/run-qemu.sh --iso build/iso/materialized-0.3.1-amd64.iso --mode bios --timeout 360
cat build/iso/materialized-0.3.1-amd64.iso.sha256
