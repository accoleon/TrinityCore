#!/bin/sh
# B3 staging: the Shadow Bolt 12739 of a Shadowy Attendant is cast at Korban (Discipline, no interrupt); a .bots enemycast caster lands
# on or next to its target at these spots, so Phillip (rogue, Kick 1766) placed 7 yd from Korban is inside 10 yd of the caster but out
# of melee reach. Halsey (tank) and Waylen (mage) are placed ~100 yd off, so Phillip's step-in is the only way to kick.
# usage: b3.sh [phillip_offset_yd]   (default 7; 14 stages a caster beyond Bot.Timeline.KickStepInYards)
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
off=${1:-7}
for b in Halsey Waylen; do O ".bots place $b 0 -9520 -150 56"; done
O ".bots place Korban 0 -9318 20 63"
O ".bots place Phillip 0 $(awk "BEGIN{print -9318+$off}") 20 63"
$OBS slice-i1033 wait --for 3 >/dev/null
for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
O ".bots enemycast Korban 47231 12739"
