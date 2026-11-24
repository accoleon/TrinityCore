#!/usr/bin/env bash
# Create and log in the three parties (human; warrior 1, paladin 2, mage 8), as item 1073 created Lumira.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for t in $TANKS; do $C "bots create $t 1 1 0"; done
for h in $HEALS; do $C "bots create $h 1 2 1"; done
for m in $MAGES; do $C "bots create $m 1 8 0"; done
# The pool's Max = 6 logs a hand-logged-in bot out (over_max); a staged bot is outside Max.
for b in $ALL; do $C "bots mode $b staged"; done
for b in $ALL; do $C "bots login $b"; done
