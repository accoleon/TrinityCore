#!/usr/bin/env bash
# One staged pull (item 1072): pull.sh <label> <tx> <ty> <tz> [mobs=3] [hx hy] [rx ry] [mx my]
# Tank Halsey at (tx,ty,tz); healer Korban at (hx,hy) (default 3 yd behind-left), Waylen at (rx,ry) and Phillip
# at (mx,my) (default 3 yd behind-right), same z; full health and mana; <mobs> x Frantic Geist (47131, 30 s
# despawn) on Halsey; Halsey, Waylen and Phillip hurt 3%/s for 25 s.
L=$1; X=$2; Y=$3; Z=$4; N=${5:-3}
HX=${6:-$(awk "BEGIN{print $X-3}")}; HY=${7:-$(awk "BEGIN{print $Y-3}")}
RX=${8:-$(awk "BEGIN{print $X+3}")}; RY=${9:-$(awk "BEGIN{print $Y-3}")}
MX=${10:-$(awk "BEGIN{print $X+2}")}; MY=${11:-$(awk "BEGIN{print $Y-4}")}
C=$(dirname "$0")/con.sh
cmds=("revive Halsey" "revive Korban" "revive Waylen" "revive Phillip"
  "bots place Halsey 33 $X $Y $Z" "bots place Korban 33 $HX $HY $Z"
  "bots place Waylen 33 $RX $RY $Z" "bots place Phillip 33 $MX $MY $Z"
  "bots set Halsey hp 100" "bots set Korban hp 100" "bots set Waylen hp 100" "bots set Phillip hp 100"
  "bots set Korban power 0 100000" "bots set Waylen power 0 100000"
  "bots eventlog label $L")
for i in $(seq 1 "$N"); do cmds+=("bots enemycast Halsey 47131 0"); done
cmds+=("bots hurt Halsey 3 25" "bots hurt Waylen 3 25" "bots hurt Phillip 3 25")
$C "${cmds[@]}"
