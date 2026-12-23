#!/bin/sh
# Opens one chest and sack of each kind each named character carries (.prey open) and prints what it held. A bot with a
# full backpack keeps the items in the container, so a second open would show the same container again.
# usage: open.sh <slice> <character>...
s=$1; shift
for n in "$@"; do
  for item in 275918 275919 275822 275917 275726 275728; do
    i=0
    while [ $i -lt 1 ]; do
      out=$(tools/observe/observe "$s" console "prey open $n $item" 2>&1 | head -1)
      case $out in *"opened $item"*) echo "$out" ;; *) break ;; esac
      i=$((i+1))
    done
  done
done
