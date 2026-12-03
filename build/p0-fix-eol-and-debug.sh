#!/usr/bin/env bash
# Normalize CRLF->LF on project shell scripts, then run the P0 debug cycle.
set -eu
cd /mnt/c/Users/iris8/Downloads/yes
find build platform tests -name '*.sh' -type f -exec sed -i 's/\r$//' {} +
echo 'EOL normalized'
bash build/p0-debug-cycle.sh
