#!/bin/bash
# all reads of party run 11: run11.sh, then the merged branches' rows
export PYTHONDONTWRITEBYTECODE=1; N="nice -n 19"; D=/home/accoleon/wowmidnight-runtime/evidence/i1903jr/unpacked/run11.sqlite; R=2; E=/home/accoleon/wowmidnight/stacks/active/i1903jr/tree/docs/evidence; G=$E/i1903jr/party-run-11/readers
cd /home/accoleon/wowmidnight-runtime/evidence/i1903jr/work; bash run11.sh $D $R > run11.log 2>&1
$N python3 $G/sentinel_rows.py $D $R > out/sentinel-rows.txt 2>&1
$N python3 $G/boss_rows.py boss-r11.pkl > out/boss-rows.txt 2>&1
for n in 8:/home/accoleon/wowmidnight-runtime/evidence/i1903jr/unpacked/run8.sqlite:6 9:/home/accoleon/wowmidnight-runtime/evidence/i1903jr/unpacked/run9.sqlite:2 10:/home/accoleon/wowmidnight-runtime/evidence/i1903jr/unpacked/run10.sqlite:5 11:$D:$R; do k=${n%%:*}; s=${n#*:}; $N python3 $E/i1903iz/readers/uses.py Feral run$k=$s > out/uses-run$k.txt 2>&1; done
$N python3 $E/i1903ja/readers/extract_ours.py ours-11.json $D:$R > /dev/null
J=/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/retail.json
for k in casts first melee; do $N python3 $E/i1903ja/readers/$k.py $J ours-11.json > out/$k-11.txt 2>&1; done
$N python3 second.py > out/second.txt 2>&1
$N python3 firsttomb.py run11 > out/first-tomb.txt 2>&1
