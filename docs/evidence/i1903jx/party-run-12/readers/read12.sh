#!/bin/bash
# all reads of party run 11: run12.sh, then the merged branches' rows
export PYTHONDONTWRITEBYTECODE=1; N="nice -n 19"; D=/home/accoleon/wowmidnight-runtime/evidence/i1903jx/unpacked/run12.sqlite; R=3; E=/home/accoleon/wowmidnight/stacks/active/i1903jx/tree/docs/evidence; G=$E/i1903jr/party-run-11/readers
cd /home/accoleon/wowmidnight-runtime/evidence/i1903jx/work; bash run12.sh $D $R > run12.log 2>&1
$N python3 $G/sentinel_rows.py $D $R > out/sentinel-rows.txt 2>&1
$N python3 $G/boss_rows.py boss-r12.pkl > out/boss-rows.txt 2>&1
for n in 12:$D:$R; do k=${n%%:*}; s=${n#*:}; $N python3 $E/i1903iz/readers/uses.py Feral run$k=$s > out/uses-run$k.txt 2>&1; done
$N python3 $E/i1903ja/readers/extract_ours.py ours-12.json $D:$R > /dev/null
J=/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/retail.json
for k in casts first melee; do $N python3 $E/i1903ja/readers/$k.py $J ours-12.json > out/$k-12.txt 2>&1; done
$N python3 second.py > out/second.txt 2>&1
$N python3 firsttomb.py run12 > out/first-tomb.txt 2>&1
