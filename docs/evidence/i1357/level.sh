#!/usr/bin/env bash
# After ./stack.sh party put the 35 online: level 90 and spec.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for b in $ALL; do $C "character level $b 90"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1357b wait --for 5 >/dev/null; cd - >/dev/null
for b in $TANKS; do $C "bots spec $b 73"; done
echo "$HEALDEF" | while read n r c s; do $C "bots spec $n $s"; done
for b in $MAGES; do $C "bots spec $b 64"; done
