#!/bin/bash
# 10 s timeline: time, world diff (server info), online, worldserver cpu%/mem, host load, top other containers cpu
OUT=/home/accoleon/wowmidnight-runtime/evidence/i1869g/timeline.tsv
[ -f "$OUT" ] || printf 'ts\tdiff_ms\tonline\tws_cpu_pct\tws_mem\tload1\tother_cpu_pct\n' > "$OUT"
while true; do
  ts=$(date +%FT%T)
  si=$(timeout 8 /home/accoleon/wowmidnight/tools/observe/observe i1869g console 'server info' 2>/dev/null)
  diff=$(sed -n 's/^Update time diff: \([0-9]*\).*/\1/p' <<<"$si")
  onl=$(sed -n 's/^Online players: \([0-9]*\).*/\1/p' <<<"$si")
  st=$(docker stats --no-stream --format '{{.Name}}\t{{.CPUPerc}}\t{{.MemUsage}}' 2>/dev/null)
  ws=$(awk -F'\t' '$1=="wow-i1869g-worldserver"{gsub("%","",$2); split($3,m," / "); print $2"\t"m[1]}' <<<"$st")
  other=$(awk -F'\t' '$1!="wow-i1869g-worldserver"{gsub("%","",$2); s+=$2} END{printf "%.0f", s}' <<<"$st")
  load=$(cut -d' ' -f1 /proc/loadavg)
  printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$ts" "$diff" "$onl" "$ws" "$load" "$other" >> "$OUT"
  sleep 8
done
