#!/bin/bash
# Builds and runs every Catch2 test of tests/ inside a slice's builder container, without a BUILD_TESTING
# reconfigure: the builder has no Catch2 package, so the tests compile against the single-header Catch2
# amalgamation (catch_amalgamated.{hpp,cpp}, Catch2 v3.5.3 `extras/`) kept in <work dir>, and link with the
# worldserver's own link line (/build/src/server/worldserver/CMakeFiles/worldserver.dir/link.txt) with the
# worldserver's main objects replaced by the test objects. The slice build (./dev-loop.sh --stack <slice>) must
# have run, so libgame.a and the other static libraries exist.
#
# usage: docker exec wow-<slice>-builder bash /src/tests/run-offline-tests.sh <work dir under /build> [catch args]
#   <work dir> holds catch_amalgamated.hpp/.cpp and catch2/catch_all.hpp (a one-line include of the former);
#   objects and the `tests` binary land there. Extra arguments go to the test binary (`"[BotRotationDsl]"`, `-l`).
set -euo pipefail
W=$1; shift || true
S=/src; B=/build
FLAGS=$(grep -E '^CXX_(DEFINES|INCLUDES)' $B/src/server/game/CMakeFiles/game.dir/flags.make | sed 's/^[A-Z_]* = //' | tr '\n' ' ')
# the game target's precompiled-header content is force-included, as the real `tests` target gets it through `game`
PCH=$B/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx
eval "CXXARGS=($FLAGS)"
CXX=(clang++ -std=c++23 -O1 -w "${CXXARGS[@]}" -include "$PCH" -I$S/tests -I$W "-DBOT_ROTATIONS_DIR=\"$S/contrib/bots/rotations\"")
mkdir -p "$W/obj"
[ -f "$W/catch_amalgamated.o" ] || "${CXX[@]}" -c "$W/catch_amalgamated.cpp" -o "$W/catch_amalgamated.o"
objs=()
pids=()
while IFS= read -r f; do
  o="$W/obj/$(echo "${f#$S/tests/}" | tr '/' '_').o"
  objs+=("$o")
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ "$S/src/server/game/Bots/BotRotationDsl.h" -nt "$o" ]; then
    "${CXX[@]}" -c "$f" -o "$o" &
    pids+=($!)
    while [ "$(jobs -rp | wc -l)" -ge "$(nproc)" ]; do wait -n || true; done
  fi
done < <(find $S/tests -name '*.cpp' | sort)
for p in "${pids[@]}"; do wait "$p"; done
LINK=$(cat $B/src/server/worldserver/CMakeFiles/worldserver.dir/link.txt)
# drop the worldserver's own objects and output, keep the libraries
LINK=$(echo "$LINK" | sed -E 's#CMakeFiles/worldserver\.dir/[^ ]+\.o##g; s# -o [^ ]+# #; s#^/usr/bin/c\+\+ #clang++ #')
cd $B/src/server/worldserver
eval "$LINK ${objs[*]} $W/catch_amalgamated.o -o $W/tests"
"$W/tests" "$@"
