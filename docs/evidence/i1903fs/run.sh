#!/bin/bash
# run.sh: rebuild the tables. Needs /tmp/fi/g_<set>.pkl (docs/evidence/i1903fi/extract.py) and, for es_ns.py, /tmp/i1903es (docs/evidence/i1903es/run.sh).
set -e; export PYTHONHASHSEED=0 PYTHONDONTWRITEBYTECODE=1; H=$(cd "$(dirname "$0")" && pwd); F=/tmp/fs; mkdir -p $F; cp "$H"/*.py $F/; cp "$H/264_restoration.i1903dj.dsl" $F/264_dj.dsl
N=$(git -C "$H" log --format=%H --grep "Nature's Swiftness first for an endangered" | tail -1)
git -C "$H" show $N~1:contrib/bots/rotations/native/264_restoration.dsl > $F/264_base.dsl; git -C "$H" show $N:contrib/bots/rotations/native/264_restoration.dsl > $F/264_ns.dsl
cd $F; U="uv run -q --with click>=8.5,<9 --with rich --with zstandard python"
[ -n "$SKIP_EXTRACT" ] || { $U extract_healer.py; $U both.py; python3 mk.py; }
for t in casts spells amounts lowest targets choice loads greedy; do python3 $t.py > $t.txt; done
python3 time_use.py > time-use.txt; python3 first_deaths.py > first-deaths.txt; python3 final.py 24 > final.txt; python3 hseen.py > capacity.txt; python3 paired.py > paired.txt; python3 es_ns.py > es-replay.txt; python3 sensitivity.py > sensitivity.txt; python3 val.py 264_dj.dsl > validation.txt
python3 variants.py; python3 variants_more.py; V=; for f in ns tankhw ch3 nolead end2 end3 ulsave storm hstsave rtsave novig nohw hst; do V="$V 264_$f.dsl"; done
python3 ev.py 264_base.dsl 264_base.dsl:need $V > variants.txt; python3 combo.py 24 ns c1 c2 c3 c4 c5 > combos.txt; python3 combo.py 40 ns ns_nostand s4 s4a s4b s4c > ns-hold.txt
