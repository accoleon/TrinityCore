#!/bin/sh
# Phase B re-run B2, Waylen (Counterspell, 40 yd) as the only ready kicker:
#  1. Phillip and Korban ~75 yd off, Halsey and Waylen at an open spot, Waylen sent ~75 yd off;
#  2. a Shadowy Attendant Shadow Bolt at 3 yd from Halsey is kicked by Halsey (its Pummel/Shield Bash is then on cooldown ~15 s);
#  3. Waylen comes back beside Halsey; two enemy casts at Halsey DISTANCE yd away start ~DELAY s apart (A first, then B);
#     Halsey (HP pct from $HP) cannot kick (spent), Waylen is the only ready kicker.
# usage: HP=<halsey hp pct> DELAY=<s> b2d.sh <entryA> <spellA> <entryB> <spellB> [yards]
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
Y=${5:-15}
for b in Phillip Korban; do O ".bots place $b 0 -9520 -150 56" >/dev/null; done
spot="${SPOT:--9318 20 63}"
set -- $spot "$@"
X=$1; YY=$2; Z=$3; shift 3
O ".bots place Halsey 0 $X $YY $Z" >/dev/null
O ".bots place Waylen 0 -9520 -150 56" >/dev/null
$OBS slice-i1033 wait --for 2 >/dev/null
for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
echo "decoy: $(O ".bots enemycast Halsey 47231 12739 3")"
$OBS slice-i1033 wait --for 3 >/dev/null
O ".bots enemyhp Halsey 47231 1" >/dev/null
$OBS slice-i1033 wait --for 3 >/dev/null
O ".bots place Waylen 0 $X $YY $Z" >/dev/null
$OBS slice-i1033 wait --for 1 >/dev/null
O ".bots set Waylen hp 100" >/dev/null
[ -n "$HP" ] && O ".bots set Halsey hp $HP" >/dev/null
O ".bots timeline Halsey" >/dev/null
O ".bots enemycast Halsey $1 $2 $Y" > /tmp/b2d.a &
sleep ${DELAY:-0.1}
O ".bots enemycast Halsey $3 $4 $Y" > /tmp/b2d.b &
wait
echo "A: $(cat /tmp/b2d.a)"; echo "B: $(cat /tmp/b2d.b)"
