# Seeded first cycle after excluding cmake's in-tree generator deps from the touch

Measurement run `slice-seed2`, 2026-09-30, host 32 threads. Build template
`stacks/build-template` (revision `e05df5879dd973b54ff917d962ce13c0ba918550`, 1618 objects, 870M),
slice `slice/slice-seed2` at the same revision.

## `./stack.sh new slice-seed2 --bots 2`

18.86 s (wall, `date +%s%N` bracket). 4 bots online, binary
`TrinityCore rev. e05df5879dd9 2026-09-30 19:22:19 -0700 (bots branch)`.

## Cycle 1: `./dev-loop.sh --stack slice-seed2` (seeded, first cycle)

* `=== Seeding /build from /home/accoleon/wowmidnight/stacks/build-template (revision e05df5879dd973b54ff917d962ce13c0ba918550, ~870M) ===`
* **no** `-- Configuring done` / `-- Generating done` anywhere (`grep -c` = 0) - the exclusion works
* `Building CXX object` lines: **1096** (`grep -c`)
* `build: 7s`; `wow-slice-seed2-worldserver ready again after 11s`
* total **18.95 s** (18,948 ms), 1151 output lines

### ccache delta across cycle 1

```
docker run --rm -v wowmidnight-builder-ccache:/ccache -e CCACHE_DIR=/ccache \
  -e CCACHE_MAXSIZE=30G --entrypoint ccache trinitycore/circle-ci:debian-13-builder -s
```

| | before | after cycle 1 |
|---|---|---|
| Cacheable calls | 336892 | 337988 (**+1096**) |
| Hits | 82668 | 83763 (**+1095**) |
| Misses | 254224 | 254225 (**+1**) |
| Uncacheable calls | 223 | 223 (+0) |

So the 1096 re-run edges are **1095 cache hits + 1 real compile**. The single miss is
`src/common/CMakeFiles/common.dir/GitRevision.cpp.o` - the only translation unit in the build tree
whose `.o.d` lists `revision_data.h` (verified: `grep -l revision_data.h **/*.o.d` in the template and
in the slice returns exactly that one file).

## Why 1096 edges re-run: the seed touch rewrites each target's precompiled header

The crux is not cmake's generator deps. Every object has `CMakeFiles/<t>.dir/cmake_pch.hxx.pch` as a
prerequisite (`src/server/game/CMakeFiles/game.dir/build.make:3181`), and the seed's
`find /build -type f ... -exec touch {} +` stamps it. `find`'s `+` form splits the tree into a few
invocations, and each invocation stamps all of its files with **one** timestamp - so per target the
PCH either shares its objects' timestamp (no rebuild) or is strictly newer than objects stamped in an
earlier invocation (rebuild).

Measured per target, mtime of `cmake_pch.hxx.pch` vs its objects (all epoch `1790825330.x`):

| target | objects | equal to pch mtime | rebuilt (cycle-1 log) |
|---|---|---|---|
| dep/g3dlite | 43 | 43 | 0 |
| dep/protobuf | 35 | 35 | 0 |
| src/common | 53 | 2 | 51 |
| src/common/network | 8 | 8 | 0 |
| src/server/database | 21 | 21 | 0 |
| src/server/proto | 99 | 99 | 0 |
| src/server/shared | 10 | 10 | 0 |
| src/server/bnetserver | 12 | 12 | 0 |
| src/server/game | 388 | 56 | 332 |
| src/server/scripts | 842 | 129 | 713 |
| src/server/worldserver | 4 | 4 | 0 |

Rebuilt columns are exactly `total - equal`, i.e. the rebuild set is the objects whose seed-touch
timestamp is older than their own PCH's. The stamp timestamps cluster tightly
(`.128412688`, `.129412699` (game .ts, proto/database/shared/bnetserver/common/network PCH + 202 of
their objects), `.132412735` (game PCH + 56 game objects), `.135412771` (scripts PCH + 129 scripts
objects + worldserver PCH + top-level `Makefile`)), which is the batching, not the tree.

Directory-order luck decides it: `src/server/{proto,database,shared,bnetserver,...}` fell inside one
invocation (PCH and objects the same stamp -> 0 rebuilds) while `game`'s and `scripts`' PCH landed in
an invocation later than most of their objects.

## `revision_data.h` (item 4)

| | template | slice |
|---|---|---|
| `TRINITY_GIT_COMMIT_HASH` | `e05df5879dd9` | `e05df5879dd9` (cycle 1) / `e05df5879dd9+` (after the cycle-3 touch) |
| `TRINITY_GIT_COMMIT_BRANCH` | `R"(bots)"` | `R"(slice/slice-seed2)"` |
| mtime | 2026-09-30 20:19:17.237392659 | absent before cycle 1; 20:28:50.574143502 after cycle 1; unchanged through cycle 2; 20:31:52.946886625 after cycle 3 |

`diff` = 3 lines (`HASH`, `BRANCH`, `FILEVERSION_STR`). The `revision_data.h` custom target
(`src/genrev/CMakeLists.txt`, an always-run `add_custom_target`) re-runs on every build, but
`configure_file` rewrites the file only when the content changes: the branch line makes it differ from
the template in every slice, and the dirty `+` makes a *touched* tree differ again (cycle 3).

It explains **1 of the 1096** edges (the miss, `GitRevision.cpp`), not the other 1095.

## Cycle 2: no source change

* `./dev-loop.sh --stack slice-seed2` -> 0.32 s:
  `no source change since the last cycle (use --watch to wait for one, --force to rebuild anyway)`
  (the guard at the end of `dev-loop.sh`), no build at all.
* `./dev-loop.sh --stack slice-seed2 --force` -> total **2.52 s**, `build: 2s`,
  `Building CXX object` lines **0**, `worldserver: unchanged`, `nothing to deploy`,
  `revision_data.h` mtime unchanged. ccache unchanged (337988 / 83763 / 254225 -> same).
  So a clean no-op cycle in the seeded world is ~2 s and already at zero edges.

## Cycle 3: `touch src/server/game/Server/Packet.cpp`

Total **14.52 s**, `build: 3s`, 2 edges (`GitRevision.cpp.o` (the dirty stamp) + `Packet.cpp.o`),
`Linking CXX executable .../worldserver`, `worldserver: deployed`,
`ready again after 10s`. ccache +2 cacheable, +1 hit, +1 miss.

## Template integrity after the run

`stacks/build-template/REVISION` unchanged (`captured=2026-09-30T20:19:27-07:00`, `revision=e05df5879dd973b54ff917d962ce13c0ba918550`,
`dirty=no`, `objects=1618`, `size=870M`), `find -name '*.o' | wc -l` = 1618, and

```
f01bcdaed8d4f7b99248d41ae8594587a0db93a18a9a5e584add481329354a27  CMakeCache.txt
f4b5c2d7ed3ba287b801cd316a199e8a11ca299a2c4d3c721561e628c0ca3853  Makefile
a8124c83830f424735ef3524b35430a42457ea77cece8a17b922e46a03655d46  revision_data.h
```
