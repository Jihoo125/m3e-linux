#!/usr/bin/env bash
set -u
cd /mnt/c/Users/iris8/Downloads/yes/build/vm
echo '--- desktop QML click logs ---'
grep -a 'desktop clicked' boot-uefi.log | tail -12
echo '--- desktop pressed ---'
grep -a 'desktop pressed' boot-uefi.log | tail -12
echo '--- launch lines ---'
grep -a 'matcomp: launch' boot-uefi.log
echo '--- matinstall/wizard ---'
grep -a -i 'matinstall' boot-uefi.log | head
