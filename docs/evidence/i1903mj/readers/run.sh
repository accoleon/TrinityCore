#!/bin/bash
# run.sh DB RUN WORK: the pickles, then every table into WORK/out (at most 6 processes)
R=$(cd "$(dirname "$0")" && pwd); D=$1; N=$2; W=$3; mkdir -p $W/p $W/out; export PYTHONDONTWRITEBYTECODE=1; P="nice -n 19 python3 -B"
$P $R/mj.py $D $N $W/p > $W/out/events.txt
$P $R/keys.py $W/p $W/ref.json > $W/out/keys.txt & $P $R/deaths.py $W/p > $W/out/deaths.txt & $P $R/corr.py $W/p > $W/out/corrections.txt & $P $R/spec.py $W/p $W/ref.json > $W/out/spec.txt & $P $R/more.py $W/p > $W/out/more.txt &
wait
