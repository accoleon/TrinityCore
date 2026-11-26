#!/usr/bin/env bash
# After ./stack.sh party put the 15 online: level 90 and spec.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for b in $ALL; do $C "character level $b 90"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1219-cohere wait --for 5 >/dev/null; cd - >/dev/null
for b in $TANKS; do $C "bots spec $b 73"; done
for b in $HEALS; do $C "bots spec $b 65"; done
for b in $MAGES; do $C "bots spec $b 64"; done
