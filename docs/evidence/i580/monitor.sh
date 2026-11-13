#!/usr/bin/env bash
# monitor.sh <slice> <out> <samples>: one `.bots dungeon count` + `server info` sample about every 60 s.
slice=$1; out=$2; n=$3
obs=/home/accoleon/wowmidnight/tools/observe/observe
for ((i = 1; i <= n; i++)); do
  ts=$(TZ=America/Los_Angeles date '+%H:%M:%S')
  counts=$($obs "$slice" console 'bots dungeon count' 2>&1 | grep -o 'map [0-9]*: .*' | sed 's/ instances, / inst /; s/ players (/ pl /; s/ populated)/ pop/' | tr '\n' '|')
  info=$($obs "$slice" console 'server info' 2>&1 | grep -oE 'Online players: [0-9]+|Update time diff: [0-9]+' | tr '\n' ' ')
  echo "$ts $counts $info" >> "$out"
  sleep 60
done
