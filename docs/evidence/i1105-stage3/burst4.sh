#!/usr/bin/env bash
# Item 1105 stage 3: stage 2b's regression walks c, d, f, h and i'' (burst3.sh), and walk fh: Waylen (mage 11, goal none) placed
# in Jangolode Mine at the Spell Focus (-9839.7, 1399.0, 37.3) where the kobolds on its ramps engage him: the face-hold rows
# (Combat.rotation.cast face_hold, chase_band*) against the chase floor in the core's 3D measure.
# Usage: burst4.sh <slice> <label> [walk ...] (no walk names = every walk). Phases as burst2.sh.
set -u
S="$1"; LABEL="$2"; shift 2; ONLY="$*"
cd /home/accoleon/wowmidnight
O=tools/observe/observe
DF='Leveling Guides\Dragonflight (10-70)\Story Campaigns\Intro & The Waking Shores (Story Only)'
WF='Leveling Guides\Classic (1-70)\Eastern Kingdoms\Westfall (5-70)'
HILL='0 -9839.7 1399.0 50.2'   # walk i'': the hill over the Spell Focus, where walk i' ends on the bots tip
c() { echo "[$(date -u +%H:%M:%S)] $1 => $($O "$S" console --wait 40 "$1" 2>&1 | tr '\n' ' ')"; }
c "bots eventlog label $LABEL"
W=(
  "a2|Korban|0 -8834.5 622.0 93.8|guide 9 DF"
  "b|Wghunt|654 -2203.2 2582.1 18.5|moveto -2197.3 2595.0 1.8 600 walk"
  "c|Fanley|0 -9466.4 30.4 63.8|moveto -9459.6 42.5 56.95 600 walk"
  "d|Halsey|0 -8848.1 623.7 96.0|guide 22 DF"
  "f|Kevyn|0 -9839.7 1399.0 37.3|guide 18 WF"
  "h|Yves|0 -8650.0 1300.0 5.7|guide 22 DF"
  "i2|Jayson|0 -10300.0 1200.0 37.4|moveto -9839.7 1399.0 37.3 300 fly"
  "i3|Phillip|0 -9987.06 1457.77 62.8|guide 16 WF 26228"   # the step's objective point; then the hill (HILL below)
  "fh|Waylen|0 -9839.7 1399.0 37.3|stay"                     # goal none: the kobolds engage him
)
for w in "${W[@]}"; do IFS='|' read -r n b at _ <<< "$w"; [ -n "$ONLY" ] && [[ " $ONLY " != *" $n "* ]] && continue; ( c "bots goal $b none"; c "bots place $b $at" ) & done
wait
for w in "${W[@]}"; do
  IFS='|' read -r n b at walk <<< "$w"; [ -n "$ONLY" ] && [[ " $ONLY " != *" $n "* ]] && continue
  case "$walk" in
    guide*) set -- $walk; case "$3" in DF) k="$DF";; WF) k="$WF";; esac
            ( if [ -n "${4:-}" ]; then c "bots quest $b remove $4"; c "bots quest $b add $4"; fi
              c "bots goal $b quest"; c "bots guide stage $b $2 $k"; c "bots place $b $at"
              if [ -n "${4:-}" ]; then $O "$S" wait --for 20 >/dev/null; c "bots place $b $HILL"; fi ) & ;;
    stay) ;;
    *) c "bots ${walk%% *} $b ${walk#* }" | sed "s/^/$b /" & ;;
  esac
done
wait
