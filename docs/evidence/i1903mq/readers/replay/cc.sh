#!/bin/bash
# cc.sh OUT PLANNER_DIR SOURCES...: compile against the tree's headers, PLANNER_DIR first
out=$1; pd=$2; shift 2
D=$(find /src/src/common /src/src/server/shared /src/src/server/database /src/src/server/game /src/src/server/proto -type d | sed 's/^/-I/')
nice -n 10 clang++ -std=c++20 -O1 -w -I$pd $D -I/w -I/src/tests/common -I/src/tests -I/src/dep/fmt/include -I/src/dep/g3dlite/include -I/src/dep/utf8cpp -I/src/dep/recastnavigation/Detour/Include -I/src/dep/short_alloc -I/src/dep/rapidjson/include -I/src/dep/advstd/include -I/src/dep/fmt/include/fmt/.. -I/src/dep/boost -DFMT_HEADER_ONLY "$@" -o $out
