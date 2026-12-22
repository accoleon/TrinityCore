set -e
cd /build/offtests
CXX=$(grep CMAKE_CXX_COMPILER: /build/CMakeCache.txt | cut -d= -f2)
FLAGS=$(grep -E '^CXX_(DEFINES|INCLUDES)' /build/src/server/game/CMakeFiles/game.dir/flags.make | sed 's/^[A-Z_]* = //' | tr '\n' ' ')
[ -f catch.o ] || $CXX -std=c++20 -O1 -c catch_amalgamated.cpp -o catch.o &
for t in "$@"; do $CXX -std=c++20 -O1 $FLAGS -I/build/offtests -I/src/tests -I/src/src/server/game/Bots -c /src/tests/game/$t.cpp -o $t.o & done
for t in BotGroundWalk; do $CXX -std=c++23 -O2 $FLAGS -c /src/src/server/game/Bots/$t.cpp -o src_$t.o & done; wait
OBJ=""; for t in "$@"; do OBJ="$OBJ $t.o"; done
cd /build/src/server/worldserver
L=$(cat CMakeFiles/worldserver.dir/link.txt | sed -E 's# CMakeFiles/worldserver.dir/[^ ]*\.o##g; s#-o [^ ]*worldserver#-o /build/offtests/t#')
O="/build/offtests/src_BotGroundWalk.o"; for t in catch $(cd /build/offtests; echo $OBJ | sed 's/\.o//g'); do O="$O /build/offtests/$t.o"; done
eval "${L/ -o / $O -o }"
/build/offtests/t
