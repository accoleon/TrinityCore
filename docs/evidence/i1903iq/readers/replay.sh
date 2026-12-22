#!/bin/bash
# replay.sh IN.txt OUTDIR [SEEDS] [OLDREV]: replay.cpp with the soak planner of OLDREV (default the merge this work starts from) and of this tree, on the pulls of replay_in.py. Read with replay_diff.py.
set -euo pipefail
IN=$1 OUT=$2 N=${3:-6} OLD=${4:-b8f53e89ca8}; T=$(cd "$(dirname "$0")/../../../.." && pwd); B=src/server/game/Bots; E=$T/docs/evidence
mkdir -p "$OUT"/{inc,old,new}
printf '#pragma once\n#include <cstdint>\ntypedef uint64_t uint64; typedef uint32_t uint32; typedef uint16_t uint16; typedef uint8_t uint8; typedef int64_t int64; typedef int32_t int32; typedef int16_t int16; typedef int8_t int8;\n#define TC_GAME_API\n' > "$OUT/inc/Define.h"
cp "$E/i1903ic/readers/shim_ObjectGuid.h" "$OUT/inc/ObjectGuid.h"; cp "$T/$B/BotPullApproach.h" "$OUT/inc/"
for f in BotSoakPlanner BotOrderBoard; do for x in h cpp; do git -C "$T" show "$OLD:$B/$f.$x" > "$OUT/old/$f.$x"; cp "$T/$B/$f.$x" "$OUT/new/"; done; done
for v in old new; do
    nice -n 19 g++ -std=c++23 -O2 -w $([ $v = old ] && echo -DOLD_PLAN) -I"$OUT/$v" -I"$OUT/inc" "$E/i1903iq/readers/replay.cpp" "$OUT/$v"/*.cpp -o "$OUT/replay_$v"
    nice -n 19 "$OUT/replay_$v" "$IN" "$N" > "$OUT/$v.txt" & done; wait
