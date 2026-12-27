#!/bin/bash
# round.sh LETTER: plays one round of 14 parties and samples the world update beside it.
set -o pipefail
R=/home/accoleon/wowmidnight; O=/home/accoleon/wowmidnight-runtime/evidence/i1903xe-behind/wave-$1; cd $R; mkdir -p $O; rm -f $O/stop
( while [ ! -e $O/stop ]; do d=$(tools/observe/observe i1903xe console 'server info' 2>/dev/null | grep -oiE 'time diff: *[0-9]+' | grep -oE '[0-9]+$'); echo "$(date +%s) $d $(cut -d' ' -f1 /proc/loadavg)" >> $O/tick.txt; sleep 4; done ) 9>&- & A=$!
( while [ ! -e $O/stop ]; do n=$(date +%s); tools/observe/observe i1903xe console 'bots perf' 2>/dev/null | grep BOTPERF | sed "s/^ */$n /" >> $O/perf.txt; for i in $(seq 12); do [ -e $O/stop ] || sleep 5; done; done ) 9>&- & P=$!
tools/mplus-run/mplus-run play i1903xe --dungeon den-of-nalorakk --stage stacks/active/i1903xe/tree/docs/evidence/i1903xe-behind/set-$1.stage --until 560 --load-max 60 --out $O 9>&-; x=$?
touch $O/stop; wait $A $P; rm -f $O/stop; echo "rc $x $(date +%T)"; exit $x
