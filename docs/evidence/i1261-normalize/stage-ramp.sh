#!/usr/bin/env bash
# Staged chase (mechanic test, not a run): party 4 teleported in its own instance onto the ramp beside the Grizzled Warbringer
# pack (spawns 11000482/11000486 at z -32.7), where run 1's healer Dnheald stood at (4926.1,-4858.9,-36.6) before its drop.
C=$(dirname "$0")/../i1261-poly-fallback/con.sh
for b in Dntankd Dnheald Dnmagej Dnmagek Dnmagel; do $C "bots teleport $b 4924.0 -4859.0 -37.5 2825"; done
