#!/usr/bin/env bash
# Level 90 and spec the 45 bots once they are online.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties9.sh
for b in $ALL9; do $C "character level $b 90"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1285 wait --for 5 >/dev/null; cd - >/dev/null
for b in $TANKS; do $C "bots spec $b 73"; done
for b in $HEALS; do $C "bots spec $b 65"; done
for b in $MAGES; do $C "bots spec $b 64"; done
