#!/bin/bash
# queries.sh SLICE BOT X Y Z "x,y,z ...": puts the bot at the place before each question and prints the bot's own generator's answer (`.bots navpath`) to each point; "from" is the place it answered from.
cd /home/accoleon/wowmidnight; S=$1 B=$2 X=$3 Y=$4 Z=$5; shift 5; q() { tools/observe/observe "$S" console "$1"; }
for d in "$@"; do
  for try in 1 2 3 4; do
    q "bots teleport $B $X $Y $Z 2825" >/dev/null; r=$(q "bots navpath $B ${d//,/ }")
    from=$(grep -oE 'navpath map 2825 \([^)]*\)' <<< "$r" | grep -oE '\(.*'); [[ $from == "(${X%.*}."* ]] && break
  done
  echo "from $from to ($d): $(grep -oE 'type=[0-9]+ .*np=[0-9]+ last=[^ ]*' <<< "$r" | tail -1)"
done
