#!/usr/bin/env bash
# Create, stage, level 90, spec and gear the 30 bots parties9.sh adds (create.sh / level.sh / gear90.sh recipes).
D=$(dirname "$0"); C=$D/con.sh; . $D/parties9.sh
for b in $NEW_TANKS; do $C "bots create $b 1 1 0"; done
for b in $NEW_HEALS; do $C "bots create $b 1 2 1"; done
g=0; for b in $NEW_MAGES; do $C "bots create $b 1 8 $g"; g=$((1-g)); done
for b in $NEW; do $C "bots mode $b staged" "bots goal $b none"; done
