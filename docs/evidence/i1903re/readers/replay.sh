#!/bin/bash
# replay.sh TREE IN.txt OUTDIR OLDREV: replay.cpp with the planners of OLDREV and of TREE, for five expected fight lengths.
set -euo pipefail
T=$1 IN=$2 OUT=$3 OLD=$4 B=src/server/game/Bots; HERE=$(cd "$(dirname "$0")" && pwd); mkdir -p "$OUT"/{inc,old,new}
printf '#pragma once\n#include <cstdint>\ntypedef uint64_t uint64; typedef uint32_t uint32; typedef uint16_t uint16; typedef uint8_t uint8; typedef int64_t int64; typedef int32_t int32; typedef int16_t int16; typedef int8_t int8;\n#define TC_GAME_API\n' > "$OUT/inc/Define.h"
git -C "$T" show "$OLD:docs/evidence/i1903ic/readers/shim_ObjectGuid.h" > "$OUT/inc/ObjectGuid.h"; cp "$T/$B/BotPullApproach.h" "$T/$B/BotLustSchedule.h" "$T/$B/BotBattleResRules.h" "$OUT/inc/"
printf '#pragma once\n#include <format>\nnamespace Trinity { template <class... A> std::string StringFormat(std::format_string<A...> f, A&&... a) { return std::format(f, std::forward<A>(a)...); } }\n' > "$OUT/inc/StringFormat.h"
for f in BotCooldownPlanner BotResourcePlanner BotOrderBoard BotExternalPlanner; do for x in h cpp; do git -C "$T" show "$OLD:$B/$f.$x" > "$OUT/old/$f.$x"; cp "$T/$B/$f.$x" "$OUT/new/"; done; done
for F in 270000 300000 330000 370000 410000; do
    for v in old new; do g++ -std=c++23 -O3 -w -DFIGHT=$F $([ $v = old ] && echo -DOLD_RULE) -I"$OUT/$v" -I"$OUT/inc" -include functional -include StringFormat.h -include algorithm "$HERE/replay.cpp" "$OUT/$v"/*.cpp -o "$OUT/r_$v" & done; wait
    for v in old new; do for q in 0 1 2 3; do "$OUT/r_$v" "$IN" x $q > "$OUT/$v-$F-$q.txt" & done; done; wait
    for v in old new; do echo "$v, plan to $((F / 1000)) s:" $(cat "$OUT/$v-$F"-?.txt | awk '/^SUM/{split($4,a,"/");split($6,b,"/");e[$2]+=a[1];E[$2]+=a[2];s[$2]+=b[1];S[$2]+=b[2]}END{for(k in e)print k,"EH",e[k]"/"E[k],"AS",s[k]"/"S[k]";";print "all",e["next"]+e["later"]+s["next"]+s["later"]}'); done
done
for v in old new; do echo "== $v: the start the pull was lost from (qz bd#7, Elemental at bellow 3), per expected length"; for F in 270000 300000 330000 370000 410000; do cat "$OUT/$v-$F"-?.txt | awk -v F=$F '$1=="qz_bd#7"&&$2=="from"{on=($3==3)} on&&$1=="Elem"{print F/1000,$0;on=0}'; done; done
