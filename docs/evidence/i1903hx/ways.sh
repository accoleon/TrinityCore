#!/bin/bash
# ways.sh [DIR]: builds ways.cpp against this tree's BotPullApproach.cpp in the slice's builder (docker exec wow-<slice>-builder bash /src/docs/evidence/i1903hx/ways.sh) into /build/hx/ways.
# DIR with BotPullApproachOld.cpp/.h (an older BotPullApproach under that namespace) adds MODE old.
set -euo pipefail
B=/build; W=$B/hx; mkdir -p $W; H=/src/docs/evidence/i1903hx; G=/src/src/server/game/Bots
eval "A=($(grep -hE '^CXX_(DEFINES|INCLUDES|FLAGS)' $B/src/server/game/CMakeFiles/game.dir/flags.make | sed 's/^[A-Z_]* = //' | tr '\n' ' '))"
O=(); [ -n "${1:-}" ] && O=(-DWITH_OLD "-I$1")
P=(-std=c++23 -O2 -w "${A[@]}" -include $B/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx)
clang++ "${P[@]}" "${O[@]}" -c $H/ways.cpp -o $W/ways.o
clang++ "${P[@]}" -c $G/BotPullApproach.cpp -o $W/approach.o
[ -n "${1:-}" ] && clang++ "${P[@]}" "-I$1" -c $1/BotPullApproachOld.cpp -o $W/old.o
L=$(sed -E 's#CMakeFiles/worldserver\.dir/[^ ]+\.o##g; s# -o [^ ]+# #; s#^/usr/bin/c\+\+ #clang++ #' $B/src/server/worldserver/CMakeFiles/worldserver.dir/link.txt)
cd $B/src/server/worldserver; eval "$L $W/ways.o $W/approach.o $([ -n "${1:-}" ] && echo $W/old.o) -o $W/ways"
