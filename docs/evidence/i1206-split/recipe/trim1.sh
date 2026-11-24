#!/bin/bash
# trim1.sh <file> <lineno>: syntax-check <file> without line <lineno>; prints the line if the file still compiles
f=$1; n=$2; t=/tmp/trim-$(basename $f .cpp)-$n.cpp
sed "${n}d" $f > $t
if /build/i1206/cc.sh $t -fsyntax-only -Wfatal-errors >/dev/null 2>&1; then echo "$n $(sed -n ${n}p $f)"; fi
rm -f $t
