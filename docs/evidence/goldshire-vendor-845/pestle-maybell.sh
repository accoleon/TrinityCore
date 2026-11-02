#!/bin/bash
# pestle-maybell.sh <slice> <bot> <seconds> <out>: the live Gerrick 19:10 case.
# The bot (repair work due, quest 114 'The Escape' in its log) is put at William
# Pestle and staged at guide step 37 (Maybell Maclure, ~550 yd west-south-west);
# Andrew Krighton, the nearest repair vendor, is 55 yd north. Position at 1 Hz.
set -u
slice=$1; bot=$2; n=$3; out=$4
root=/home/accoleon/wowmidnight
c() { "$root/tools/observe/observe" "$slice" console "$1"; }
c "bots teleport $bot -9463 33 57.0 0"
c 'bots guide stage '"$bot"' 37 Leveling Guides\Classic (1-70)\Eastern Kingdoms\Elwynn Forest (1-70)'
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
