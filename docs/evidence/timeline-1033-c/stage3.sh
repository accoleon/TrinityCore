#!/bin/sh
# C3 staging (item 1032's recipe): three Frantic Geists 47131 on <victim> (.bots enemycast <victim> 47131 0), then .bots hurt <victim> 3 25.
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
V=${1:-Waylen}
SPOT=${SPOT:--9494 79 56.8}
for b in Halsey Korban Waylen Phillip; do O ".bots place $b 0 $SPOT" >/dev/null; done
$OBS slice-i1033 wait --for 3 >/dev/null
for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
O ".bots set Korban power 0 100000" >/dev/null
O ".bots set $V hp ${2:-70}"
for i in 1 2 3; do O ".bots enemycast $V 47131 0 8"; done
O ".bots hurt $V 3 25"
