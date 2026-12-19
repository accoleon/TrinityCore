#!/bin/bash
# sum.sh <T0 epoch> <n>: summarize step n (staged T0+5(n-1) min; measure +2 min .. +5 min)
T0=$1; n=$2
a=$((T0+(n-1)*300+120)); b=$((T0+(n-1)*300+300))
cd /home/accoleon/wowmidnight
E=/home/accoleon/wowmidnight-runtime/evidence/i1869g
python3 -I stacks/active/i1869g/tree/docs/evidence/i1869g/step_summary.py stacks/active/i1869g/logs/worldserver/bots-events.sqlite $E/timeline.tsv step$n "$(date -d @$a '+%F %T')" "$(date -d @$b '+%F %T')" > $E/step$n.txt 2>&1
cat $E/step$n.txt
