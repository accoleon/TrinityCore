#!/usr/bin/env bash
# Staged chase (mechanic test, not a run): party 4 of the finder run teleported in its own instance to the ramp below
# the Grizzled Warbringer pack (spawns 11000482/11000486), where item 1244's healer stood before its drop.
D=$(dirname "$0"); C=$D/con.sh
for b in Dntankd Dnheald Dnmagej Dnmagek Dnmagel; do $C "bots teleport $b 4914.8 -4857.7 -47.3 2825"; done
