#!/usr/bin/env bash
set -u
cd /mnt/c/Users/iris8/Downloads/yes/build/vm
echo '== input devices =='
grep -a 'input device' boot-uefi.log
echo '== launch lines =='
grep -a 'matcomp: launch' boot-uefi.log
echo '== matinstall / wizard =='
grep -a -i 'matinstall\|wizard' boot-uefi.log | head
