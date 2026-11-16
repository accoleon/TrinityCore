#!/bin/bash
# Item 1066: one round - stage the leader, wait for its Potion of Shrouding cast at the door (its ride in draws the front
# Mercenaries, Agent Kearnen's Kill Shot kills them, 120 s respawn), then (60 s later) stage the follower, which arrives while they are
# dead and leaves the tower after they respawn. usage: round.sh <round label> <leader> <follower>
cd /home/accoleon/wowmidnight || exit 1
D=$(dirname "$(readlink -f "$0")"); OUT=$D/console-reads.txt
label=$1 L=$2 F=$3
$D/stage.sh "$label: leader $L" "$L"
w=$(tools/observe/observe slice-i1066 wait --log Server.log --grep "spells.cast GO caster=$L spell=79528" --from now --timeout 120 2>&1 | tail -1)
echo "$(TZ=America/Los_Angeles date +%H:%M:%S) | wait for $L's Potion of Shrouding (Server.log 'spells.cast GO caster=$L spell=79528') | $w" | tee -a "$OUT"
tools/observe/observe slice-i1066 wait --for 60 >/dev/null 2>&1
$D/stage.sh "$label: follower $F" "$F"
