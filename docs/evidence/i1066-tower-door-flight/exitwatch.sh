#!/bin/bash
# Item 1066: the front Mercenary alive read at the exit moment. Waits (console 'bots position') until <bot> is on the
# tower's upper floors (z >= 50), then until it is back on the ground floor by the door after the credit
# (x -11134..-11126, y 560..569, z 35-36), then reads the respawn rows and the bot's position at once.
cd /home/accoleon/wowmidnight || exit 1
D=$(dirname "$(readlink -f "$0")"); OUT=$D/console-reads.txt; B=$1
st(){ echo "$(TZ=America/Los_Angeles date +%H:%M:%S) | $1 | $2" | tee -a "$OUT"; }
w=$(tools/observe/observe slice-i1066 wait --console "bots position $B" --grep "online at \(-111[0-9][0-9]\.[0-9], 5[3-7][0-9]\.[0-9], ([5-9][0-9])\.[0-9]\)" --timeout 300 2>&1 | grep -o "online at ([^)]*)" | tail -1)
st "wait: $B on the upper floors (bots position)" "$w"
w=$(tools/observe/observe slice-i1066 wait --console "bots position $B" --grep "online at \(-111(2[6-9]|3[0-4])\.[0-9], 56[0-9]\.[0-9], 3[56]\.[0-9]\)" --timeout 300 2>&1 | grep -o "online at ([^)]*)" | tail -1)
st "wait: $B on the ground floor by the door (bots position)" "$w"
"$D/stage.sh" --mercs "exit read for $B"
st "bots position $B" "$(tools/observe/observe slice-i1066 console "bots position $B" 2>&1 | head -1)"
