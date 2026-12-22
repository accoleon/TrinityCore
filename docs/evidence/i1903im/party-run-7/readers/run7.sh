#!/bin/bash
# reads party run 7: run7.sh DB RUN, from a work directory holding the readers and ref.pkl (ref.py)
D=$1; R=$2; N="nice -n 19"; export PYTHONDONTWRITEBYTECODE=1; SFX="va vb vc vd ve vf wa wb wc wd we wf"
mkdir -p out
$N python3 rounds.py $D $R --gathers --pickle rounds-r7.pkl > out/rounds.txt
$N python3 summary.py rounds-r7.pkl > out/summary.txt
$N python3 clock.py $D $R "$SFX" > out/clock.txt
$N python3 items.py $D $R r7.pkl
$N python3 report.py r7.pkl rounds-r7.pkl --rows > out/first-gather-and-list.txt
$N python3 ext2.py $D $R r7ext.pkl > /dev/null
$N python3 window.py r7ext.pkl r7.pkl > out/starts.txt
$N python3 arrive.py r7ext.pkl > out/arrive.txt
$N python3 mech.py $D:$R > out/mech.txt
$N python3 after_bellow.py ours $D $R > out/bellow.txt
$N python3 wave.py $D $R > out/wave-lanes.txt
$N python3 gate.py $D $R > out/gate.txt
$N python3 m2.py $D $R > out/m2.txt
$N python3 feast.py $D $R > out/feasts.txt
$N python3 deaths.py $D $R > out/first-deaths.txt
$N python3 merge6.py $D $R > out/merge-rows.txt
$N python3 /home/accoleon/wowmidnight/stacks/active/i1903im/tree/docs/evidence/i1903ho/readers/winddeaths.py $D $R > out/wind-deaths.txt
$N python3 gatherbins.py out/merge-rows.txt > out/gather-bins.txt
$N python3 run7rows.py $D $R > out/run7-rows.txt
