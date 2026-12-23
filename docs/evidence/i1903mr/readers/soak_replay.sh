# soak_replay.sh WORKDIR GITREV|- [away tank healer ranged] : build the replay against the soak planner of GITREV (-: the working tree) and run it on WORKDIR/sets.txt
set -e
W=$1; REV=$2; shift 2; HERE=$(cd "$(dirname "$0")"; pwd); T=$(git -C "$HERE" rev-parse --show-toplevel); D=$(mktemp -d "$W/sr.XXXX"); trap 'rm -rf "$D"' EXIT
for f in BotSoakPlanner.h BotSoakPlanner.cpp BotOrderBoard.h BotOrderBoard.cpp BotPullApproach.h; do if [ "$REV" != - ]; then git -C "$T" show "$REV:src/server/game/Bots/$f" > "$D/$f"; else cp "$T/src/server/game/Bots/$f" "$D/$f"; fi; done
cat > "$D/Define.h" <<'H'
#pragma once
#include <cstdint>
#include <cstddef>
#include <string>
using uint8=std::uint8_t; using uint16=std::uint16_t; using uint32=std::uint32_t; using int32=std::int32_t; using uint64=std::uint64_t; using int64=std::int64_t; using int8=std::int8_t; using int16=std::int16_t;
#define TC_GAME_API
H
cat > "$D/ObjectGuid.h" <<'H'
#pragma once
#include "Define.h"
#include <compare>
struct ObjectGuid { uint64 V=0; void SetRawValue(uint64, uint64 l) { V=l; } bool IsEmpty() const { return !V; } void Clear() { V=0; } uint64 GetCounter() const { return V; } std::string ToString() const { return std::to_string(V); } auto operator<=>(ObjectGuid const&) const = default; static ObjectGuid const Empty; };
inline ObjectGuid const ObjectGuid::Empty{};
H
cp "$HERE/soak_replay.cpp" "$D"; (cd "$D"; g++ -std=c++23 -O2 -include algorithm -include map -include functional -o sr soak_replay.cpp BotSoakPlanner.cpp BotOrderBoard.cpp); nice -n 19 "$D/sr" "$W/sets.txt" "$@"
