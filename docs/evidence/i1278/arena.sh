#!/usr/bin/env bash
# Teleport the named bots into Nalorakk's arena beside Zul'jarra (246409 at 4957.3, -4844.6), spread 2 yd.
D=$(dirname "$0"); C=$D/con.sh
X0=${X0:-4968}; i=0; for b in "$@"; do x=$(awk "BEGIN{printf \"%.1f\", $X0+2*$i}"); $C "bots teleport $b $x -4846.0 -23.4 2825"; i=$((i+1)); done
