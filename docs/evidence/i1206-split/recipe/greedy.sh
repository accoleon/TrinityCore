#!/bin/bash
# greedy.sh <file> <rmlist>: remove the candidate include lines; all at once if that compiles, else one by one
f=$1; list=$2; b=$(basename $f .cpp); t=/tmp/greedy-$b.cpp
cands=$(awk '{print $1}' $list)
expr=$(for n in $cands; do printf '%sd;' $n; done)
sed "$expr" $f > $t
if /build/i1206/cc.sh $t -fsyntax-only -Wfatal-errors >/dev/null 2>&1; then echo "$b: all $(echo $cands | wc -w) removed"; echo $cands > /build/i1206/final-$b.txt; exit 0; fi
keep=""
removed=""
for n in $cands; do
  expr=$(for m in $removed $n; do printf '%sd;' $m; done)
  sed "$expr" $f > $t
  if /build/i1206/cc.sh $t -fsyntax-only -Wfatal-errors >/dev/null 2>&1; then removed="$removed $n"; else keep="$keep $n"; fi
done
echo "$b: removed $(echo $removed | wc -w), kept back$keep"
echo $removed > /build/i1206/final-$b.txt
