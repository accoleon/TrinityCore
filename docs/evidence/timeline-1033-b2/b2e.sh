#!/bin/sh
# Phase B re-run B2/B3 staging with one ready kicker. Two enemy casts at TARGET, started DELAY s apart (A first), YARDS from TARGET.
#  KICKER=Waylen: casts aimed at Korban (Discipline: no interrupt); Waylen beside Korban (Counterspell 40 yd), Halsey and Phillip ~75 yd off.
#  KICKER=Halsey: casts aimed at Halsey, Halsey placed at the spot, Waylen/Phillip/Korban ~75 yd off (Halsey's own victims, casters near).
# usage: KICKER=Waylen|Halsey [HP=<target hp pct>] [DELAY=s] [SPOT="x y z"] b2e.sh <entryA> <spellA> <entryB> <spellB> [yards]
OBS=/home/accoleon/wowmidnight/tools/observe/observe
O() { $OBS slice-i1033 console "$1" | tail -1; }
Y=${5:-15}
FARSPOT="0 -9520 -150 56"
spot="${SPOT:--9318 20 63}"
set -- $spot "$@"
X=$1; YY=$2; Z=$3; shift 3
if [ "$KICKER" = Halsey ]; then T=Halsey; for b in Waylen Phillip Korban; do O ".bots place $b $FARSPOT" >/dev/null; done; O ".bots place Halsey 0 $X $YY $Z" >/dev/null
else T=Korban; for b in Halsey Phillip; do O ".bots place $b $FARSPOT" >/dev/null; done; O ".bots place Korban 0 $X $YY $Z" >/dev/null; O ".bots place Waylen 0 $X $YY $Z" >/dev/null; fi
$OBS slice-i1033 wait --for 2 >/dev/null
for b in Halsey Korban Waylen Phillip; do O ".bots set $b hp 100" >/dev/null; done
[ "$KICKER" != Halsey ] && O ".bots place Waylen 0 $X $YY $Z" >/dev/null
[ -n "$HP" ] && O ".bots set $T hp $HP" >/dev/null
O ".bots timeline $T" >/dev/null
O ".bots enemycast $T $1 $2 $Y" > /tmp/b2e.a &
sleep ${DELAY:-0.1}
O ".bots enemycast $T $3 $4 $Y" > /tmp/b2e.b &
wait
echo "A: $(cat /tmp/b2e.a)"; echo "B: $(cat /tmp/b2e.b)"
