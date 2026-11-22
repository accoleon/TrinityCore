#!/usr/bin/env bash
# Item 1160 trace 8: .bots navpath probes (wide/prod/any = plain search, no door cost; gen = the bot's PathGenerator,
# door-cost search + closed-door cut) for the Shadowfang Keep ramp/rampart legs, with the staged bot Doortest
# teleported (z + 0.3) into its own map 33 instance (a fresh instance: Baron Ashbury alive, Courtyard Door closed).
# probe.sh <slice>   (run from the repo root; the navmesh is whatever the slice's data/mmaps holds at boot)
set -uo pipefail
S=$1; O=tools/observe/observe
$O "$S" console "bots login Doortest" >/dev/null
$O "$S" wait --online Doortest --timeout 60 >/dev/null
probe() { # <label> "<from x y z>" "<to x y z>"
    read -r x y z <<<"$2"
    $O "$S" console "bots teleport Doortest $x $y $(awk "BEGIN{print $z+0.3}") 33" | sed 's/^/  tp: /'
    echo "== $1: ($2) -> ($3)"
    $O "$S" console "bots navpath Doortest $3" | grep -E "^ *(wide|any|gen) " | sed -E 's/nodes=65535 maxpolys=8192 //'
}
FLOOR="-212.9 2140.1 90.6"; RAMP="-213.0 2137.1 94.9"; RAMPART="-241.9 2137.2 100.1"; ABOVE_ASH="-255.9 2115.9 100.0"
ASH="-256.2 2117.25 81.2"; STEP2="-234.8 2150.0 90.6"
C0="-258.2 2118.0 100.0"; C1="-259.3 2149.6 92.5"; C2="-250.3 2156.6 92.5"; C3="-253.7 2169.0 93.9"
DFLOOR="-236.7 2150.0 90.6"; COURT="-231.8 2182.4 79.7"; RAMP09="-213.4 2136.3 94.4"; WP5="-176.6 2221.2 79.8"
probe a1-floor-ramptop      "$FLOOR" "$RAMP"
probe a2-ramptop-rampart    "$RAMP" "$RAMPART"
probe a3-floor-rampart      "$FLOOR" "$RAMPART"
probe a4-ramptop-floor      "$RAMP" "$FLOOR"
probe b1-rampart-aboveash   "$RAMPART" "$ABOVE_ASH"
probe b2-rampart-ashbury    "$RAMPART" "$ASH"
probe b3-ramptop-step2      "$RAMP" "$STEP2"
probe c1                    "$C0" "$C1"
probe c2                    "$C1" "$C2"
probe c3                    "$C2" "$C3"
probe c4-c0-c3              "$C0" "$C3"
probe c5-c3-courtyard       "$C3" "$COURT"
probe c6-c0-courtyard       "$C0" "$COURT"
probe d1-floor-courtyard    "$DFLOOR" "$COURT"
probe f1-ramp09-wp5         "$RAMP09" "$WP5"
probe f2-floor-wp5          "$DFLOOR" "$WP5"
