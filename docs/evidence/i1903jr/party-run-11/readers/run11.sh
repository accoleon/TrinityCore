#!/bin/bash
# reads party run 11: run9.sh DB RUN (from the work directory holding party run 7's readers and ref.pkl); then the rows run 7's scripts lack
D=$1; R=$2; N="nice -n 19"; export PYTHONDONTWRITEBYTECODE=1
bash run7.sh $D $R
$N python3 limit7.py $D $R rounds-r7.pkl > out/time-limit.txt
$N python3 pulv7.py $D $R > out/pulv.txt
$N python3 sent7.py $D $R > out/sentinel.txt
$N python3 sent8.py $D $R > out/shivercore.txt
$N python3 ic_extract.py ic_run11.pkl $D:$R > /dev/null
$N python3 ic_wave.py ic_run11.pkl > out/ic-wave.txt
$N python3 ic_orders.py ic_run11.pkl > out/ic-orders.txt
$N python3 run8rows.py $D:$R > out/run8-rows.txt
E=/home/accoleon/wowmidnight/stacks/active/i1903jr/tree/docs/evidence
$N python3 $E/i1903iq/readers/extract.py boss-r11.pkl $D:$R:run11
$N python3 $E/i1903iq/readers/outcome.py run11=boss-r11.pkl > out/spores-outcome.txt
for L in 20 24; do $N /home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare accept --ref 26582959 --ours $D:$R --level $L > out/accept-$L.txt; done
$N python3 stands.py $D $R > out/stands.txt
$N python3 run9rows.py $D $R > out/run11-rows.txt
