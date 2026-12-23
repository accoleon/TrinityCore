#!/bin/bash
# volley.sh TREE IN.txt OUTDIR OLDREV [SEEDS]: volley.cpp with the planners of OLDREV and of TREE.
set -euo pipefail
T=$1 IN=$2 OUT=$3 OLD=$4 SEEDS=${5:-50} B=src/server/game/Bots; HERE=$(cd "$(dirname "$0")" && pwd); rm -rf "$OUT"/{inc,old,new}; mkdir -p "$OUT"/{inc,old,new}
printf '#pragma once\n#include <cstdint>\ntypedef uint64_t uint64; typedef uint32_t uint32; typedef uint16_t uint16; typedef uint8_t uint8; typedef int64_t int64; typedef int32_t int32; typedef int16_t int16; typedef int8_t int8;\n#define TC_GAME_API\n' > "$OUT/inc/Define.h"
git -C "$T" show "$OLD:docs/evidence/i1903ic/readers/shim_ObjectGuid.h" > "$OUT/inc/ObjectGuid.h"
printf '#pragma once\n#include <format>\nnamespace Trinity { template <class... A> std::string StringFormat(std::format_string<A...> f, A&&... a) { return std::format(f, std::forward<A>(a)...); } }\n' > "$OUT/inc/StringFormat.h"
cp "$T/$B/BotPullApproach.h" "$T/$B/BotLustSchedule.h" "$T/$B/BotBattleResRules.h" "$OUT/inc/"
for f in BotSoakPlanner BotDispelPlanner BotOrderBoard; do for x in h cpp; do git -C "$T" show "$OLD:$B/$f.$x" > "$OUT/old/$f.$x"; cp "$T/$B/$f.$x" "$OUT/new/"; done; done
for v in old new; do nice -n 19 g++ -std=c++23 -O2 -w $([ $v = old ] && echo -DOLD_RULE) -I"$OUT/$v" -I"$OUT/inc" -include functional -include StringFormat.h -include algorithm -include vector -include string "$HERE/volley.cpp" "$OUT/$v"/*.cpp -o "$OUT/v_$v" & done; wait
for v in old new; do nice -n 19 "$OUT/v_$v" "$IN" "$SEEDS" > "$OUT/$v.txt" & done; wait
wc -l "$OUT"/{old,new}.txt
