#!/bin/bash
# usage: summarize.sh <file.txt>...: the kill line, deaths and the judged per-ability lines of `telemetry encounter --ref`
for f in "$@"; do
  echo "== $(basename $f)"
  grep -m1 -E '^kill time' "$f"
  grep -m1 -iE '^deaths|deaths:' "$f"
  grep -E '^(1294976|1290480|1290662|1289201|1303196|1310371|1297338|1308711|1295107|1295115|1290338) ' "$f" | sed -E 's/\(review[^)]*\)//; s/ {2,}/  /g' | cut -c1-170
  grep -iE 'unavoidable' "$f" | head -3 | cut -c1-200
  grep -E '^1290516  Ravenous Feast|^1289201  Caustic Globule|^1290336  Eternal Venom' "$f" | sed -n '1,6p' | cut -c1-140
done
