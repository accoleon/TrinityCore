#!/bin/sh
# Runs the survival readers over a telemetry database for wave 1 (run 4, build 799fb198be1) and waves 2-3 (run 5, build
# ea01a5e39a9), and the i1903bw wave 4 baseline (run 6). Usage: run_readers.sh DB BW_DB OUTDIR
DB=$1; BW=$2; OUT=$3; D=$(dirname "$0")/survival24
mkdir -p "$OUT"
W1=4:a,b,c,d,e,f,g,h; W23=5:k,l,m,n,o,p,q,r,t,u,v,w,x,y,z,ab; BW4=6:ad,ae,af,ag,ah,ai,aj,ak
python3 "$D/ours_survival.py" "$DB" $W1 > "$OUT/wave1-survival.txt" 2>&1
python3 "$D/ours_survival.py" "$DB" $W23 > "$OUT/wave23-survival.txt" 2>&1
python3 "$D/ours_survival.py" "$BW" $BW4 > "$OUT/bw-wave4-survival.txt" 2>&1
python3 "$D/stagger.py" "$DB" $W1 > "$OUT/wave1-stagger.txt" 2>&1
python3 "$D/stagger.py" "$DB" $W23 > "$OUT/wave23-stagger.txt" 2>&1
python3 "$D/stagger.py" "$BW" $BW4 > "$OUT/bw-wave4-stagger.txt" 2>&1
python3 "$D/stand_state.py" "$DB" $W23 > "$OUT/wave23-stand-state.txt" 2>&1
python3 "$D/death_recap.py" "$DB" $W1 $W23 > "$OUT/wave123-death-recap.txt" 2>&1
python3 "$(dirname "$0")/stand_check.py" "$DB" 4 a b c d e f g h > "$OUT/wave1-stand.txt" 2>&1
python3 "$(dirname "$0")/stand_check.py" "$DB" 5 k l m n o p q r t u v w x y z ab > "$OUT/wave23-stand.txt" 2>&1
