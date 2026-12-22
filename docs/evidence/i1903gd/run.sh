#!/bin/bash
# run.sh: rebuild the tables (about 10 minutes). Needs /tmp/fi/g_<set>.pkl (docs/evidence/i1903fi/extract.py), /tmp/fs (docs/evidence/i1903fs/run.sh; it reads its paths
# from its own set) and the Warcraft Logs response cache; fetch.py fills the two +25 runs that are no stored reference (78 points).
set -e; export PYTHONHASHSEED=0 PYTHONDONTWRITEBYTECODE=1; E=$(cd "$(dirname "$0")" && pwd); export GD_TMP=${GD_TMP:-/tmp/gd}; mkdir -p $GD_TMP
cp $E/264_restoration.merged.dsl $GD_TMP/264_base.dsl; cp $E/../../../contrib/bots/rotations/native/264_restoration.dsl $GD_TMP/264_new.dsl
cd /home/accoleon/wowmidnight; U="uv run -q --with click>=8.5,<9 --with rich --with zstandard python"
$U $E/load.py > $GD_TMP/load.txt; $U $E/mkboss.py
for t in where amounts need moving; do python3 $E/$t.py > $E/$t.txt; done
python3 $E/paired.py 40 $GD_TMP/264_base.dsl $GD_TMP/264_new.dsl > $E/paired.txt; python3 $E/round4.py 24 > $E/variants-round4.txt
python3 $E/core.py > $E/core.txt; python3 $E/bins.py $GD_TMP/264_base.dsl $GD_TMP/264_new.dsl > $E/bins.txt; python3 $E/key.py 12 400 > $E/key.txt
