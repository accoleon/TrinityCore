#!/bin/sh
# Builds the replay twice: /tmp/fn/sim_old from the merge's planner (a84d91ee504), /tmp/fn/sim_new from the tree's.
cd "$(dirname "$0")/../../.." && mkdir -p /tmp/fn/inc /tmp/fn/old /tmp/fn/new; B=src/server/game/Bots; E=docs/evidence/i1903fn
printf '#pragma once\n#include <cstdint>\ntypedef uint64_t uint64; typedef uint32_t uint32; typedef uint16_t uint16; typedef uint8_t uint8; typedef int64_t int64; typedef int32_t int32; typedef int16_t int16; typedef int8_t int8;\n#define TC_GAME_API\n' > /tmp/fn/inc/Define.h
cp $E/shim_ObjectGuid.h /tmp/fn/inc/ObjectGuid.h
for f in BotKickPlanner.h BotKickPlanner.cpp BotOrderBoard.h BotOrderBoard.cpp; do git show a84d91ee504:$B/$f > /tmp/fn/old/$f; cp $B/$f /tmp/fn/new/$f; done
cp $B/BotPullApproach.h /tmp/fn/inc/
for v in old new; do g++ -std=c++23 -O2 -w $([ $v = old ] && echo -DOLD_PLAN) -I/tmp/fn/$v -I/tmp/fn/inc $E/sim.cpp /tmp/fn/$v/BotKickPlanner.cpp /tmp/fn/$v/BotOrderBoard.cpp -o /tmp/fn/sim_$v || exit 1; done
