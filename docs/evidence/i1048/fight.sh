#!/usr/bin/env bash
# One pull (item 1219 hoard's fight.sh): fight.sh <x> <y> <z> with P=<prefix>. The party is placed 35 yd west of the boss
# (outside its pull range; the tank last), then each member steps to its fight spot: tank 6 yd, healer 12 yd, mages 16-20 yd.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
X=$1; Y=$2; Z=$3
set -- $ALL; T=$1; H=$2; M1=$3; M2=$4; M3=$5
at() { awk "BEGIN{printf \"%.2f %.2f\", $X-$1, $Y+$2}"; }
# The bot pool logs idle bots out: log the party in first.
for b in $ALL; do $C "bots mode $b staged" "bots login $b" >/dev/null; done
# A questing bot on the Midnight guide fails step 0 (quest 91281 no_starter) and the pool logs it out (step_relog,
# step_stopped): the GM party has goal none, as item 1219 GM party had.
(cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1048 wait --online $(echo $ALL | tr " " ",") --timeout 120 >/dev/null)
for b in $ALL; do $C "bots goal $b none" >/dev/null; done
(cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1048 wait --online $(echo $ALL | tr ' ' ',') --timeout 120 >/dev/null) || exit 1
for b in $ALL; do $C "revive $b" "bots set $b hp 100" >/dev/null; done
for b in $H $M1 $M2 $M3; do $C "bots set $b power 0 1000000" >/dev/null; done
$C "bots place $H 2825 $(at 35 0) $Z" "bots place $M1 2825 $(at 35 3) $Z" "bots place $M2 2825 $(at 35 -3) $Z" \
   "bots place $M3 2825 $(at 37 0) $Z" "bots place $T 2825 $(at 33 0) $Z" | grep -i "refused\|not online"
(cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1048 wait --for 5 >/dev/null)
$C "bots place $H 2825 $(at 12 0) $Z" "bots place $M1 2825 $(at 16 4) $Z" "bots place $M2 2825 $(at 18 -4) $Z" \
   "bots place $M3 2825 $(at 20 0) $Z" "bots place $T 2825 $(at 6 0) $Z" | grep -i "refused\|not online"
