#!/usr/bin/env bash
# Place party P (Dn|Db) on the pack: pull.sh <P> <x> <y> <z>   (tank first; healer/mages 1-3 yd behind on x)
D=$(dirname "$0"); P=$1; X=$2; Y=$3; Z=$4
$D/con.sh "revive ${P}tank" "revive ${P}heal" "revive ${P}magea" "revive ${P}mageb" "revive ${P}magec" >/dev/null
$D/con.sh "bots place ${P}tank 2825 $X $Y $Z" "bots place ${P}heal 2825 $(awk "BEGIN{print $X-1}") $Y $Z" \
 "bots place ${P}magea 2825 $(awk "BEGIN{print $X-1.5}") $(awk "BEGIN{print $Y+2}") $Z" \
 "bots place ${P}mageb 2825 $(awk "BEGIN{print $X-1.5}") $(awk "BEGIN{print $Y-2}") $Z" \
 "bots place ${P}magec 2825 $(awk "BEGIN{print $X-2}") $Y $Z" "bots set ${P}tank hp 100" "bots set ${P}heal power 0 1000000" | grep -v "^>"
