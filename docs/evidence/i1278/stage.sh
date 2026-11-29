#!/usr/bin/env bash
# One staging pass for both finder parties in their fresh instances: into the arena beside Zul'jarra (her 30 yd
# arrival starts Loa Speaker Nanea's trial), then, once Nanea is down and Nalorakk is attackable, onto Nalorakk.
D=$(dirname "$0"); O="/home/accoleon/wowmidnight/tools/observe/observe slice-1278"
P1="Cotanka Coheala Comagea Comageb Comagec"; P2="Cotankb Cohealb Comaged Comagee Comagef"
$O wait --console 'bots position Comagef' --grep 'map 2825' --timeout 400 | head -1
$O wait --console 'bots position Comagea' --grep 'map 2825' --timeout 100 | head -1
X0=4972 $D/arena.sh $P1 $P2 | grep -c teleported
$O wait --log Server.log --grep "Nalorakk .* is attackable" --count 2 --from boot --timeout 240 | head -1
X0=4998 $D/arena.sh $P1 $P2 | grep -c teleported
$O wait --log Server.log --grep "Nalorakk: engaged by" --count 2 --from boot --timeout 60 | tail -2
