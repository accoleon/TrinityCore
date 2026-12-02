#!/usr/bin/env bash
# Place party P (Ka|Kb|Kc) on the pack: pull.sh <P> <x> <y> <z>   (.bots teleport <bot> <x> <y> <z> <map>;
# tank first; healer/mages 1-2 yd behind on x)
D=$(dirname "$0"); P=$1; X=$2; Y=$3; Z=$4
a() { awk "BEGIN{print $1}"; }
$D/con.sh "revive ${P}tank" "revive ${P}heal" "revive ${P}magea" "revive ${P}mageb" "revive ${P}magec" >/dev/null
$D/con.sh "bots teleport ${P}tank $X $Y $Z 2825" "bots teleport ${P}heal $(a "$X-1") $Y $Z 2825" \
 "bots teleport ${P}magea $(a "$X-1.5") $(a "$Y+2") $Z 2825" \
 "bots teleport ${P}mageb $(a "$X-1.5") $(a "$Y-2") $Z 2825" \
 "bots teleport ${P}magec $(a "$X-2") $Y $Z 2825" | grep -v "^>"
