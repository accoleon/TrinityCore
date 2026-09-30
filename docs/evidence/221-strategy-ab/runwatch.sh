#!/usr/bin/env bash
# runwatch.sh <server.log> <max_seconds>
# Timestamped event stream for one arm run: every run-progress line as it appears,
# so wall-clock to the first/second boss kill is measurable (the appender carries
# no timestamp field). Ends at the run's own summary line or at the cap.
LOG=$1
LIMIT=${2:-300}
N=$(wc -l < "$LOG")
START=$(date +%s)
RE=' - pull [0-9]+ of the run|kill [0-9]+ of the run|death [0-9]+ of the run|wipe [0-9]+ of the run|instance run:|walks the party to guide step|is on map 34|role Tank |role Healer |strategy set to|resumes attacking|holds its swing|entered the dungeon'
while :; do
  L=$(wc -l < "$LOG")
  if [ "$L" -gt "$N" ]; then
    tail -n +$((N + 1)) "$LOG" | grep -E "$RE" | while IFS= read -r line; do
      printf '%s %s\n' "$(date -u +%H:%M:%S)" "$line"
    done
    N=$L
  fi
  if tail -n 40 "$LOG" | grep -q 'instance run:'; then echo "WATCHEND summary"; break; fi
  if [ $(( $(date +%s) - START )) -ge "$LIMIT" ]; then echo "WATCHEND timeout $LIMIT s"; break; fi
  sleep 2
done
