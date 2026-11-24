#!/bin/bash
# cc.sh <file> [extra flags...]: compile one game TU like the build does (no ccache), all errors shown
cd /build/src/server/game || exit 1
F=CMakeFiles/game.dir/flags.make
D=$(sed -n 's/^CXX_DEFINES = //p' $F); I=$(sed -n 's/^CXX_INCLUDES = //p' $F); X=$(sed -n 's/^CXX_FLAGS = //p' $F | sed 's/-Wfatal-errors//')
PCH="-Winvalid-pch -Xclang -include-pch -Xclang /build/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx.pch -Xclang -include -Xclang /build/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx"
f=$1; shift
o=/tmp/cc-$(basename $f).o
[ -n "$NOPCH" ] && PCH=""
eval "/usr/bin/c++ $D $I $X $PCH -ferror-limit=200 $* -o $o -c $f"
