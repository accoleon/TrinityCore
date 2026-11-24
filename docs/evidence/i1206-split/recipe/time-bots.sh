#!/bin/bash
# Time the game-target compile command alone (no ccache) for each Bots/*.cpp; two runs, keep the lower.
cd /build/src/server/game || exit 1
F=CMakeFiles/game.dir/flags.make
D=$(sed -n 's/^CXX_DEFINES = //p' $F); I=$(sed -n 's/^CXX_INCLUDES = //p' $F); X=$(sed -n 's/^CXX_FLAGS = //p' $F)
PCH="-Winvalid-pch -Xclang -include-pch -Xclang /build/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx.pch -Xclang -include -Xclang /build/src/server/game/CMakeFiles/game.dir/cmake_pch.hxx"
files=("$@"); [ ${#files[@]} -eq 0 ] && files=(/src/src/server/game/Bots/*.cpp)
for f in "${files[@]}"; do
  best=""
  for r in 1 2; do
    s=$(date +%s.%N)
    if ! eval "/usr/bin/c++ $D $I $X $PCH -o /tmp/i1206-scratch-$$.o -c $f" 2>/tmp/i1206-err-$$.txt; then echo "FAIL $f"; head -5 /tmp/i1206-err.txt; continue 2; fi
    e=$(date +%s.%N); t=$(awk -v a=$s -v b=$e 'BEGIN{printf "%.3f", b-a}')
    if [ -z "$best" ] || awk -v a=$t -v b=$best 'BEGIN{exit !(a<b)}'; then best=$t; fi
  done
  printf '%6.2f %6d %s\n' "$best" "$(wc -l < $f)" "$(basename $f)"
done
