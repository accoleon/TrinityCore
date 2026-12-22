#!/bin/bash
# Builds tests/game/BotHazardEscape.cpp against the slice's libgame with the Catch2 stand-in (runs in the slice builder).
set -e
cd /build
F=src/server/game/CMakeFiles/game.dir/flags.make
DEF=$(sed -n 's/^CXX_DEFINES = //p' $F)
INC=$(sed -n 's/^CXX_INCLUDES = //p' $F)
mkdir -p /tmp/tc_test
mkdir -p /tmp/tc_inc2
printf '#include "/tmp/tc_inc/tc_catch2.h"\n#include <cmath>\n#ifndef REQUIRE_FALSE\n#define REQUIRE_FALSE(...) REQUIRE(!(__VA_ARGS__))\n#endif\nnamespace Catch { struct Approx { double V; double M = 1e-4; explicit Approx(double v) : V(v) { } Approx margin(double m) const { Approx a = *this; a.M = m; return a; } friend bool operator==(double l, Approx const& r) { return std::abs(l - r.V) <= std::max(r.M, 1.2e-5 * std::abs(r.V)); } }; }\n' > /tmp/tc_inc2/tc_catch2.h
c++ -O1 -std=c++23 -Wno-narrowing -w $DEF -I/tmp/tc_inc2 $INC /src/tests/game/BotHazardEscape.cpp \
  -Wl,--start-group /build/src/server/game/libgame.a /build/src/server/shared/libshared.a /build/src/server/database/libdatabase.a /build/src/common/libcommon.a /build/dep/fmt/libfmt.a /build/dep/g3dlite/libg3dlib.a /build/dep/SFMT/libsfmt.a /build/dep/protobuf/libprotobuf.a /build/src/server/proto/libproto.a /build/src/common/mmaps_common/libmmaps_common.a /build/src/common/network/libtrinity_network.a /build/dep/recastnavigation/Recast/libRecast.a /build/dep/sqlite/libsqlite.a -Wl,--end-group -lboost_filesystem -lboost_system -lboost_locale -lboost_regex -lboost_program_options -lz -L/build/bin/Release/lib -lopenssl_ed25519 -Wl,-rpath,/build/bin/Release/lib -lmysqlclient /build/dep/argon2/libargon2.a /build/dep/recastnavigation/Detour/libDetour.a -lssl -lcrypto -lpthread -ldl \
  -o /tmp/tc_test/escape 2>&1 | tail -20
/tmp/tc_test/escape
