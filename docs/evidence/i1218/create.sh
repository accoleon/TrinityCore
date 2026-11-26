#!/usr/bin/env bash
# Create the five Retribution paladins as staged bots, goal none, spec 70.
D=$(dirname "$0"); C=$D/con.sh; . $D/bots.sh
for b in $ALL; do $C "bots create $b 1 2 0"; done
for b in $ALL; do $C "bots mode $b staged" "bots goal $b none"; done
for b in $ALL; do $C "bots login $b"; done
for b in $ALL; do $C "character level $b 90" "bots spec $b 70"; done
