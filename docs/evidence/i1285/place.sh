#!/usr/bin/env bash
# place.sh <x> <y> <z> <m1> <m2> <m3> <m4>: revive and place four members at (x, y+2), (x, y-2), (x+2, y), (x-2, y), z.
D=$(dirname "$0"); C=$D/con.sh; X=$1; Y=$2; Z=$3; shift 3
OFF=("0 2" "0 -2" "2 0" "-2 0"); i=0
for m in "$@"; do set -- ${OFF[$i]}; i=$((i+1))
  $C "revive $m" "bots place $m 2825 $(awk "BEGIN{printf \"%.1f %.1f\", $X+$1, $Y+$2}") $Z" "bots set $m hp 100" "bots set $m power 0 1000000"
done
