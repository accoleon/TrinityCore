#!/bin/bash
# probe.sh SLICE BOT "x,y,z ...": `.bots walkprobe` (the heights the map answers, searched down from z) for each point; BOT is any bot in the instance.
S=$1 B=$2; shift 2; l=; for p in $@; do l+="bots walkprobe $B ${p//,/ }"$'\n'; done
/home/accoleon/wowmidnight/tools/observe/observe "$S" console "${l%$'\n'}" --max-lines 400 2>/dev/null || /home/accoleon/wowmidnight/tools/observe/observe "$S" console "${l%$'\n'}"
