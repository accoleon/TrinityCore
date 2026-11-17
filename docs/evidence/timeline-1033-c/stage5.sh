#!/bin/sh
# C5 staging: the whole party at the Elwynn spot, three members set to <hp> percent, a Shadow Bolt cast started at each of them.
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
SPOT=${SPOT:--9494 79 56.8}
for b in Halsey Korban Waylen Phillip; do O ".bots place $b 0 $SPOT" >/dev/null; done
$OBS slice-i1033 wait --for 3 >/dev/null
for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
O ".bots set Korban power 0 100000" >/dev/null
for b in Halsey Waylen Phillip; do O ".bots set $b hp ${1:-24}"; done
for b in Halsey Waylen Phillip; do O ".bots enemycast $b 47231 12739 ${2:-30}"; done
