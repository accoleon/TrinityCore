#!/bin/bash
# fpbuild.sh SLICE : first configure of the slice's build directory, frame pointers switched on in it, then the build
cd /home/accoleon/wowmidnight; S=$1; B=stacks/active/$S/build; W=/home/accoleon/wowmidnight-runtime/i1914m-work
setsid ./dev-loop.sh --stack $S --build-only > $W/conf-$S.log 2>&1 & p=$!
until [ -e $B/.dev-loop-argv-sha ]; do sleep 0.3; kill -0 $p 2>/dev/null || break; done
kill -TERM -$p; docker exec -u 1000 wow-$S-builder pkill -f 'cmake --build' ; docker exec -u 1000 wow-$S-builder pkill make; docker exec -u 1000 wow-$S-builder pkill ninja; wait $p
docker exec -u 1000 wow-$S-builder cmake -DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer" /build 2>&1 | tail -1
grep CXX_FLAGS_RELEASE: $B/CMakeCache.txt
(time ./dev-loop.sh --stack $S --build-only) > $W/build-$S.log 2>&1; echo "build exit $?"; tail -5 $W/build-$S.log
grep CXX_FLAGS_RELEASE: $B/CMakeCache.txt
