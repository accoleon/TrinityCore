#!/bin/bash
# leave the instance, set dungeon difficulty $1, unbind, re-enter Den of Nalorakk
D=$1; S=slice-i1247
say() { ./client.sh $S key Escape >/dev/null; ./client.sh $S key Escape >/dev/null; ./client.sh $S type "$1" >/dev/null; ./client.sh $S key Return >/dev/null; }
w() { tools/observe/observe $S wait --for $1 >/dev/null; }
tools/observe/observe $S console 'revive Rayna' >/dev/null; say '.cheat god on'; w 1
say '.go xyz -8949 -132 83 0'; w 10
tools/observe/observe $S wth eval Rayna "return GetZoneText()" | tail -1
tools/observe/observe $S wth eval Rayna "SetDungeonDifficultyID($D)" | tail -1
w 2; say '.instance unbind all'; w 3
