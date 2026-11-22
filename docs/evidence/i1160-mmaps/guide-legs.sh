#!/usr/bin/env bash
# Item 1160 part 5: .bots navpath (gen + any) for each consecutive pair of the client's positions on the Zygor
# step-15 route (ZygorDungeonAllianceMOP.lua step 15, Shadowfang Keep/3): loft -> east ramp -> hallway -> floor 109 ->
# spiral -> Lord Walden's floor. guide-legs.sh <slice> ["x y z" ...]; staged bot Doortest teleported to each start.
# Without positions it probes the client walk's positions (part5.txt).
set -euo pipefail
S=$1; shift; O=tools/observe/observe
P=( "-135.65 2181.5 112.69" "-120.35 2174.59 112.69" "-104.8 2168.37 105.16" "-108.15 2156.15 101.52"
    "-126.96 2157.33 101.53" "-158.89 2169.01 109.19" "-172.8 2174.65 109.25" "-172.9 2185.36 111.03"
    "-181.39 2189.21 113.53" "-183.79 2179.23 116.42" "-173.3 2179.2 119.42" "-177.67 2188.77 122.64"
    "-184.88 2181.19 125.91" )
[ $# -gt 0 ] && P=( "$@" )
prev=""
for p in "${P[@]}"; do
    if [ -n "$prev" ]; then
        read -r x y z <<<"$prev"
        $O "$S" console "bots teleport Doortest $x $y $(awk "BEGIN{print $z+0.3}") 33" >/dev/null
        echo "== ($prev) -> ($p)"
        $O "$S" console "bots navpath Doortest $p" | grep -E "^ *(any|gen) " | sed -E 's/ path: .*//; s/nodes=65535 maxpolys=8192 //' | cut -c1-240
    fi
    prev=$p
done
