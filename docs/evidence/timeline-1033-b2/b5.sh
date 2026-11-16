#!/bin/sh
# B5 round (heal prediction arms): all four bots are placed at the spot each round, Lord Overheat 46264 casts Fireball 12466 at Halsey
# from 15 yd right away, Halsey is set to 60% hp at once and again 1 s later so Korban decides a heal inside the cast bar window.
# The Stockade (map 34) refused the placement (TRANSFER_ABORT_ZONE_IN_COMBAT) after the first visit, so the open-world spot below is used.
# usage: ROUNDS=<n> b5.sh
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
n=0
while [ $n -lt ${ROUNDS:-6} ]; do
  n=$((n+1))
  for b in Halsey Korban Waylen Phillip; do O ".bots place $b 0 -9318 20 63" >/dev/null; done
  for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
  echo "round $n: $(O ".bots enemycast Halsey 46264 12466 15")"
  O ".bots set Halsey hp 60" >/dev/null
  O ".bots set Halsey hp 60" >/dev/null
  $OBS slice-i1033 wait --for 12 >/dev/null
done
