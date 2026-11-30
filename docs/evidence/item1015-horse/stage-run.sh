#!/usr/bin/env bash
cd /home/accoleon/wowmidnight
obs=tools/observe/observe; slice=slice-i1015
T0=$(date +%s)000
for n in Bswar Bsmag; do
  $obs $slice console "bots mode $n staged" | tail -1
done
$obs $slice wait --online Bswar,Bsmag --timeout 120 >/dev/null 2>&1
for n in Bswar Bsmag; do
  for c in "bots quest $n reward 14293" "bots quest $n reward 14294" "bots quest $n remove 14212" "bots quest $n add 14212" "character level $n 6" "bots teleport $n -1737.7 1655.1 20.6 654" "bots guide stage $n 36 Leveling Guides\\Starter Guides\\Worgen Starter" "bots resume $n"; do
    echo "> $c"; $obs $slice console "$c" 2>&1 | tail -1
  done
done
for n in Bswar Bsmag; do bash /tmp/watch.sh $n $T0 & done
wait
echo staged-done
