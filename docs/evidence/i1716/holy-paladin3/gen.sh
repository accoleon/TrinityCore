#!/bin/bash
# usage: gen.sh WAVE (run from the repo root) - telemetry outputs, raw healing, Holy Paladin table and rotation lines of a wave's copies
# (stdin: lab enc ref stage)
set -e
S=stacks/active/i1716hp3; R=$S/tree/docs/evidence/i1716/holy-paladin3; DB=$S/logs/worldserver/bots-events.sqlite; W=$1
QD='Qd8PDF6ZC7MtLWXG#22'
args=()
while read lab enc ref stage; do
  [ -z "$lab" ] && continue
  tools/telemetry/telemetry i1716hp3 encounter $enc --ref "$ref" --players --stage $R/$stage > $R/$W-$lab-ref-players.txt
  tools/telemetry/telemetry i1716hp3 encounter $enc --ref "$ref" --players --stage $R/$stage --json > $R/$W-$lab-ref-players.json
  if [ "$ref" = "$QD" ]; then RJ=docs/reference/wcl/3470-raid-finder-nekzali-Qd8PDF6ZC7MtLWXG-22.json; else RJ=docs/reference/wcl/3470-raid-finder-nekzali.json; fi
  python3 -I $R/rawheal.py $DB $enc $RJ $R/$W-$lab-ref-players.txt $R/$W-$lab-rawheal.json
  args+=("$W-$lab:$enc:$RJ")
  python3 -I $R/idle.py $DB $enc >> $R/$W-rotation-lines.txt.new
done
mv $R/$W-rotation-lines.txt.new $R/$W-rotation-lines.txt
python3 -I $R/hpsum.py $DB $R "${args[@]}" > $R/$W-summary.txt
