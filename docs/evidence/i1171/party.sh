#!/usr/bin/env bash
# Group each party under its tank.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
for p in "${PARTIES[@]}"; do set -- $p; $C "bots invite $2 $1" "bots invite $3 $1"; done
