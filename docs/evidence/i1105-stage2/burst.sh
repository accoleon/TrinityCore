#!/usr/bin/env bash
# Item 1105 stage 2: every regression walk staged in one burst. Usage: burst.sh <slice> <label>
# Phase 1: every walk bot on goal none at its start point (all bots in parallel), so the stage below runs on the start's map.
# Phase 2 (all bots in parallel): a guide bot gets goal quest, its step, and is placed at its start again - the place ends
# any trip or flight the step began in the seconds before (trip_close `teleported`), so the walk starts from the ground
# (item 1063); a moveto bot gets its moveto. All walks start within seconds of each other.
set -u
S="$1"; LABEL="$2"
cd /home/accoleon/wowmidnight
O=tools/observe/observe
DF='Leveling Guides\Dragonflight (10-70)\Story Campaigns\Intro & The Waking Shores (Story Only)'
WF='Leveling Guides\Classic (1-70)\Eastern Kingdoms\Westfall (5-70)'
LM='Leveling Guides\Classic (1-70)\Eastern Kingdoms\Loch Modan (5-70)'
c() { echo "[$(date -u +%H:%M:%S)] $1 => $($O "$S" console --wait 40 "$1" 2>&1 | tr '\n' ' ')"; }
c "bots eventlog label $LABEL"
# walk | bot | start (map x y z) | the walk
W=(
  "a1|Wgwarr|0 -8833.1 622.8 93.9|guide 9 DF"          # Trade District -> Dungar Longdrink 352 (spiral stair, nav link 5), then the goto
  "a2|Korban|0 -8834.5 622.0 93.8|guide 9 DF"          # the same stair at the same time
  "b|Wghunt|654 -2203.2 2582.1 18.5|moveto -2197.3 2595.0 1.8 600 walk"   # Gilneas ship deck -> Captain Morris 36399's floor
  "c|Fanley|0 -9466.4 30.4 63.8|moveto -9459.6 42.5 56.95 600 walk"       # Lion's Pride Inn z-only re-aim
  "d|Halsey|0 -8848.1 623.7 96.0|guide 22 DF"          # Trade District -> harbor, Portal to the Dragon Isles 466766 (stage 1 trip 10)
  "e|Phillip|0 -8807.0 507.2 99.9|guide 9 DF"          # below the tower -> tower top (stage 1 trips 11, 13)
  "f|Kevyn|0 -9839.7 1399.0 37.3|guide 18 WF"          # Jangolode Mine -> Jimb \"Candles\" McHannigan 42498
  "g|Wgmage|0 -8841.0 484.7 109.6|guide 9 DF"          # tower top, 8 yd from the goto point after Dungar Longdrink 352
  "h|Yves|0 -8650.0 1300.0 5.7|guide 22 DF"            # dock, 26 yd from Portal to the Dragon Isles 466766 (a portal row)
  "i|Jayson|0 -8700.0 620.0 99.9|moveto -8835.3 490.4 109.7 300 fly"      # a flight to the tower top
  "j|Elrond|0 -8829.6 496.1 98.3|guide 0 LM"           # street under the tower top, 8 yd (2D) from Dungar Longdrink 352; taxi 1212
)
for w in "${W[@]}"; do IFS='|' read -r _ b at _ <<< "$w"; ( c "bots goal $b none"; c "bots place $b $at" ) & done
wait
for w in "${W[@]}"; do
  IFS='|' read -r _ b at walk <<< "$w"
  case "$walk" in
    guide*) set -- $walk; case "$3" in DF) k="$DF";; WF) k="$WF";; LM) k="$LM";; esac
            ( c "bots goal $b quest"; c "bots guide stage $b $2 $k"; c "bots place $b $at" ) & ;;
    *) c "bots ${walk%% *} $b ${walk#* }" | sed "s/^/$b /" & ;;
  esac
done
wait
