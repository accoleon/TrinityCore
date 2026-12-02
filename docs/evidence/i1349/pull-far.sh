#!/usr/bin/env bash
# Place party P (Ka|Kb|Kc) with its tank on the pack and its healer and mages D yd back on x, outside a
# 10 yd cloud on the pack: pull-far.sh <P> <x> <y> <z> <D>   (.bots teleport <bot> <x> <y> <z> <map>)
D0=$(dirname "$0"); P=$1; X=$2; Y=$3; Z=$4; D=$5
a() { awk "BEGIN{print $1}"; }
$D0/con.sh "revive ${P}tank" "revive ${P}heal" "revive ${P}magea" "revive ${P}mageb" "revive ${P}magec" >/dev/null
$D0/con.sh "bots teleport ${P}heal $(a "$X-$D") $Y $Z 2825" \
 "bots teleport ${P}magea $(a "$X-$D") $(a "$Y+3") $Z 2825" \
 "bots teleport ${P}mageb $(a "$X-$D") $(a "$Y-3") $Z 2825" \
 "bots teleport ${P}magec $(a "$X-$D-2") $Y $Z 2825" \
 "bots teleport ${P}tank $X $Y $Z 2825" | grep -v "^>"
