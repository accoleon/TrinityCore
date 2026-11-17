#!/usr/bin/env bash
# Item 1105 stage 2 re-run: the regression walks and walk i' staged in one burst. Usage: burst2.sh <slice> <label> [walk ...]
# (no walk names = every walk). Walks g' and j' have no start point in the data (RAW-WINDOWS.md says which query showed it).
# Phase 1: every walk bot on goal none at its start point (all bots in parallel), so the stage below runs on the start's map.
# Phase 2 (all bots in parallel): a guide bot gets goal quest, its step, and is placed at its start again - the place ends
# any trip or flight the step began in the seconds before (trip_close `teleported`), so the walk starts from the ground
# (item 1063); a moveto bot gets its moveto. All walks start within seconds of each other.
set -u
S="$1"; LABEL="$2"; shift 2; ONLY="$*"
cd /home/accoleon/wowmidnight
O=tools/observe/observe
DF='Leveling Guides\Dragonflight (10-70)\Story Campaigns\Intro & The Waking Shores (Story Only)'
WF='Leveling Guides\Classic (1-70)\Eastern Kingdoms\Westfall (5-70)'
LM='Leveling Guides\Classic (1-70)\Eastern Kingdoms\Loch Modan (5-70)'
c() { echo "[$(date -u +%H:%M:%S)] $1 => $($O "$S" console --wait 40 "$1" 2>&1 | tr '\n' ' ')"; }
c "bots eventlog label $LABEL"
# walk | bot | start (map x y z) | the walk
W=(
  "a2|Korban|0 -8834.5 622.0 93.8|guide 9 DF"          # Trade District -> Dungar Longdrink 352 (spiral stair, nav link 5), then the goto
  "b|Wghunt|654 -2203.2 2582.1 18.5|moveto -2197.3 2595.0 1.8 600 walk"   # Gilneas ship deck -> Captain Morris 36399's floor
  "c|Fanley|0 -9466.4 30.4 63.8|moveto -9459.6 42.5 56.95 600 walk"       # Lion's Pride Inn z-only re-aim
  "d|Halsey|0 -8848.1 623.7 96.0|guide 22 DF"          # Trade District -> harbor, Portal to the Dragon Isles 466766
  "f|Kevyn|0 -9839.7 1399.0 37.3|guide 18 WF"          # Jangolode Mine -> Jimb \"Candles\" McHannigan 42498
  "h|Yves|0 -8650.0 1300.0 5.7|guide 22 DF"            # dock, 26 yd from Portal to the Dragon Isles 466766 (a portal row)
  "i2|Jayson|0 -10300.0 1200.0 37.4|moveto -9839.7 1399.0 37.3 300 fly"   # open ground -> inside Jangolode Mine: flyplan refuses the
                                                       # target (inside a building), TryFlyTo flies to its open-sky point (-9859.2, 1388.7, 51.8), 26.4 yd (3D) off it
)
for w in "${W[@]}"; do IFS='|' read -r n b at _ <<< "$w"; [ -n "$ONLY" ] && [[ " $ONLY " != *" $n "* ]] && continue; ( c "bots goal $b none"; c "bots place $b $at" ) & done
wait
for w in "${W[@]}"; do
  IFS='|' read -r n b at walk <<< "$w"; [ -n "$ONLY" ] && [[ " $ONLY " != *" $n "* ]] && continue
  case "$walk" in
    guide*) set -- $walk; case "$3" in DF) k="$DF";; WF) k="$WF";; LM) k="$LM";; esac
            ( c "bots goal $b quest"; c "bots guide stage $b $2 $k"; c "bots place $b $at" ) & ;;
    *) c "bots ${walk%% *} $b ${walk#* }" | sed "s/^/$b /" & ;;
  esac
done
wait
