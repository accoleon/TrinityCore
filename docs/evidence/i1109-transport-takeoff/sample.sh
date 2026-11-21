#!/bin/bash
# Item 1109 observable 4: every ~5 s, the server's bot position (.bots position Jayson, with the ridden transport) and the
# client's view (Mabel): UnitPosition("party1")/UnitDistanceSquared (the party-member state the server sends, whole yards)
# and CheckInteractDistance("party1", 3|2|4) (9.9 / 11.1 / 28 yd, measured on the client's own unit object). The two
# requests go out at the same moment. Usage: sample.sh N OUT
set -u
cd /home/accoleon/wowmidnight
O=tools/observe/observe
N=${1:-8}; OUT=${2:-/tmp/i1109-samples.txt}
$O i1109 wth eval Mabel 'WX=function() local d=UnitDistanceSquared("party1") local x,y=UnitPosition("party1") local a,b=UnitPosition("player") return {d=d,x=x,y=y,a=a,b=b} end return {ok=1}' | tail -1
$O i1109 wth eval Mabel 'WY=function() return {c3=CheckInteractDistance("party1",3),c2=CheckInteractDistance("party1",2),c4=CheckInteractDistance("party1",4),v=UnitIsVisible("party1"),t=GetTime()} end return {ok=1}' | tail -1
for i in $(seq 1 "$N"); do
  t0=$(date +%s.%N)
  $O i1109 console 'bots position Jayson' > /tmp/i1109-pos.$i &
  $O i1109 wth eval Mabel 'return {WX(),WY()}' > /tmp/i1109-wth.$i &
  wait
  {
    echo "=== sample $i sent $t0"
    grep -E "online at|transport:" /tmp/i1109-pos.$i
    tail -2 /tmp/i1109-wth.$i
  } >> "$OUT"
  sleep 4
done
