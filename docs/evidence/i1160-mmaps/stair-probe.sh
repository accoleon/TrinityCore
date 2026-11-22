#!/usr/bin/env bash
# Item 1160: the two spiral-stair probes in a Shadowfang Keep instance, with the staged bot Doortest.
# stair-probe.sh <slice>   (run from the repo root)
set -uo pipefail
s="$1"; c() { tools/observe/observe "$s" console "$1"; }
c "bots login Doortest" >/dev/null
tools/observe/observe "$s" wait --online Doortest --timeout 60 >/dev/null
probe() { # <label> <from x y z> <to x y z>
    c "bots teleport Doortest $2 $3 $4 33" >/dev/null
    echo "== $1: from ($2, $3, $4) to ($5, $6, $7)"
    c "bots navpath Doortest $5 $6 $7" | grep -E "^ *(any|gen)" | sed -E 's/ path: .*//' | cut -c1-420
}
probe "stair foot -> stair" -182.3 2174.7 97.5 -181.9 2185.4 114.7
probe "landing -> Lord Walden" -134.4 2182.9 113.1 -142.0 2184.0 128.8
probe "Lord Walden -> landing" -142.0 2184.0 128.8 -134.4 2182.9 113.1
