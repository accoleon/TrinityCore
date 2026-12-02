#!/usr/bin/env bash
# Create (guid order: tanks, healers, mages) and stage the 15 bots: Human Warrior, Human Priest, Human Paladin, Human Mage.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for b in $TANKS; do $C "bots create $b 1 1 0"; done
for b in $PRIESTS; do $C "bots create $b 1 5 1"; done
for b in $PALS; do $C "bots create $b 1 2 1"; done
g=0; for b in $MAGES; do $C "bots create $b 1 8 $g"; g=$((1-g)); done
for b in $ALL; do $C "bots mode $b staged" "bots goal $b none"; done
