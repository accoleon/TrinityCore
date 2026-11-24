#!/bin/bash
# usage: touch-build.sh  (run in the builder after the caller touched a source on the host)
export CCACHE_DISABLE=1
s=$(date +%s.%N)
cmake --build /build --target worldserver -j24 > /build/i1206/tb.log 2>&1; rc=$?
e=$(date +%s.%N)
grep -E 'Building CXX|Linking|undefined reference|error' /build/i1206/tb.log | head -20
awk -v a=$s -v b=$e -v rc=$rc 'BEGIN{printf "touch+build %.2f s rc=%d\n", b-a, rc}'
