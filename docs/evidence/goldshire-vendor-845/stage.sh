#!/bin/bash
# stage.sh <slice> <bot> <seconds> <out>: the Goldshire walk of item 845.
# A fresh low-level Alliance bot gets the Elwynn quests that gate guide step 32
# (106, 111 rewarded; 107 in the log, complete), is put on the road west of
# Goldshire with two grey items, staged at step 32 (William Pestle -> Remy ->
# Marshal Dughan -> the murlocs south), and its position is sampled at 1 Hz.
set -u
slice=$1; bot=$2; n=$3; out=$4
root=/home/accoleon/wowmidnight
c() { "$root/tools/observe/observe" "$slice" console "$1"; }
c "bots quest $bot reward 106"
c "bots quest $bot reward 111"
c "bots quest $bot add 107"
c "bots quest $bot complete 107"
c "bots teleport $bot -9600 78 62.2 0"
c "bots give $bot 4865 2"
c 'bots guide stage '"$bot"' 32 Leveling Guides\Classic (1-70)\Eastern Kingdoms\Elwynn Forest (1-70)'
echo "staged at $(date -u +%T) UTC"
: > "$out"
for ((i = 0; i < n; i++)); do
    t0=$(date +%s%N)
    line=$(c "bots position $bot" | head -1)
    printf '%s %s\n' "$(date -u +%T)" "$line" \
        | sed -E 's/^(..:..:..) .*at \((-?[0-9.]+), (-?[0-9.]+), (-?[0-9.]+)\).*/\1 \2 \3 \4/' >> "$out"
    el=$(( ($(date +%s%N) - t0) / 1000000 ))
    [ "$el" -lt 1000 ] && sleep "0.$(printf '%03d' $((1000 - el)))"
done
