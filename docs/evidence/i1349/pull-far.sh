#!/usr/bin/env bash
# Place party P (Ka|Kb|Kc) with its tank on the pack first and, 4 s later (the tank holds the pack), its healer and
# mages D yd back on x and 4-10 yd on -y, outside a 10 yd cloud on the pack (the x-only offset of item 1347 dropped
# two bots off the ledge at +y): pull-far.sh <P> <x> <y> <z> <D>   (.bots teleport <bot> <x> <y> <z> <map>)
D0=$(dirname "$0"); P=$1; X=$2; Y=$3; Z=$4; D=$5
a() { awk "BEGIN{print $1}"; }
$D0/con.sh "revive ${P}tank" "revive ${P}heal" "revive ${P}magea" "revive ${P}mageb" "revive ${P}magec" >/dev/null
$D0/con.sh "bots teleport ${P}tank $X $Y $Z 2825" | grep -v "^>"
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1349 wait --for 4 >/dev/null; cd - >/dev/null
$D0/con.sh "bots teleport ${P}heal $(a "$X-$D") $(a "$Y-4") $Z 2825" \
 "bots teleport ${P}magea $(a "$X-$D") $(a "$Y-7") $Z 2825" \
 "bots teleport ${P}mageb $(a "$X-$D") $(a "$Y-10") $Z 2825" \
 "bots teleport ${P}magec $(a "$X-$D+2") $(a "$Y-7") $Z 2825" | grep -v "^>"
