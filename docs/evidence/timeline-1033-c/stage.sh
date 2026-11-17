#!/bin/sh
# Staging for item 1033 phase C. usage: stage.sh <tank_hp_pct> <entry> <spell> [yards]
# Halsey and Korban stand at the Elwynn spot, Waylen and Phillip ~75 yd off (no kicker in range); full health and mana, then the tank is set
# to <tank_hp_pct> and the enemy cast is started at it (`.bots enemycast`).
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
SPOT=${SPOT:--9318 20 63}
FAR=${FAR:--9520 -150 56}
MAP=${MAP:-0}
for b in Waylen Phillip; do O ".bots place $b $MAP $FAR" >/dev/null; done
O ".bots place Halsey $MAP $SPOT" >/dev/null
O ".bots place Korban $MAP $SPOT" >/dev/null
$OBS slice-i1033 wait --for 3 >/dev/null
for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
O ".bots set Korban power 0 100000" >/dev/null
O ".bots set Halsey hp $1"
O ".bots enemycast Halsey $2 $3 $4"
