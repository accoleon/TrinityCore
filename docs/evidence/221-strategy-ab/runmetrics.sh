#!/usr/bin/env bash
# runmetrics.sh <log-file> <arm> <resolved-strategy>
# One machine-readable line per run + the raw counts it came from. Identical code
# for every run of both arms.
L=$1
ARM=$2
STRAT=$3
g() { grep -c "$1" "$L"; }
pulls=$(g 'pull [0-9]\+ of the run')
kills=$(g 'kill [0-9]\+ of the run')
deaths=$(g 'death [0-9]\+ of the run')
wipes=$(g 'wipe [0-9]\+ of the run')
# Roadmap items 226/227: the density gate's own counter (the line `passes over`
# is shared by both pull paths and by every gate reason), its two reasons, and
# the bounded gather hold's own line.
passes=$(g 'passes over')
passes_engaged=$(g 'creature(s) are already fighting the party')
passes_nearby=$(g 'un-engaged hostile(s) stand within')
gathered_out=$(g 'waited [0-9]\+ s for the party')
holds=$(g 'holds its swing')
resumes=$(g 'resumes attacking')
outofmelee=$(g '\[voidspark\] was out of melee\|is out of melee with')
oom_native=$(g '\[native\] was out of melee for')
oom_void=$(g '\[voidspark\] .*out of melee')
peel=$(g 'peels\|peel taunt\|taunts .* off')
summary=$(grep 'instance run:' "$L" | tail -1)
firstpull=$(grep -n 'pull 1 of the run' "$L" | head -1 | cut -d: -f1)
lastcursor=$(grep 'walks the party to guide step' "$L" | tail -1)
holders=$(grep -o "threat holder: '[A-Za-z]*'" "$L" | sort | uniq -c | tr -s ' \n' ' ' | sed 's/ $//')
stratlines=$(grep -o "\[[a-z]*\]" "$L" | sort | uniq -c | tr -s ' \n' ' ' | sed 's/ $//')
echo "RUN arm=$ARM strategy=$STRAT pulls=$pulls kills=$kills deaths=$deaths wipes=$wipes holds=$holds resumes=$resumes"
echo "PASS passes_over=$passes by_engagement=$passes_engaged by_density=$passes_nearby gather_timeouts=$gathered_out  # grep -c 'passes over' / \"creature(s) are already fighting the party\" / \"un-engaged hostile(s) stand within\" / \"waited [0-9]\\+ s for the party\""
echo "RAW  pulls='grep -c "pull [0-9]\+ of the run"' kills='grep -c "kill [0-9]\+ of the run"' deaths='grep -c "death [0-9]\+ of the run"' wipes='grep -c "wipe [0-9]\+ of the run"'"
echo "CEIL holds=$holds resumes=$resumes holders=[$holders]"
echo "OOM  tagged=[$stratlines] native_outofmelee=$oom_native void_outofmelee=$oom_void peel_events=$peel"
echo "PULL1 line=$firstpull"
echo "CURSOR $lastcursor"
echo "SUMMARY $summary"
