#!/usr/bin/env bash
# finish_runs.sh — arm B's window, then the uniform per-run windows for all three
# runs, appended to ARM-RESULTS.md so a hard kill still leaves the record.
cd /home/accoleon/wowmidnight/stacks/strategyab221 || exit 1
./runwatch.sh logs/worldserver/Server.log 165 > evidence-B1.watch 2>&1
cp logs/worldserver/Server.log logs-B1.log
OUT=ARM-RESULTS.md
{
  echo
  echo "## Per-run blocks (uniform window: first 'of the run' progress line + 150 s)"
  echo
} >> "$OUT"
for spec in "A1 native native evidence-A1.watch logs-A1.log" \
            "A2 native native evidence-A2.watch logs-A2.log" \
            "B1 voidspark voidspark evidence-B1.watch logs-B1.log"; do
  set -- $spec
  RUN=$1; ARM=$2; STRAT=$3; WATCH=$4; LOG=$5
  awk '{split($1,a,":"); s=a[1]*3600+a[2]*60+a[3]} /of the run/{if(!start)start=s} start&&s-start<=150{print}' "$WATCH" > "win-$RUN.txt"
  startts=$(awk '{split($1,a,":"); s=a[1]*3600+a[2]*60+a[3]} /of the run/{if(!start){start=s; print $1}}' "$WATCH" | head -1)
  pulls=$(grep -c 'pull [0-9]\+ of the run' "win-$RUN.txt")
  kills=$(grep -c 'kill [0-9]\+ of the run' "win-$RUN.txt")
  deaths=$(grep -c 'death [0-9]\+ of the run' "win-$RUN.txt")
  wipes=$(grep -c 'wipe [0-9]\+ of the run' "win-$RUN.txt")
  holds=$(grep -c 'holds its swing' "win-$RUN.txt")
  resumes=$(grep -c 'resumes attacking' "win-$RUN.txt")
  holders=$(grep -o "threat holder: '[A-Za-z]*'" "win-$RUN.txt" | sort | uniq -c | tr -s ' \n' ' ' | sed 's/ $//')
  tags=$(grep -o '\[[a-z]*\]' "$LOG" | sort | uniq -c | tr -s ' \n' ' ' | sed 's/ $//')
  cursor=$(grep 'walks the party to guide step' "$LOG" | tail -1)
  summary=$(grep 'instance run:' "$LOG" | tail -1)
  boss1=$(grep -n "killed 'Randolph Moloch'" "$WATCH" | head -1)
  boss2=$(grep -n "killed 'Lord Overheat'" "$WATCH" | head -1)
  {
    echo "### run $RUN"
    echo
    echo '```'
    echo "RUN arm=$ARM strategy=$STRAT pulls=$pulls kills=$kills deaths=$deaths wipes=$wipes"
    echo "RAW cmd: grep -c 'pull [0-9]\+ of the run' win-$RUN.txt  -> $pulls"
    echo "RAW cmd: grep -c 'kill [0-9]\+ of the run' win-$RUN.txt  -> $kills"
    echo "RAW cmd: grep -c 'death [0-9]\+ of the run' win-$RUN.txt -> $deaths"
    echo "RAW cmd: grep -c 'wipe [0-9]\+ of the run' win-$RUN.txt  -> $wipes"
    echo "RAW cmd: grep -c 'holds its swing' win-$RUN.txt          -> $holds"
    echo "RAW cmd: grep -c 'resumes attacking' win-$RUN.txt        -> $resumes"
    echo "window starts $startts (first 'of the run' line), 150 s"
    echo "window first line: $(head -1 "win-$RUN.txt")"
    echo "window last  line: $(tail -1 "win-$RUN.txt")"
    echo "threat holders in window: [$holders]"
    echo "strategy tags in the whole run log: [$tags]"
    echo "boss 1 (Randolph Moloch): ${boss1:-none}"
    echo "boss 2 (Lord Overheat):   ${boss2:-none}"
    echo "guide cursor: ${cursor:-none}"
    echo "SUMMARY: ${summary:-none}"
    echo '```'
    echo
  } >> "$OUT"
done
echo "finish_runs: done"
