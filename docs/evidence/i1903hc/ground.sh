#!/bin/bash
# ground.sh: builds ground.cpp in a slice's builder container (docker exec wow-<slice>-builder bash /src/docs/evidence/i1903hc/ground.sh) into /build/hc/ground.
set -euo pipefail
B=/build; W=$B/hc; mkdir -p $W
eval "A=($(grep -hE '^CXX_(DEFINES|INCLUDES)' $B/src/server/game/CMakeFiles/game.dir/flags.make | sed 's/^[A-Z_]* = //' | tr '\n' ' '))"
clang++ -std=c++23 -O1 -w "${A[@]}" -include $B/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx -c /src/docs/evidence/i1903hc/ground.cpp -o $W/ground.o
L=$(sed -E 's#CMakeFiles/worldserver\.dir/[^ ]+\.o##g; s# -o [^ ]+# #; s#^/usr/bin/c\+\+ #clang++ #' $B/src/server/worldserver/CMakeFiles/worldserver.dir/link.txt)
cd $B/src/server/worldserver; eval "$L $W/ground.o -o $W/ground"
