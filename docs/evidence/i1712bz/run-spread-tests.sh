#!/bin/bash
# Builds and runs the [botspread] Catch2 tests standalone (BotPositionPlanner + BotOrderBoard, no game library):
# usage: run-spread-tests.sh <tree> <build-dir-with-revision_data.h> <catch2-install-prefix>
set -e
T=$1; B=$2; C=$3; W=$(mktemp -d)
INC="-I$T/tests -I$T/src/common -I$T/src/server/game/Bots -I$T/src/server/game/Entities/Object -I$T/src/server/shared -I$T/src/server/game/Miscellaneous -I$T/dep/fmt/include -I$T/src/common/Utilities -I$T/src/common/Debugging -I$T/src/common/Logging -I$T/src/server/game/Entities -I$T/src/server/game/Entities/Unit -I$T/src/server/game/Server -I$T/src/server/game/Globals -I$T/src/server/game/DataStores -I$T/src/server/game/Maps -I$T/src/server/game/Spells -I$B -I$B/src/common -I$B/src/server/game -I$C/include"
for f in tests/game/BotSpreadOrders.cpp src/server/game/Bots/BotPositionPlanner.cpp src/server/game/Bots/BotOrderBoard.cpp; do
  ${CXX:-g++} -std=c++20 -O0 $INC -c "$T/$f" -o "$W/$(basename $f).o" & done; wait
${CXX:-g++} "$W"/*.o -L"$C/lib" -lCatch2Main -lCatch2 -o "$W/spreadtest"
"$W/spreadtest" "[botspread]"
