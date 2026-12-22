#!/bin/bash
# wave.sh OUT SUFFIX... : stage the parties one after another, a* at +20, b* at +24; the carry stays on
cd /home/accoleon/wowmidnight; O=$1; shift; D=stacks/active/i1903ij/tree/docs/evidence/i1903ij
for s in "$@"; do l=20; [ ${s:0:1} = b ] && l=24
 for try in 1 2 3; do nice -n 10 ./stack.sh stage i1903ij $D/den-key$l.stage --suffix $s > $O/$s.log 2>&1 && { echo "$(date +%s) $s staged"; break; } || echo "$(date +%s) $s try $try exit $?"
  grep -q "Stage 'den-key$l-$s.stage' done" stacks/active/i1903ij/logs/worldserver/Bots.log && break; sleep 3; done
done; echo end
