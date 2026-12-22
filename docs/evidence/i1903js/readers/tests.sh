#!/bin/bash
# tests.sh N: offline tests in the builder container, a new directory /build/js-tests-N
d=/build/js-tests-$1
docker exec -u $(id -u):$(id -g) wow-i1903js-builder sh -c "mkdir $d && cd $d && nice -n 10 cmake /src -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo -DSCRIPTS=static -DTOOLS=0 -DSERVERS=1 \$(grep -E '^(CMAKE_(C|CXX)_(COMPILER|FLAGS|COMPILER_LAUNCHER)|USE_[A-Z_]*|CMAKE_EXE_LINKER_FLAGS|CMAKE_LINKER_TYPE):' /build/CMakeCache.txt | sed 's/^/-D/' | grep -v ' ' | tr '\n' ' ') > /dev/null && nice -n 10 make -j6 tests && ./bin/RelWithDebInfo/bin/tests 2>&1 | tail -30 || ls tests"
