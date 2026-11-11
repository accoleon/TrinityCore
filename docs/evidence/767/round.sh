#!/usr/bin/env bash
# Item 767 summon round on a slice: revive the five, put them at the Stockade's LFG entrance point,
# summon Harvest Golem 36 on the tank (golem A), place the healer 8 yd behind the tank, summon golem B on
# the healer, and capture Bots.log with wall-clock stamps (Bots.log lines carry none) for 100 s.
# usage (from the root repo): [X=66.8 Z=-23.0] round.sh <slice> <out.log>  (X/Z: the stand point, default the LFG entrance)
# After the summons it reads .bots position of the rogue and the tank every 2 s for 16 s (local time stamps).
set -u
S=$1; OUT=$2
ROOT=/home/accoleon/wowmidnight
LOG=/home/accoleon/wowmidnight-runtime/stacks/active/$S/logs/worldserver/Bots.log
O() { echo "> $1"; "$ROOT/tools/observe/observe" "$S" console "$1" 2>&1 | head -1; }
timeout 100 tail -n0 -F "$LOG" 2>/dev/null | gawk '{ print strftime("%H:%M:%S"), $0; fflush() }' > "$OUT" &
for b in Postank Posheal Posrogue Posmage Poshunt; do O ".revive $b"; done
X=${X:-66.8}; Z=${Z:--23.0}
for b in Posrogue Postank Posheal Posmage Poshunt; do O ".bots place $b 34 $X 0.8 $Z"; done
"$ROOT/tools/observe/observe" "$S" wait --for 6 --timeout 30 | tail -1
for b in Postank Posheal Posrogue Posmage Poshunt; do O ".bots position $b"; done
date -u +"summon A at %T UTC"
O ".bots summon Postank 36"
pos=$("$ROOT/tools/observe/observe" "$S" console ".bots position Postank" | head -1); echo "$pos"
read -r hx hy hz < <(echo "$pos" | sed -n 's/.*at (\([-0-9.]*\), \([-0-9.]*\), \([-0-9.]*\)) map 34, orientation \([-0-9.]*\).*/\1 \2 \3 \4/p' \
    | awk '{ printf "%.1f %.1f %.1f\n", $1 - 8 * cos($4), $2 - 8 * sin($4), $3 }')
O ".bots place Posheal 34 $hx $hy $hz"
O ".bots summon Posheal 36"
date -u +"summon B at %T UTC"
# Independent readings for the cross-check: the bots' own positions next to the posture lines' stamps.
for i in 1 2 3 4 5 6 7 8; do
    "$ROOT/tools/observe/observe" "$S" wait --for 2 --timeout 10 > /dev/null
    for b in Posrogue Postank; do echo "$(date +%H:%M:%S) $("$ROOT/tools/observe/observe" "$S" console ".bots position $b" | head -1)"; done
done
wait
