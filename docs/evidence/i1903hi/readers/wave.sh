#!/bin/bash
# wave.sh SUFFIX...: stages one +24 party per suffix and bounds its gathers at 8 creatures
cd /home/accoleon/wowmidnight
for s in "$@"; do
  ( ./stack.sh stage i1903hi stacks/active/i1903hi/stage/den-key24.stage --suffix $s --timeout 240 >/tmp/i1903hi/stage-$s.txt 2>&1; echo "$s stage exit $?"; tail -2 /tmp/i1903hi/stage-$s.txt | cut -c1-160 )
  tools/observe/observe i1903hi console ".bots dungeon gathermax Viadok$s 8" 2>&1 | tail -1 | cut -c1-160
done
