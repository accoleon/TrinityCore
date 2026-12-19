#!/bin/bash
# 4 parallel loops of `server info`; each appends "epoch_ms<TAB>diff_ms" to fastdiff.tsv (about 2 samples/s in total)
OUT=/home/accoleon/wowmidnight-runtime/evidence/i1869g/fastdiff.tsv
loop() {
  while true; do
    d=$(timeout 8 /home/accoleon/wowmidnight/tools/observe/observe i1869g console 'server info' 2>/dev/null | sed -n 's/^Update time diff: \([0-9]*\).*/\1/p')
    [ -n "$d" ] && printf '%s\t%s\n' "$(date +%s%3N)" "$d" >> "$OUT"
  done
}
for i in 1; do loop & sleep 0.4; done
wait
