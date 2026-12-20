#!/bin/bash
# Builds tests/game/BotKickPlanner.cpp with the Catch2 stand-in against the slice's libgame objects.
set -e
cd /build
F=src/server/game/CMakeFiles/game.dir/flags.make
DEF=$(sed -n 's/^CXX_DEFINES = //p' $F)
INC=$(sed -n 's/^CXX_INCLUDES = //p' $F)
mkdir -p /tmp/tc_test
O=src/server/game/CMakeFiles/game.dir/Bots
c++ -O1 -std=c++23 -Wno-narrowing -w $DEF -I/tmp/tc_inc $INC /src/tests/game/BotKickPlanner.cpp \
  /src/src/server/game/Bots/BotKickPlanner.cpp /src/src/server/game/Bots/BotOrderBoard.cpp \
  -Wl,--start-group /build/src/server/game/libgame.a /build/src/server/shared/libshared.a /build/src/server/database/libdatabase.a /build/src/common/libcommon.a /build/dep/fmt/libfmt.a /build/dep/g3dlite/libg3dlib.a -Wl,--end-group \
  -o /tmp/tc_test/kick 2>&1 | tail -20
/tmp/tc_test/kick
