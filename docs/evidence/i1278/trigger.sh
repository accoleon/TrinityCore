#!/usr/bin/env bash
# trigger.sh <instance> <bot> [scream]: in instance N, (with "scream": after an Echo of Nalorakk has reached
# Zul'jarra and she screamed) wait for the next "Echoing Maul marks 3 of" line, then set Nalorakk to 1.02% so the
# party's next hit crosses 1% while the 4 s marks are on.
set -o pipefail; O="/home/accoleon/wowmidnight/tools/observe/observe slice-1278"; I=$1; B=$2
if [ "$3" = scream ]; then $O wait --log Server.log --grep "i$I Echo of Nalorakk .* reached Zul'jarra" --from boot --timeout 540 | tail -1 || exit 1; fi
$O wait --log Server.log --grep "i$I Nalorakk: Echoing Maul marks 3 of" --from now --timeout 120 | tail -1 || exit 1
$O console "bots enemyhp $B 246404 1.02"
