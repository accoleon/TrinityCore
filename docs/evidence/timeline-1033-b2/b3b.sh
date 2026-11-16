#!/bin/sh
# Phase B re-run B3 (step-in): Phillip (rogue, Kick 1766) holds one victim (a Mangy Wolf 525 melee dummy staged on it); a Shadowy
# Attendant casts Shadow Bolt 12739 at Korban from CASTER_YD yd in front of Korban; Phillip stands OFFSET yd from Korban.
# Halsey and Waylen are ~75 yd off, so Phillip's step-in is the only way to kick; Korban has no interrupt.
# WAYLEN_NEAR=1 puts Waylen (Counterspell 40 yd) beside Korban so the beyond-range case has a kicker whose assignment lists Phillip's reason.
# usage: OFFSET=<yd> CASTER_YD=<yd> b3b.sh
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
for b in Halsey Waylen; do O ".bots place $b 0 -9520 -150 56" >/dev/null; done
[ -n "$WAYLEN_NEAR" ] && O ".bots place Waylen 0 -9318 20 63" >/dev/null
O ".bots place Korban 0 -9318 20 63" >/dev/null
O ".bots place Phillip 0 $(awk "BEGIN{print -9318+${OFFSET:-7}}") 20 63" >/dev/null
$OBS slice-i1033 wait --for 2 >/dev/null
for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
echo "dummy: $(O ".bots enemycast Phillip 525 0")"
$OBS slice-i1033 wait --for 1 >/dev/null
O ".bots place Phillip 0 $(awk "BEGIN{print -9318+${OFFSET:-7}}") 20 63" >/dev/null
[ -n "$WAYLEN_NEAR" ] && O ".bots place Waylen 0 -9318 20 63" >/dev/null
echo "cast: $(O ".bots enemycast Korban 47231 12739 ${CASTER_YD:-3}")"
