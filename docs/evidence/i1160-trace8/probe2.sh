#!/usr/bin/env bash
# Item 1160 trace 8: which navmesh piece the run 7 tank's raised positions (z 97-104 above the entrance hall) and its
# step-back end resolve to; same staging as probe.sh. probe2.sh <slice>
set -uo pipefail
S=$1; O=tools/observe/observe
$O "$S" console "bots login Doortest" >/dev/null
$O "$S" wait --online Doortest --timeout 60 >/dev/null
probe() {
    read -r x y z <<<"$2"
    $O "$S" console "bots teleport Doortest $x $y $(awk "BEGIN{print $z+0.3}") 33" | sed 's/^/  tp: /'
    echo "== $1: ($2) -> ($3)"
    $O "$S" console "bots navpath Doortest $3" | grep -E "^ *(wide:|any |gen )" | sed -E 's/nodes=65535 maxpolys=8192 //'
}
FLOOR="-236.7 2150.0 90.6"; RAMPART="-241.9 2137.2 100.1"
probe s1-tank-before-step-back "-213.0 2138.5 90.6" "-213.1 2135.5 90.6"
probe s2-tank-to-geist         "-213.0 2138.5 90.6" "-213.68 2135.71 90.6"
for t in "-235.0 2150.0 101.0" "-216.0 2147.0 97.6" "-209.0 2142.0 103.5" "-217.0 2142.0 100.6" "-223.0 2142.0 98.9" "-213.0 2137.1 99.1"; do
    probe "u-floor-to" "$FLOOR" "$t"
    probe "u-rampart-to" "$RAMPART" "$t"
done
