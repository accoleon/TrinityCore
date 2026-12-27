set -e -o pipefail
mkdir -p /build/ut-tmp
flags=$(grep '^CMAKE_CXX_FLAGS:' /build/CMakeCache.txt | cut -d= -f2-)
gen=$(grep '^CMAKE_GENERATOR:' /build/CMakeCache.txt | cut -d= -f2-)
grep -E '^(WITH_|USE_|TOOLS|SCRIPTS|SERVERS|NOJEM|CMAKE_BUILD_TYPE|CMAKE_EXE_LINKER_FLAGS:|CMAKE_SHARED_LINKER_FLAGS:|CMAKE_C_COMPILER_LAUNCHER|CMAKE_CXX_COMPILER_LAUNCHER)' /build/CMakeCache.txt | grep -v -- "-STRINGS:" | sed "s/^/-D/" > /build/ut-tmp/args
mapfile -t A < /build/ut-tmp/args
[ -f /build/unit-tests/Makefile ] || (mkdir -p /build/unit-tests && cd /build/unit-tests && cmake -S /src -B /build/unit-tests -G "$gen" "${A[@]}" "-DCMAKE_CXX_FLAGS=$flags" -DBUILD_TESTING=1 > /build/ut-tmp/cfg.log 2>&1) || { tail -20 /build/ut-tmp/cfg.log; exit 1; }
cmake --build /build/unit-tests --target tests -j${JOBS:-14} -- -k > /build/ut-tmp/b.log 2>&1 || { grep -E "error" -A4 /build/ut-tmp/b.log | head -40; exit 2; }
T=$(find /build/unit-tests -type f -name tests -perm -u+x | head -1); D=$(mktemp -d); cd $D; LD_LIBRARY_PATH=$(find /build/unit-tests -name '*.so*' -printf '%h:' | sort -u) $T 2>&1 | tail -40
