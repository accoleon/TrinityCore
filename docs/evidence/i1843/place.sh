#!/usr/bin/env bash
# Usage: place.sh SLICE - GM placements into the Twin Fangs venom pool (bed z 444.8, surface z 466.2) and the bot's
# liquid status, swimming flag and the liquid auras read right after each one.
set -uo pipefail
obs=/home/accoleon/wowmidnight/tools/observe/observe; s=$1
while read -r bot x y z; do
  echo "== $bot -> ($x, $y, $z)"
  $obs "$s" console ".bots teleport $bot $x $y $z" | tail -1
  $obs "$s" console "bots position $bot" | grep -E "online at|swimming|liquid:"
  $obs "$s" console ".bots aura $bot 1315732" | head -1
  $obs "$s" console ".bots aura $bot 1297338"
done <<'P'
Theizakpa 620 -60 444.8
Liagletoxpa 610 0 444.8
Vlunoupa 580 -78 444.8
Brardulpa 650 -52 444.8
Sharglouflpa 660 -40 466.2
Salelspa 650 -55 466.2
Gelchanespa 700 8 444.8
Beteixpa 700 -30 444.8
P
