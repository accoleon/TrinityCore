set -euo pipefail
W=/build/ut; S=/src; B=/build
FLAGS=$(grep -E '^CXX_(DEFINES|INCLUDES)' $B/src/server/game/CMakeFiles/game.dir/flags.make | sed 's/^[A-Z_]* = //' | tr '\n' ' ')
eval "A=($FLAGS)"
clang++ -std=c++23 -O1 -w "${A[@]}" -include $B/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx -I$S/tests -I$W -c $W/replay.cpp -o $W/replay.o
LINK=$(sed -E 's#CMakeFiles/worldserver\.dir/[^ ]+\.o##g; s# -o [^ ]+# #; s#^/usr/bin/c\+\+ #clang++ #' $B/src/server/worldserver/CMakeFiles/worldserver.dir/link.txt)
cd $B/src/server/worldserver
eval "$LINK $W/replay.o $W/catch_amalgamated.o -o $W/replay"
$W/replay "[.replay]"
