#!/usr/bin/env bash
# Form the party: the tank leads, the healer and the three mages are invited (item 1219's GM party).
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for p in "${PARTIES[@]}"; do set -- $p; $C "bots invite $2 $1" "bots invite $3 $1" "bots invite $4 $1" "bots invite $5 $1"; done
