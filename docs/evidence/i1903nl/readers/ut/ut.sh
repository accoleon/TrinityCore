# ut.sh TREE: the touched pure unit cases of a tree with a stand-in for Catch2
cd "$(dirname "$0")"; for t in BotGatherProjection BotGatherSet BotDungeonPrepRules; do g++ -std=c++23 -O1 -w -I. -I$1/src/server/game/Bots -c $1/tests/game/$t.cpp -o $t.o & done; g++ -std=c++23 -O1 -w -I. -c main.cpp -o main.o & wait; g++ *.o -o t && ./t
