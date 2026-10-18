#!/usr/bin/env bash
# item 632: one .wth eval round trip on the slice client; prints the WTH reply line.
# usage: wth.sh <char> '<lua>'   (run from the root checkout)
set -euo pipefail
S=slice-avoid632
out=$(tools/observe/observe $S console ".wth eval $1 $2")
REQ=$(sed -n 's/.*wth req=\([0-9]*\) ->.*/\1/p' <<<"$out")
[ -n "$REQ" ] || { echo "refused: $out"; exit 1; }
tools/observe/observe $S wait --grep "WTH reply req=$REQ " --from boot --timeout 30 | grep -o 'WTH reply.*' | tail -1
