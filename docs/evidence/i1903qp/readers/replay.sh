#!/bin/bash
# replay.sh TREE IN.txt OUTDIR OLDREV: builds replay.cpp with the planners of OLDREV and of TREE and runs both on the recorded pulls.
set -euo pipefail
T=$1 IN=$2 OUT=$3 OLD=$4 B=src/server/game/Bots; HERE=$(cd "$(dirname "$0")" && pwd); mkdir -p "$OUT"/{inc,old,new}
printf '#pragma once\n#include <cstdint>\ntypedef uint64_t uint64; typedef uint32_t uint32; typedef uint16_t uint16; typedef uint8_t uint8; typedef int64_t int64; typedef int32_t int32; typedef int16_t int16; typedef int8_t int8;\n#define TC_GAME_API\n' > "$OUT/inc/Define.h"
cp "$T/docs/evidence/i1903ic/readers/shim_ObjectGuid.h" "$OUT/inc/ObjectGuid.h"; cp "$T/$B/BotPullApproach.h" "$T/$B/BotLustSchedule.h" "$T/$B/BotBattleResRules.h" "$OUT/inc/"
printf '#pragma once\n#include <format>\nnamespace Trinity { template <class... A> std::string StringFormat(std::format_string<A...> f, A&&... a) { return std::format(f, std::forward<A>(a)...); } }\n' > "$OUT/inc/StringFormat.h"
for f in BotCooldownPlanner BotResourcePlanner BotOrderBoard BotExternalPlanner; do for x in h cpp; do git -C "$T" show "$OLD:$B/$f.$x" > "$OUT/old/$f.$x"; cp "$T/$B/$f.$x" "$OUT/new/"; done; done
for v in old new; do
    nice -n 19 g++ -std=c++23 -O2 -w $([ $v = old ] && echo -DOLD_PLAN) -I"$OUT/$v" -I"$OUT/inc" -include functional -include StringFormat.h -include algorithm "$HERE/replay.cpp" "$OUT/$v"/*.cpp -o "$OUT/replay_$v"
    "$OUT/replay_$v" "$IN" > "$OUT/replay-$v.txt"; "$OUT/replay_$v" "$IN" offplan > "$OUT/replay-$v-offplan.txt"; for x in $v $v-offplan; do echo "== $x"; tail -3 "$OUT/replay-$x.txt"; done; done
