#!/usr/bin/env bash
# Create in guid order (tanks, healers, mages) so the finder seats the warriors as tanks and each healer class as healer.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for b in $TANKS; do $C "bots create $b 1 1 0"; done
echo "$HEALDEF" | while read n r c s; do $C "bots create $n $r $c 0"; done
g=0; for b in $MAGES; do $C "bots create $b 1 8 $g"; g=$((1-g)); done
for b in $ALL; do $C "bots mode $b staged" "bots goal $b none"; done
