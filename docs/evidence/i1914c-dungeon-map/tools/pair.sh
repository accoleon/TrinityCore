#!/bin/bash
# pair.sh OUTDIR : base (i1914d) and candidate (i1914c) play the same stage at the same time
W=/home/accoleon/wowmidnight-runtime/i1914c-work; O=$1; mkdir -p $O/base $O/cand
$W/wave.sh i1914d $O/base > $O/base/wave.log 2>&1 & a=$!
$W/wave.sh i1914c $O/cand > $O/cand/wave.log 2>&1 & b=$!
wait $a; x=$?; wait $b; y=$?; cp $W/base/worldserver $O/base/ ; cp /home/accoleon/wowmidnight/stacks/active/i1914c/deploy/worldserver $O/cand/
for s in base cand; do zstd -dq -f $O/$s/set/bots-events.sqlite.zst -o $O/$s/ev.sqlite; done
echo "pair exit base $x candidate $y"
