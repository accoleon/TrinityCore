#!/bin/bash
# prep.sh <stagefile> <char>: stage, seed, launch, enter world, start recording
set -e
cd /home/accoleon/wowmidnight
S=i1378v
./client.sh $S close --wait 60 >/dev/null 2>&1 || true
tools/observe/observe $S wait --db "SELECT COUNT(*)=0 FROM characters WHERE account=1 AND online=1" --timeout 120 | tail -1
./stack.sh stage $S "$1" > /tmp/stage.out 2>&1 || { tail -20 /tmp/stage.out; exit 1; }; tail -3 /tmp/stage.out
./client.sh $S ui-seed --view close "$2" 2>&1 | tail -3
C=stacks/active/$S/client/_retail_/Interface/AddOns/Blizzard_SharedXMLBase/Flags.lua
grep -q "local WTH_PICK_NAME = " "$C" 2>/dev/null || ./client.sh $S addon install --secure 2>&1 | tail -3
./client.sh $S launch --no-harness --character "$2" --wait 400 2>&1 | tail -3
date +%T; ./client.sh $S screen --wait-for character-list --timeout 180 2>&1 | tail -2
date +%T; ./client.sh $S enter-world --wait 180 2>&1 | tail -3 ; [ ${PIPESTATUS[0]} = 0 ] || exit 1
date +%T; ./client.sh $S screen --wait-for in-world --timeout 300 2>&1 | tail -1
date +%T; tools/observe/observe $S console "bots self on $2" | tail -1; tools/observe/observe $S console "bots goal $2 prey" | tail -2; date +%T
./client.sh $S record start --codec hevc --fps 60 2>&1 | tail -3
date -u +%T
