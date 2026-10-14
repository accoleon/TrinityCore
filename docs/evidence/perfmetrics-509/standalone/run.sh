#!/bin/sh
# Run from the tree root: sh docs/evidence/perfmetrics-509/standalone/run.sh
D=docs/evidence/perfmetrics-509/standalone
g++ -std=c++20 -O1 -Wall -Wextra -I$D/stubs -Isrc/server/game/Bots $D/check.cpp src/server/game/Bots/BotPerf.cpp -o /tmp/botperf_check && /tmp/botperf_check
