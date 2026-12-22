# fury_replay.sh WORKDIR [GITREV] [args] : build the replay against BotChargePlan of GITREV (empty: the working tree) and run it on WORKDIR/cases.txt
set -e
W=$1; REV=$2; shift 2 || shift; HERE=$(cd "$(dirname "$0")"; pwd); T=$(git -C "$HERE" rev-parse --show-toplevel); D=$(mktemp -d "$W/fr.XXXX"); trap 'rm -rf "$D"' EXIT
for f in BotChargePlan.h BotChargePlan.cpp; do if [ -n "$REV" ]; then git -C "$T" show "$REV:src/server/game/Bots/$f" > "$D/$f"; else cp "$T/src/server/game/Bots/$f" "$D/$f"; fi; done
cat > "$D/ObjectGuid.h" <<'H'
#pragma once
#include <cstdint>
#include <string>
using uint8=std::uint8_t; using uint32=std::uint32_t; using int32=std::int32_t; using uint64=std::uint64_t; using int64=std::int64_t;
struct ObjectGuid { uint64 V=0; auto operator<=>(ObjectGuid const&) const = default; };
H
cat > "$D/BotHazardMgr.h" <<'H'
#pragma once
#include "ObjectGuid.h"
namespace BotHazard { struct CreatureChargeRow { float InterceptRange=0, TargetReach=0; }; struct EscapeShape { float X=0, Y=0, Radius=0; }; }
H
cp "$HERE/fury_replay.cpp" "$D"; (cd "$D"; g++ -std=c++20 -O2 -o fr fury_replay.cpp BotChargePlan.cpp); "$D/fr" "$W/cases.txt" "$@"
