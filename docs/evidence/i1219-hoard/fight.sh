#!/usr/bin/env bash
# One fight: log the party in (the bot pool logs idle bots out), park the tank outside, place the others, then the tank.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for b in $ALL; do $C "bots login $b" >/dev/null; done
(cd /home/accoleon/wowmidnight && tools/observe/observe i1219-hoard wait --online $(echo $ALL | tr ' ' ',') --timeout 120) || exit 1
$C "bots place Ratank 0 -8949.95 -132.49 83.53" "revive Ratank" >/dev/null
(cd /home/accoleon/wowmidnight && tools/observe/observe i1219-hoard wait --for 20 >/dev/null)
bash $D/boss.sh "$ALL" 4242.39 -5250.65 109.04 -35 0
# Pull: the tank steps to 10 yd, then the healer and mages close to 16-24 yd (the placements above are outside any pull range).
$C "bots place Ratank 2825 4232.39 -5250.65 109.04" "bots place Raheal 2825 4226.39 -5250.65 109.04" \
   "bots place Ramagea 2825 4222.39 -5250.65 109.04" "bots place Ramageb 2825 4220.39 -5250.65 109.04" "bots place Ramagec 2825 4218.39 -5250.65 109.04" | grep -i "refused\|not online"
