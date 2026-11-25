#!/usr/bin/env bash
# Create, stage, log in, level and spec both parties (item 1118's create.sh, two 5-player parties).
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for p in "${PARTIES[@]}"; do set -- $p
  $C "bots create $1 1 1 0" "bots create $2 1 2 1" "bots create $3 1 8 0" "bots create $4 1 8 1" "bots create $5 1 8 0"
done
for b in $ALL; do $C "bots mode $b staged"; done
for b in $ALL; do $C "bots login $b"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1219-knock wait --online $(echo $ALL | tr ' ' ',') --timeout 120 || exit 1; cd - >/dev/null
for b in $ALL; do $C "character level $b 90"; done
for b in $TANKS; do $C "bots spec $b 73"; done
for b in $HEALS; do $C "bots spec $b 65"; done
for b in $MAGES; do $C "bots spec $b 64"; done
