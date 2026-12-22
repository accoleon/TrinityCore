#!/bin/sh
# Builds the replay's libraries: /tmp/fi/new.so from the tree's BotGatherProjection.h, m1.0.so and m1.25.so with another KILL_MARGIN, old.so from
# merged-rules.h (the fifth number of a body is a share of its loss there, a factor of its own healing in the others).
cd "$(dirname "$0")/../../.." && mkdir -p /tmp/fi/inc
printf '#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8;\n' > /tmp/fi/inc/Define.h
one() { mkdir -p /tmp/fi/$1; sed "$3" $2 > /tmp/fi/$1/BotGatherProjection.h; g++ -std=c++20 -O2 -shared -fPIC -I/tmp/fi/$1 -I/tmp/fi/inc docs/evidence/i1903fi/project.cpp -o /tmp/fi/$1.so || exit 1; }
H=src/server/game/Bots/BotGatherProjection.h
one new $H ''; one old docs/evidence/i1903fi/merged-rules.h ''
for k in 1.15 1.3 1.5; do one r$k $H "s/if (body.Pool > line || body.Survival/if (body.Pool > line * (body.Tank ? 1.0 : $k) || body.Survival/"; done
one m1.0 $H 's/KILL_MARGIN = 1.5/KILL_MARGIN = 1.0/'; one m1.25 $H 's/KILL_MARGIN = 1.5/KILL_MARGIN = 1.25/'
