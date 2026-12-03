#!/usr/bin/env bash
# The trail-stop staging. PARTIES lists "tank:member,member,..." per party (each in its own fresh Den of Nalorakk
# instance). teleport: every member to the shelter interior (4425.3,-5505.3,97.99). walk N HOLD: N episodes of the
# party teleported to the interior, a 6 s settle, then the ~10 yd walk to the blind spot (4435.3,-5501.8,99.33), HOLD seconds
# watched after each; every start is printed as "episode <n> <epoch ms>".
cd /home/accoleon/wowmidnight || exit 1
O="tools/observe/observe slice-i1355"
con() { $O console "$1" 2>&1 | tail -n 1; }
case "$1" in
  teleport)
    for p in $PARTIES; do
      for b in ${p%%:*} $(echo ${p#*:} | tr , ' '); do con "bots teleport $b 4425.3 -5505.3 97.99 2825"; done
    done ;;
  walk)
    for n in $(seq 1 "$2"); do
      "$0" teleport >/dev/null
      $O wait --for 6 >/dev/null
      for p in $PARTIES; do con "bots moveto ${p%%:*} 4435.3 -5501.8 99.33 60 walk"; done
      echo "episode $n $(date +%s%3N)"
      $O wait --for "$3" >/dev/null
    done ;;
esac
